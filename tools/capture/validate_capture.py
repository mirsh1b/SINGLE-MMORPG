"""Reject blank or static capture artifacts before upload; never create pixels."""
from __future__ import annotations

import hashlib
import json
from pathlib import Path
import struct
import subprocess
import sys


def require(condition: bool, message: str) -> None:
    if not condition:
        raise RuntimeError(message)


def png_size(file: Path) -> tuple[int, int]:
    with file.open("rb") as stream:
        header = stream.read(24)
    require(header[:8] == b"\x89PNG\r\n\x1a\n" and header[12:16] == b"IHDR",
            f"Missing real PNG header: {file}")
    return struct.unpack(">II", header[16:24])


def main() -> None:
    base = Path(sys.argv[1])
    receipt = json.loads((base / "receipt.json").read_text())
    require(receipt["mode"] == "actual-render" and receipt["display"] != "headless",
            "A simulation-only run is not an image capture")
    require(receipt["actual_hero_hits"] > 0 and receipt["starting_hp"] > receipt["ending_hp"]
            and "1097" in receipt["phases"] and "1201" in receipt["phases"]
            and receipt["phase_1201_frames"] >= 5 and receipt["population"] == 1999,
            "No verified production-world boss combat")
    require(receipt["frames"] == 70 and receipt["fps"] == 10,
            "Expected 70 native ticks at 10 fps")
    frames = sorted((base / "frames").glob("frame-*.png"))
    require(len(frames) == receipt["frames"], "Incomplete frame sequence")
    hashes = set()
    for frame in frames:
        require(png_size(frame) == (1280, 720), "Unexpected viewport size")
        hashes.add(hashlib.sha256(frame.read_bytes()).digest())
    require(len(hashes) >= 20, "Static or repeated viewport frames")
    png = base / "boss.png"
    require(png_size(png) == (1280, 720), "Incorrect screenshot dimensions")
    pixels = subprocess.check_output(["ffmpeg", "-v", "error", "-i", str(png),
                                     "-frames:v", "1", "-f", "rawvideo", "-pix_fmt", "rgb24", "-"])
    # Native map/UI/art necessarily have real color variation; reject black,
    # uniform and near-blank dummy renderer output.
    colors = {pixels[i:i+3] for i in range(0, len(pixels) - 2, 30)}
    require(len(colors) >= 200, "Blank or near-uniform screenshot")
    gif = base / "boss.gif"
    require(0 < gif.stat().st_size <= 12 * 1024 * 1024, "Missing or oversized GIF")
    digest = subprocess.check_output(["ffmpeg", "-v", "error", "-i", str(gif),
                                      "-f", "framemd5", "-"], text=True)
    records = [line for line in digest.splitlines() if line and not line.startswith("#")]
    decoded = {line.rsplit(",", 1)[-1].strip() for line in records}
    require(len(records) == 70 and len(decoded) >= 20, "GIF frame count or motion validation failed")
    receipt.update({"png_unique_sample_colors": len(colors), "png_unique_frames": len(hashes),
                    "gif_decoded_frames": len(records), "gif_unique_frames": len(decoded)})
    (base / "receipt.json").write_text(json.dumps(receipt, ensure_ascii=False, indent=2) + "\n")
    print("CAPTURE VALIDATED:", json.dumps(receipt, ensure_ascii=False))


if __name__ == "__main__":
    main()
