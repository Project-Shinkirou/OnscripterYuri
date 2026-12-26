# Dependency sources

CoreKit b521f323d8ae3d6fedbe38d842fab1955886271f
https://github.com/Project-Shinkirou/ShinkiEMU-CoreKit/tree/b521f323d8ae3d6fedbe38d842fab1955886271f
SDK GPL-3.0-only. ABI Apache-2.0. Original MIT notice retained.

Mediabunny 1.66.8, MPL-2.0, unmodified JS library bundled by esbuild.
Original TypeScript source is included in the src directory of the pinned archive.
https://registry.npmjs.org/mediabunny/-/mediabunny-1.66.8.tgz
SHA512 /1FZuI/nWLOxvDSNTyTh5dYaVenQvAzfBm3c+jkVCiaPeuR1rSoEKS5plM8l8cJxp2TLD3BhNNtYVp4lHkh4Og==
https://github.com/Vanilagy/mediabunny

Preserve these notices and provide complete corresponding sources with
distribution. Upstream ONScripter notices and the libretro dependency pins
are in the producer repository. No third-party media is included.

## Reproducing the release

Use the adapter commit linked by the GitHub release, including all six gitlinks.
Initialize the external/freetype gitlink under SDL_ttf at the recorded revision.
The exact build commands and dependency revisions are in the adapter workflow,
`.shinki/core-ci.py`, `shinki/native_build.py`, and `shinki/assemble.py`.
The Web media adapter is built by `shinki/bundle.mjs` from the original
CoreKit movie source noted above and the unmodified npm archive. The tagged
source includes the adapter, engine and build scripts. The common bridge and
ABI headers come from the CoreKit revision pinned in the adapter workflow.
