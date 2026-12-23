# ONScripter Yuri for ShinkiEMU

Independent producer for the onscripter family. This source distribution
contains the real ONScripter Yuri engine, its libretro backend, and the
ShinkiEMU adaptation. It is a candidate, with no game compatibility claim.

Upstream is https://github.com/YuriSizuku/OnscripterYuri at
c8d053c1af1e80900974ee184d645b1bdf03bc74. The source-only baseline omits
screenshots, theme artwork, app packages, unused launchers and CI files.
See LICENSE, src/onsyuri/COPYING and individual file notices. The engine
is GPL v2, with GPL v2 or later terms in individual ONScripter files.
All gitlinks retain upstream revision pins. Changes are documented in
shinki/MODIFICATIONS.md. The supported build here requires SHINKI_KIT.

## Build

Use a dedicated checkout. Run from its root.

```sh
git submodule update --init --depth 1
git -C src/onsyuri_libretro/deps/SDL_ttf submodule update --init --depth 1 external/freetype
cmake -G Ninja -S src/onsyuri_libretro -B out -DSHINKI_KIT=/absolute/path/to/CoreKit -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build out -j2 --target shinki_emu_onscripter_yuri
python shinki/assemble.py /absolute/path/to/CoreKit native
```

Use MinGW-w64 for native Windows. CoreKit revision
c727bf162d479431254d859184dfad5d27778a6a is the reference checkout.
For Web, use Emscripten 6.0.6 with pthread support, a private EM_CACHE,
and the tagged Manager 0.7.0 package writer. See shinki/web.ps1 for
the reference machine paths, toolchain, locking and assembly commands.
Edit paths for another machine. The result needs a cross-origin-isolated
Manager Worker. Run shinki/check_web.py with the Manager repository path.
No game, platform runtime, font, key, or release artifact is bundled.
