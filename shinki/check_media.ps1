$ErrorActionPreference="Stop"
Set-Location $PSScriptRoot/..
$em = if ($env:EMSDK) { "$env:EMSDK/upstream/emscripten" } else { Split-Path (Get-Command emcc -ErrorAction Stop).Source }
$revision = python -B -c "import runpy; print(runpy.run_path('shinki/pin.py')['PIN'][:7])"
if ($LASTEXITCODE) { throw "Unable to resolve the CoreKit revision" }
$kit = (Resolve-Path "out/sdk-$revision").Path.Replace('\','/')
New-Item -ItemType Directory -Force web-build | Out-Null
$env:PATH="$em;$em/../bin;$env:PATH"
$env:EM_LLVM_ROOT=(Resolve-Path "$em/../bin").Path
$env:EM_CACHE=(Resolve-Path web-build/private-cache).Path
$env:EM_FROZEN_CACHE='1'
$env:EMCC_CORES=2
$env:BINARYEN_CORES=2
$lock=[IO.File]::Open((Join-Path $PWD "web-build/build.lock"),"OpenOrCreate","ReadWrite","None")
try {
 $sdk="$kit/Source/SDK/shinki-emu-browser"
 em++ -std=c++17 -fexceptions -pthread -Isrc/onsyuri_libretro "-I$kit/Source/FamilyApi/shinki-emu-abi/include" "-I$sdk" shinki/movie_check.cpp "$sdk/movie.cpp" --no-entry -sMODULARIZE=1 -sEXPORT_ES6=1 -sPTHREAD_POOL_SIZE=0 -sEXPORT_NAME=createProbe -sALLOW_MEMORY_GROWTH=1 -o web-build/media-probe.mjs
 if($LASTEXITCODE){exit 1}
 ffmpeg -loglevel error -y -f lavfi -i "color=c=red:size=160x90:rate=24:duration=1" -f lavfi -i "sine=frequency=440:sample_rate=48000:duration=1" -c:v libx264 -pix_fmt yuv420p -bf 3 -threads 1 -c:a aac -ac 2 web-build/tone.mp4
 if($LASTEXITCODE){exit 1}
 ffmpeg -loglevel error -y -i web-build/tone.mp4 -an -c:v copy web-build/silent.mp4
 if($LASTEXITCODE){exit 1}
 ffmpeg -loglevel error -y -i web-build/tone.mp4 -c:v copy -ar 44100 -ac 1 -c:a aac -threads 1 web-build/tone441.mp4
 if($LASTEXITCODE){exit 1}
} finally { $lock.Dispose() }
