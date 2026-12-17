use super::{FrameInstaller, valid_target};
use crate::i18n::tr;
use eframe::egui::{self, Ui};

pub(super) fn destination(input: &str) -> Option<String> {
    let input = input.trim();
    let target = if input.contains('@') {
        input.to_owned()
    } else {
        format!("steamos@{input}")
    };
    if !valid_target(&target) {
        return None;
    }
    let (_, host) = target.split_once('@')?;
    if host.bytes().all(|c| c.is_ascii_digit() || c == b'.') {
        let ip = host.parse::<std::net::Ipv4Addr>().ok()?;
        if ip.is_loopback() || ip.is_unspecified() || ip.is_multicast() || ip.is_broadcast() {
            return None;
        }
    }
    Some(target)
}

pub(super) fn diagnostic(error: String) -> String {
    let hint = if error.contains("Windows OpenSSH Client is required for Devkit") {
        "Windows OpenSSH Client is required for Devkit. Install it or use manual SSH."
    } else if error.contains("Devkit login") {
        "Devkit login is unavailable. Register this PC again or use manual SSH."
    } else if error.contains("Cannot resolve") {
        "Enter the IPv4 address shown on Frame and try again."
    } else if error.contains("SSH operation failed") {
        "Check the Frame address, SSH access and login in the installer window."
    } else if error.contains("hash mismatch") || error.contains("ARM64 release") {
        "Extract the complete matching ARM64 package again."
    } else {
        return error;
    };
    format!("{}\n{error}", tr(hint))
}

impl FrameInstaller {
    pub fn ui(&mut self, ui: &mut Ui) {
        if self.busy() {
            ui.ctx()
                .request_repaint_after(std::time::Duration::from_millis(250));
        }
        ui.add_enabled_ui(!self.busy(), |ui| {
            let mut changed = self.devkit.switch(ui);
            if self.devkit.enabled {
                changed |= self.devkit.ui(ui);
            } else {
                ui.label(tr("Enable developer mode and SSH on Frame. Use the same network as this PC or the 6 GHz direct link."));
                changed |= self.suggestions.ui(ui, &mut self.target, &mut self.direct);
                ui.horizontal_wrapped(|ui| {
                    ui.label(tr("Headset IP or hostname"));
                    changed |= ui.add(egui::TextEdit::singleline(&mut self.target)
                        .hint_text("192.168.1.50").desired_width(245.)).changed();
                });
                let target = destination(&self.target);
                if let Some(login) = &target {
                    ui.weak(format!("SSH  {login}"));
                } else if !self.target.trim().is_empty() {
                    ui.colored_label(egui::Color32::LIGHT_RED,tr("Enter a valid Frame IP or hostname. Leave out the password."));
                }
            }
            let target = self.destination();
            ui.horizontal_wrapped(|ui| {
                changed |= ui.selectable_value(&mut self.direct,false,tr("Local network")).changed();
                changed |= ui.selectable_value(&mut self.direct,true,tr("6 GHz direct link")).changed();
            });
            let custom = self.bundled.as_deref() != Some(self.release.as_str());
            if custom && self.release.trim().is_empty() {
                ui.label(tr("No bundled client found. Extract the matching ARM64 ZIP and paste its folder below."));
            } else if custom {
                ui.label(format!("{}  {}",tr("Selected package"),self.release));
            }
            egui::CollapsingHeader::new(tr("Advanced options")).default_open(self.bundled.is_none()).show(ui, |ui| {
                if !self.devkit.enabled {
                    ui.weak(tr("The default login is steamos. For another account enter user@address."));
                }
                if !custom { ui.weak(tr("Bundled Frame client found. No separate download needed.")); }
                ui.label(tr("Extracted Frame release folder"));
                changed |= ui.add(egui::TextEdit::singleline(&mut self.release).desired_width(f32::INFINITY)).changed();
                ui.weak(tr("Select the folder containing release-manifest.json."));
                if let Some(folder) = &self.bundled {
                    if ui.button(tr("Use bundled client")).clicked() {
                        self.release.clone_from(folder);
                        changed = true;
                    }
                }
                if changed {self.confirm_uninstall = false;}
                ui.horizontal_wrapped(|ui| {
                    let ready = target.is_some() && !self.release.trim().is_empty();
                    if ui.add_enabled(ready,egui::Button::new(tr("Preview installation plan"))).clicked() {self.start(true,false);}
                    if ui.add_enabled(ready,egui::Button::new(tr("Uninstall Steam Frame client"))).clicked() {self.confirm_uninstall = true;}
                });
                ui.weak(tr("Preview checks the package locally without connecting to Frame."));
            });
            if changed {
                self.confirm_uninstall = false;
                self.result.clear();
                self.transcript.clear();
            }
            if self.confirm_uninstall {
                ui.label(tr("Uninstall the client from this Frame? Saved connections and settings will be kept."));
                ui.label(target.as_deref().unwrap_or_default());
                ui.horizontal_wrapped(|ui| {
                    if ui.button(tr("Cancel")).clicked() {self.confirm_uninstall = false;}
                    if ui.button(tr("Confirm uninstall")).clicked() {self.start(false,true);}
                });
            } else {
                if !self.devkit.enabled && target.is_some() {
                    ui.label(tr("Verify the headset in the SSH window and sign in when prompted. SurfXR will pair it after installation."));
                }
                let ready = target.is_some() && !self.release.trim().is_empty();
                if ui.add_enabled(ready,crate::dashboard::appearance::primary("Install or update and pair")).clicked() {
                    self.start(false,false);
                }
            }
        });
        if self.pending.is_some() {
            ui.spinner();
            ui.label(tr(if self.plan {
                "Generating command preview locally. No connection to Frame."
            } else {
                "Installer is running. Complete prompts in its window."
            }));
        }
        if !self.result.is_empty() {
            ui.group(|ui| {
                ui.label(self.result.lines().next().unwrap_or_default());
                if ui.button(tr("Copy result")).clicked() {
                    ui.ctx()
                        .copy_text(format!("{}\n{}", self.result, self.transcript));
                }
                if self.result.lines().count() > 1 || !self.transcript.is_empty() {
                    egui::CollapsingHeader::new(tr("Installation details"))
                        .default_open(self.plan)
                        .id_salt(("frame_details", self.plan))
                        .show(ui, |ui| {
                            egui::ScrollArea::both()
                                .id_salt("frame_install_result")
                                .max_height(260.)
                                .show(ui, |ui| {
                                    ui.add(
                                        egui::Label::new(
                                            egui::RichText::new(&self.result).monospace(),
                                        )
                                        .selectable(true)
                                        .wrap_mode(egui::TextWrapMode::Extend),
                                    );
                                    if !self.transcript.is_empty() {
                                        ui.add(
                                            egui::Label::new(&self.transcript)
                                                .selectable(true)
                                                .wrap(),
                                        );
                                    }
                                });
                        });
                }
            });
        }
    }
}

#[test]
fn addresses_normalize_before_building_ssh_arguments() {
    assert_eq!(
        destination(" 192.168.1.50 ").as_deref(),
        Some("steamos@192.168.1.50")
    );
    assert_eq!(
        destination("frame.local").as_deref(),
        Some("steamos@frame.local")
    );
    assert_eq!(destination("alex@frame").as_deref(), Some("alex@frame"));
    for bad in [
        "",
        "-oProxyCommand=x",
        "a@b@c",
        "192.168.1.999",
        "127.0.0.1",
        "0.0.0.0",
        "a:b@frame",
        "host;cmd",
    ] {
        assert_eq!(destination(bad), None);
    }
}
