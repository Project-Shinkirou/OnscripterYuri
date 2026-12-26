"""CoreKit read-only native candidate entry point."""
import argparse
import json
import os
from pathlib import Path
import subprocess
import shutil
import tempfile
import sys

ROOT = Path(__file__).resolve().parents[1]
KIT = Path(os.getenv("SHINKI_COREKIT_ROOT", ROOT.parent / "corekit")).resolve()
PIN = "957a1ad00ed95ec90d1d573d9f22734d94281b01"
TARGETS = {"win32": "x86_64-pc-windows-msvc", "linux": "x86_64-unknown-linux-gnu"}


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--target", required=True, choices=[*TARGETS.values(), "wasm32-unknown-emscripten"])
    parser.add_argument("--mode", required=True, choices=["standalone"])
    parser.add_argument("--out", required=True, type=Path)
    args = parser.parse_args()
    web = args.target == "wasm32-unknown-emscripten"
    if not web and TARGETS.get(sys.platform) != args.target:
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
    if web:
        # Configure in a copy because upstream SDL and bzip2 generate source headers.
        manager = Path(os.environ["SHINKI_WEB_MANAGER"]).resolve()
        with tempfile.TemporaryDirectory(dir=args.out) as temp:
            scratch = Path(temp).resolve()
            for name in ("src/onsyuri", "src/onsyuri_libretro", "shinki"):
                shutil.copytree(ROOT / name, scratch / name,
                    ignore=shutil.ignore_patterns(".git", "node_modules", "__pycache__"))
            binary = scratch / "build"
            subprocess.run(["emcmake", "cmake", "-G", "Ninja", "-S", scratch / "src/onsyuri_libretro",
                            "-B", binary, "-DCMAKE_TRY_COMPILE_TARGET_TYPE=STATIC_LIBRARY",
                            "-DSHINKI_KIT=" + KIT.as_posix(), "-DCMAKE_POLICY_VERSION_MINIMUM=3.5"], check=True)
            subprocess.run(["cmake", "--build", binary, "--parallel", "2", "--target",
                            "shinki_emu_onscripter_yuri"], check=True)
            subprocess.run([sys.executable, "-B", "shinki/assemble.py", KIT, "web", manager, binary], check=True)
            shutil.copyfile(ROOT / "out/v2/onscripter-yuri-web.zip", args.out / "core.zip")
        return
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
