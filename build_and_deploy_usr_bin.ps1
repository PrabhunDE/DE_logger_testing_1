# Build DEDatalogger with Docker and deploy to Omega at /usr/bin/
# Usage: .\build_and_deploy_usr_bin.ps1 -OmegaIP "192.168.1.100"
#        .\build_and_deploy_usr_bin.ps1   (uses omega_host.txt or 192.168.10.10)
# Requires: Docker running (for build), ssh/scp in PATH

param(
    [string]$OmegaIP = "",
    [switch]$DeployOnly
)

$ErrorActionPreference = "Stop"
$Root = $PSScriptRoot
$DestPath = "/usr/bin/DEDatalogger"
$InitScriptDest = "/etc/init.d/DEDatalogger"
$InitScript = Join-Path $Root "deploy\init.d\DEDatalogger"

# Resolve Omega IP
if ([string]::IsNullOrWhiteSpace($OmegaIP)) {
    $hostFile = Join-Path $Root "deploy\omega_host.txt"
    if (Test-Path $hostFile) {
        $OmegaIP = (Get-Content $hostFile -First 1).Trim()
        if ($OmegaIP -match "^#") { $OmegaIP = "" }
    }
    if ([string]::IsNullOrWhiteSpace($OmegaIP)) { $OmegaIP = "192.168.10.10" }
}

$candidates = @(
    (Join-Path $Root "DEDatalogger\Debug\DEDatalogger"),
    (Join-Path $Root "Debug\DEDatalogger"),
    (Join-Path $Root "build\bin\DEDatalogger")
)

$BinaryPath = $null
foreach ($c in $candidates) {
    if (Test-Path $c -PathType Leaf) { $BinaryPath = $c; break }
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
export CFLAGS_EXTRA=-DROOT_TEST_DEPLOY
make clean
make all CFLAGS_EXTRA="-DROOT_TEST_DEPLOY"
"@
    docker run --rm -v "${Root}:/project" -w /project -e STAGING_DIR=/toolchain/openwrt-sdk/staging_dir de-datalogger-builder:latest /bin/bash -c $makeCmd 2>&1 | Out-Host

    $BinaryPath = $null
    foreach ($c in $candidates) {
        if (Test-Path $c -PathType Leaf) { $BinaryPath = $c; break }
    }
}

if (-not $BinaryPath) {
    Write-Host "`nNo DEDatalogger binary found. Build in Eclipse or fix Docker link step." -ForegroundColor Yellow
    Write-Host "Deploy only (existing binary): .\build_and_deploy_usr_bin.ps1 -OmegaIP `"$OmegaIP`" -DeployOnly" -ForegroundColor White
    exit 1
}

# SSH options for older OpenWrt/Omega that only offer ssh-rsa (avoid "no matching host key type" errors)
# Added UserKnownHostsFile=/dev/null and StrictHostKeyChecking=no to handle changed host keys.
$sshOpts = @("-o", "HostKeyAlgorithms=+ssh-rsa", "-o", "PubkeyAcceptedAlgorithms=+ssh-rsa", "-o", "StrictHostKeyChecking=no", "-o", "UserKnownHostsFile=/dev/null")

Write-Host "`nUsing binary: $BinaryPath" -ForegroundColor Cyan
Write-Host "=== Stopping DEDatalogger on Omega ===" -ForegroundColor Cyan
ssh @sshOpts "root@$OmegaIP" "/etc/init.d/DEDatalogger stop 2>/dev/null; killall DEDatalogger 2>/dev/null; mkdir -p /usr/bin; true"
if ($LASTEXITCODE -ne 0) { Write-Host "SSH warning (device reachable?)" -ForegroundColor Yellow }

Write-Host "`n=== Copying binary to $DestPath on Omega ===" -ForegroundColor Cyan
scp @sshOpts $BinaryPath "root@${OmegaIP}:${DestPath}"
if ($LASTEXITCODE -ne 0) { Write-Host "SCP failed." -ForegroundColor Red; exit 1 }

Write-Host "=== Making executable ===" -ForegroundColor Cyan
ssh @sshOpts "root@$OmegaIP" "chmod +x $DestPath"

# Install init script so DEDatalogger starts automatically on Omega boot
if (Test-Path $InitScript -PathType Leaf) {
    Write-Host "=== Installing init script (autostart on boot) ===" -ForegroundColor Cyan
    scp @sshOpts $InitScript "root@${OmegaIP}:${InitScriptDest}" 2>&1 | Out-Null
    if ($LASTEXITCODE -eq 0) {
        ssh @sshOpts "root@$OmegaIP" "chmod +x $InitScriptDest; $InitScriptDest enable"
        Write-Host "DEDatalogger enabled to start automatically on Omega boot." -ForegroundColor Green
    }
}

Write-Host "`nDone. DEDatalogger built and deployed to $DestPath on Omega ($OmegaIP)." -ForegroundColor Green
Write-Host "Run on Omega: $DestPath" -ForegroundColor Gray
Write-Host "Autostart on boot: enabled. Start service now: ssh root@$OmegaIP '/etc/init.d/DEDatalogger start'" -ForegroundColor Gray
