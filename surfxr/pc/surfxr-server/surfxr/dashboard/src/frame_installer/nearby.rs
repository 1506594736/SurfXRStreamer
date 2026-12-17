//! Address hints only. Neither discovery nor remembered preferences authorize a device.
use super::guided::destination;
use crate::i18n::tr;
use eframe::egui::Ui;
use std::{
    collections::VecDeque,
    net::{IpAddr, Ipv4Addr, ToSocketAddrs},
    path::PathBuf,
    sync::{Mutex, mpsc},
    time::{Duration, Instant},
};
use surfxr_session::SessionConfig;

const LIFETIME: Duration = Duration::from_secs(60);
static RECENT: Mutex<VecDeque<(Ipv4Addr, Instant)>> = Mutex::new(VecDeque::new());

fn usable(ip: Ipv4Addr) -> bool {
    (ip.is_private() || ip.is_link_local()) && destination(&ip.to_string()).is_some()
}

pub(crate) fn seen(peer: IpAddr) {
    if let IpAddr::V4(ip) = peer {
        if usable(ip) {
            let mut recent = RECENT.lock().unwrap_or_else(|e| e.into_inner());
            remember(&mut recent, ip, Instant::now());
        }
    }
}

fn remember(queue: &mut VecDeque<(Ipv4Addr, Instant)>, ip: Ipv4Addr, now: Instant) {
    queue.retain(|(other, at)| *other != ip && now.saturating_duration_since(*at) < LIFETIME);
    if queue.len() == 8 {
        queue.pop_back();
    }
    queue.push_front((ip, now));
}

#[derive(Default)]
pub(super) struct Suggestions {
    paired: Vec<(String, Ipv4Addr)>,
    lookup: Option<mpsc::Receiver<Vec<Ipv4Addr>>>,
    checked: bool,
    last: Option<(String, Ipv4Addr, bool)>,
}

fn location() -> PathBuf {
    crate::get_filesystem_layout()
        .session()
        .with_file_name("frame-install-last.json")
}

impl Suggestions {
    pub(super) fn load() -> Self {
        let last = if cfg!(test) {
            None
        } else {
            std::fs::read(location())
                .ok()
                .and_then(|data| serde_json::from_slice(&data).ok())
        };
        Self {
            last,
            ..Default::default()
        }
    }

    pub(super) fn paired(&mut self, session: &SessionConfig) {
        self.paired.clear();
        for (name, client) in &session.client_connections {
            if !client.trusted {
                continue;
            }
            for ip in client.current_ip.iter().chain(&client.manual_ips) {
                if let IpAddr::V4(ip) = ip {
                    if destination(&ip.to_string()).is_some() {
                        self.paired.push((name.clone(), *ip));
                    }
                }
            }
        }
        self.paired.sort();
        self.paired.dedup();
    }

    pub(super) fn confirmed(&mut self, name: String, ip: IpAddr, direct: bool) {
        let IpAddr::V4(ip) = ip else { return };
        self.last = Some((name, ip, direct));
        if !cfg!(test) {
            if let Ok(bytes) = serde_json::to_vec(&self.last) {
                if let Err(err) = std::fs::write(location(), bytes) {
                    surfxr_common::warn!("Could not remember Frame installation address: {err}");
                }
            }
        }
    }

    fn last_paired(&self) -> Option<(Ipv4Addr, bool)> {
        let (name, ip, direct) = self.last.as_ref()?;
        self.paired
            .iter()
            .any(|(n, address)| n == name && address == ip)
            .then_some((*ip, *direct))
    }

    fn resolve(&mut self) {
        if self.lookup.is_some() {
            return;
        }
        self.checked = true;
        let (tx, rx) = mpsc::channel();
        self.lookup = Some(rx);
        std::thread::spawn(move || {
            let addresses = ("frame.local", 0)
                .to_socket_addrs()
                .into_iter()
                .flatten()
                .filter_map(|addr| match addr.ip() {
                    IpAddr::V4(ip) if usable(ip) => Some(ip),
                    _ => None,
                })
                .take(8)
                .collect();
            let _ = tx.send(addresses);
        });
    }

    pub(super) fn ui(&mut self, ui: &mut Ui, target: &mut String, direct: &mut bool) -> bool {
        if !self.checked && !cfg!(test) {
            self.resolve();
        }
        if let Some(lookup) = &self.lookup {
            match lookup.try_recv() {
                Ok(ips) => {
                    for ip in ips {
                        seen(ip.into());
                    }
                    self.lookup = None;
                }
                Err(mpsc::TryRecvError::Disconnected) => self.lookup = None,
                Err(mpsc::TryRecvError::Empty) => {
                    ui.ctx().request_repaint_after(Duration::from_millis(300));
                }
            }
        }
        let recent: Vec<_> = RECENT
            .lock()
            .unwrap_or_else(|e| e.into_inner())
            .iter()
            .filter(|(_, at)| at.elapsed() < LIFETIME)
            .map(|(ip, _)| *ip)
            .collect();
        let mut changed = false;
        ui.horizontal_wrapped(|ui| {
            if let Some((ip, link)) = self.last_paired() {
                if ui
                    .button(format!(
                        "{}  {ip}  ·  {}",
                        tr("Last paired"),
                        tr(if link {
                            "6 GHz direct link"
                        } else {
                            "Local network"
                        })
                    ))
                    .clicked()
                {
                    *target = ip.to_string();
                    *direct = link;
                    changed = true;
                }
            }
            if ui
                .add_enabled(
                    self.lookup.is_none(),
                    eframe::egui::Button::new(tr("Find Frame")),
                )
                .clicked()
            {
                self.resolve();
            }
            if self.lookup.is_some() {
                ui.spinner();
            }
        });
        if !recent.is_empty() {
            ui.horizontal_wrapped(|ui| {
                ui.label(tr("Recently seen (verify before installing)"));
                for ip in recent {
                    if ui.button(ip.to_string()).clicked() {
                        *target = ip.to_string();
                        changed = true;
                    }
                }
            });
        } else if self.lookup.is_none() {
            ui.weak(tr(
                "Enter the IP shown on Frame, or use Find PCs on a Frame already running SurfXR.",
            ));
        }
        if !self.paired.is_empty() {
            ui.collapsing(tr("Paired headset addresses"), |ui| {
                for (name, ip) in &self.paired {
                    if ui.button(format!("{name}  ·  {ip}")).clicked() {
                        *target = ip.to_string();
                        changed = true;
                    }
                }
            });
        }
        changed
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn discoveries_expire_and_do_not_authorize_or_replace_user_input() {
        let now = Instant::now();
        let mut q = VecDeque::new();
        for index in 1..=12 {
            remember(&mut q, Ipv4Addr::new(192, 168, 1, index), now);
        }
        let ip = Ipv4Addr::new(192, 168, 1, 10);
        remember(&mut q, ip, now);
        assert_eq!(q.len(), 8);
        assert_eq!(q[0].0, ip);
        remember(&mut q, ip, now + LIFETIME);
        assert_eq!(q.len(), 1);
        assert!(!usable(Ipv4Addr::LOCALHOST));
        assert!(!usable(Ipv4Addr::new(8, 8, 8, 8)));
    }

    #[test]
    fn restoring_link_requires_matching_paired_address() {
        let ip = Ipv4Addr::new(192, 168, 1, 42);
        let mut hints = Suggestions::default();
        hints.confirmed("frame".into(), ip.into(), true);
        assert_eq!(hints.last_paired(), None);
        hints.paired.push(("other".into(), ip));
        assert_eq!(hints.last_paired(), None);
        hints.paired.push(("frame".into(), ip));
        assert_eq!(hints.last_paired(), Some((ip, true)));
        hints.paired(&SessionConfig::default());
        assert_eq!(hints.last_paired(), None);
    }
}
