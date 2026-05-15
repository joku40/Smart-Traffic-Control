# Flash tof_mux_serial_test to ESP32-S3 (TOF node board).
param(
    [string]$Fqbn = "esp32:esp32:esp32s3",
    [string]$Port = ""
)

$ErrorActionPreference = "Stop"
$sketchDir = $PSScriptRoot
$repoRoot = Resolve-Path (Join-Path $PSScriptRoot "..\..")
$libraryPath = Join-Path $repoRoot "libraries"

$arduinoCli = @(
    (Get-Command "arduino-cli" -ErrorAction SilentlyContinue | Select-Object -ExpandProperty Source),
    "C:\Program Files\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe"
) | Where-Object { $_ -and (Test-Path $_) } | Select-Object -First 1

if (-not $arduinoCli) { throw "arduino-cli not found" }

Write-Host "Requires: arduino-cli lib install Adafruit_VL53L0X"

if (-not $Port) {
    $json = & $arduinoCli board list --format json 2>$null | ConvertFrom-Json
    $first = $json.detected_ports | Where-Object { $_.port.address } | Select-Object -First 1
    if ($first) { $Port = $first.port.address }
}
if (-not $Port) { throw "Pass -Port COMx" }

Write-Host "Compiling $sketchDir"
& $arduinoCli compile --fqbn $Fqbn --libraries $libraryPath $sketchDir
if ($LASTEXITCODE -ne 0) { throw "compile failed" }

Write-Host "Uploading to $Port"
& $arduinoCli upload -p $Port --fqbn $Fqbn $sketchDir
if ($LASTEXITCODE -ne 0) { throw "upload failed" }
Write-Host "Done."
