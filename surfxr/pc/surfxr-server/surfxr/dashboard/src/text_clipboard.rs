//! The interactive Dashboard owns CF_UNICODETEXT. Never read the old
//! selection on activation or relay text back to the device that wrote it.
use std::{io::Read, net::TcpStream};
const LIMIT: usize = 16384;

#[derive(Default)]
pub(super) struct Session {
    generation: u32,
    seen: Option<u32>,
}
trait Text {
    fn sequence(&self) -> u32;
    fn read(&self) -> Option<String>;
    fn write(&self, text: &str) -> bool;
}
#[cfg(windows)]
struct UserDesktop;
#[cfg(windows)]
impl Text for UserDesktop {
    fn sequence(&self) -> u32 {
        unsafe { windows_sys::Win32::System::DataExchange::GetClipboardSequenceNumber() }
    }
    fn read(&self) -> Option<String> {
        arboard::Clipboard::new().ok()?.get_text().ok()
    }
    fn write(&self, text: &str) -> bool {
        arboard::Clipboard::new().is_ok_and(|mut c| c.set_text(text).is_ok())
    }
}

impl Session {
    fn poll(&mut self, desktop: &impl Text, generation: u32, input: &[u8]) -> Option<Vec<u8>> {
        if generation == 0 || input.len() > LIMIT || input.contains(&0) {
            return None;
        }
        let text = std::str::from_utf8(input).ok()?;
        let current = desktop.sequence();
        if self.generation != generation {
            self.generation = generation;
            self.seen = Some(current);
            return Some(vec![]);
        }
        // If both devices copied before this poll, the newer local
        // selection takes precedence over a pending remote write.
        if self.seen != Some(current) {
            let value = desktop.read();
            if current != desktop.sequence() {
                return Some(vec![]);
            }
            self.seen = Some(current);
            return Some(
                value
                    .filter(|s| s.len() <= LIMIT && !s.contains('\0'))
                    .unwrap_or_default()
                    .into_bytes(),
            );
        }
        if !text.is_empty() && desktop.write(text) {
            self.seen = Some(desktop.sequence());
        }
        Some(vec![])
    }

    pub(super) fn exchange(&mut self, stream: &mut TcpStream) -> Option<Vec<u8>> {
        let mut header = [0; 6];
        stream.read_exact(&mut header).ok()?;
        let generation = u32::from_le_bytes(header[..4].try_into().ok()?);
        let len = u16::from_le_bytes(header[4..].try_into().ok()?) as usize;
        if len > LIMIT || generation == 0 {
            return Some(vec![2]);
        }
        let mut bytes = vec![0; len];
        stream.read_exact(&mut bytes).ok()?;
        #[cfg(windows)]
        {
            let result = self.poll(&UserDesktop, generation, &bytes)?;
            let mut reply = vec![0];
            reply.extend((result.len() as u32).to_le_bytes());
            reply.extend(result);
            Some(reply)
        }
        #[cfg(not(windows))]
        Some(vec![2])
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::cell::{Cell, RefCell};
    #[derive(Default)]
    struct Fake(Cell<u32>, RefCell<String>);
    impl Text for Fake {
        fn sequence(&self) -> u32 {
            self.0.get()
        }
        fn read(&self) -> Option<String> {
            Some(self.1.borrow().clone())
        }
        fn write(&self, s: &str) -> bool {
            self.1.replace(s.to_owned());
            self.0.set(self.sequence() + 1);
            true
        }
    }
    #[test]
    fn clipboard_suppresses_history_echo_and_invalid_writes() {
        let d = Fake::default();
        let mut s = Session::default();
        d.write("old");
        assert_eq!(s.poll(&d, 1, b""), Some(vec![]));
        d.write("测试 🥽");
        assert_eq!(s.poll(&d, 1, b""), Some("测试 🥽".as_bytes().to_vec()));
        assert_eq!(s.poll(&d, 1, b"frame"), Some(vec![]));
        assert_eq!(s.poll(&d, 1, b""), Some(vec![]));
        for bad in [vec![255], vec![0], vec![65; LIMIT + 1]] {
            assert!(s.poll(&d, 1, &bad).is_none());
        }
        assert_eq!(d.read().as_deref(), Some("frame"));
        d.write("copied while in VR");
        assert_eq!(s.poll(&d, 3, b""), Some(vec![]));
    }
}
