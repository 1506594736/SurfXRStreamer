use crate::{dashboard::ServerRequest, i18n::tr};
use eframe::egui::Ui;
#[cfg(not(windows))]
use eframe::egui::{Button, ScrollArea};

pub enum SetupWizardRequest {
    ServerRequest(ServerRequest),
    Close { finished: bool },
}

pub struct SetupWizard;

impl SetupWizard {
    pub fn new() -> Self {
        Self
    }

    #[cfg(windows)]
    pub fn ui(&mut self, ui: &mut Ui) -> Option<SetupWizardRequest> {
        let mut request = None;
        ui.horizontal_wrapped(|ui| {
            crate::dashboard::appearance::brand(ui);
            ui.heading(tr("Welcome to SurfXR"));
            crate::i18n::settings_selector(ui);
            if ui.button(tr("Back to Dashboard")).clicked() {
                request = Some(SetupWizardRequest::Close { finished: true });
            }
        });
        ui.collapsing(tr("Reset settings"), |ui| {
            ui.label(tr("Your existing settings are kept when updating. Reset only if you want to start over."));
            if ui.button(tr("Reset settings")).clicked() {
                request = Some(SetupWizardRequest::ServerRequest(ServerRequest::UpdateSession(Box::default())));
            }
        });
        ui.separator();
        request
    }

    #[cfg(not(windows))]
    pub fn ui(&mut self, ui: &mut Ui) -> Option<SetupWizardRequest> {
        let mut request = None;
        ScrollArea::vertical().show(ui, |ui| {
            ui.horizontal_wrapped(|ui| {
                crate::dashboard::appearance::brand(ui);
            ui.heading(tr("Welcome to SurfXR"));
                crate::i18n::settings_selector(ui);
                if ui.button(tr("Close")).clicked() {
                    request = Some(SetupWizardRequest::Close { finished:false });
                }
            });
            ui.separator();
            ui.heading(tr("1. Prepare your Windows PC"));
            ui.label(tr("Update your graphics driver. Install Steam and SteamVR to play PC VR games."));
            ui.label(tr("Allow SurfXR through Windows Firewall. Windows may ask for administrator permission."));
            if ui.button(tr("Add firewall rules")).clicked() {
                request = Some(SetupWizardRequest::ServerRequest(ServerRequest::AddFirewallRules));
            }
            ui.add_space(12.);
            ui.heading(tr("2. Set up Steam Frame"));
            ui.label(tr("Enable developer mode and SSH on Frame. Use the same network as this PC or the 6 GHz direct link."));
            ui.label(tr("On the Installation page, prepare the PC service and driver, then enter the headset IP to install and pair."));
            ui.add_space(12.);
            if ui.add(Button::new(tr("Continue to Installation")).min_size(eframe::egui::vec2(200.,36.))).clicked() {
                request = Some(SetupWizardRequest::Close { finished:true });
            }
            ui.add_space(12.);
            ui.collapsing(tr("Reset settings"),|ui| {
                ui.label(tr("Your existing settings are kept when updating. Reset only if you want to start over."));
                if ui.button(tr("Reset settings")).clicked() {
                    request = Some(SetupWizardRequest::ServerRequest(ServerRequest::UpdateSession(Box::default())));
                }
            });
        });
        request
    }
}
