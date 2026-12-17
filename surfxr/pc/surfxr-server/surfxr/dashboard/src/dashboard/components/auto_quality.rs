//! Read existing pipeline telemetry. Browsing never writes settings.
use crate::i18n::tr;
#[cfg(target_arch = "wasm32")]
use instant::Instant;
use serde_json::json;
#[cfg(not(target_arch = "wasm32"))]
use std::time::Instant;
use std::{collections::VecDeque, time::Duration};
use surfxr_events::GraphStatistics;
use surfxr_packets::{PathSegment, PathValuePair};
use surfxr_session::frame_settings::TIERS;

#[derive(Default)]
pub(super) struct AutoQuality {
    history: VecDeque<(Instant, f32, f32, f32, f32)>,
}
#[derive(Debug, PartialEq)]
struct Plan {
    tier: usize,
    hz: u32,
    mbps: u32,
}

impl AutoQuality {
    pub(super) fn observe(&mut self, stats: &GraphStatistics) {
        let now = Instant::now();
        if self
            .history
            .back()
            .is_some_and(|s| now.duration_since(s.0) > Duration::from_secs(2))
        {
            self.history.clear();
        }
        let gpu = (stats.game_time_s + stats.server_compositor_s) * 1000.;
        let enc = stats.encoder_s * 1000.;
        let net = stats.network_s * 1000.;
        let rate = stats.bitrate_bps / 1e6;
        if [gpu, enc, net, rate]
            .iter()
            .all(|n| n.is_finite() && *n > 0.)
        {
            if self.history.len() >= 180 {
                self.history.pop_front();
            }
            self.history.push_back((now, gpu, enc, net, rate));
        }
    }
    fn plan(&self, now: Instant) -> Option<Plan> {
        let valid: Vec<_> = self
            .history
            .iter()
            .filter(|s| now.duration_since(s.0) < Duration::from_secs(5))
            .collect();
        if valid.len() < 60 || now.duration_since(valid.last()?.0) > Duration::from_secs(2) {
            return None;
        }
        let percentile = |mut v: Vec<f32>, p: usize| {
            v.sort_by(f32::total_cmp);
            v[(v.len() - 1) * p / 100]
        };
        let gpu = percentile(valid.iter().map(|s| s.1).collect(), 90);
        let enc = percentile(valid.iter().map(|s| s.2).collect(), 90);
        let net = percentile(valid.iter().map(|s| s.3).collect(), 90);
        let rate = percentile(valid.iter().map(|s| s.4).collect(), 50);
        let (tier, hz, cap) = if gpu > 12. || enc > 8. || net > 16. {
            (2, 72, 60)
        } else if gpu > 7. || enc > 5. || net > 8. {
            (3, 90, 90)
        } else {
            (5, 120, 150)
        };
        let factor = if net > 16. {
            0.7
        } else if net > 8. {
            0.9
        } else {
            1.1
        };
        let mbps = ((rate * factor).round() as u32).clamp(10, cap);
        Some(Plan { tier, hz, mbps })
    }
    pub(super) fn ui(
        &mut self,
        ui: &mut eframe::egui::Ui,
        settings: &serde_json::Value,
    ) -> Vec<PathValuePair> {
        let Some(plan) = self.plan(Instant::now()) else {
            ui.weak(tr(
                "Auto quality needs recent VR frames. Start streaming and return here.",
            ));
            return vec![];
        };
        let (width, height) = TIERS[plan.tier];
        ui.label(format!(
            "{}  {} x {} / {} Hz / {} Mbps",
            tr("Auto quality"),
            width,
            height,
            plan.hz,
            plan.mbps
        ));
        ui.weak(tr("Apply to enable adaptive bitrate with this ceiling. A conflicting minimum will be disabled. Save your game before restarting SteamVR."));
        if ui.button(tr("Apply recommended quality")).clicked() {
            self.history.clear();
            return plan.changes(settings);
        }
        vec![]
    }
}
impl Plan {
    fn changes(&self, settings: &serde_json::Value) -> Vec<PathValuePair> {
        let (w, h) = TIERS[self.tier];
        let mut values = vec![];
        let mut set = |field: &str, value| {
            values.push(PathValuePair {
                path: format!("session_settings.video.{field}")
                    .split('.')
                    .map(|s| PathSegment::Name(s.into()))
                    .collect(),
                value,
            })
        };
        for field in [
            "emulated_headset_view_resolution",
            "transcoding_view_resolution",
        ] {
            set(&format!("{field}.variant"), json!("Absolute"));
            set(&format!("{field}.Absolute.width"), json!(w));
            set(&format!("{field}.Absolute.height.set"), json!(true));
            set(&format!("{field}.Absolute.height.content"), json!(h));
        }
        set("preferred_fps", json!(self.hz as f32));
        set("bitrate.mode.variant", json!("Adaptive"));
        set(
            "bitrate.mode.Adaptive.max_throughput_mbps.enabled",
            json!(true),
        );
        set(
            "bitrate.mode.Adaptive.max_throughput_mbps.content",
            json!(self.mbps),
        );
        let floor = &settings["video"]["bitrate"]["mode"]["Adaptive"]["min_throughput_mbps"];
        if floor["enabled"] == true
            && floor["content"]
                .as_u64()
                .is_some_and(|v| v >= u64::from(self.mbps))
        {
            set(
                "bitrate.mode.Adaptive.min_throughput_mbps.enabled",
                json!(false),
            );
        }
        values
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn plans_only_from_fresh_valid_samples() {
        let mut advisor = AutoQuality::default();
        let mut sample = GraphStatistics {
            game_time_s: 0.005,
            encoder_s: 0.003,
            network_s: 0.004,
            bitrate_bps: 100e6,
            ..Default::default()
        };
        for _ in 0..59 {
            advisor.observe(&sample);
        }
        assert!(advisor.plan(Instant::now()).is_none());
        advisor.observe(&sample);
        let fast = advisor.plan(Instant::now()).unwrap();
        assert_eq!(
            fast,
            Plan {
                tier: 5,
                hz: 120,
                mbps: 110
            }
        );
        let mut server = surfxr_server_io::ServerSessionManager::new(None);
        {
            let mut session = server.session_mut();
            let mode = &mut session.session_settings.video.bitrate.mode;
            mode.ConstantMbps = 55;
            mode.Adaptive.min_throughput_mbps.enabled = true;
            mode.Adaptive.min_throughput_mbps.content = 120;
        }
        let settings = json!(server.session().session_settings);
        server.set_session_values(fast.changes(&settings)).unwrap();
        let mode = &server.session().session_settings.video.bitrate.mode;
        assert_eq!(mode.ConstantMbps, 55);
        assert!(!mode.Adaptive.min_throughput_mbps.enabled);
        assert!(matches!(
            server.settings().video.bitrate.mode,
            surfxr_session::BitrateMode::Adaptive { .. }
        ));
        let snapshot = server.frame_snapshot(1);
        assert_eq!(
            (snapshot.quality, snapshot.fps, snapshot.bitrate),
            (4., 120., 110.)
        );
        sample.network_s = 0.022;
        for _ in 0..60 {
            advisor.observe(&sample);
        }
        assert_eq!(
            advisor.plan(Instant::now()),
            Some(Plan {
                tier: 2,
                hz: 72,
                mbps: 60
            })
        );
        assert!(
            advisor
                .plan(Instant::now() + Duration::from_secs(3))
                .is_none()
        );
        sample.network_s = f32::NAN;
        advisor.observe(&sample);
        assert_eq!(advisor.history.len(), 120);
    }
}
