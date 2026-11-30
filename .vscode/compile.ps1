# arduino-cli requires the sketch folder to have the same name as the .ino.
# This repo keeps sketch.ino at the root, so the script compiles a copy and
# rewrites diagnostics back to that file. sketch.yaml must sit in that folder:
# default_profile makes compile use the pinned board, core, and libraries.
$ErrorActionPreference = 'Continue'
if (Get-Variable -Name PSNativeCommandUseErrorActionPreference -Scope Global -ErrorAction SilentlyContinue) {
    $PSNativeCommandUseErrorActionPreference = $false
}

$workspace = Split-Path -Parent $PSScriptRoot
$sketchFile = Join-Path $workspace 'sketch.ino'
$projectFile = Join-Path $workspace 'sketch.yaml'
if (-not (Test-Path -LiteralPath $sketchFile)) {
    Write-Output "No se encontró $sketchFile"
    exit 1
}
if (-not (Test-Path -LiteralPath $projectFile)) {
    Write-Output "No se encontró $projectFile"
    exit 1
}
if (-not (Get-Command arduino-cli -ErrorAction SilentlyContinue)) {
    Write-Output 'No se encontró arduino-cli en PATH.'
    exit 1
}

# $env:TEMP is often an 8.3 path. The compiler prints the long path, so build
# the copy from the user profile or the rewrite will not match sketch.ino.
$sketchDir = Join-Path $env:USERPROFILE 'AppData\Local\Temp\arduino-tp-final\sketch'
$buildDir = Join-Path $workspace 'build'
New-Item -ItemType Directory -Force -Path $sketchDir | Out-Null
if (Test-Path -LiteralPath $buildDir) {
    Get-ChildItem -LiteralPath $buildDir -Force | Remove-Item -Recurse -Force
}
New-Item -ItemType Directory -Force -Path $buildDir | Out-Null
Copy-Item -LiteralPath $sketchFile -Destination (Join-Path $sketchDir 'sketch.ino') -Force
Copy-Item -LiteralPath $projectFile -Destination (Join-Path $sketchDir 'sketch.yaml') -Force

$output = & arduino-cli compile `
    --warnings default `
    --output-dir $buildDir `
    $sketchDir 2>&1
$code = $LASTEXITCODE
if ($null -eq $code) { $code = 1 }

$shortSketchDir = Join-Path $env:TEMP 'arduino-tp-final\sketch'
foreach ($line in @($output)) {
    $text = if ($line -is [System.Management.Automation.ErrorRecord]) { $line.ToString() } else { [string]$line }
    $text = $text -replace [regex]::Escape($sketchDir), $workspace
    if ($shortSketchDir -ne $sketchDir) {
        $text = $text -replace [regex]::Escape($shortSketchDir), $workspace
    }
    Write-Output $text
}

exit $code
