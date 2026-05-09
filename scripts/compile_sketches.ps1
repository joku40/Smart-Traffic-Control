param(
    [string]$Fqbn = "esp32:esp32:esp32s3",
    [string[]]$Sketches = @("cam_node", "tof_node", "master")
)

$ErrorActionPreference = "Stop"

$repoRoot = Resolve-Path (Join-Path $PSScriptRoot "..")
$libraryPath = Join-Path $repoRoot "libraries"
$arduinoCli = Get-Command "arduino-cli" -ErrorAction SilentlyContinue

if ($null -eq $arduinoCli) {
    throw "arduino-cli was not found on PATH. Install Arduino CLI or compile the sketches from Arduino IDE."
}

foreach ($sketch in $Sketches) {
    $sketchPath = Join-Path $repoRoot $sketch
    if (-not (Test-Path $sketchPath)) {
        throw "Sketch path not found: $sketchPath"
    }
    Write-Host "Compiling $sketch with $Fqbn"
    & $arduinoCli.Source compile --fqbn $Fqbn --libraries $libraryPath $sketchPath
    if ($LASTEXITCODE -ne 0) {
        throw "Compile failed for $sketch"
    }
}

Write-Host "All sketch compile checks completed."
