//! Explicit PC setup only. Use the local firewall API without temporary scripts.
use std::path::{Path, PathBuf};
use surfxr_server_io::SETUP_LAN_RULES as NAMES;
use windows::{
    Win32::{
        Foundation::{E_FAIL, VARIANT_TRUE},
        NetworkManagement::WindowsFirewall::*,
        System::Com::*,
    },
    core::{BSTR, Error, Result},
};

type Rule = (&'static str, PathBuf);

fn desktop_rules(dashboard: PathBuf, service: &Path) -> Vec<Rule> {
    vec![
        (NAMES[0], dashboard),
        (NAMES[1], service.join("surfxr-daemon.exe")),
        (NAMES[2], service.join("surfxr-desktop.exe")),
    ]
}

fn vr_rules(runtime: &Path) -> Vec<Rule> {
    vec![
        (NAMES[3], runtime.join("bin/win64/vrserver.exe")),
        (NAMES[4], runtime.join("bin/win32/vrserver.exe")),
    ]
}

fn targets(vr: bool) -> Result<Vec<Rule>> {
    let mut entries = if vr {
        let root = surfxr_server_io::steamvr_root_dir().map_err(|_| Error::from(E_FAIL))?;
        vr_rules(&root)
    } else {
        let root = std::env::var_os("ProgramFiles").ok_or(Error::from(E_FAIL))?;
        let exe = std::env::current_exe().map_err(|_| Error::from(E_FAIL))?;
        desktop_rules(exe, &PathBuf::from(root).join("SurfXRDesktop"))
    };
    // The 32-bit runtime and the legacy desktop host are optional.
    if entries
        .iter()
        .take(if vr { 1 } else { 2 })
        .any(|(_, p)| !p.is_absolute() || !p.is_file())
    {
        return Err(Error::from(E_FAIL));
    }
    entries.retain(|(_, p)| p.is_file());
    Ok(entries)
}

struct Apartment;
impl Drop for Apartment {
    fn drop(&mut self) {
        unsafe { CoUninitialize() }
    }
}

pub fn apply(vr: bool) -> Result<()> {
    let entries = targets(vr)?;
    // All COM interfaces are used on this worker thread and dropped before uninitializing.
    unsafe {
        CoInitializeEx(None, COINIT_APARTMENTTHREADED).ok()?;
        let _apartment = Apartment;
        let policy: INetFwPolicy2 = CoCreateInstance(&NetFwPolicy2, None, CLSCTX_INPROC_SERVER)?;
        let rules = policy.Rules()?;
        for (label, path) in entries {
            let name = BSTR::from(label);
            let app = BSTR::from(path.to_str().ok_or(Error::from(E_FAIL))?);
            let existing = match rules.Item(&name) {
                Ok(rule) => Some(rule),
                // INetFwRules::Item returns HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND).
                Err(e) if e.code() == windows::core::HRESULT::from_win32(2) => None,
                Err(e) => return Err(e),
            };
            if let Some(rule) = existing {
                // Preserve local policy changes. Do not turn a block into an allow.
                if rule.Direction()? != NET_FW_RULE_DIR_IN
                    || rule.Action()? != NET_FW_ACTION_ALLOW
                    || !rule.Enabled()?.as_bool()
                    || !rule
                        .RemoteAddresses()?
                        .to_string()
                        .eq_ignore_ascii_case("LocalSubnet")
                {
                    return Err(Error::from(E_FAIL));
                }
                if rule.ApplicationName()? != app {
                    rule.SetApplicationName(&app)?;
                }
                continue;
            }
            let rule: INetFwRule = CoCreateInstance(&NetFwRule, None, CLSCTX_INPROC_SERVER)?;
            rule.SetName(&name)?;
            rule.SetApplicationName(&app)?;
            rule.SetDirection(NET_FW_RULE_DIR_IN)?;
            rule.SetRemoteAddresses(&BSTR::from("LocalSubnet"))?;
            rule.SetAction(NET_FW_ACTION_ALLOW)?;
            rule.SetEnabled(VARIANT_TRUE)?;
            rules.Add(&rule)?;
        }
    }
    Ok(())
}

#[test]
fn local_rules_are_distinct_and_desktop_does_not_require_openvr() {
    let dashboard = PathBuf::from(r"C:\应用程序\SurfXR Dashboard.exe");
    let root = Path::new(r"C:\Program Files\SurfXRDesktop");
    let local = desktop_rules(dashboard.clone(), root);
    assert_eq!(local[0].1, dashboard);
    assert_eq!(local[1].1, root.join("surfxr-daemon.exe"));
    let vr = vr_rules(Path::new(r"D:\SteamVR"));
    assert_eq!(vr[0].1, Path::new(r"D:\SteamVR\bin\win64\vrserver.exe"));
    assert_eq!(
        local
            .iter()
            .chain(&vr)
            .map(|r| r.0)
            .collect::<std::collections::HashSet<_>>()
            .len(),
        NAMES.len()
    );
}
