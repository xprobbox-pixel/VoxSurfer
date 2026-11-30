param(
    [string]$BuildDir = (Join-Path $PSScriptRoot '..\build'),
    [string]$Version = '0.1.0',
    [string]$OutputDir = (Join-Path $PSScriptRoot '..\dist'),
    [string]$IsccPath = ''
)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$BuildDir = (Resolve-Path $BuildDir).Path
$artefacts = Join-Path $BuildDir 'VoxSurfer_artefacts\Release'
foreach ($relative in @('VST3\VoxSurfer.vst3', 'Standalone\VoxSurfer.exe')) {
    if (-not (Test-Path (Join-Path $artefacts $relative))) {
        throw "Missing Release output: $(Join-Path $artefacts $relative)"
    }
}
if (-not $IsccPath) {
    $compiler = Get-Command ISCC.exe -ErrorAction SilentlyContinue
    if ($compiler) { $IsccPath = $compiler.Source }
    else { $IsccPath = Join-Path ${env:ProgramFiles(x86)} 'Inno Setup 6\ISCC.exe' }
}
if (-not (Test-Path $IsccPath)) { throw 'Install Inno Setup 6, or pass -IsccPath to its ISCC.exe.' }
New-Item -ItemType Directory -Force -Path $OutputDir | Out-Null
$OutputDir = (Resolve-Path $OutputDir).Path
& $IsccPath "/DAppVersion=$Version" "/DArtefactsDir=$artefacts" "/DInstallerOutputDir=$OutputDir" `
    (Join-Path $root 'packaging\windows\VoxSurfer.iss')
if ($LASTEXITCODE -ne 0) { throw "Inno Setup failed with exit code $LASTEXITCODE" }
Write-Output "Created: $(Join-Path $OutputDir "VoxSurfer-$Version-Windows-x64-Setup.exe")"
