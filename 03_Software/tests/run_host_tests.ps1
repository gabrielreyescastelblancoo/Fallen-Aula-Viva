$ErrorActionPreference = 'Stop'
$compiler = Get-Command g++, clang++ -ErrorAction SilentlyContinue | Select-Object -First 1
if (-not $compiler) {
  Write-Output 'No host C++ compiler was found. Install MinGW-w64 g++ or LLVM clang++ and run this script again.'
  exit 2
}
$root = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$sketch = Join-Path $root '03_Software/AulaViva'
$out = Join-Path $env:TEMP 'aulaviva_host_tests.exe'
$sources = @(
  (Join-Path $PSScriptRoot 'host/ArduinoMock.cpp'),
  (Join-Path $PSScriptRoot 'host/test_aulaviva.cpp'),
  (Join-Path $sketch 'AlertManager.cpp'),
  (Join-Path $sketch 'SimulatedSensor.cpp'),
  (Join-Path $sketch 'DisplayManager.cpp'),
  (Join-Path $sketch 'SensorManager.cpp'),
  (Join-Path $sketch 'DataLogger.cpp'),
  (Join-Path $sketch 'MeasurementStatistics.cpp'),
  (Join-Path $sketch 'AnomalyDetector.cpp'),
  (Join-Path $sketch 'Pms5003FrameParser.cpp')
)
& $compiler.Source -std=c++11 -Wall -Wextra -Werror `
  ("-I" + (Join-Path $PSScriptRoot 'host')) ("-I" + $sketch) `
  $sources -o $out
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
& $out
exit $LASTEXITCODE
