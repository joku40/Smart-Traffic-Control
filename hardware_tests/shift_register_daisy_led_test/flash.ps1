# Flash shift_register_daisy_led_test to ESP32-S3 via Arduino CLI.
# Requires: Arduino CLI + esp32 core (esp32:esp32).
#
# Run exactly ONE of these lines in PowerShell (do not paste several lines as one line):
#   .\flash.ps1
#   .\flash.ps1 -Port COM7
# If you concatenate text (e.g. COM7cd or path.\flash.ps1), PowerShell reports parse errors.
param(
    [string]$Fqbn = "esp32:esp32:esp32s3",
    [string]$Port = ""
)

$ErrorActionPreference = "Stop"
$sketchDir = $PSScriptRoot

$arduinoCli = @(
    (Get-Command "arduino-cli" -ErrorAction SilentlyContinue | Select-Object -ExpandProperty Source),
    "C:\Program Files\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe"
) | Where-Object { $_ -and (Test-Path $_) } | Select-Object -First 1

if (-not $arduinoCli) {
    throw "arduino-cli not found. Install Arduino CLI or Arduino IDE."
}

if (-not $Port) {
    $json = & $arduinoCli board list --format json 2>$null | ConvertFrom-Json
    $first = $json.detected_ports | Where-Object { $_.port.address } | Select-Object -First 1
    if ($first) {
        $Port = $first.port.address
    }
}

if (-not $Port) {
    throw "No serial port detected. Pass -Port COMx"
}

Write-Host "Compiling sketch in $sketchDir"
& $arduinoCli compile --fqbn $Fqbn $sketchDir
if ($LASTEXITCODE -ne 0) {
    throw "compile failed"
}

Write-Host "Uploading to $Port"
& $arduinoCli upload -p $Port --fqbn $Fqbn $sketchDir
if ($LASTEXITCODE -ne 0) {
    throw "upload failed"
}

Write-Host "Done."
