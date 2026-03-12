# Build DEDatalogger with Docker and deploy to Omega.
# Usage: .\docker_build_and_deploy.ps1 -OmegaIP "192.168.1.100"
#        .\docker_build_and_deploy.ps1 -OmegaIP "192.168.1.100" -DeployOnly   (skip Docker build, deploy existing binary)
# Requires: Docker running (unless -DeployOnly), ssh/scp in PATH

param(
    [Parameter(Mandatory=$true)]
    [string]$OmegaIP,
    [switch]$DeployOnly
)

$ErrorActionPreference = "Stop"
$Root = $PSScriptRoot
$TestDir = "/root/DEDatalogger_test"

# Same binary search as deploy_to_omega.ps1
$candidates = @(
    (Join-Path $Root "DEDatalogger\Debug\DEDatalogger"),
    (Join-Path $Root "Debug\DEDatalogger"),
    (Join-Path $Root "build\bin\DEDatalogger")
)

$BinaryPath = $null
foreach ($c in $candidates) {
    if (Test-Path $c -PathType Leaf) {
        $BinaryPath = $c
        break
    }
}

if (-not $DeployOnly) {
    Write-Host "=== Building Docker image (if needed) ===" -ForegroundColor Cyan
    docker build -t de-datalogger-builder:latest $Root 2>&1 | Out-Host
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

    Write-Host "`n=== Building DEDatalogger in Docker ===" -ForegroundColor Cyan
    $makeCmd = @"
export PATH=/toolchain/openwrt-sdk/staging_dir/toolchain-mipsel_24kc_gcc-7.5.0_musl/bin:/usr/bin:/usr/local/bin:`$PATH
export CC=mipsel-openwrt-linux-gcc
export STAGING_DIR=/toolchain/openwrt-sdk/staging_dir
export CFLAGS_EXTRA=-DROOT_TEST_DEPLOY -DDEDATALOGGER_MQTT_NO_SSL
make clean
make all CFLAGS_EXTRA="-DROOT_TEST_DEPLOY -DDEDATALOGGER_MQTT_NO_SSL"
"@
    docker run --rm -v "${Root}:/project" -w /project -e STAGING_DIR=/toolchain/openwrt-sdk/staging_dir -e CFLAGS_EXTRA=-DROOT_TEST_DEPLOY de-datalogger-builder:latest /bin/bash -c $makeCmd 2>&1 | Out-Host

    # Re-check for binary after build
    $BinaryPath = $null
    foreach ($c in $candidates) {
        if (Test-Path $c -PathType Leaf) {
            $BinaryPath = $c
            break
        }
    }
}

if (-not $BinaryPath) {
    Write-Host "`nNo DEDatalogger binary found. Docker link step needs libmodbus and paho-mqtt (use Eclipse to build)." -ForegroundColor Yellow
    Write-Host "Build in Eclipse with ROOT_TEST_DEPLOY, then run:" -ForegroundColor Yellow
    Write-Host "  .\docker_build_and_deploy.ps1 -OmegaIP `"$OmegaIP`" -DeployOnly" -ForegroundColor White
    Write-Host "  or: .\deploy\deploy_to_omega.ps1 -OmegaIP `"$OmegaIP`"" -ForegroundColor White
    exit 1
}

Write-Host "`nUsing binary: $BinaryPath" -ForegroundColor Cyan
Write-Host "=== Stopping DEDatalogger on Omega and preparing $TestDir ===" -ForegroundColor Cyan
ssh "root@$OmegaIP" "mkdir -p $TestDir/pending_data; /etc/init.d/DEDatalogger stop 2>/dev/null; killall DEDatalogger 2>/dev/null; true"
if ($LASTEXITCODE -ne 0) { Write-Host "SSH warning (device reachable?)" -ForegroundColor Yellow }

Write-Host "`n=== Copying binary to Omega ===" -ForegroundColor Cyan
scp $BinaryPath "root@${OmegaIP}:${TestDir}/DEDatalogger"
if ($LASTEXITCODE -ne 0) { Write-Host "SCP failed." -ForegroundColor Red; exit 1 }

Write-Host "=== Making executable ===" -ForegroundColor Cyan
ssh "root@$OmegaIP" "chmod +x $TestDir/DEDatalogger"

Write-Host "`nDone. On Omega run: $TestDir/DEDatalogger" -ForegroundColor Green
Write-Host "To restart the normal service: ssh root@$OmegaIP '/etc/init.d/DEDatalogger start'" -ForegroundColor Gray
