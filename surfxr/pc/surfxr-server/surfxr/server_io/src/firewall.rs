use crate::openvrpaths;
use surfxr_packets::FirewallRulesAction;
use std::{
    env, fs,
    path::{Path, PathBuf},
    process::Command,
};

// Stable names for the Windows setup worker's application-scoped LAN rules.
pub const SETUP_LAN_RULES: [&str; 5] = [
    "SurfXR LAN Dashboard", "SurfXR LAN Daemon", "SurfXR LAN Desktop",
    "SurfXR LAN SteamVR x64", "SurfXR LAN SteamVR x86",
];

fn netsh_add_rule_command_string(rule_name: &str, program_path: &Path) -> String {
    format!(
        "netsh advfirewall firewall add rule name=\"{}\" dir=in program=\"{}\" action=allow",
        rule_name,
        program_path.to_string_lossy()
    )
}

// An installation may have the old rules, the LAN-only rules, or both.
// Missing optional rules must not turn a successful removal into an error.
fn removal_script() -> String {
    let mut commands = String::from("netsh advfirewall show currentprofile state >nul || exit /b 1");
    for name in SETUP_LAN_RULES.into_iter().chain([
        "SteamVR SURFXR vrserver", "SurfXR Dashboard",
        "SURFXR Frame Desktop", "SURFXR Frame Desktop SYSTEM",
        "SURFXR Frame Daemon", "SURFXR Frame Daemon SYSTEM",
    ]) {
        commands.push_str(&format!(
            "\nnetsh advfirewall firewall show rule name=\"{name}\" >nul\nif not errorlevel 1 (\n  netsh advfirewall firewall delete rule name=\"{name}\" || exit /b 1\n)"
        ));
    }
    commands.push_str("\nexit /b 0");
    commands
}

// Errors:
// 1: firewall rule is already set
// 126: pkexec request dismissed
// other: command failed
pub fn firewall_rules(
    action: FirewallRulesAction,
    filesystem_layout: &surfxr_filesystem::Layout,
) -> Result<(), i32> {
    let exit_status = if cfg!(target_os = "linux") {
        let action = if matches!(action, FirewallRulesAction::Add) {
            "add"
        } else {
            "remove"
        };
        // run as normal user since we use pkexec to sudo
        Command::new("bash")
            .arg(
                PathBuf::from("../").join(
                    filesystem_layout
                        .firewall_script_dir
                        .join("surfxr_fw_config.sh"),
                ),
            )
            .arg(action)
            .status()
            .map_err(|_| -1)?
    } else {
        let script_path = env::temp_dir().join("surfxr_firewall_rules.bat");
        let mut firewall_rules_script_content = if matches!(action, FirewallRulesAction::Add) {
            let mut commands = netsh_add_rule_command_string("SurfXR Dashboard", &filesystem_layout.dashboard_exe());
            if let Ok(root) = openvrpaths::steamvr_root_dir() {
                for arch in ["win64", "win32"] {
                    let path = root.join("bin").join(arch).join("vrserver.exe");
                    if path.is_file() {
                        commands.push('\n');
                        commands.push_str(&netsh_add_rule_command_string("SteamVR SURFXR vrserver", &path));
                    }
                }
            }
            commands
        } else {
            removal_script()
        };
        // Reuse the existing explicit/elevated rule action for both host paths.
        // The service uses its installed Program Files executable, not sources.
        let desktop=filesystem_layout.dashboard_exe().with_file_name("surfxr-desktop.exe");
        let daemon=filesystem_layout.dashboard_exe().with_file_name("surfxr-daemon.exe");
        if matches!(action,FirewallRulesAction::Add) {
            if desktop.is_file(){firewall_rules_script_content.push_str(&format!("\n{}",netsh_add_rule_command_string("SURFXR Frame Desktop",&desktop)));}
            if daemon.is_file(){firewall_rules_script_content.push_str(&format!("\n{}",netsh_add_rule_command_string("SURFXR Frame Daemon",&daemon)));}
            if let Some(root)=env::var_os("ProgramFiles") {
                let service=PathBuf::from(&root).join("SurfXRDesktop").join("surfxr-desktop.exe");
                firewall_rules_script_content.push_str(&format!("\n{}",netsh_add_rule_command_string("SURFXR Frame Desktop SYSTEM",&service)));
                let daemon=PathBuf::from(root).join("SurfXRDesktop").join("surfxr-daemon.exe");
                firewall_rules_script_content.push_str(&format!("\n{}",netsh_add_rule_command_string("SURFXR Frame Daemon SYSTEM",&daemon)));
            }
        }
        fs::write(&script_path, firewall_rules_script_content).map_err(|_| -1)?;

        // run with admin privileges
        runas::Command::new(script_path)
            .gui(true) // UAC, if available
            .status()
            .map_err(|_| -1)?
    };

    if exit_status.success() {
        Ok(())
    } else {
        Err(exit_status.code().unwrap())
    }
}

#[test]
fn manual_removal_covers_guided_and_legacy_installs() {
    let script = removal_script();
    for name in SETUP_LAN_RULES.into_iter().chain(["SURFXR Frame Daemon SYSTEM", "SteamVR SURFXR vrserver"]) {
        assert!(script.contains(&format!("delete rule name=\"{name}\"")));
    }
    assert!(script.ends_with("exit /b 0"));
}
