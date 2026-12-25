"""CoreKit read-only native candidate entry point."""
import argparse
import json
import os
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
KIT = Path(os.getenv("SHINKI_COREKIT_ROOT", ROOT.parent / "corekit")).resolve()
PIN = "75a344142dff795d7978b09b820eb8bed7922f78"
TARGETS = {"win32": "x86_64-pc-windows-msvc", "linux": "x86_64-unknown-linux-gnu"}


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--target", required=True, choices=TARGETS.values())
    parser.add_argument("--mode", required=True, choices=["standalone"])
    parser.add_argument("--out", required=True, type=Path)
    args = parser.parse_args()
    if TARGETS.get(sys.platform) != args.target:
        parser.error("the query test requires a matching native x64 runner")
    os.chdir(ROOT)
    pin = subprocess.check_output(["git", "-C", KIT, "rev-parse", "HEAD"], text=True).strip()
    if pin != PIN:
        parser.error("unexpected CoreKit checkout")
    sdl_ttf = ROOT / "src/onsyuri_libretro/deps/SDL_ttf"
    subprocess.run(["git", "-C", sdl_ttf, "submodule", "update", "--init", "--depth", "1",
                    "--", "external/freetype"], check=True)
    for directory, paths in [(ROOT, []), (sdl_ttf, ["external/freetype"])]:
        lines = subprocess.check_output(["git", "-C", directory, "submodule", "status", *paths],
                                        text=True).splitlines()
        if len(lines) != (1 if paths else 6) or not all(line.startswith(" ") for line in lines):
            parser.error("initialize the exact tracked engine submodules first")
    args.out.mkdir(parents=True, exist_ok=True)
    messages = args.out / "cargo.jsonl"
    with messages.open("wb") as stream:
        subprocess.run(["cargo", "build", "--locked", "--release", "--lib", "--target", args.target,
                        "--message-format=json-render-diagnostics"], check=True, stdout=stream,
                       env=dict(os.environ, SHINKI_PYTHON=sys.executable, SHINKI_COREKIT_ROOT=str(KIT)))
    records = [json.loads(line) for line in messages.read_bytes().splitlines()]
    build, = [Path(row["out_dir"]) for row in records if row["reason"] == "build-script-executed"]
    report = json.loads((build / "core-build.json").read_bytes())
    if report["target"] != args.target or report["plugin_id"] != "onscripter-yuri":
        parser.error("wrong target or producer")
    subprocess.run([sys.executable, "-B", "shinki/check.py", report["native_library"]], check=True)


if __name__ == "__main__":
    main()
