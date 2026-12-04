# Sonic R LinuxEX

Experimental native Linux build of the Android enhanced engine. Original non-commercial license and asset requirements apply.

## Linux build

Ubuntu/Debian dependencies:

```sh
sudo apt install build-essential pkg-config libsdl2-dev libsdl2-mixer-dev libminiupnpc-dev libgl1-mesa-dev libgles-dev
cd sonic-r-main/source/sdl
make -j2 release LINUX_GLES=1
./build-release-gles/sonicr /path/to/owned-game-data
```

Legacy fallback: `make -j2 release`, then `./build-release/sonicr /path/to/owned-game-data`.

The GLES build shares the Android shader source, uses desktop SDL input and windowing, and omits the Android touch overlay. Linux GLES runtime support and graphical accuracy require testing. Both build variants are compiled by CI.
