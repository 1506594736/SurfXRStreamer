# Build and launch entry points

For local WSL builds, follow [WSL_BUILD.md](WSL_BUILD.md) and invoke `build_viewer.py --local`. This path never opens SSH or deploys.

For an explicitly selected independent ARM64 SSH build host, from the repository root:

```powershell
.\Build-PC.ps1 -PrepareDependencies
.\Start-Frame.ps1 -Plan -BuildOnly -FrameSsh builder@linux-builder
.\Start-Frame.ps1 -BuildOnly -FrameSsh builder@linux-builder
```

`scripts/Start-Frame.cmd` and `scripts/Start-FrameSingle.cmd` forward to the corresponding PowerShell entries. The default link is direct 6 GHz. Use `-Link lan` and explicit `-PcLan` / `-FrameLan` when needed. Set `-PcDirect` / `-FrameDirect` for explicit direct-link addresses. Empty PC addresses select discovery.

`-BuildOnly` stops after compile and offline CTest. The source entry uses the same SSH target for building and deployment; it is not a split build-host/headset pipeline. Do not remove `-BuildOnly` on an independent builder to deploy to a different device. Prefer local WSL builds and precompiled release installation on the headset; compiling on a headset requires an explicit request.

Without `-BuildOnly`, the source entry can stop the managed viewer, deploy, configure services and request the selected mode. `-NoStart` only leaves streaming idle after deployment; it is not a build-only switch. PC SurfXR Dashboard is independently started by the user and owns device trust. Building the PC software does not install or restart its services or automatically run the separate native/Cargo tests; see [TESTING.md](TESTING.md).

`scripts/Install-Frame.ps1 -ReleaseDirectory <unpacked-release>` installs a precompiled package. `-Plan` verifies the local package and prints actual SSH/SCP commands, remote shell content and JSON stdin without contacting Frame; specify the package directory even for a preview. The remote staging directory remains an explicit variable until preparation returns its value. `-Action uninstall` preserves settings; `-Action purge` removes the installed client and its saved data. Do not run purge as routine maintenance.

`builder@linux-builder` and the installation default `steamos@frame` are placeholders configured by the operator, not publicly available hosts. The selected host must already be trusted by SSH. Build reports record source and binary hashes; packaging refuses changed sources. For an overview of command side effects, see [GETTING_STARTED.md](GETTING_STARTED.md).


PC Dashboard **Installation / Steam Frame client** uses the same release entry with `-PairOnInstall`. It reads the installed target's viewer-compatible hostname and SSH server IP through authenticated SSH, then lets the current Dashboard session owner save trust. The UI waits for a trusted session snapshot before confirming pairing. This private adapter option requires release install; Plan never contacts a device, and BuildOnly/removal cannot pair. Manual script installs retain explicit pairing in Devices. Captured plans and results stay visible in Dashboard; SSH owns interactive host-key/password prompts. If a Dashboard target cannot resolve, enter its IPv4 address in the SSH field and retry.

Update PC `frame-installer/` with Dashboard: it contains the matching PC-side adapter, independently of the chosen ARM64 package in `frame-client/`. Updating only the executable can otherwise leave new Dashboard parameters incompatible with an old archive's installer. Preview includes the pairing identity command and uses the same command generator as execution. Entry-point errors, including missing launch scripts, are returned to the persistent result area instead of only an exit code.

Dashboard accepts an IPv4 address, hostname or explicit user@host. It supplies steamos when no user is given and defaults to LAN. Full PC packages include frame-client. Use Advanced options to override the folder, preview locally or uninstall with confirmation. Changing the address, link or package clears the prior result and cancels pending uninstall confirmation.

The installer offers recent discovery requests and a background frame.local lookup. These are address hints only. Selecting Last paired restores the link and IPv4 from frame-install-last.json beside the session file if the trusted device still matches. No password or login name is saved. Discovery does not contact SSH, install software or grant trust.

### Windows first run

The welcome screen and Installation page use the same three steps. **Set up this PC** reuses Dashboard's authorized service worker for installation, LAN firewall rules and startup. It does not replace an installed service or change boot preferences. The optional SteamVR step uses the logged-in user's OpenVR registration and checks the result. Use **Manual PC controls** to stop and update an existing service after ending any active stream. Frame installation still requires explicit target selection and SSH verification. The third step explains how to connect from Frame.

### SteamOS Devkit Client handoff (experimental, Windows)

Valve owns discovery and **Register**. See [Valve's Frame setup](https://partner.steamgames.com/doc/steamhardware/steamframe/loadgames) and [ClientAPI in the reviewed source](https://gitlab.steamos.cloud/devkit/steamos-devkit/-/blob/9a1a28240c232e1ef9f8ec4202cddaf868e4bb0e/client/devkit_client/gui2/gui2.py). The local tool API exposes the selected device but no registration operation. Its endpoints and identity layout may change.

PC Dashboard reads the selection only on request from the local tool at 127.0.0.1 port 32010. Before an explicit install, update or confirmed uninstall, it rechecks the selection and validates the tool's reported identity location. The adapter accepts only a fixed profile label and derives the path under LocalApplicationData. Windows OpenSSH handles the authentication and host prompt. No private key is copied into SurfXR or its settings. Plans use a placeholder and never contact Devkit Client or the headset. Use manual SSH for an unsupported tool, login or address.

The existing release adapter verifies the ARM64 payload and runs the same native installation. Registration alone never grants SurfXR streaming access. An install still needs the authenticated identity receipt for the selected address and Dashboard confirmation of saved trust. No app is needed on Frame before developer pairing.
