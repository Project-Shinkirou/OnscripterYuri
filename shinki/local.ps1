$ErrorActionPreference="Stop"
Set-Location $PSScriptRoot/..
$lock=[IO.File]::Open("D:\Workspace\shinki-new-build.lock","OpenOrCreate","ReadWrite","None")
try {
 $kit=(Resolve-Path out/sdk-323749b).Path.Replace('\','/')
 cmake -G Ninja -S src/onsyuri_libretro -B out "-DSHINKI_KIT=$kit" -DCMAKE_BUILD_TYPE=Debug "-DCMAKE_POLICY_VERSION_MINIMUM=3.5" *> config.log
 if ($LASTEXITCODE) { Get-Content config.log -Tail 16; exit 1 }
 cmake --build out -j2 --target shinki_emu_onscripter_yuri -- -k 0 *> build.log
 $result=$LASTEXITCODE
 Get-Content build.log -Tail 10
 if ($result) {exit $result}
 python shinki/assemble.py $kit native
 if ($LASTEXITCODE) {exit 1}
} finally { $lock.Dispose() }
