use std::{
    collections::VecDeque,
    num::NonZeroUsize,
    time::{Duration, Instant},
};
use surfxr_common::SlidingWindowAverage;
use surfxr_events::BitrateDirectives;
use surfxr_session::{
    BitrateAdaptiveFramerateConfig, BitrateConfig, BitrateMode, settings_schema::Switch,
};

const UPDATE_INTERVAL: Duration = Duration::from_secs(1);

pub struct DynamicEncoderParams {
    pub bitrate_bps: f32,
    pub framerate: f32,
}

pub struct BitrateManager {
    nominal_frame_interval: Duration,
    frame_interval_average: SlidingWindowAverage<Duration>,
    // note: why packet_sizes_bits_history is a queue and not a sliding average? Because some
    // network samples will be dropped but not any packet size sample
    packet_bytes_history: VecDeque<(Duration, usize)>,
    packet_bytes_average: SlidingWindowAverage<f32>,
    network_latency_average: SlidingWindowAverage<Duration>,
    encoder_latency_average: SlidingWindowAverage<Duration>,
    decoder_latency_overstep_count: usize,
    last_frame_instant: Instant,
    last_update_instant: Instant,
    decoder_cap_bytes: Option<f32>,
    healthy_decoder_frames: usize,
    previous_config: Option<BitrateConfig>,
    update_needed: bool,
    startup_budget: Option<f32>,
}

impl BitrateManager {
    pub fn new(max_history_size: usize, initial_framerate: f32) -> Self {
        Self {
            nominal_frame_interval: Duration::from_secs_f32(1. / initial_framerate),
            frame_interval_average: SlidingWindowAverage::new(
                Duration::from_millis(16),
                max_history_size,
            ),
            packet_bytes_history: VecDeque::new(),
            packet_bytes_average: SlidingWindowAverage::new(50000.0, max_history_size),
            network_latency_average: SlidingWindowAverage::new(
                Duration::from_millis(5),
                max_history_size,
            ),
            encoder_latency_average: SlidingWindowAverage::new(
                Duration::from_millis(5),
                max_history_size,
            ),
            decoder_latency_overstep_count: 0,
            last_frame_instant: Instant::now(),
            last_update_instant: Instant::now(),
            decoder_cap_bytes: None,
            healthy_decoder_frames: 0,
            previous_config: None,
            update_needed: true,
            startup_budget: None,
        }
    }

    pub fn set_startup_budget(&mut self, mbps: u64) {
        self.startup_budget = Some(mbps as f32 * 1e6);
    }

    // Note: This is used to calculate the framerate/frame interval. The frame present is the most
    // accurate event for this use.
    pub fn report_frame_present(&mut self, config: &Switch<BitrateAdaptiveFramerateConfig>) {
        let now = Instant::now();

        let interval = now - self.last_frame_instant;
        self.last_frame_instant = now;

        if let Some(config) = config.as_option() {
            let interval_ratio =
                interval.as_secs_f32() / self.frame_interval_average.get_average().as_secs_f32();

            self.frame_interval_average.submit_sample(interval);

            if interval_ratio > config.framerate_reset_threshold_multiplier
                || interval_ratio < 1.0 / config.framerate_reset_threshold_multiplier
            {
                // Clear most of the samples, keep some for stability
                self.frame_interval_average
                    .retain(NonZeroUsize::new(5).unwrap());
                self.update_needed = true;
            }
        }
    }

    pub fn report_frame_encoded(
        &mut self,
        timestamp: Duration,
        encoder_latency: Duration,
        size_bytes: usize,
    ) {
        self.encoder_latency_average.submit_sample(encoder_latency);

        // Do not retain unbounded history when client feedback goes missing.
        if self.packet_bytes_history.len() >= 1024 {
            self.packet_bytes_history.pop_front();
        }
        self.packet_bytes_history.push_back((timestamp, size_bytes));
    }

    // decoder_latency is used to learn a suitable maximum bitrate bound to avoid decoder runaway
    // latency
    pub fn report_frame_latencies(
        &mut self,
        config: &BitrateMode,
        timestamp: Duration,
        network_latency: Duration,
        decoder_latency: Duration,
    ) {
        if network_latency.is_zero() {
            return;
        }

        // A stale or duplicate report must not consume newer frames or count
        // toward decoder overload/recovery. Drop skipped frames only on a match.
        let Some(index) = self
            .packet_bytes_history
            .iter()
            .position(|(t, _)| *t == timestamp)
        else {
            return;
        };
        let size_bytes = self.packet_bytes_history[index].1;
        self.packet_bytes_history.drain(..=index);
        self.packet_bytes_average.submit_sample(size_bytes as f32);
        self.network_latency_average.submit_sample(network_latency);

        let BitrateMode::Adaptive {
            decoder_latency_limiter: Switch::Enabled(config),
            ..
        } = config
        else {
            self.reset_decoder_limit();
            return;
        };

        if decoder_latency > Duration::from_millis(config.max_decoder_latency_ms) {
            self.healthy_decoder_frames = 0;
            self.decoder_latency_overstep_count += 1;
            if self.decoder_latency_overstep_count >= config.latency_overstep_frames {
                let observed = self.packet_bytes_average.get_average();
                if observed > 0.0 {
                    let base = observed.min(self.decoder_cap_bytes.unwrap_or(observed));
                    self.decoder_cap_bytes = Some(base * config.latency_overstep_multiplier);
                    self.update_needed = true;
                }
                self.decoder_latency_overstep_count = 0;
            }
        } else {
            self.decoder_latency_overstep_count = 0;
            if self.decoder_cap_bytes.is_some() {
                if decoder_latency.is_zero() {
                    self.healthy_decoder_frames = 0;
                } else {
                    self.healthy_decoder_frames = self.healthy_decoder_frames.saturating_add(1);
                }
            }
        }
    }

    fn reset_decoder_limit(&mut self) {
        self.decoder_cap_bytes = None;
        self.healthy_decoder_frames = 0;
        self.decoder_latency_overstep_count = 0;
    }

    pub fn get_encoder_params(
        &mut self,
        config: &BitrateConfig,
    ) -> Option<(DynamicEncoderParams, BitrateDirectives)> {
        let now = Instant::now();

        if self.previous_config.as_ref() != Some(config) {
            self.previous_config = Some(config.clone());
            // Continue method. Always update bitrate in this case
        } else if !self.update_needed
            && (now < self.last_update_instant + UPDATE_INTERVAL
                || matches!(config.mode, BitrateMode::ConstantMbps(_)))
        {
            return None;
        }

        let regular_update = now.duration_since(self.last_update_instant) >= UPDATE_INTERVAL;
        if !matches!(
            &config.mode,
            BitrateMode::Adaptive {
                decoder_latency_limiter: Switch::Enabled(_),
                ..
            }
        ) {
            self.reset_decoder_limit();
        }
        self.last_update_instant = now;
        self.update_needed = false;

        let frame_interval = if config.adapt_to_framerate.enabled() {
            self.frame_interval_average.get_average()
        } else {
            self.nominal_frame_interval
        };

        let framerate = 1.0 / f32::min(frame_interval.as_secs_f32(), 1.0);
        let mut bitrate_directives = BitrateDirectives::default();

        let startup = self.startup_budget.take();
        let bitrate_bps = match &config.mode {
            BitrateMode::ConstantMbps(bitrate_mbps) => *bitrate_mbps as f32 * 1e6,
            BitrateMode::Adaptive {
                saturation_multiplier,
                max_throughput_mbps,
                min_throughput_mbps,
                max_network_latency_ms,
                encoder_latency_limiter,
                decoder_latency_limiter: _,
            } => {
                let packet_bytes_average = self.packet_bytes_average.get_average();
                let network_latency_average_s =
                    self.network_latency_average.get_average().as_secs_f32();

                let mut throughput_bps =
                    packet_bytes_average * 8.0 * saturation_multiplier / network_latency_average_s;
                if let Some(limit) = startup {
                    throughput_bps = throughput_bps.min(limit);
                }
                bitrate_directives.scaled_calculated_throughput_bps = Some(throughput_bps);

                if let Some(cap) = &mut self.decoder_cap_bytes {
                    // Probe at most once per regular update after a nominal
                    // second of healthy reports. Never raise the network target.
                    let window = (1.0 / self.nominal_frame_interval.as_secs_f32()).round() as usize;
                    if regular_update
                        && self.healthy_decoder_frames >= window.max(1)
                        && *cap * 8.0 * framerate <= throughput_bps
                    {
                        *cap *= 1.02;
                        self.healthy_decoder_frames = 0;
                    }
                    let limit_bps = *cap * 8.0 * framerate;
                    throughput_bps = throughput_bps.min(limit_bps);
                    bitrate_directives.decoder_latency_limiter_bps = Some(limit_bps);
                }

                if let Switch::Enabled(max_ms) = max_network_latency_ms {
                    let max_bps =
                        throughput_bps * (*max_ms as f32 / 1000.0) / network_latency_average_s;
                    throughput_bps = f32::min(throughput_bps, max_bps);

                    bitrate_directives.network_latency_limiter_bps = Some(max_bps);
                }

                if let Switch::Enabled(config) = encoder_latency_limiter {
                    // Note: this assumes linear relationship between bitrate and encoder latency
                    // but this may not be the case
                    let saturation = self.encoder_latency_average.get_average().as_secs_f32()
                        / self.nominal_frame_interval.as_secs_f32();
                    let max_bps = throughput_bps * config.max_saturation_multiplier / saturation;
                    bitrate_directives.encoder_latency_limiter_bps = Some(max_bps);

                    if saturation > config.max_saturation_multiplier {
                        throughput_bps = f32::min(throughput_bps, max_bps);
                    }
                }

                if let Switch::Enabled(max) = max_throughput_mbps {
                    let max_bps = *max as f32 * 1e6;
                    throughput_bps = f32::min(throughput_bps, max_bps);

                    bitrate_directives.manual_max_throughput_bps = Some(max_bps);
                }
                if let Switch::Enabled(min) = min_throughput_mbps {
                    let min_bps = *min as f32 * 1e6;
                    throughput_bps = f32::max(throughput_bps, min_bps);

                    bitrate_directives.manual_min_throughput_bps = Some(min_bps);
                }

                // NB: Here we assign the calculated throughput to the requested bitrate. This is
                // crucial for the working of the adaptive bitrate algorithm. The goal is to
                // optimally occupy the available bandwidth, which is when the bitrate corresponds
                // to the throughput.
                throughput_bps
            }
        };

        bitrate_directives.requested_bitrate_bps = bitrate_bps;

        Some((
            DynamicEncoderParams {
                bitrate_bps,
                framerate,
            },
            bitrate_directives,
        ))
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use surfxr_session::DecoderLatencyLimiter;

    #[test]
    fn startup_budget_only_limits_the_initial_adaptive_target() {
        let mut m = BitrateManager::new(1, 90.);
        m.set_startup_budget(24);
        assert_eq!(m.get_encoder_params(&adaptive()).unwrap().0.bitrate_bps, 24e6);
        m.update_needed = true;
        assert_eq!(m.get_encoder_params(&adaptive()).unwrap().0.bitrate_bps, 80e6);
        m.set_startup_budget(24);
        let mut cfg = adaptive();
        cfg.mode = BitrateMode::ConstantMbps(64);
        assert_eq!(m.get_encoder_params(&cfg).unwrap().0.bitrate_bps, 64e6);
    }

    fn adaptive() -> BitrateConfig {
        BitrateConfig {
            mode: BitrateMode::Adaptive {
                saturation_multiplier: 1.0,
                max_throughput_mbps: Switch::Disabled,
                min_throughput_mbps: Switch::Disabled,
                max_network_latency_ms: Switch::Disabled,
                encoder_latency_limiter: Switch::Disabled,
                decoder_latency_limiter: Switch::Enabled(DecoderLatencyLimiter {
                    max_decoder_latency_ms: 30,
                    latency_overstep_frames: 2,
                    latency_overstep_multiplier: 0.99,
                }),
            },
            adapt_to_framerate: Switch::Disabled,
            history_size: 1,
            image_corruption_fix: false,
        }
    }

    fn feedback(m: &mut BitrateManager, cfg: &BitrateConfig, n: u64, ms: u64) {
        let stamp = Duration::from_millis(n);
        m.report_frame_encoded(stamp, Duration::from_millis(1), 125_000);
        m.report_frame_latencies(
            &cfg.mode,
            stamp,
            Duration::from_millis(5),
            Duration::from_millis(ms),
        );
    }

    #[test]
    fn decoder_limit_converts_bytes_per_picture_at_stream_fps() {
        for fps in [72.0, 90.0, 120.0] {
            let cfg = adaptive();
            let mut m = BitrateManager::new(1, fps);
            feedback(&mut m, &cfg, 1, 40);
            assert_eq!(
                m.get_encoder_params(&cfg).unwrap().0.bitrate_bps,
                200_000_000.0
            );
            feedback(&mut m, &cfg, 2, 40);
            let (params, stats) = m.get_encoder_params(&cfg).unwrap();
            assert!(
                (params.bitrate_bps - fps * 990_000.0).abs() < 32.0,
                "{}",
                params.bitrate_bps
            );
            assert_eq!(stats.decoder_latency_limiter_bps, Some(params.bitrate_bps));
        }
    }

    #[test]
    fn recovery_requires_sustained_health_and_respects_user_ceiling() {
        let mut cfg = adaptive();
        let mut m = BitrateManager::new(1, 120.0);
        feedback(&mut m, &cfg, 1, 40);
        feedback(&mut m, &cfg, 2, 40);
        let low = m.get_encoder_params(&cfg).unwrap().0.bitrate_bps;
        for i in 3..123 {
            feedback(&mut m, &cfg, i, 4);
        }
        feedback(&mut m, &cfg, 123, 40);
        m.last_update_instant -= UPDATE_INTERVAL;
        assert_eq!(m.get_encoder_params(&cfg).unwrap().0.bitrate_bps, low);
        for i in 124..244 {
            feedback(&mut m, &cfg, i, 4);
        }
        if let BitrateMode::Adaptive {
            max_throughput_mbps,
            ..
        } = &mut cfg.mode
        {
            *max_throughput_mbps = Switch::Enabled(120);
        }
        m.last_update_instant -= UPDATE_INTERVAL;
        let (params, stats) = m.get_encoder_params(&cfg).unwrap();
        assert_eq!(params.bitrate_bps, 120_000_000.0);
        assert!((stats.decoder_latency_limiter_bps.unwrap() - low * 1.02).abs() < 32.0);
    }

    #[test]
    fn stale_feedback_cannot_discard_next_sample_or_trigger_overload() {
        let cfg = adaptive();
        let mut m = BitrateManager::new(1, 90.0);
        feedback(&mut m, &cfg, 1, 40);
        m.report_frame_encoded(Duration::from_millis(2), Duration::ZERO, 125_000);
        for stamp in [1, 2] {
            m.report_frame_latencies(
                &cfg.mode,
                Duration::from_millis(stamp),
                Duration::from_millis(5),
                Duration::from_millis(if stamp == 1 { 40 } else { 4 }),
            );
        }
        assert!(
            m.get_encoder_params(&cfg)
                .unwrap()
                .1
                .decoder_latency_limiter_bps
                .is_none()
        );
        assert!(m.packet_bytes_history.is_empty());
    }

    #[test]
    fn switching_to_constant_and_back_forgets_previous_cap() {
        let mut cfg = adaptive();
        let mut m = BitrateManager::new(1, 90.0);
        feedback(&mut m, &cfg, 1, 40);
        feedback(&mut m, &cfg, 2, 40);
        assert!(
            m.get_encoder_params(&cfg)
                .unwrap()
                .1
                .decoder_latency_limiter_bps
                .is_some()
        );
        cfg.mode = BitrateMode::ConstantMbps(100);
        assert_eq!(
            m.get_encoder_params(&cfg).unwrap().0.bitrate_bps,
            100_000_000.0
        );
        assert!(
            m.get_encoder_params(&adaptive())
                .unwrap()
                .1
                .decoder_latency_limiter_bps
                .is_none()
        );
    }
}
