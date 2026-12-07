# Remmina (Matriarchy)

A Qt Widgets connection window built with the Matriarchy UI SDK. Enter an RDP host (optionally with a port) or open an existing Remmina or RDP profile. The installed Remmina client handles the session and credentials.

## Build and run

Install Qt 6 Widgets and MatriarchyUI 0.1.5 in a CMake search prefix. These commands assume the SDK is in your user prefix. Run them from the repository root.

```sh
cmake -S matriarchy -B build/matriarchy -DCMAKE_PREFIX_PATH="$HOME/.local"
cmake --build build/matriarchy
cmake --install build/matriarchy --prefix "$HOME/.local"
```

Launch **Remmina (Matriarchy)** from the application menu or run `~/.local/bin/remmina-matriarchy`. The launcher needs `remmina` on PATH. On Arch, install `freerdp` for the RDP plugin.
