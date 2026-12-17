//! Optional handoff from Valve's SteamOS Devkit Client. Valve owns host registration.
//! Source: steamos-devkit/client/devkit_client/gui2/gui2.py (ClientAPI, AppID 943760).
use crate::i18n::tr;
use eframe::egui::{self, Ui};
use std::{net::Ipv4Addr, path::Path, sync::mpsc, time::Duration};

const CLIENT: &str = "http://127.0.0.1:32010";
const OFFLINE: &str = "Open SteamOS Devkit Client on this PC and try again.";
const EMPTY: &str = "Register and select your Frame in Devkits, then read the selection again.";
const INVALID: &str =
    "Select a Steam Frame with a local IPv4 address and the steamos account, or use manual SSH.";
const CHANGED: &str = "The Devkit selection changed. Read it again and verify the headset.";
const IDENTITY: &str = "Devkit login is unavailable. Register this PC again or use manual SSH.";
const INCOMPATIBLE: &str = "Unexpected Devkit response. Update the tool or use manual SSH.";

#[derive(Clone, Debug, PartialEq, Eq)]
pub(super) struct Selection {
    name: String,
    pub(super) ip: Ipv4Addr,
}

impl Selection {
    pub(super) fn target(&self) -> String {
        format!("steamos@{}", self.ip)
    }
}

fn read(base: &str, endpoint: &str) -> Result<serde_json::Value, &'static str> {
    let agent: ureq::Agent = ureq::Agent::config_builder()
        .proxy(None)
        .max_redirects(0)
        .timeout_global(Some(Duration::from_secs(3)))
        .build()
        .into();
    let mut response = agent
        .get(format!("{base}/{endpoint}"))
        .call()
        .map_err(|_| OFFLINE)?;
    if response.status().as_u16() != 200 {
        return Err(INCOMPATIBLE);
    }
    response
        .body_mut()
        .with_config()
        .limit(32 * 1024)
        .read_json()
        .map_err(|_| INCOMPATIBLE)
}

fn parse(value: serde_json::Value) -> Result<Selection, &'static str> {
    let obj = value.as_object().ok_or(INCOMPATIBLE)?;
    if obj.is_empty() {
        return Err(EMPTY);
    }
    if value["login"].as_str() != Some("steamos") {
        return Err(INVALID);
    }
    let ip: Ipv4Addr = value["address"]
        .as_str()
        .ok_or(INVALID)?
        .parse()
        .map_err(|_| INVALID)?;
    if !ip.is_private() && !ip.is_link_local() {
        return Err(INVALID);
    }
    let name = value["name"].as_str().ok_or(INCOMPATIBLE)?;
    if name.trim().is_empty()
        || name.len() > 255
        || name.chars().any(|c| {
            c.is_control() || matches!(c, '\u{202a}'..='\u{202e}' | '\u{2066}'..='\u{2069}')
        })
    {
        return Err(INCOMPATIBLE);
    }
    Ok(Selection {
        name: name.to_owned(),
        ip,
    })
}

fn selected(base: &str) -> Result<Selection, &'static str> {
    parse(read(base, "selected_devkit")?)
}

// Only a profile label crosses the installer boundary. Never open/copy key material
// or forward an arbitrary path supplied by a local HTTP service.
fn profile(local: &Path, reported: &Path) -> Result<&'static str, &'static str> {
    let root = local.join("steamos-devkit");
    if reported == root.join("steamos-devkit/devkit_rsa") {
        Ok("Nested")
    } else if reported == root.join("devkit_rsa") {
        Ok("Standard")
    } else {
        Err(IDENTITY)
    }
}

fn verify(base: &str, expected: &Selection, local: &Path) -> Result<&'static str, &'static str> {
    if selected(base)? != *expected {
        return Err(CHANGED);
    }
    let response = read(base, "ssh_key_path").map_err(|_| IDENTITY)?;
    let reported = Path::new(response["key_path"].as_str().ok_or(IDENTITY)?);
    profile(local, reported)
}

pub(super) fn authorize(expected: &Selection, plan: bool) -> Result<&'static str, String> {
    if plan {
        return Ok("Preview");
    }
    let local = std::env::var_os("LOCALAPPDATA").ok_or_else(|| tr(IDENTITY))?;
    verify(CLIENT, expected, Path::new(&local)).map_err(tr)
}

fn launch(install: bool) -> bool {
    // Use the OS protocol handler. eframe's web links open a browser.
    #[cfg(windows)]
    {
        use windows_sys::Win32::UI::{Shell::ShellExecuteW, WindowsAndMessaging::SW_SHOWNORMAL};
        let uri = if install {
            "steam://install/943760"
        } else {
            "steam://rungameid/943760"
        };
        let uri: Vec<_> = uri.encode_utf16().chain([0]).collect();
        let null = std::ptr::null();
        unsafe {
            ShellExecuteW(
                std::ptr::null_mut(),
                null,
                uri.as_ptr(),
                null,
                null,
                SW_SHOWNORMAL,
            ) as isize
                > 32
        }
    }
    #[cfg(not(windows))]
    {
        let _ = install;
        false
    }
}

#[derive(Default)]
pub(super) struct Picker {
    pub(super) enabled: bool,
    launch_failed: bool,
    pending: Option<mpsc::Receiver<Result<Selection, &'static str>>>,
    result: Option<Result<Selection, &'static str>>,
}

impl Picker {
    pub(super) fn selection(&self) -> Option<&Selection> {
        if !self.enabled {
            return None;
        }
        self.result.as_ref()?.as_ref().ok()
    }

    pub(super) fn switch(&mut self, ui: &mut Ui) -> bool {
        if !cfg!(windows) {
            return false;
        }
        let old = self.enabled;
        ui.horizontal_wrapped(|ui| {
            ui.selectable_value(&mut self.enabled, false, tr("Manual SSH"));
            ui.selectable_value(&mut self.enabled, true, tr("Valve pairing (experimental)"));
        });
        if old != self.enabled {
            self.result = None;
            self.pending = None;
        }
        old != self.enabled
    }

    pub(super) fn ui(&mut self, ui: &mut Ui) -> bool {
        if self.result.as_ref().is_none_or(Result::is_err) {
            ui.label(tr("Pair this PC in Devkit Client, approve it on Frame, then read the selected headset."));
        }
        ui.collapsing(tr("How to pair with Valve"), |ui| {
            ui.label(tr("On Frame, enable Developer Mode under System, then choose Developer > Pair new host. Connect both devices to the same network."));
            ui.label(tr("In SteamOS Devkit Client, open Devkits and choose Register. Approve this PC on Frame, then select the headset. Only register a trusted PC."));
        });
        let mut changed = false;
        ui.horizontal_wrapped(|ui| {
            if ui.button(tr("Open Devkit Client")).clicked() {
                self.launch_failed = !launch(false);
            }
            if ui.button(tr("Install Devkit Client via Steam")).clicked() {
                self.launch_failed = !launch(true);
            }
            if ui
                .add_enabled(
                    self.pending.is_none(),
                    egui::Button::new(tr("Read selected device")),
                )
                .clicked()
            {
                let (send, recv) = mpsc::channel();
                self.result = None;
                self.pending = Some(recv);
                changed = true;
                std::thread::spawn(move || {
                    let _ = send.send(selected(CLIENT));
                });
            }
        });
        if self.launch_failed {
            ui.label(tr(
                "Could not open Steam. Launch SteamOS Devkit Client from your Steam library.",
            ));
        }
        if let Some(task) = &self.pending {
            match task.try_recv() {
                Err(mpsc::TryRecvError::Empty) => {
                    ui.spinner();
                    ui.ctx().request_repaint_after(Duration::from_millis(150));
                }
                result => {
                    self.result = Some(result.unwrap_or(Err(OFFLINE)));
                    self.pending = None;
                    changed = true;
                }
            }
        }
        match &self.result {
            Some(Ok(device)) => {
                ui.strong(format!("{}  ·  {}", device.name, device.target()));
                ui.label(tr("Verify this is your Frame. Keep Devkit Client open. Installation uses its paired SSH identity and may ask you to verify the host."));
            }
            Some(Err(error)) => {
                ui.colored_label(egui::Color32::LIGHT_RED, tr(error));
            }
            None => {}
        }
        changed
    }
}

#[cfg(test)]
mod tests;
