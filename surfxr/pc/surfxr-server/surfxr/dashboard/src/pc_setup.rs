//! One explicit PC setup action. Never stop streams or opt users into autostart.
use crate::{desktop_service, i18n::tr, service_elevation};
use eframe::egui::{self, Ui};
use std::{
    sync::mpsc,
    time::{Duration, Instant},
};

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
enum Step {
    Install,
    DesktopRules,
    Start,
    Verify,
    VrRules,
    Driver,
}
impl Step {
    fn key(self) -> &'static str {
        match self {
            Self::Install => "Installing the desktop service",
            Self::DesktopRules => "Allowing SurfXR on the local network",
            Self::Start => "Starting the desktop service",
            Self::Verify => "Checking the desktop service",
            Self::VrRules => "Allowing SteamVR on the local network",
            Self::Driver => "Registering the SurfXR driver",
        }
    }
    fn vr(self) -> bool {
        matches!(self, Self::Driver | Self::VrRules)
    }
}

#[derive(Debug, PartialEq)]
enum Outcome {
    Desktop,
    Both,
    NoRuntime,
    Failed(Step, String),
}
fn prepare(
    service: desktop_service::ServiceStatus,
    vr: bool,
    runtime_available: impl FnOnce() -> bool,
    mut run: impl FnMut(Step) -> Result<(), String>,
) -> Outcome {
    let mut steps = vec![];
    if !service.installed {
        steps.push(Step::Install);
    }
    steps.push(Step::DesktopRules);
    if !service.running {
        steps.push(Step::Start);
    }
    steps.push(Step::Verify);
    for step in steps {
        if let Err(e) = run(step) {
            return Outcome::Failed(step, e);
        }
    }
    if !vr {
        return Outcome::Desktop;
    }
    if !runtime_available() {
        return Outcome::NoRuntime;
    }
    for step in [Step::VrRules, Step::Driver] {
        if let Err(e) = run(step) {
            return Outcome::Failed(step, e);
        }
    }
    Outcome::Both
}

fn execute(step: Step) -> Result<(), String> {
    match step {
        Step::Install => service_elevation::action("install"),
        Step::DesktopRules => service_elevation::action("desktop-lan"),
        Step::VrRules => service_elevation::action("vr-lan"),
        Step::Start => service_elevation::action("start"),
        Step::Verify => {
            // sc start can return START_PENDING. Only the setup worker waits.
            let deadline = Instant::now() + Duration::from_secs(10);
            loop {
                if desktop_service::status().running {
                    return Ok(());
                }
                if Instant::now() >= deadline {
                    return Err("Desktop service did not reach Running.".into());
                }
                std::thread::sleep(Duration::from_millis(200));
            }
        }
        Step::Driver => {
            let root = crate::get_filesystem_layout().openvr_driver_root_dir;
            if !root.join("bin/win64/driver_surfxr_server.dll").is_file()
                || !root.join("driver.vrdrivermanifest").is_file()
            {
                return Err(
                    "SurfXR driver files are missing. Reinstall the complete PC package.".into(),
                );
            }
            // OpenVR registration belongs to the interactive user, never the UAC worker.
            let registered = || {
                surfxr_server_io::get_registered_drivers()
                    .map(|paths| {
                        paths
                            .iter()
                            .any(|p| p == &root || crate::dashboard::same_driver_path(p, &root))
                    })
                    .map_err(|e| e.to_string())
            };
            if !registered()? {
                surfxr_server_io::driver_registration(std::slice::from_ref(&root), true)
                    .map_err(|e| e.to_string())?;
                if !registered()? {
                    return Err("Driver registration was not confirmed.".into());
                }
            }
            Ok(())
        }
    }
}

enum Progress {
    Running(Step),
    Finished(Outcome),
    Interrupted,
}
pub struct Setup {
    vr: bool,
    pending: Option<mpsc::Receiver<Progress>>,
    progress: Option<Progress>,
}
impl Default for Setup {
    fn default() -> Self {
        Self {
            vr: true,
            pending: None,
            progress: None,
        }
    }
}
impl Setup {
    fn start(&mut self) {
        let vr = self.vr;
        let (send, recv) = mpsc::channel();
        if desktop_service::run_task(move || {
            let result = prepare(
                desktop_service::status(),
                vr,
                || {
                    surfxr_server_io::steamvr_root_dir()
                        .is_ok_and(|p| p.join("bin/win64/vrserver.exe").is_file())
                },
                |step| {
                    let _ = send.send(Progress::Running(step));
                    execute(step)
                },
            );
            let _ = send.send(Progress::Finished(result));
        }) {
            self.pending = Some(recv);
            self.progress = None;
        }
    }

    pub fn clear(&mut self) {
        if self.pending.is_none() {
            self.progress = None;
        }
    }

    pub fn ui(&mut self, ui: &mut Ui) {
        if let Some(receiver) = &self.pending {
            loop {
                match receiver.try_recv() {
                    Ok(Progress::Running(step)) => self.progress = Some(Progress::Running(step)),
                    Ok(done) => {
                        self.progress = Some(done);
                        self.pending = None;
                        break;
                    }
                    Err(mpsc::TryRecvError::Empty) => break,
                    Err(mpsc::TryRecvError::Disconnected) => {
                        self.progress = Some(Progress::Interrupted);
                        self.pending = None;
                        break;
                    }
                }
            }
        }
        ui.label(tr("Allow local network access and install and start the desktop service. Windows may ask for administrator approval."));
        ui.add_enabled_ui(!desktop_service::busy() && self.pending.is_none(), |ui| {
            if ui
                .checkbox(
                    &mut self.vr,
                    tr("Also set up PC VR if SteamVR is installed"),
                )
                .changed()
            {
                self.clear();
            }
            if ui
                .add(egui::Button::new(tr("Set up this PC")).min_size(egui::vec2(200., 36.)))
                .clicked()
            {
                self.start();
            }
        });
        if desktop_service::busy() || self.pending.is_some() {
            ui.ctx().request_repaint_after(Duration::from_millis(200));
            ui.horizontal(|ui| {
                ui.spinner();
                if let Some(Progress::Running(step)) = self.progress {
                    ui.label(tr(step.key()));
                }
            });
            return;
        }
        if matches!(self.progress, Some(Progress::Interrupted)) {
            ui.colored_label(
                egui::Color32::LIGHT_RED,
                tr("Installer worker stopped unexpectedly"),
            );
        }
        let Some(Progress::Finished(result)) = &self.progress else {
            return;
        };
        match result {
            Outcome::Both => {
                ui.label(tr(
                    "Desktop and SteamVR setup complete. Continue with your headset.",
                ));
            }
            Outcome::Desktop => {
                ui.label(tr("Desktop setup complete. Continue with your headset."));
            }
            Outcome::NoRuntime => {
                ui.label(tr("Desktop setup complete. For VR, install and open SteamVR once, then run PC setup again."));
            }
            Outcome::Failed(step, reason) => {
                ui.colored_label(
                    egui::Color32::LIGHT_RED,
                    format!("{} · {}", tr(step.key()), tr("Setup incomplete")),
                );
                ui.label(tr(if step.vr() {
                    "Desktop setup complete. Check SteamVR and retry PC setup, or continue with desktop only."
                } else {
                    "Check administrator approval and the PC installation. Retry setup or open manual controls."
                }));
                ui.collapsing(tr("Installation details"), |ui| {
                    ui.label(tr(reason));
                });
            }
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use Step::*;
    use desktop_service::ServiceStatus;

    #[test]
    fn fresh_setup_and_rerun_keep_the_correct_order() {
        let mut calls = vec![];
        let mut run = |s| {
            calls.push(s);
            Ok(())
        };
        assert_eq!(
            prepare(ServiceStatus::default(), true, || true, &mut run),
            Outcome::Both
        );
        assert_eq!(
            calls,
            [Install, DesktopRules, Start, Verify, VrRules, Driver]
        );
        for running in [true, false] {
            let mut calls = vec![];
            let result = prepare(
                ServiceStatus {
                    installed: true,
                    running,
                },
                false,
                || panic!("desktop only must not touch OpenVR"),
                |s| {
                    calls.push(s);
                    Ok(())
                },
            );
            assert_eq!(result, Outcome::Desktop);
            assert_eq!(
                calls,
                if running {
                    vec![DesktopRules, Verify]
                } else {
                    vec![DesktopRules, Start, Verify]
                }
            );
        }
    }

    #[test]
    fn missing_steamvr_preserves_desktop_and_does_not_register() {
        let result = prepare(
            ServiceStatus::default(),
            true,
            || false,
            |s| {
                assert!(!s.vr());
                Ok(())
            },
        );
        assert_eq!(result, Outcome::NoRuntime);
    }

    #[test]
    fn cancellation_or_failure_stops_at_the_failed_step() {
        for fail in [Install, DesktopRules, Start, Verify, VrRules, Driver] {
            let mut failed = false;
            let result = prepare(
                ServiceStatus::default(),
                true,
                || true,
                |s| {
                    assert!(!failed);
                    failed = s == fail;
                    if failed {
                        Err("cancelled".into())
                    } else {
                        Ok(())
                    }
                },
            );
            assert_eq!(result, Outcome::Failed(fail, "cancelled".into()));
        }
    }
}
