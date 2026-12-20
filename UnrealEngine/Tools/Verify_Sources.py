"""Read-only verification of a fresh YunQue extraction. Python 3.9+, standard library only."""
from pathlib import Path, PurePosixPath
import hashlib
import json
import math
import re
import struct
import sys
import wave

ROOT = Path(__file__).resolve().parents[1]
LIB = ROOT / "SourceArt"
CHECKSUMS = ROOT / "Checks" / "SHA256SUMS.txt"


def insist(condition, detail):
    if not condition:
        raise ValueError(detail)


def verify_files():
    names = set()
    failed = []
    for line in CHECKSUMS.read_text(encoding="utf-8").splitlines():
        digest, relative = line.split("  ", 1)
        part = PurePosixPath(relative)
        insist(
            re.fullmatch(r"[0-9a-f]{64}", digest)
            and relative not in names and not part.is_absolute()
            and ":" not in relative and "\\" not in relative and ".." not in part.parts,
            "Malformed checksum entry " + line,
        )
        path = ROOT / part
        names.add(relative)
        if not path.is_file():
            failed.append("missing  " + relative)
            continue
        actual = hashlib.sha256()
        with path.open("rb") as source:
            for block in iter(lambda: source.read(2 ** 20), b""):
                actual.update(block)
        if digest != actual.hexdigest():
            failed.append("changed  " + relative)
    insist(not failed, "\n".join(failed))
    insist(len(names) == 134 and len({x.casefold() for x in names}) == len(names),
           "Expected 134 distinct SHA-256 entries for YunQue Explore 2.0.1")
    insist({"YunQue.uproject", "Tools/Build.py", "README.md"}.issubset(names),
           "Missing project files in checksum list")
    print("SHA-256 matches on", len(names), "files.")
    return names


def scene(tag):
    return json.loads((LIB / "Scene" / (tag + ".json")).read_text(encoding="utf-8"))


def library(names):
    static, characters = scene("meshes"), scene("skins")
    colors, maps, sounds = scene("materials"), scene("textures"), scene("sounds")
    insist(tuple(map(len, (static, characters, colors, maps, sounds))) == (24, 2, 100, 30, 12),
           "The asset manifest counts are inconsistent with this release.")
    slots = set()
    for tag, desc in {**static, **characters}.items():
        relative = "SourceArt/Meshes/" + tag + ".fbx"
        insist(relative in names and tag == desc["id"], relative)
        with (ROOT / relative).open("rb") as f:
            insist(f.read(27) == b"Kaydara FBX Binary  \x00\x1a\x00" + struct.pack("<I", 7400),
                   "FBX header  " + relative)
        slots.update(desc["slots"])
    insist(slots == set(colors), "Material reference mismatch")
    used = set()
    for spec in colors.values():
        for attr in ("albedo", "normal", "orm", "rough_tex", "pattern", "texture", "detail"):
            if attr in spec:
                kind = "Normal" if attr == "normal" else "Mask" if attr in ("orm", "rough_tex", "detail") else "Color"
                insist(maps[spec[attr]]["kind"] == kind, "Invalid sampler for " + spec[attr])
                used.add(spec[attr])
    insist(used == set(maps), "Texture reference mismatch")
    for tag, tex in maps.items():
        relative = "SourceArt/Textures/" + tex["file"]
        insist(relative in names, relative)
        with (ROOT / relative).open("rb") as f:
            data = f.read(32)
        if relative.endswith(".png"):
            insist(data[:8] == b"\x89PNG\r\n\x1a\n" and data[12:16] == b"IHDR", relative)
            w, h = struct.unpack_from(">II", data, 16)
            if tag in ("T_bank", "T_TideBeyond"):
                insist((w, h, data[25]) == (8192, 2048, 6), "Cloud alpha  " + tag)
            if tag in ("T_gold", "T_DuskBeyond"):
                insist((w, h) == (8192, 4096), "Sky size  " + tag)
        else:
            insist(data.startswith(b"\xff\xd8\xff"), relative)
    for tag, desc in sounds.items():
        relative = "SourceArt/Sound/" + desc["file"]
        insist(relative in names, relative)
        with wave.open(str(ROOT / relative), "rb") as w:
            given = w.getnchannels(), w.getsampwidth(), w.getframerate(), w.getnframes()
            insist(given == (desc["channels"], 2, 48000, desc["frames"]), "PCM layout  " + tag)
    print("26 FBX containers, 100 materials, 30 texture references and 12 sound waves checked.")
    return characters


def motion(names, characters):
    relative = "Content/YunQueMotion/Chizun.yqm"
    insist(relative in names, relative)
    clip = (ROOT / relative).read_bytes()
    header, bones, frames, fps = struct.unpack_from("<4sIII", clip)
    insist((header, bones, frames, fps) == (b"YQM1", 59, 601, 30), "Motion header")
    start = 16 + 36 * bones
    insist(len(clip) == start + 28 * bones * frames, "Motion length")
    by_name = characters["SK_Chizun"]["bones"]
    found = set()
    for index, (joint, *xyz) in enumerate(struct.iter_unpack("<24sfff", clip[16:start])):
        name = joint.rstrip(b"\x00").decode("ascii")
        insist(len(name) < 24 and "\x00" not in name, "Invalid joint padding  " + str(index))
        insist(index > 1 or name == ("Root", "Head")[index], "Unexpected palette order  " + name)
        insist(name in by_name and name not in found, "Joint name  " + name)
        insist(math.dist(xyz, by_name[name]["anchor"]) < .01, "Joint pivot  " + name)
        found.add(name)
    insist(found == set(by_name), "Clip and skeleton names do not agree.")
    for k, row in enumerate(struct.iter_unpack("<7f", clip[start:])):
        length = sum(q * q for q in row[3:])
        insist(.999 <= length <= 1.001 and sum(x * x for x in row[:3]) <= 2.5e9,
               "Motion key " + str(k))
    print("Chizun animation checked against bind data,", bones * frames, "motion keys.")


def main():
    names = verify_files()
    motion(names, library(names))
    print("PASS | Source package only. This test does not run Unreal Engine.")


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, KeyError, TypeError, struct.error, wave.Error, EOFError) as error:
        print("FAIL |", error, file=sys.stderr)
        sys.exit(1)
