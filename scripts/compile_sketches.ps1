param(
    [string]$Fqbn = "esp32:esp32:esp32s3",
    [string[]]$Sketches = @("cam_node", "tof_node", "master", "tests/esp_now_dummy_cam")
)

$ErrorActionPreference = "Stop"

$repoRoot = Resolve-Path (Join-Path $PSScriptRoot "..")
$libraryPath = Join-Path $repoRoot "libraries"
$arduinoCli = Get-Command "arduino-cli" -ErrorAction SilentlyContinue
$fallbackArduinoCli = "C:\Users\felix\AppData\Local\Programs\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe"

if ($null -eq $arduinoCli) {
    if (Test-Path $fallbackArduinoCli) {
        $arduinoCli = @{
            Source = $fallbackArduinoCli
        }
    } else {
        throw "arduino-cli was not found on PATH and no Arduino IDE bundled CLI was detected."
    }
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
