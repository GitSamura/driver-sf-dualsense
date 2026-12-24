param(
  [string]$ZigExe = 'zig.exe',
  [string]$AudioAssetsDirectory = ''
)
$ErrorActionPreference='Stop'
$p=$PSScriptRoot
$zig=(Get-Command $ZigExe -ErrorAction Stop).Source
if(!$zig){throw 'Zig not found. Use -ZigExe C:\path\to\zig.exe (tested 0.13.0).'}
New-Item -ItemType Directory -Force -Path "$p\build","$p\bin" | Out-Null
$env:ZIG_GLOBAL_CACHE_DIR="$p\build\zig-cache"
$env:ZIG_LOCAL_CACHE_DIR="$p\build\zig-local"
function Compile([string[]]$argsList){
  & $zig @argsList
  if($LASTEXITCODE -ne 0){throw "Compilation failed: $($argsList -join ' ')"}
}
function Test-Exe([string]$Name,[string[]]$Arguments=@()){
  & "$p\build\$Name.exe" @Arguments
  if($LASTEXITCODE -ne 0){throw "Test failed: $Name"}
}
$common=@('cc','-target','x86-windows-gnu','-O2','-s','-Wall','-Wextra')
Compile ($common + @('-shared',"$p\src\ds.c","$p\src\ds_audio.c","$p\src\speaker.c","$p\src\feel.c","$p\src\telemetry.c","$p\src\rtpc.c","$p\src\audioevent.c","$p\src\bridge.c","$p\src\compatibility.c","$p\src\xinput1_3.def",'-lsetupapi','-lhid','-luser32','-lole32','-luuid','-lpropsys','-lbcrypt','-o',"$p\bin\xinput1_3.dll"))
Compile ($common + @('-shared',"$p\src\di_bridge.c","$p\src\dinput8.def",'-lole32','-luuid','-o',"$p\bin\dinput8.dll"))
Compile ($common + @('-municode','-Wl,--subsystem,windows',"$p\src\settings.c",'-luser32','-lgdi32','-o',"$p\bin\DualSenseSettings.exe"))
Compile ($common + @('-Werror',"$p\src\ds.c","$p\src\probe.c",'-lsetupapi','-lhid','-o',"$p\build\DSProbe.exe"))
Compile ($common + @('-Werror',"$p\src\feel_test.c","$p\src\feel.c","$p\src\ds.c",'-lsetupapi','-lhid','-o',"$p\build\FeelTest.exe"))
Compile ($common + @('-Werror',"$p\src\vehicle_feel_test.c","$p\src\feel.c",'-o',"$p\build\VehicleFeelTest.exe"))
Compile ($common + @("$p\src\rtpc_test.c","$p\src\rtpc.c",'-o',"$p\build\RtpcTest.exe"))
Compile ($common + @('-Werror',"$p\src\engine_feel_test.c","$p\src\feel.c",'-o',"$p\build\EngineFeelTest.exe"))
Compile ($common + @('-municode',"$p\src\speaker_test.c","$p\src\speaker.c","$p\src\audioevent.c","$p\src\ds.c",'-lsetupapi','-lhid','-o',"$p\build\SpeakerTest.exe"))
Compile ($common + @("$p\src\paths_test.c",'-o',"$p\build\PathsTest.exe"))
Compile ($common + @('-Werror','-municode',"$p\src\compatibility_test.c","$p\src\compatibility.c",'-lbcrypt','-o',"$p\build\CompatibilityTest.exe"))
Test-Exe 'CompatibilityTest'
Test-Exe 'PathsTest'
Test-Exe 'DSProbe' @('--synthetic')
Test-Exe 'FeelTest'
Test-Exe 'VehicleFeelTest'
Test-Exe 'RtpcTest'
Test-Exe 'EngineFeelTest'
Test-Exe 'SpeakerTest'
if($AudioAssetsDirectory){Test-Exe 'SpeakerTest' @((Resolve-Path -LiteralPath $AudioAssetsDirectory).Path)}
$st=Start-Process -FilePath "$p\bin\DualSenseSettings.exe" -ArgumentList '--self-test' -WindowStyle Hidden -Wait -PassThru
if($st.ExitCode -ne 0){throw "Settings round-trip test failed $($st.ExitCode)"}
'Settings round-trip test PASS'
# Zig may emit import libraries alongside DLLs; they are not distributable mod files.
$sidecars=Join-Path $p 'build\debug-sidecars'
New-Item -ItemType Directory -Force -Path $sidecars | Out-Null
foreach($name in 'di_bridge.lib','dinput8.lib','ds.lib','xinput1_3.lib','dinput8.pdb','xinput1_3.pdb','DualSenseSettings.pdb'){
  $file=Join-Path $p "bin\$name"
  if(Test-Path -LiteralPath $file){Move-Item -LiteralPath $file -Destination (Join-Path $sidecars $name) -Force}
}
$hashes=[ordered]@{}
foreach($name in 'xinput1_3.dll','dinput8.dll','DualSenseSettings.exe'){$hashes[$name]=(Get-FileHash -LiteralPath "$p\bin\$name" -Algorithm SHA256).Hash}
[IO.File]::WriteAllText("$p\bin\SHA256SUMS.json",($hashes|ConvertTo-Json),[Text.Encoding]::ASCII)
$hashes
