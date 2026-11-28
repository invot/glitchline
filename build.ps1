param(
    [ValidateSet('all','configure','tests','smoke','package')][string]$Target='all',
    [int]$Jobs=4,
    [string]$JuceDir='',
    [string]$IsccPath='',
    [ValidateSet('Auto','MSVC','MinGW')][string]$Toolchain='Auto'
)
$ErrorActionPreference='Stop'
$taskRoot=$PSScriptRoot
$buildPath=Join-Path $taskRoot 'build'
$dist=Join-Path $taskRoot 'dist'
function Check-Exit([string]$step) { if($LASTEXITCODE -ne 0) { throw "$step failed ($LASTEXITCODE)" } }
if(-not $JuceDir) {
    $candidates=@((Join-Path $taskRoot '.tools/JUCE'),(Join-Path $taskRoot '../SightLine/.tools/JUCE-8.0.6'),(Join-Path $taskRoot '../humline/.tools/JUCE-8.0.6'))
    $JuceDir=$candidates | Where-Object { Test-Path (Join-Path $_ 'CMakeLists.txt') } | Select-Object -First 1
}
if(-not $JuceDir) {
    $JuceDir=Join-Path $taskRoot '.tools/JUCE'
    New-Item -ItemType Directory -Force (Split-Path $JuceDir) | Out-Null
    & git clone --depth 1 --branch 8.0.6 https://github.com/juce-framework/JUCE.git $JuceDir
    Check-Exit 'JUCE download'
}
$JuceDir=(Resolve-Path $JuceDir).Path
$toolRoot=Join-Path $taskRoot '../SightLine/.tools'
$cmake=Join-Path $toolRoot 'cmake-3.31.6-windows-x86_64/bin/cmake.exe'
if(-not (Test-Path $cmake)) { $cmake=(Get-Command cmake -ErrorAction SilentlyContinue).Source }
if(-not (Test-Path $cmake)) { throw 'Install CMake 3.22 or newer.' }
$mingw=Join-Path $toolRoot 'mingw64/bin'
if($Toolchain -eq 'Auto') {
    if(Test-Path "$mingw/c++.exe") { $Toolchain='MinGW' } else { $Toolchain='MSVC' }
}
if($Target -ne 'package') {
    $configure=@('-S',$taskRoot,'-B',$buildPath,"-DGLITCHLINE_JUCE_DIR=$JuceDir",'-DCMAKE_BUILD_TYPE=Release')
    if($Toolchain -eq 'MinGW') {
        if(-not (Test-Path "$mingw/c++.exe")) { throw 'Sibling MinGW toolchain missing. Use MSVC, or edit the tool path.' }
        $mingw=$mingw.Replace('\','/')
        $env:PATH="$mingw;$(Split-Path $cmake);$env:PATH"
        $env:SIGHTLINE_MANIFEST_RC=(Join-Path $taskRoot 'Source/platform/win_manifest.rc').Replace('\','/')
        $flags='-include utility -include cstring -include cstdint -include cstdio -include '+(Join-Path $taskRoot 'Source/platform/mingw_uia_shim.h').Replace('\','/')+' -static'
        $env:CXXFLAGS=$flags
        $configure+=@('-G','MinGW Makefiles',"-DCMAKE_C_COMPILER=$mingw/gcc.exe","-DCMAKE_CXX_COMPILER=$mingw/c++.exe","-DCMAKE_RC_COMPILER=$mingw/windres.exe","-DCMAKE_MAKE_PROGRAM=$mingw/mingw32-make.exe","-DCMAKE_CXX_FLAGS=$flags")
    } else { $configure+=@('-G','Visual Studio 17 2022','-A','x64') }
    & $cmake @configure
    Check-Exit 'Configure'
    if($Target -eq 'configure') { exit 0 }
    [string[]]$targets=@(switch($Target){ 'tests' {'GlitchlineTests'} 'smoke' {'GlitchlineSmoke'} default {'GlitchlineTests';'GlitchlineSmoke';'GlitchlineVST3Check';'Glitchline_VST3';'Glitchline_Standalone'} })
    & $cmake --build $buildPath --config Release --parallel $Jobs --target $targets
    Check-Exit 'Build'
    $exeDir=if($Toolchain -eq 'MSVC'){Join-Path $buildPath 'Release'}else{$buildPath}
    if($Target -eq 'tests' -or $Target -eq 'all') { & (Join-Path $exeDir 'GlitchlineTests.exe'); Check-Exit 'DSP tests' }
    if($Target -eq 'smoke' -or $Target -eq 'all') { & (Join-Path $exeDir 'GlitchlineSmoke.exe') --snapshot (Join-Path $taskRoot 'docs/screenshots/glitchline.png'); Check-Exit 'Plugin smoke checks' }
    if($Target -eq 'all') { & (Join-Path $exeDir 'GlitchlineVST3Check.exe') (Join-Path $buildPath 'Glitchline_artefacts/Release/VST3/glitchline.vst3/Contents/x86_64-win/glitchline.vst3'); Check-Exit 'VST3 binary checks' }
    if($Target -in @('tests','smoke')) { exit 0 }
}
New-Item -ItemType Directory -Force $dist | Out-Null
$artefacts=Join-Path $buildPath 'Glitchline_artefacts/Release'
$vst=Join-Path $artefacts 'VST3/glitchline.vst3'
$app=Join-Path $artefacts 'Standalone/glitchline.exe'
if(-not (Test-Path $app) -or -not (Test-Path $vst)) { throw 'Build VST3 and standalone before packaging.' }
$stage=Join-Path $dist 'glitchline.vst3'
if(Test-Path $stage) {
    $resolved=(Resolve-Path $stage).Path
    if($resolved -ne (Join-Path $taskRoot 'dist/glitchline.vst3')) { throw 'Unexpected staging path.' }
    Remove-Item -LiteralPath $resolved -Recurse -Force
}
Copy-Item -LiteralPath $vst -Destination $dist -Recurse
Copy-Item -LiteralPath $app -Destination $dist -Force
Copy-Item -LiteralPath (Join-Path $taskRoot 'docs/QUICKSTART.txt') -Destination $dist -Force
$zip=Join-Path $dist 'glitchline-1.0.0-vst3-windows-x64.zip'
Compress-Archive -LiteralPath $stage -DestinationPath $zip -Force
if(-not $IsccPath) {
    $inno=@((Join-Path $taskRoot '.tools/InnoSetup/ISCC.exe'),(Join-Path $taskRoot '.tools/InnoSetup/{app}/ISCC.exe'),'C:/Program Files (x86)/Inno Setup 6/ISCC.exe','C:/Program Files/Inno Setup 6/ISCC.exe',"$env:LOCALAPPDATA/Programs/Inno Setup 6/ISCC.exe")
    $IsccPath=$inno | Where-Object { Test-Path $_ } | Select-Object -First 1
}
if(-not $IsccPath) { throw "VST3 and app are in $dist. Install Inno Setup 6 or pass -IsccPath to also build the installer." }
& $IsccPath (Join-Path $taskRoot 'installer/glitchline.iss')
Check-Exit 'Installer compiler'
& (Join-Path $taskRoot 'Tools/package_source.ps1') -JuceDir $JuceDir
Get-ChildItem $dist -File | Where-Object Extension -in @('.exe','.zip') | ForEach-Object { '{0}  {1}' -f (Get-FileHash $_.FullName -Algorithm SHA256).Hash.ToLowerInvariant(),$_.Name } | Set-Content (Join-Path $dist 'SHA256SUMS.txt') -Encoding ascii
Write-Host "Downloads ready: $dist"
