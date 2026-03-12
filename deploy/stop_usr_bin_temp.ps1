# Stop the production DEDatalogger (/usr/bin) temporarily on Omega.
# This stops the init service and kills any running DEDatalogger process.
#
# Usage:
#   .\stop_usr_bin_temp.ps1
#   .\stop_usr_bin_temp.ps1 -OmegaIP "192.168.10.10"
#   .\stop_usr_bin_temp.ps1 -OmegaIP "192.168.10.10" -Password "admin@123"
#   .\stop_usr_bin_temp.ps1 -Restart
#
# Notes:
# - Omega IP is taken from deploy/omega_host.txt if present, else defaults to 192.168.10.10.
# - If PuTTY (plink/pscp) is available, password auth is supported; otherwise falls back to OpenSSH.

param(
    [string]$OmegaIP = "",
    [string]$Password = "admin@123",
    [switch]$Restart = $false
)

$ErrorActionPreference = "Continue"
$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path

# Resolve Omega IP
$hostFile = Join-Path $ScriptDir "omega_host.txt"
if (-not $OmegaIP -and (Test-Path $hostFile)) {
    $first = (Get-Content $hostFile -First 1).Trim()
    if ($first -and $first -notmatch "^\s*#") { $OmegaIP = $first }
}
if (-not $OmegaIP) { $OmegaIP = "192.168.10.10" }

Write-Host "==============================================" -ForegroundColor Cyan
Write-Host "  Stop /usr/bin DEDatalogger temporarily" -ForegroundColor Cyan
Write-Host "  Omega: $OmegaIP" -ForegroundColor Cyan
Write-Host "==============================================" -ForegroundColor Cyan
Write-Host ""

$stopCmd = "/etc/init.d/DEDatalogger stop 2>/dev/null; killall DEDatalogger 2>/dev/null; sleep 1; killall -9 DEDatalogger 2>/dev/null; pidof DEDatalogger >/dev/null 2>&1 && echo 'STILL RUNNING' || echo 'STOPPED'; true"
$startCmd = "/etc/init.d/DEDatalogger start 2>/dev/null; sleep 1; pidof DEDatalogger >/dev/null 2>&1 && echo 'RUNNING' || echo 'NOT RUNNING'; true"

# Find plink (PuTTY) for password auth
$plink = $null
foreach ($p in @("$env:ProgramFiles\PuTTY\plink.exe", "plink.exe")) {
    if ($p -and (Test-Path $p)) { $plink = $p; break }
    $found = Get-Command $p -ErrorAction SilentlyContinue
    if ($found) { $plink = $found.Source; break }
}

if ($plink) {
    $env:PLINK_PROTOCOL = "ssh"
    Write-Host "--- Stopping service (via plink) ---" -ForegroundColor Yellow
    & $plink -ssh "root@$OmegaIP" -pw $Password -batch $stopCmd 2>&1
    if ($Restart) {
        Write-Host ""
        Write-Host "--- Restarting service (via plink) ---" -ForegroundColor Yellow
        & $plink -ssh "root@$OmegaIP" -pw $Password -batch $startCmd 2>&1
    }
} else {
    Write-Host "--- Stopping service (via ssh) ---" -ForegroundColor Yellow
    & ssh -o StrictHostKeyChecking=accept-new "root@$OmegaIP" $stopCmd 2>&1
    if ($Restart) {
        Write-Host ""
        Write-Host "--- Restarting service (via ssh) ---" -ForegroundColor Yellow
        & ssh -o StrictHostKeyChecking=accept-new "root@$OmegaIP" $startCmd 2>&1
    }
}

Write-Host ""
Write-Host "Done." -ForegroundColor Green

