#!/usr/bin/env python3
"""Import owned Sonic R PC discs without running any Windows executable."""
import pathlib as P
import re
import shutil
import subprocess
import sys
import tempfile
import wave

REQUIRED = {"GENERAL", "ISLAND", "CITY", "RUIN", "FACTORY", "EMERALD", "AI", "BIN", "SOUND"}
MODES = {"MODE1/2048": (2048, 0), "MODE1/2352": (2352, 16), "MODE2/2352": (2352, 24), "AUDIO": (2352, 0)}

def split_cue(cue, tmp):
    tracks = []
    current = None
    for line in cue.read_text(encoding="utf-8-sig", errors="replace").splitlines():
        m = re.match(r'\s*FILE\s+(?:"([^"]+)"|(\S+))\s+(\S+)', line, re.I)
        if m:
            if m[3].upper() != "BINARY":
                raise ValueError("Only BINARY CUE tracks are supported.")
            current = cue.parent / (m[1] or m[2]).replace("\\", "/")
            continue
        m = re.match(r'\s*TRACK\s+(\d+)\s+(\S+)', line, re.I)
        if m:
            if current is None or m[2].upper() not in MODES:
                raise ValueError("Unsupported CUE track format.")
            tracks.append(dict(path=current, number=int(m[1]), mode=m[2].upper()))
            continue
        m = re.match(r'\s*INDEX\s+(\d+)\s+(\d+):(\d+):(\d+)', line, re.I)
        if m and tracks:
            index = int(m[1])
            if index in (0, 1):
                tracks[-1][index] = (int(m[2])*60 + int(m[3]))*75 + int(m[4])
    if not tracks or any(1 not in t for t in tracks):
        raise ValueError("CUE has no complete track indexes.")
    iso = None
    music = tmp / "audio"
    music.mkdir()
    for i, t in enumerate(tracks):
        sector, offset = MODES[t["mode"]]
        size = t["path"].stat().st_size
        if size % sector:
            raise ValueError("BIN size does not match CUE sector format.")
        end = size // sector
        if i+1 < len(tracks) and tracks[i+1]["path"] == t["path"]:
            nxt = tracks[i+1]
            if MODES[nxt["mode"]][0] != sector:
                raise ValueError("Mixed sector sizes in one BIN are unsupported.")
            end = nxt.get(0, nxt[1])
        if not 0 <= t[1] < end <= size//sector:
            raise ValueError("Invalid CUE track boundaries.")
        with t["path"].open("rb") as f:
            f.seek(t[1]*sector)
            remaining = end-t[1]
            if t["mode"] == "AUDIO":
                with wave.open(str(music / ("track%d.wav" % t["number"])), "wb") as w:
                    w.setparams((2, 2, 44100, 0, "NONE", "not compressed"))
                    while remaining:
                        n = min(remaining, 256)
                        data = f.read(n*sector)
                        if len(data) != n*sector:
                            raise ValueError("Truncated audio track.")
                        w.writeframesraw(data)
                        remaining -= n
            elif iso is None:
                iso = tmp / "disc.iso"
                with iso.open("wb") as out:
                    while remaining:
                        n = min(remaining, 256)
                        data = f.read(n*sector)
                        if len(data) != n*sector:
                            raise ValueError("Truncated data track.")
                        if sector == 2048:
                            out.write(data)
                        else:
                            out.write(b"".join(data[j+offset:j+offset+2048] for j in range(0,len(data),sector)))
                        remaining -= n
    if iso is None:
        raise ValueError("No PC data track in CUE.")
    return iso, music

def extract(iso, target):
    tool = next((p for n in ("7zz", "7z", "7za") if (p := shutil.which(n))), None)
    if not tool:
        raise ValueError("Disc import needs 7-Zip (7z or 7zz). Install the system package first.")
    result = subprocess.run([tool, "x", "-y", "-o"+str(target), str(iso)], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    if result.returncode:
        raise ValueError("Disc extraction failed: " + result.stdout[-800:])

def find_data(root):
    for p in (root, *root.rglob("*")):
        if p.is_dir() and not p.is_symlink():
            children = {x.name.upper(): x for x in p.iterdir() if x.is_dir() and not x.is_symlink()}
            if REQUIRED <= children.keys():
                if any(x.name.upper() == "SONICR.BIT" and x.is_file() for x in children["GENERAL"].iterdir()):
                    return children
    raise ValueError("No Sonic R PC asset tree found. This may be a Saturn disc or an edition requiring installation. No Windows installer was run.")

def copy_upper(src, dst):
    if src.is_symlink():
        raise ValueError("Unexpected symbolic link in disc.")
    if src.is_dir():
        dst.mkdir()
        for child in src.iterdir():
            copy_upper(child, dst / child.name.upper())
    elif src.is_file():
        with dst.open("xb") as f, src.open("rb") as r:
            shutil.copyfileobj(r, f)

def main():
    source = P.Path(sys.argv[1]).resolve()
    library = P.Path(sys.argv[2]).resolve()
    library.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix=".import-", dir=library) as td:
        tmp = P.Path(td)
        if source.suffix.lower() == ".cue":
            iso, music = split_cue(source, tmp)
        elif source.suffix.lower() == ".iso":
            iso, music = source, None
        else:
            raise ValueError("Select the CUE file, not its BIN, or an ISO.")
        unpack = tmp / "disc"
        extract(iso, unpack)
        folders = find_data(unpack)
        game = tmp / "game"
        game.mkdir()
        for name in sorted(REQUIRED):
            copy_upper(folders[name], game / name)
        if "MUSIC" in folders:
            copy_upper(folders["MUSIC"], game / "MUSIC")
            for f in (game / "MUSIC").iterdir():
                if f.is_file() and re.fullmatch(r"TRACK\d+\.[A-Z0-9]+", f.name):
                    f.rename(f.with_name(f.name.lower()))
        if music and any(music.iterdir()):
            (game / "MUSIC").mkdir(exist_ok=True)
            for track in music.iterdir():
                target = game / "MUSIC" / track.name
                if not target.exists():
                    shutil.copyfile(track, target)
        dest = library / "Sonic R"
        n = 2
        while dest.exists():
            dest = library / ("Sonic R %d" % n)
            n += 1
        game.rename(dest)
        print(dest)

if __name__ == "__main__":
    try:
        main()
    except Exception as e:
        print(str(e), file=sys.stderr)
        sys.exit(1)
