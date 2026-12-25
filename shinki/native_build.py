"""Compile the pinned upstream code without CMake modifying the submodule checkouts."""
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
KIT = Path(os.environ["SHINKI_COREKIT_ROOT"]).resolve()
OUT = Path(os.environ["OUT_DIR"]).resolve()
TARGET = os.environ["TARGET"]
WINDOWS = TARGET == "x86_64-pc-windows-msvc"
NAME = "shinki_emu_onscripter_yuri"
DLL = NAME + (".dll" if WINDOWS else ".so")


def run(*cmd):
    subprocess.run(cmd, check=True, stdout=sys.stderr)


def notice(path):
    source = ROOT / path
    if not source.is_file():
        raise FileNotFoundError(source)
    dest = path.removeprefix("src/onsyuri_libretro/deps/").removeprefix("shinki/licenses/")
    return {"source": str(source), "dest": "licenses/" + dest}


def build():
    if TARGET not in ("x86_64-pc-windows-msvc", "x86_64-unknown-linux-gnu"):
        raise ValueError(TARGET)
    # The libretro CMake config overwrites SDL headers and creates bz_version.h.
    # Copy into a short, isolated build tree (avoids MAX_PATH on MinGW).
    work = ROOT / "out" / ("ci-win" if WINDOWS else "ci-linux")
    scratch = work / "source"
    if scratch.resolve() != scratch or work.parent.resolve() != ROOT / "out":
        raise ValueError("unexpected scratch location")
    if scratch.exists():
        shutil.rmtree(scratch)
    for name in ("src/onsyuri", "src/onsyuri_libretro", "shinki"):
        shutil.copytree(ROOT / name, scratch / name, ignore=shutil.ignore_patterns(".git", "node_modules", "__pycache__"))
    binary = work / "build"
    flags = ["-DCMAKE_C_COMPILER=gcc", "-DCMAKE_CXX_COMPILER=g++"] if WINDOWS else []
    run("cmake", "-G", "Ninja", "-S", scratch / "src/onsyuri_libretro", "-B", binary,
        "-DSHINKI_KIT=" + KIT.as_posix(), "-DCMAKE_BUILD_TYPE=Release",
        "-DCMAKE_POLICY_VERSION_MINIMUM=3.5", *flags)
    run("cmake", "--build", binary, "--parallel", os.environ.get("CMAKE_BUILD_PARALLEL_LEVEL", "3"),
        "--target", NAME)
    library = OUT / "native" / DLL
    library.parent.mkdir(exist_ok=True)
    shutil.copyfile(binary / DLL, library)
    licenses = [notice("LICENSE"), notice("shinki/MODIFICATIONS.md")]
    licenses.extend(notice("shinki/licenses/" + name) for name in
                    ("LICENSE-GPL-3.0", "LICENSE-APACHE", "LICENSE-MIT", "SOURCES.md"))
    licenses.extend(notice("src/onsyuri_libretro/deps/" + name) for name in
                    ("SDL/LICENSE.txt", "SDL_ttf/LICENSE.txt", "SDL_image/LICENSE.txt",
                     "SDL_mixer/LICENSE.txt", "SDL_ttf/external/freetype/docs/FTL.TXT",
                     "bzip2/COPYING", "lua/lua.h"))
    report = dict(plugin_id="onscripter-yuri", target=TARGET, artifact_kind="native-shared",
                  native_library=str(library), resources=[], licenses=licenses)
    (OUT / "core-build.json").write_text(json.dumps(report), encoding="utf-8")


if __name__ == "__main__":
    build()
