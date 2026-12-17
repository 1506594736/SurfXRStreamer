use crate::i18n::tr;
use eframe::egui::{Color32, Ui};
#[cfg(target_arch = "wasm32")]
use instant::Instant;
#[cfg(not(target_arch = "wasm32"))]
use std::time::Instant;
use std::{collections::VecDeque, time::Duration};
use surfxr_events::GraphStatistics;

const ADVICE: [&str; 7] = [
    "Rendering is slow. Lower game graphics or rendering resolution.",
    "Encoding is slow. Try a faster preset or a lower refresh rate.",
    "Estimated network delay is high. Lower the adaptive ceiling and check Wi-Fi.",
    "Decoding is slow. Lower streaming resolution or try H.264.",
    "Frames are waiting for decoding. Lower the refresh rate.",
    "Headset FPS trails PC FPS. Check headset load and wireless stability.",
    "Headset composition is slow. Reduce headset load.",
];
#[derive(Default)]
pub(super) struct Diagnostics(VecDeque<(Instant, [f32; 7])>);

impl Diagnostics {
    pub(super) fn observe(&mut self, s: &GraphStatistics) {
        let now = Instant::now();
        if self
            .0
            .back()
            .is_some_and(|(last, _)| now.duration_since(*last) > Duration::from_secs(1))
        {
            self.0.clear();
        }
        if !s.server_fps.is_finite()
            || s.server_fps <= 0.
            || !s.client_fps.is_finite()
            || s.client_fps <= 0.
        {
            return;
        }
        let ms = 1000. / s.server_fps.clamp(60., 144.);
        // Normalize each stage by its budget. FPS divergence is a symptom,
        // not a packet-loss counter. Prefer an actionable stage when present.
        let values = [
            (s.game_time_s + s.server_compositor_s) * 1000. / (ms * 0.95),
            s.encoder_s * 1000. / (ms * 0.7),
            s.network_s * 1000. / 15.,
            s.decoder_s * 1000. / ms,
            s.decoder_queue_s * 1000. / ms,
            ((1. - s.client_fps / s.server_fps) / 0.15).max(0.),
            s.client_compositor_s * 1000. / ms,
        ];
        if values.iter().any(|x| !x.is_finite() || *x < 0.)
            || s.encoder_s <= 0.
            || s.decoder_s <= 0.
        {
            return;
        }
        if self.0.len() >= 180 {
            self.0.pop_front();
        }
        self.0.push_back((now, values));
    }

    fn status(&self, now: Instant) -> &'static str {
        let mut high = [0usize; 7];
        let mut count = 0;
        for (time, values) in self
            .0
            .iter()
            .rev()
            .take_while(|(time, _)| now.duration_since(*time) < Duration::from_secs(2))
        {
            if count == 0 && now.duration_since(*time) > Duration::from_secs(1) {
                break;
            }
            count += 1;
            for (i, v) in values.iter().enumerate() {
                high[i] += usize::from(*v > 1.);
            }
        }
        if count < 30 {
            return "Waiting for recent VR frames";
        }
        let mut best = None;
        for i in [0, 1, 2, 3, 4, 6, 5] {
            if high[i] * 3 >= count && best.is_none_or(|j| high[i] > high[j] && i != 5) {
                best = Some(i);
            }
        }
        best.map_or("No sustained bottleneck detected", |i| ADVICE[i])
    }
    pub(super) fn ui(&self, ui: &mut Ui) {
        let message = self.status(Instant::now());
        ui.group(|ui| {
            ui.strong(tr("Live VR diagnosis"));
            if ADVICE.contains(&message) {
                ui.colored_label(Color32::from_rgb(239, 169, 60), tr(message));
            } else {
                ui.label(tr(message));
            }
        });
    }
}

#[test]
fn requires_sustained_recent_evidence() {
    let mut s = GraphStatistics {
        server_fps: 90.,
        client_fps: 90.,
        encoder_s: 0.003,
        decoder_s: 0.003,
        network_s: 0.005,
        ..Default::default()
    };
    let mut d = Diagnostics::default();
    for _ in 0..40 {
        d.observe(&s);
    }
    s.network_s = 0.04;
    d.observe(&s);
    assert_eq!(d.status(Instant::now()), "No sustained bottleneck detected");
    for _ in 0..40 {
        d.observe(&s);
    }
    assert_eq!(d.status(Instant::now()), ADVICE[2]);
    assert_eq!(
        d.status(Instant::now() + Duration::from_secs(3)),
        "Waiting for recent VR frames"
    );
    s.network_s = 0.004;
    s.decoder_s = 0.020;
    s.client_fps = 52.;
    for _ in 0..120 {
        d.observe(&s);
    }
    assert_eq!(d.status(Instant::now()), ADVICE[3]);
}
