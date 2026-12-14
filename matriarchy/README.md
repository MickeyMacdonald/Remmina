# Kinfolk

**Application ownership · 14 December 2026.** Kinfolk owns SSH, RDP, remote profiles, VPNs and client mesh connectivity. Matriarchy VPN is retired as a separate app. Migrate its workflows here. Homestead owns service lifecycle, device admission and the mesh controller. Seeker can request a route without taking ownership of its credentials. Check the implemented session types below before assuming a VPN adapter exists.

A Qt Widgets connection window built with the Matriarchy UI SDK. Enter an RDP host (optionally with a port) or open an existing Remmina or RDP profile. The installed Remmina client handles the session and credentials.

## Build and run

Install GLib development files, Remmina, Qt 6 Widgets and MatriarchyUI 0.1.5 in a CMake search prefix. These commands assume the SDK is in your user prefix. Run them from the repository root.

```sh
cmake -S matriarchy -B build/matriarchy -DCMAKE_PREFIX_PATH="$HOME/.local"
cmake --build build/matriarchy
cmake --install build/matriarchy --prefix "$HOME/.local"
```

Launch **Kinfolk** from the application menu or run `~/.local/bin/kinfolk`. CMake resolves the Remmina executable at configure time. The launcher uses a dedicated desktop session ID. On Arch, install `freerdp` for the RDP plugin.

Choose **New connection…** to configure the RDP host, port, username, domain, gateway, display size, audio and clipboard. Save the profile for later or save and connect immediately. Profiles use Remmina’s key-file format in the user data directory under `remmina-matriarchy/profiles`. The remote session prompts for credentials.

## Ribbon widget

Copy the contents of `matriarchy/widget` into `~/.config/omarchy/plugins/matriarchy.kinfolk/` and place the widget on the bar or in a Worldview ribbon. The shell needs `kinfolk` on PATH. Click the monitor button to open the saved connection list. Each row starts its session, and the expand button opens the resizable controller with `kinfolk --tile`. Its Wayland app ID is `kinfolk-tile` for compositor placement rules.

RDP profiles open in Remmina. Saved SSH profiles launch OpenSSH in the preferred terminal using `xdg-terminal-exec`.
