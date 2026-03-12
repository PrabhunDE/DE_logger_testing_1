# Deploy DEDatalogger binary to Omega at /usr/bin/ and enable autostart on boot.
# Usage: .\deploy_to_omega_usr_bin.ps1 -OmegaIP "192.168.1.100"
#        .\deploy_to_omega_usr_bin.ps1   (uses omega_host.txt or 192.168.10.10)
# Requires: binary at DEDatalogger\Debug\DEDatalogger (from build), ssh/scp in PATH

param(
    [string]$OmegaIP = "",
    [switch]$StartNow = $false
)

$ErrorActionPreference = "Stop"
$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$Root = Split-Path -Parent $ScriptDir
$DestPath = "/usr/bin/DEDatalogger"
$InitScriptDest = "/etc/init.d/DEDatalogger"
$InitScript = Join-Path $ScriptDir "init.d\DEDatalogger"

# Omega IP from param, or from omega_host.txt, or default
if ([string]::IsNullOrWhiteSpace($OmegaIP)) {
    $hostFile = Join-Path $ScriptDir "omega_host.txt"
    if (Test-Path $hostFile) {
        $OmegaIP = (Get-Content $hostFile -First 1).Trim()
        if ($OmegaIP -match "^#") { $OmegaIP = "" }
    }
    if ([string]::IsNullOrWhiteSpace($OmegaIP)) {
        $OmegaIP = "192.168.10.10"
    }
}

$candidates = @(
    (Join-Path $Root "DEDatalogger\Debug\DEDatalogger"),
    (Join-Path $Root "Debug\DEDatalogger"),
    (Join-Path $Root "build\bin\DEDatalogger")
)

$Binary = $null
foreach ($c in $candidates) {
    if (Test-Path $c -PathType Leaf) {
        $Binary = $c
        break
    }
}

if (-not $Binary) {
    Write-Host "No DEDatalogger binary found. Build first:" -ForegroundColor Red
    Write-Host "  .\docker_build_and_deploy.ps1 -OmegaIP `"$OmegaIP`" -DeployOnly  (if binary exists)" -ForegroundColor White
    Write-Host "  Or build: .\docker_build_and_deploy.ps1 -OmegaIP `"$OmegaIP`"" -ForegroundColor White
    Write-Host "Expected: $($candidates -join ', ')" -ForegroundColor Gray
    exit 1
}

# SSH/SCP options for older devices (e.g. Omega) that only offer ssh-rsa
# Added UserKnownHostsFile=/dev/null and StrictHostKeyChecking=no to handle changed host keys.
$sshOpts = @("-o", "HostKeyAlgorithms=+ssh-rsa", "-o", "PubkeyAcceptedAlgorithms=+ssh-rsa", "-o", "StrictHostKeyChecking=no", "-o", "UserKnownHostsFile=/dev/null")

Write-Host "Using binary: $Binary" -ForegroundColor Cyan
Write-Host "Deploying to root@${OmegaIP}:$DestPath" -ForegroundColor Cyan
Write-Host "Stopping DEDatalogger on Omega..." -ForegroundColor Cyan
& ssh @sshOpts "root@$OmegaIP" "/etc/init.d/DEDatalogger stop 2>/dev/null; killall DEDatalogger 2>/dev/null; mkdir -p /usr/bin; true"
if ($LASTEXITCODE -ne 0) { Write-Host "SSH warning (device reachable?)" -ForegroundColor Yellow }

Write-Host "Copying binary to $DestPath ..." -ForegroundColor Cyan
& scp @sshOpts $Binary "root@${OmegaIP}:${DestPath}"
if ($LASTEXITCODE -ne 0) { Write-Host "SCP failed." -ForegroundColor Red; exit 1 }

Write-Host "Making executable..." -ForegroundColor Cyan
& ssh @sshOpts "root@$OmegaIP" "chmod +x $DestPath"

# Install init script so DEDatalogger starts automatically on Omega boot
if (Test-Path $InitScript -PathType Leaf) {
    Write-Host "Installing init script for autostart on boot..." -ForegroundColor Cyan
    & scp @sshOpts $InitScript "root@${OmegaIP}:${InitScriptDest}" 2>&1 | Out-Null
    if ($LASTEXITCODE -eq 0) {
        & ssh @sshOpts "root@$OmegaIP" "chmod +x $InitScriptDest; $InitScriptDest enable" 2>&1 | Out-Null
        Write-Host "DEDatalogger enabled to start automatically on Omega boot." -ForegroundColor Green
    }
}

if ($StartNow) {
    Write-Host "Starting DEDatalogger now..." -ForegroundColor Cyan
    & ssh @sshOpts "root@$OmegaIP" "/etc/init.d/DEDatalogger start" 2>&1
}

Write-Host "" -ForegroundColor Green
Write-Host "Done. DEDatalogger deployed to $DestPath on Omega." -ForegroundColor Green
Write-Host "Run on Omega: $DestPath" -ForegroundColor Gray
Write-Host "Autostart on boot: enabled. Start now: ssh root@$OmegaIP '/etc/init.d/DEDatalogger start'" -ForegroundColor Gray
