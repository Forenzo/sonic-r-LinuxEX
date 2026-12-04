# Sonic R LinuxEX

Native Linux build of the Android enhanced engine. Original non-commercial license and asset requirements apply.

## Linux build

Ubuntu/Debian dependencies:

```sh
sudo apt install build-essential pkg-config libsdl2-dev libsdl2-mixer-dev libminiupnpc-dev libgl1-mesa-dev libgles-dev
cd sonic-r-main/source/sdl
make -j2 release LINUX_GLES=1
./build-release-gles/sonicr /path/to/owned-game-data
```

Legacy fallback: `make -j2 release`, then `./build-release/sonicr /path/to/owned-game-data`.

The GLES build shares the Android shader source, uses desktop SDL input and windowing, and omits the Android touch overlay. Both build variants are compiled by CI. Initial gameplay on Nobara Linux (Lenovo Legion Go) was reported successful on December 4, 2026; renderer-specific and exhaustive compatibility tests remain outstanding.

## Import a PC disc

Install Python 3 and 7-Zip (Fedora/Nobara: `sudo dnf install python3 7zip`; Debian/Ubuntu: `sudo apt install python3 7zip`). In the launcher choose Import PC disc, select the CUE (with its BIN files alongside) or ISO. Assets are copied and normalized into a new folder under the user's XDG data directory, normally ~/.local/share/sonic-r-linuxex/games. CD audio is extracted as WAV. Original images are not changed. The importer supports common raw binary CUE tracks and ISO images with an accessible PC asset tree; installer-only editions and Saturn discs are not supported. No Windows installer is executed.

Linux release builds link MiniUPnPc statically by default to avoid shared-library version mismatches between distributions. SDL2, SDL2_mixer, GTK3 and graphics drivers remain system dependencies. For local builds without the static archive, use `STATIC_MINIUPNPC=0` (not recommended for distribution).

See [README.md](README.md#testing) for the initial runtime test record and verified CI build.
