param([Parameter(Mandatory=$true)][string]$JuceDir)
$ErrorActionPreference='Stop'
$taskRoot=Split-Path $PSScriptRoot
Add-Type -AssemblyName System.IO.Compression
Add-Type -AssemblyName System.IO.Compression.FileSystem
$zipPath=Join-Path $taskRoot 'dist/glitchline-1.0.0-source.zip'
if(Test-Path -LiteralPath $zipPath) { Remove-Item -LiteralPath $zipPath -Force }
$zip=[System.IO.Compression.ZipFile]::Open($zipPath,[System.IO.Compression.ZipArchiveMode]::Create)
function Add-SourceFile([string]$file,[string]$entry) {
    [System.IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip,$file,$entry.Replace('\','/'),[System.IO.Compression.CompressionLevel]::Optimal) | Out-Null
}
try {
    foreach($folder in @('Source','Tests','Tools','Assets','installer','docs','.github')) {
        $root=Join-Path $taskRoot $folder
        Get-ChildItem -LiteralPath $root -Recurse -File | ForEach-Object { Add-SourceFile $_.FullName $_.FullName.Substring($taskRoot.Length+1) }
    }
    foreach($name in @('CMakeLists.txt','build.ps1','build-macos.sh','README.md','LICENSE','THIRD_PARTY.txt','.gitignore')) { Add-SourceFile (Join-Path $taskRoot $name) $name }
    $depRoot=(Resolve-Path -LiteralPath $JuceDir).Path
    Get-ChildItem -LiteralPath $depRoot -Recurse -File | Where-Object { $_.FullName -notmatch '[\\/]\.git[\\/]' } | ForEach-Object {
        Add-SourceFile $_.FullName ('Dependencies/JUCE/'+$_.FullName.Substring($depRoot.Length+1))
    }
} finally { $zip.Dispose() }
Write-Host "Matching source: $zipPath"
