# Build DEDatalogger only (no device deploy).
# Produces binary at DEDatalogger\Debug\DEDatalogger and a deploy package in deploy\output.
# Requires: Docker installed and running.
#
# Usage: .\build_only.ps1

param()

$ErrorActionPreference = "Stop"
$Root = $PSScriptRoot
$DeployOutput = Join-Path $Root "deploy\output"

$candidates = @(
    (Join-Path $Root "DEDatalogger\Debug\DEDatalogger"),
    (Join-Path $Root "Debug\DEDatalogger"),
    (Join-Path $Root "build\bin\DEDatalogger")
)

Write-Host "=== Build DEDatalogger (Docker) ===" -ForegroundColor Cyan
docker build -t de-datalogger-builder:latest $Root 2>&1 | Out-Host
if ($LASTEXITCODE -ne 0) {
    Write-Host "Docker build failed." -ForegroundColor Red
    exit 1
}

$makeCmd = @"
export PATH=/toolchain/openwrt-sdk/staging_dir/toolchain-mipsel_24kc_gcc-7.5.0_musl/bin:/usr/bin:/usr/local/bin:`$PATH
export CC=mipsel-openwrt-linux-gcc
export STAGING_DIR=/toolchain/openwrt-sdk/staging_dir
make -C /project clean 2>/dev/null; make -C /project all CFLAGS_EXTRA="-DROOT_TEST_DEPLOY -DDEDATALOGGER_MQTT_NO_SSL"
"@
Write-Host "`n=== Compiling DEDatalogger ===" -ForegroundColor Cyan
docker run --rm -v "${Root}:/project" -w /project -e STAGING_DIR=/toolchain/openwrt-sdk/staging_dir de-datalogger-builder:latest /bin/bash -c $makeCmd 2>&1 | Out-Host
if ($LASTEXITCODE -ne 0) {
    Write-Host "Make failed." -ForegroundColor Red
    exit 1
}

$BinaryPath = $null
foreach ($c in $candidates) {
    if (Test-Path $c -PathType Leaf) { $BinaryPath = $c; break }
}
if (-not $BinaryPath) {
    Write-Host "Binary not found after build." -ForegroundColor Red
    exit 1
}

Write-Host "`n=== Creating deploy package in deploy\output ===" -ForegroundColor Cyan
New-Item -ItemType Directory -Force -Path $DeployOutput | Out-Null
Copy-Item -Path $BinaryPath -Destination (Join-Path $DeployOutput "DEDatalogger") -Force
if (Test-Path (Join-Path $Root "deploy\init.d\DEDatalogger")) {
    Copy-Item -Path (Join-Path $Root "deploy\init.d\DEDatalogger") -Destination (Join-Path $DeployOutput "init.d_DEDatalogger") -Force
}
if (Test-Path (Join-Path $Root "deploy\device.conf.example")) {
    Copy-Item -Path (Join-Path $Root "deploy\device.conf.example") -Destination (Join-Path $DeployOutput "device.conf.example") -Force
}
@"
# DEDatalogger deploy package
# Copy to Omega:
#   scp DEDatalogger root@<Omega_IP>:/usr/bin/DEDatalogger
#   scp init.d_DEDatalogger root@<Omega_IP>:/etc/init.d/DEDatalogger
#   ssh root@<Omega_IP> chmod +x /usr/bin/DEDatalogger /etc/init.d/DEDatalogger
#   ssh root@<Omega_IP> /etc/init.d/DEDatalogger enable
# device.conf.example -> /etc/Datalogger/settings/device.conf
"@ | Set-Content (Join-Path $DeployOutput "README.txt") -Encoding UTF8

Write-Host "`nDone. Binary: $BinaryPath" -ForegroundColor Green
Write-Host "Deploy package: $DeployOutput" -ForegroundColor Green
Write-Host "  - DEDatalogger (binary)" -ForegroundColor Gray
Write-Host "  - init.d_DEDatalogger (autoboot script)" -ForegroundColor Gray
Write-Host "  - device.conf.example" -ForegroundColor Gray
Write-Host "  - README.txt (copy instructions)" -ForegroundColor Gray
