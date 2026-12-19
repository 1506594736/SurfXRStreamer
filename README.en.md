# SurfXR

SurfXR starts its independent product version at **1.0.0** and is based on **ALVR**, with original attribution and licenses retained. Product and wire revisions are separate; SurfXR never queries or installs ALVR updates.

English | [简体中文](README.md)

**SurfXR** streams a Windows PC desktop and SteamVR to **Steam Frame**. Run the SurfXR Dashboard on your PC and the companion **SurfXR** client on your headset to use your desktop or switch to PC VR games. A complete release package lets you install without setting up a compiler.

Both endpoints, their build tools and SurfXR protocol extensions are maintained together. You can contribute directly or work with your own coding agent; development does not depend on a particular agent product or the maintainer's chat history.

<a id="user-features"></a>

## Useful features

| Feature | What it does and where to find it |
|---|---|
| Safety boundary synchronization | Synchronizes Steam Frame's valid safety boundary with PC SteamVR and aligns the standing space, reducing duplicate room setup. Headset `Devices → SAFETY BOUNDARY` is on by default. |
| Controllers disconnect and disappear when disabled | Turning off headset `Devices → VR CONTROLLERS` reports both controllers as disconnected to PC SteamVR and releases held buttons, avoiding controllers frozen at their last position. Local menus and desktop controls remain usable. Physical power-off or disconnection also follows the connection state reported by Frame. |
| Switch between desktop and PC VR | Use Windows and SteamVR from the same client. During streaming, double-click left `View` or right `Menu` to switch modes, handle a desktop task and return to VR. |
| Multiple desktop panels and a virtual keyboard | Arrange PC monitors as floating panels with adjustable position, size and curvature. Use controller clicks, right-clicks, scrolling and typing; keep the keyboard in space or attach it to a hand. See [controllers and built-in menus](#controller-guide). |
| Gaze streaming | The focus region filters small movements and compensates for sample age during consistent motion. The peripheral image uses multiple samples to reduce aliasing. Focus dimensions stay fixed during the session. Enable both PC **Quick setup → Picture & performance → SurfXR gaze streaming** and `Stream → Gaze streaming` on Frame's connection screen. Disconnect before changing the Frame setting; it applies on the next connection. For PC changes, restart SteamVR as prompted. Unsupported configurations use full-frame video. |
| PC mouse / VR pointer priority | Headset `Devices → CURSOR PRIORITY` offers `VR HAND` or `PC MOUSE` priority when both move at once, reducing cursor contention on the same desktop. |
| Customizable Mini HUD | Enable `Diagnostics → OVERLAYS → MINI HUD` for FPS, estimated latency and other statistics. Choose its content, position and size, or reveal it only while looking at its area. See [Mini HUD](#mini-hud). |

Boundary synchronization updates **the PC SteamVR live room boundary and standing origin**, preserving seated calibration and boundary visibility preferences. Turning it off stops further updates; it **does not restore the PC's previous boundary**. To restore that boundary, configure it again in PC SteamVR. Synchronization copies an existing boundary and does not replace headset safety setup.

`VR CONTROLLERS` controls forwarding for both hands together. Connected physical controllers still operate the local SurfXR interface while forwarding is off; turn it back on to resume PC input. Physical power-off detection depends on Frame's reported state. Games that draw their own controller models control whether those models are hidden.

<a id="user-guide"></a>

## User guide

### First connection

Use Windows 10/11 x64 and Steam Frame. Check [Releases](https://github.com/1506594736/SurfXRStreamer/releases) for a matching package. If only source is available, wait for a package or have a maintainer run [Build only](https://github.com/1506594736/SurfXRStreamer/actions/workflows/build.yml) and download `windows-packages` from a successful run. GitHub's **Code → Download ZIP** contains source code.

Run `SurfXR-Windows-setup.exe` and leave **Run SurfXR** checked on the last page. For the portable version, extract the entire ZIP and run `SurfXR Dashboard.exe`. Both full packages include the headset client. No WSL or compiler is needed. This guide follows the main branch. Older builds may look different.

1. **Prepare the PC.** On the welcome screen or under **Installation**, choose **Set up this PC** and approve the Windows prompt. SurfXR configures local network firewall rules and installs and starts the desktop service as needed. For desktop only, you can uncheck the VR option. For PC VR, install Steam and SteamVR, open SteamVR once and run setup with the VR option checked. If SteamVR is missing, desktop setup still works.
2. **Install on Frame.** Use the same LAN as the PC or the 6 GHz direct link. Under **Set up Steam Frame**, choose [Valve pairing (experimental)](#valve-pairing) or manual SSH. Skip this step if the matching client is already installed and paired with SurfXR.
3. **Start streaming.** Once paired, keep Dashboard running. Open SurfXR on Frame, select the same link, choose **Find PCs**, select your computer, then choose **Desktop** or **SteamVR**. When entering an address on Frame, use the **PC IP**.

**Next time**, connect from the headset with Dashboard and the service running. After a reboot, use **Installation → Manual PC controls → Start service** if needed. Boot startup is optional under **Quick setup → Startup & diagnostics**.

**When upgrading**, guided setup preserves an installed service. To update the service binary, end streaming and use **Installation → Manual PC controls** to stop, install or update, then start the service. Driver checks and firewall removal are also available there.

<a id="valve-pairing"></a>

#### Two ways to install on Frame

**Valve pairing (experimental)** works with the SteamOS Devkit Client and Windows OpenSSH Client. The headset does not need SurfXR preinstalled. This option still uses SSH. Only grant developer access to a trusted PC.

1. On Frame, enable Developer Mode in **Settings → System** and choose **Developer → Pair new host**.
2. In PC SurfXR, open **Installation → Set up Steam Frame → Valve pairing (experimental)**. Choose **Install Devkit Client via Steam** or **Open Devkit Client**. In **Devkits**, choose **Register** next to your headset, approve on Frame, then select it on the PC. For a registered device, just select it.
3. Leave the tool running. In SurfXR click **Read selected device**, verify the name and IP, choose the link and select **Install or update and pair**. Verify the SSH host fingerprint if prompted. Once SurfXR confirms pairing, follow step 3 above.

The tool must report a local IPv4 address and the `steamos` account. If needed, add the device by IPv4 in Devkits and select it again, or switch to manual SSH. Hardware validation is pending. [Valve pairing guide](https://partner.steamgames.com/doc/steamhardware/steamframe/loadgames)

**Manual SSH (default)** Enable developer mode and SSH on Frame. Select or enter the **headset IP** on the PC. Choose the link, select **Install or update and pair**, verify the device in the SSH window and sign in. The default user is `steamos`. For another account enter `user@address`.

**Finding a headset.** In manual SSH mode, Installation tries `frame.local` and lists LAN addresses that sent discovery requests to Dashboard in the last minute. Use **Find Frame** to retry or type the IP on first installation. Verify each address before installing. Choosing a suggestion only fills the form. After successful pairing, **Last paired** recalls the address and link while the trusted record matches. Enter a custom SSH username again if needed.

<details>
<summary>Missing package, manual installation or command preview</summary>

- In **Advanced options**, paste the path to the extracted ARM64 folder containing `release-manifest.json`. The optional preview checks the package locally and shows commands without contacting Frame. Installation also verifies the files.
- Update Dashboard together with `frame-installer`, `frame-client` and the bundled DLLs. For manual setup use `Install-SteamFrame.cmd` in the PC package or `scripts/Install-Frame.ps1` in this repository. Verify and trust the headset in Devices after manual installation. See the [installation guide](surfxr/docs/ONE_CLICK.md).
- If a hostname fails to resolve, enter the headset IPv4 address. If pairing was not confirmed after installation, check trust in Devices.

</details>

### When do I need the headset?

Steam Frame runs Linux-based SteamOS and uses the ARM64 client. WSL on a PC supports builds and offline checks. To evaluate display timing, controller input, gaze, audio and reconnection, run the matching client on Frame and connect to your PC. Reuse an existing matching installation.

### Everyday controls

| What to change | Where to find it |
|---|---|
| Auto quality | Open **Settings → Quick setup → Picture & performance** during VR streaming. After enough samples, use **Apply recommended quality** to set resolution and refresh rate only. The bitrate suggestion is informational. New installs use Constant. Choose Constant or Adaptive under VR bitrate. |
| Upgrades | Keep trusted devices and manual IPs. Pair again if an older build already erased a device. |
| Startup check | After authentication, unified streaming briefly samples the downlink. Only the first adaptive VR target uses this estimate. Desktop and fixed VR targets retain the configured values. |
| Live diagnosis | Open Statistics during VR streaming for sustained rendering, encoding, estimated network, decoding, queue and headset FPS issues. Chinese and English are available. |
| Clipboard | Off by default on both devices. On PC open **Settings → SurfXR features → Desktop streaming** and enable **Keyboard & mouse input** and **Sync clipboard text**. On Frame, click left `View` once in desktop mode to open settings and enable **Sync clipboard text** in **Devices**. Copy new text during unified desktop streaming and paste on the other device. |
| Decoder recovery | The launcher prefers hardware decoding. For H.264 and 8-bit HEVC, device failures or repeated busy errors can trigger software decoding up to 12,582,912 pixels per stream. Lower the resolution if playback slows down. |
| Encoder fallback | Desktop tries hardware H.264 if HEVC initialization fails. Unified VR can retry H.264 on NVIDIA and AMD for 8-bit SDR. Intel VR retains its oneVPL HEVC restriction. |
| Encoding | Choose a codec, preset, multi-pass mode and gaze streaming in Picture & performance. Unified VR selects NVIDIA NVENC, AMD AMF or Intel oneVPL based on the GPU. Driver support varies. AMD and Intel still need hardware verification. |
| Sound and microphone | Use Quick setup → Sound for game audio and Advanced → Audio for microphone routing. Default playback follows device changes. On exit SurfXR tries to restore temporary mute and Steam microphone gain changes. |
| Performance and recovery | See latency components under Performance. Unified streaming retries established connections after a timeout. Frame skips stale pictures during a backlog while keeping future pictures queued. |
| Resolution, frame rate, bitrate and desktop monitor count | PC **Quick setup → Picture & performance**. The headset's `Stream` page also edits the corresponding stream settings. VR resolution/frame-rate changes require a manual SteamVR restart; bitrate can change during streaming. |
| Desktop access and audio | PC **SurfXR features → Desktop streaming**. Check desktop service status under **Installation → Manual PC controls**. |
| Headset image processing, devices and diagnostics | SurfXR `Image`, `Devices` and `Diagnostics`. See [Mini HUD](#mini-hud) below for the small statistics overlay. |
| Prepare desktop streaming at boot | PC **Quick setup → Startup & diagnostics → Start desktop streaming automatically at boot**. This configures service startup and the tray Dashboard at sign-in, with administrator approval. Use **Start service** to start it immediately. |
| Dashboard sign-in startup and log level | PC **Quick setup → Startup & diagnostics**. Dashboard can start independently in the tray. Logs default to Warning; Debug enables detail and severity changes apply immediately. |
| View and disconnect desktop devices | PC **Devices → Desktop / unified connections** shows devices, addresses and desktop/VR/idle state without requiring SteamVR. **Disconnect session** keeps pairing; reconnect from the headset when needed. |
| Hide or exit Dashboard | With a tray icon, closing the window hides it and keeps streaming. Confirming **Exit completely** first notifies the service to disconnect all sessions. Update both Dashboard and the desktop service for this behavior; the service remains installed/running. |

Clipboard sync requires matching builds, the Windows desktop service and a headset graphical session supporting background clipboard access. Only newly copied plain text up to 16 KiB is shared. Sync pauses in VR. Copied passwords may be shared while enabled.

<a id="controller-guide"></a>

### Steam Frame controllers and built-in menus

During streaming, **double-click left `View`** to switch between the PC desktop and SteamVR. A single click opens a different menu in each mode.

| Controller action | PC desktop | SteamVR game |
|---|---|---|
| Click left `View` | Toggle SurfXR settings | Toggle the SteamVR dashboard overlay |
| Double-click left `View` | Enter or return to SteamVR | Return to the desktop |
| Hold left `View` for about 0.8 seconds | No action | Open SurfXR settings |
| Click right `Menu` | Toggle the virtual keyboard | Toggle the virtual keyboard |
| Double-click right `Menu` | Enter or return to SteamVR | Return to the desktop |

A single click takes effect about 0.35 seconds after release. To double-click, press the same button again within 0.35 seconds of the first release.

**SteamVR dashboard won't open?** Enable **Devices → VR Controllers** in SurfXR settings on the headset and check that the SteamVR system button is still bound. SurfXR reserves left `View`. Other game controls follow your SteamVR and game bindings.

#### SurfXR settings and virtual keyboard

- **Open settings** from the `SETTINGS` button at the top of the keyboard to access `STREAM`, `IMAGE`, `DEVICES` and `DIAGNOSTICS`. On the desktop, you can also aim just below the screen and select `SETTINGS` at the right end of the control strip.
- **Close settings** with `CLOSE SETTINGS` at the top right. The keyboard reappears if it was visible before you opened settings.
- **Go straight from settings to the keyboard** by clicking right `Menu` once. After the keyboard appears, click again to hide it.

#### Connection and switching notices

A small notice appears in the lower right during initial connection, mode changes and recovery. It disappears automatically when the operation finishes. While waiting for SteamVR to start on the PC, SurfXR keeps the desktop live when possible. The screen may briefly go black as the video source changes.

**While a notice is visible, clicking right `Menu` only dismisses that notice.** To use the keyboard, click again once the notice is gone. To turn off future notices, disable **Diagnostics → Overlays → Switching HUD** in the headset's SurfXR Dashboard or in-stream settings. This option is on by default and independent of the [performance Mini HUD](#mini-hud).

#### Desktop and panel controls

Open **Settings → Controls** in the stream or **Controls → Controller guide** in Dashboard. Use the arrows to browse the layouts. Steam Frame shows desktop bindings. Quest 2, Quest Pro, Quest 3 / 3S, PICO 4 and PICO 4 Ultra are visual references only. Switching diagrams does not change the input profile.

Under **Advanced bindings**, click a direction, A/B/X/Y or a bumper to cycle through Off, Left click, Right click and Middle click. **Reset bindings** restores these ten buttons. Turning off **Control PC desktop** leaves local menus accessible. Idle pointers hide after four seconds and wake on motion or a button press. The settings panel has its own position and size, independent of the keyboard.

The Dashboard header shows local time, the active streaming interface’s wireless band and battery levels for the headset and both controllers (L/R). In-stream settings show estimated VR network time. A plus sign indicates charging, red indicates 15% or less and `--` indicates unavailable data.

Aim the controller ray at the target first. The table lists the default controls.

| Action | How to do it |
|---|---|
| Left-click or drag | Pull either trigger. Hold it and move the controller to drag. Either bumper, right `A` or left D-pad `↓` also clicks. |
| Right-click | Press right `B` or left D-pad `←`. Stick click defaults to middle click. Turn off Stick middle click in Controls for right click. |
| Scroll continuously | Aim at the desktop, release the grip and move the thumbstick up or down. Controls has independent vertical and horizontal scroll switches. Horizontal scrolling defaults off. |
| Move one page at a time | In apps that support paging, select `PGUP` or `PGDN` on the virtual keyboard. |
| Switch or snap windows | On the virtual keyboard, select `SWAP` to switch windows or `WIN←` / `WIN→` to snap the active window to either side. |
| Move or tilt a panel | Aim at the desktop, keyboard or settings panel. Hold the grip, move or rotate the controller, then release. You can also drag the desktop's bottom `MOVE` strip with the trigger. |
| Change panel distance or size | While gripping a panel, move the stick vertically for distance or horizontally for size. For diagonal input, the larger movement takes priority. |
| Change desktop size or curvature | Aim just below the screen to reveal the controls. Hold the trigger on `SIZE` or `CURVE` above the screen and drag horizontally. |

The buttons below the desktop are `RESET`, `KEYBOARD`, `CLOSE` and `SETTINGS` from left to right. `CLOSE` hides the current screen. To show it again, select the matching `CAPTURE 1` through `CAPTURE 4` button at the top of the keyboard. Only monitors supplied by the PC have an image.

At the bottom of the keyboard, choose `IN SPACE`, `LEFT HAND` or `RIGHT HAND`. When the keyboard follows one hand, use the other hand to interact with it. If the Steam Frame system menu takes input focus, close it before using SurfXR.

### Troubleshooting

| Symptom | Check first |
|---|---|
| PC not found or connection never completes | Dashboard is running, the link/address is correct, the device is trusted and firewall rules were added. After changing the PC installation folder, add rules again from the new Dashboard, then run `Find PCs`. |
| No desktop picture | Check the desktop service under PC **Installation → Manual PC controls**. Read the headset status card's error and suggested action, then select `Desktop` to reconnect. |
| Desktop works but SteamVR is black or fails to start | Check PC SteamVR status, SurfXR driver registration and the headset error. After addressing the error, select `SteamVR` again, or continue with `Desktop`. Confirm that PC and headset use matching releases. |
| Stuttering or high delay | Reduce bitrate first and check link stability. Then adjust resolution or frame rate and restart SteamVR. Observe changes with the HUD and change one setting at a time. |
| No sound or no microphone in an application | Check PC desktop audio/audio-device settings, Windows and headset volume, and mute state. With the default Steam microphone route, select `Steam Streaming Microphone` as the input in your game or voice application. |

Upgrade using complete matching packages and rerun PC installation and Frame install/update. Keep executable and DLL versions together. The ordinary Frame uninstall option preserves settings; **fully uninstall** deletes settings, layouts and logs and is not a routine reconnection step. If the issue persists, include the running PC/Frame versions, reproduction steps and error message using the [problem-reporting guidance](#report-problems) below.

## Start here

| Your goal | Read |
|---|---|
| Install and use the application | [User guide](#user-guide) |
| Explore features and controller controls | [Useful features](#user-features), [buttons and built-in menus](#controller-guide) |
| Describe a feature for your coding agent | [Requirements, prompts and acceptance criteria](surfxr/docs/REQUESTS.en.md) |
| Take over maintenance as an agent | [Agent entry point](#agent-guide) |
| Build or contribute for the first time | [Getting started](surfxr/docs/GETTING_STARTED.en.md), [contributing](CONTRIBUTING.en.md) |
| Add a feature or locate its owner | [Development guide](surfxr/docs/DEVELOPMENT.en.md) |
| Evaluate a change | [Testing and acceptance](surfxr/docs/TESTING.en.md) |
| Install or package a release | [Build and launch entries](surfxr/docs/ONE_CLICK.md), [release packaging](surfxr/docs/RELEASE.md) |
| Prepare a public repository | [Open-source preparation](surfxr/docs/OPEN_SOURCE.en.md), [notices](NOTICE.md) |

See the [English documentation index](surfxr/docs/README.en.md) for the complete reading map. Chinese and English are both welcome in issues, pull requests and requirements.

## Features and supported development

- **PC:** SurfXR Dashboard, device trust and settings, SteamVR driver, video encoding, desktop capture/input/audio and persistent connection service.
- **Frame:** native SurfXR launcher, desktop/VR switching, OpenXR/Vulkan presentation, decoding, tracking/haptics, audio/microphone and local settings UI.
- **SurfXR extensions:** gaze atlases, device state, boundary/IPD synchronization, accepted settings, desktop input and stream lifecycle, maintained at both endpoints.
- **Development:** Windows PC builds; Linux/WSL native and ARM64 cross builds; CPU and isolated loopback tests; explicit GPU fixtures; release integrity checks.

SurfXR is the only network backend. The default protocol version is **21.0.0-dev14**; the **20.14.1** VR path remains explicitly selectable.

PC product builds target Windows x64. Frame releases target the headset OS on ARM64. Linux x86_64 and QEMU support offline development and do not establish headset compatibility. See the [architecture](surfxr/docs/ARCHITECTURE.md) for lifecycle rules and the current 8-bit SDR color contract.

<a id="agent-guide"></a>

## Maintaining and extending the project with an agent

Read [AGENTS.md](AGENTS.md), [ARCHITECTURE.md](surfxr/docs/ARCHITECTURE.md), [TOOLS.md](surfxr/docs/TOOLS.md) and [PROTOCOL.md](surfxr/docs/PROTOCOL.md), then follow the [agent maintenance guide](surfxr/docs/AGENT_GUIDE.en.md).

1. Inspect the working tree and baseline commit, preserve unrelated changes, and establish the environment and authorized actions.
2. Define observable behavior, the owning module, affected interfaces and validation plan.
3. Implement within existing owners. Maintain both endpoints of SurfXR extensions and test configuration migrations.
4. Reuse existing tools. Keep generated output under root `build/`, maintained code within 500 lines per file, and preserve protocol bytes, acceptance serials, queue bounds, frame association and resource lifetimes.
5. Provide evidence using the [test guide](surfxr/docs/TESTING.en.md). Separate builds, CPU/loopback tests, offscreen GPU checks, headset operation and wearer acceptance.
6. Update documentation, commit coherent validated changes, and report commit IDs, untested areas and manual acceptance steps.

You can give your agent this prompt:

```text
Implement this requirement in the current repository:
[Describe the scenario, current behavior, expected behavior and acceptance criteria.]
Read AGENTS.md and the documents required by surfxr/docs/AGENT_GUIDE.en.md.
Preserve unrelated changes. State the owner, affected interfaces and validation plan,
then finish the implementation and necessary checks.
Follow DEVELOPMENT.en.md and TESTING.en.md, update relevant documentation and commit
coherent validated changes. This task authorizes local edits, builds and offline tests;
device deployment, service changes and publication require separately established scope.
Report behavior changes, evidence, untested areas, acceptance steps and commit IDs.
```

Adjust the authorization paragraph to your actual task. See [requirements and examples](surfxr/docs/REQUESTS.en.md). Contributors without a headset can still help and should identify outstanding device checks. Agent-assisted changes use the same [review standards](CONTRIBUTING.en.md) as other contributions.

## Repository layout

- `surfxr/pc/surfxr-server`: the full SurfXR Cargo workspace, PC driver, assets, packaging tools and OpenVR SDK submodule.
- `surfxr/pc/desktop`, `pc/daemon`: Windows capture, input, encoding, service and persistent connection orchestration.
- `surfxr/frame`: Steam Frame client, native launcher, OpenXR/Vulkan, hardware decoding and local UI.
- `surfxr/shared/surfxr`: shared SurfXR codecs, framing, authentication, FEC and SurfXR extensions.
- `surfxr/tests`: offline and isolated loopback tests. `surfxr/docs`: architecture, development and operation guides.

Client executables, services, configuration and installation roots use `surfxr-*`. Internal `surfxr` namespaces and public `surfxr/*.hpp` includes are stable module interfaces. The only network backend is `surfxr`; PC branding remains SurfXR.

<a id="mini-hud"></a>

## Mini HUD

Enable **Mini HUD** under **Diagnostics → Overlays** in Dashboard or the in-stream settings. When enabled, its default layout continuously shows FPS and latency in the upper-right corner during VR streaming. The separate Performance HUD shows the active stream and PC timing breakdown. Enable HUD shortcut under Diagnostics to toggle it with both stick clicks during VR. This shortcut defaults off. Frame details replaces the gaze chart with frame percentiles. PC values expire after 2.5 seconds. Estimated network time and the local receive-to-decode interval may overlap. GPU guidance uses per-eye resolution and target FPS as a rough workload estimate.

- **HUD content:** independently select FPS, latency, frame interval and decode time; disabling all rows hides the HUD.
- **HUD layout:** horizontal and vertical position from 0 to 100, and size from 50% to 200%.
- **HUD gaze:** gaze-only mode shows values after about 80 ms of gaze and hides them after about 250 ms away. It requires valid eye tracking; invalid tracking hides values. The target marker has a separate switch. Disable gaze-only mode for continuous display.

These settings are local to the client and survive restarts. FPS counts new video images; frame interval uses the existing two-second window. `LAT UP->XR` measures tracking upload to XR submission, and `DECODE` measures reception to decoder output. Neither measures physical display latency. Missing data is shown as `--`.

## Build

PC builds require Windows x64, Visual Studio 2022 C++ tools, Windows SDK, CMake, Python 3 and the Rust toolchain pinned in the workspace. SurfXR's existing `cargo xtask prepare-deps` owns dependency preparation:

```powershell
git submodule update --init --recursive
.\scripts\Build-PC.ps1 -PrepareDependencies
```

Build Frame locally in WSL/Linux or cross-compile ARM64 using the [WSL guide](surfxr/docs/WSL_BUILD.md). Initialize the pinned OpenVR submodule with `git submodule update --init --recursive`; prepare OpenXR headers and system libraries as documented. An explicitly selected SSH build host is also supported. `-BuildOnly` compiles and runs offline checks without installation, pairing or service changes.

Compilation, caches, validation and packaging staging stay under root `build/`: native PC output at `build/pc/native/Release`, complete PC output at `build/pc/surfxr_streamer_windows`, Cargo at `build/cargo`, local client output at `build/frame/<configuration>`, and SSH reports at `build/reports/frame-ssh/validation.json`. Final archives and installers go under `release/`.

`scripts/Build-PC.ps1 -Package -Setup -FrameArchive <Frame ZIP>` creates the portable ZIP and Setup from the same payload. See [release packaging](surfxr/docs/RELEASE.md). The PC builder does not automatically run all native CTest or Cargo unit tests; follow [TESTING.en.md](surfxr/docs/TESTING.en.md). `scripts/Start-Frame.ps1 -NoStart` can still deploy and configure services. Prefer local builds; compilation on a headset requires an explicit request.

<a id="report-problems"></a>

## Requirements, bug reports and acceptance

Describe the conditions, action, current result and expected result, followed by normal, failure and regression checks. Identify the PC/Frame versions actually running; edited source does not update an installation.

Use the [feature template](.github/ISSUE_TEMPLATE/feature_request.md), [bug template](.github/ISSUE_TEMPLATE/bug_report.md) and [PR template](.github/pull_request_template.md), or the [investigation prompts](surfxr/docs/REQUESTS.en.md). Sanitize logs and attachments. Do not commit pairing material, keys, user settings or private media.

Record expected and actual results for each acceptance item and the corresponding version. A build does not establish correct visuals, audio, input or comfort. [VALIDATION.md](surfxr/docs/VALIDATION.md) does not replace evidence for the selected public commit; use the [acceptance template](surfxr/docs/TESTING.en.md).

## Provenance, licensing and public preparation

Project-owned code and documentation are licensed under the [GNU GPL v3 (GPL-3.0-only)](LICENSE), with the notice `Copyright (c) 2026 F-19-F`. Distribution must comply with GPL v3, including its corresponding-source requirements; retain copyright and third-party notices.

SurfXR, OpenVR, shaders and other third-party components retain their own licenses and attribution; see [NOTICE.md](NOTICE.md). GPL-3.0-only does not replace those third-party terms. See [open-source preparation](surfxr/docs/OPEN_SOURCE.en.md) for release preparation.

GitHub Actions provides **Build only** and **Build and publish release**, with a custom version and pre-release option; see the [release guide](surfxr/docs/RELEASE.md#github-actions).
