# Sonic R LinuxEX

**Enhanced native Linux port of Sonic R (1998 PC), with a lightweight GTK3 launcher, GLES2 graphics, widescreen, mod loading and original PC disc import.**

LinuxEX builds on [ZinexDa's Android edition](https://github.com/ZinexDa/sonic-r-android) of [jnmartin84's Sonic R decompilation](https://github.com/jnmartin84/sonic-r). It shares the enhanced C engine and restores native Linux support without requiring Android, Wine or an emulator.

## Download and play

[Download the tested Linux x86-64 package (5.44 MB)](https://github.com/Forenzo/sonic-r-LinuxEX/actions/runs/47395960150/artifacts/15871613896) (GitHub Actions artifact; sign-in may be required and artifacts expire).

Extract the ZIP and the enclosed tar.gz archive. Open **LinuxEX**, select an existing PC game-data folder or import your original PC CUE/ISO disc, choose graphics settings and press Play.

On Fedora/Nobara, install any missing runtime dependencies:

```sh
sudo dnf install SDL2 SDL2_mixer gtk3 libglvnd-gles python3 7zip
```

Original game assets are required. The importer supports common BIN/CUE and ISO images containing accessible PC assets, extracts CD audio, and normalizes filenames. Installer-only editions and Saturn discs are not supported. Imported assets remain separate from the application.

## Features

- Native Linux x86-64 engine with an optional shared GLES2 shader renderer and legacy OpenGL fallback.
- Widescreen, native/720p/480p rendering settings, fullscreen and unlock options.
- Small native GTK3 launcher with remembered game folder and settings.
- PC BIN/CUE and ISO import, CD soundtrack extraction and case normalization.
- Native mod VFS inherited from the Android port.
- Static MiniUPnPc linkage to avoid distro-specific library ABI mismatches.
- Android source retained; Linux build changes are isolated where practical.

## Testing

**Initial Linux gameplay test passed — December 4, 2026.**

The project maintainer reported successful gameplay on a Lenovo Legion Go running Nobara Linux after installing SDL2_mixer and using the MiniUPnPc compatibility build. The PC disc import had completed and the game launched successfully.

[Verified CI run](https://github.com/Forenzo/sonic-r-LinuxEX/actions/runs/47395960150): both renderers compiled, static MiniUPnPc linkage checks passed, and the launcher package was produced. Tested engine commit: [3b55d87](https://github.com/Forenzo/sonic-r-LinuxEX/commit/3b55d8770e1d7c5e3276bad65326483c68da44d9).

This is an initial real-world smoke test, not exhaustive QA. Individual renderer selection, every race, multiplayer, mods, soundtrack accuracy, Android regression testing, other Linux distributions and macOS have not been independently verified.

## Build from source

See [LINUXEX.md](LINUXEX.md) for dependencies and build commands. [GitHub Actions](https://github.com/Forenzo/sonic-r-LinuxEX/actions) produces both engines and the launcher archive.

## Credits and license

- jnmartin84 and contributors: original reverse engineering and portable C engine.
- ZinexDa and contributors: Android port, GLES2 renderer and enhancements.
- LinuxEX: native Linux integration, launcher, disc importer and portable packaging.

Sonic R belongs to SEGA / Traveller's Tales. This unofficial non-commercial preservation project supplies the engine, not the retail game. You must provide your own legally obtained PC game data. The original custom non-commercial [LICENSE](LICENSE) remains in force; sale is prohibited.

The original Android documentation is retained in [ANDROID.md](ANDROID.md).
