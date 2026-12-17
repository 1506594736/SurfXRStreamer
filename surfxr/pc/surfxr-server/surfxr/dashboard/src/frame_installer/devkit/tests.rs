use super::*;
use serde_json::json;
use std::{
    io::{BufRead, BufReader, Write},
    net::TcpListener,
};

fn device() -> serde_json::Value {
    json!({"name":"Frame 客厅", "login":"steamos","address":"192.168.5.25",
        "settings":{}, "devkit1":[], "_http_port":32000})
}

fn server(responses: Vec<(&'static str, String)>) -> (String, std::thread::JoinHandle<()>) {
    let listener = TcpListener::bind(("127.0.0.1", 0)).unwrap();
    let base = format!("http://{}", listener.local_addr().unwrap());
    listener.set_nonblocking(true).unwrap();
    let worker = std::thread::spawn(move || {
        for (path, body) in responses {
            let deadline = std::time::Instant::now() + Duration::from_secs(5);
            let mut socket = loop {
                match listener.accept() {
                    Ok((s, _)) => break s,
                    Err(e)
                        if e.kind() == std::io::ErrorKind::WouldBlock
                            && std::time::Instant::now() < deadline =>
                    {
                        std::thread::sleep(Duration::from_millis(5))
                    }
                    Err(e) => panic!("{e}"),
                }
            };
            socket.set_nonblocking(false).unwrap();
            socket
                .set_read_timeout(Some(Duration::from_secs(3)))
                .unwrap();
            let mut lines = BufReader::new(&socket).lines();
            assert_eq!(
                lines.next().unwrap().unwrap(),
                format!("GET /{path} HTTP/1.1")
            );
            for line in lines {
                if line.unwrap().is_empty() {
                    break;
                }
            }
            let _ = write!(
                socket,
                "HTTP/1.0 200 OK\r\nContent-type: application/json\r\n\r\n{body}"
            );
        }
    });
    (base, worker)
}

#[test]
fn valve_loopback_selection_rechecked_before_explicit_handoff() {
    let root = Path::new("fixture root");
    let id = root.join("steamos-devkit/steamos-devkit/devkit_rsa");
    let (base, worker) = server(vec![
        ("selected_devkit", device().to_string()),
        ("selected_devkit", device().to_string()),
        ("ssh_key_path", json!({"key_path":id}).to_string()),
    ]);
    let picked = selected(&base).unwrap();
    assert_eq!(picked.target(), "steamos@192.168.5.25");
    assert_eq!(authorize(&picked, true).unwrap(), "Preview");
    assert_eq!(verify(&base, &picked, root), Ok("Nested"));
    worker.join().unwrap();
    assert_eq!(
        profile(root, &root.join("steamos-devkit/devkit_rsa")),
        Ok("Standard")
    );
    assert_eq!(profile(root, &root.join("other/devkit_rsa")), Err(IDENTITY));
}

#[test]
fn selection_change_stops_before_identity_lookup() {
    let picked = parse(device()).unwrap();
    let mut other = device();
    other["address"] = json!("192.168.5.26");
    let (base, worker) = server(vec![("selected_devkit", other.to_string())]);
    assert_eq!(verify(&base, &picked, Path::new("fixture")), Err(CHANGED));
    worker.join().unwrap();
}

#[test]
fn bad_selections_and_unexpected_replies_never_enable_install() {
    assert_eq!(parse(json!({})), Err(EMPTY));
    for (field, invalid) in [
        ("login", "root"),
        ("login", "deck"),
        ("address", "127.0.0.1"),
        ("address", "8.8.8.8"),
        ("address", "-oOption"),
        ("address", "frame.local"),
        ("name", "frame\nbad"),
        ("address", "224.0.0.1"),
        ("address", "::1"),
    ] {
        let mut value = device();
        value[field] = json!(invalid);
        assert!(parse(value).is_err());
    }
    for body in [
        "oops".to_owned(),
        format!("{{\"junk\":\"{}\"}}", "x".repeat(34000)),
    ] {
        let (base, worker) = server(vec![("selected_devkit", body)]);
        assert_eq!(selected(&base), Err(INCOMPATIBLE));
        worker.join().unwrap();
    }
}

#[test]
fn never_reuse_manual_target_or_trust_the_wrong_receipt() {
    let mut installer = super::super::FrameInstaller::new();
    installer.target = "192.168.1.2".into();
    installer.devkit.enabled = true;
    assert_eq!(installer.destination(), None);
    installer.devkit.result = Some(parse(device()));
    assert_eq!(installer.destination().unwrap(), "steamos@192.168.5.25");
    let (sender, receiver) = mpsc::channel();
    installer.pending = Some(receiver);
    sender
        .send(Ok(
            "SURFXR_PAIR_ID {\"hostname\":\"fixture\",\"ip\":\"192.168.5.26\"}".into(),
        ))
        .unwrap();
    assert!(installer.poll().is_empty());
    assert!(installer.awaiting_trust.is_none());
    installer.devkit.enabled = false;
    assert_eq!(installer.destination().unwrap(), "steamos@192.168.1.2");
}

#[cfg(windows)]
#[test]
fn pairing_controls_are_localized_and_require_explicit_selection() {
    use crate::i18n::{Language, set_language};
    use egui::{Context, Pos2, RawInput, Rect, epaint::Shape};
    for (lang, read_label, launch_label) in [
        (
            Language::English,
            "Read selected device",
            "Open Devkit Client",
        ),
        (Language::SimplifiedChinese, "读取所选设备", "打开官方工具"),
    ] {
        set_language(lang);
        let ctx = Context::default();
        let mut picker = Picker {
            enabled: true,
            ..Default::default()
        };
        let output = ctx.run_ui(
            RawInput {
                screen_rect: Some(Rect::from_min_size(Pos2::ZERO, egui::vec2(900., 700.))),
                ..Default::default()
            },
            |ui| {
                egui::CentralPanel::default().show(ui, |ui| {
                    assert!(!picker.ui(ui));
                });
            },
        );
        let labels: Vec<_> = output
            .shapes
            .iter()
            .filter_map(|s| match &s.shape {
                Shape::Text(t) => Some(t.galley.text()),
                _ => None,
            })
            .collect();
        assert!(
            labels.contains(&read_label) && labels.contains(&launch_label),
            "{labels:?}"
        );
        assert!(picker.pending.is_none() && picker.selection().is_none());
    }
}
