# Deploy DEDatalogger to Omega at /usr/bin/ using password (no SSH key).
# Requires: PuTTY plink.exe and pscp.exe in PATH.
# Usage: .\deploy_to_omega_usr_bin_with_password.ps1
#        .\deploy_to_omega_usr_bin_with_password.ps1 -OmegaIP "192.168.1.100" -Password "admin@123"
#        .\deploy_to_omega_usr_bin_with_password.ps1 -OmegaIP "192.168.1.100" -StartNow
# Omega IP is read from deploy/omega_host.txt if -OmegaIP not set.

param(
    [string]$OmegaIP = "",
    [string]$Password = "admin@123",
    [switch]$StartNow = $false
)

$OmegaUser = "root"
$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
if ([string]::IsNullOrWhiteSpace($OmegaIP) -and (Test-Path (Join-Path $ScriptDir "omega_host.txt"))) {
    $first = (Get-Content (Join-Path $ScriptDir "omega_host.txt") -First 1).Trim()
    if ($first -and $first -notmatch "^\s*#") { $OmegaIP = $first }
}
if ([string]::IsNullOrWhiteSpace($OmegaIP)) { $OmegaIP = "192.168.10.10" }
$DestPath = "/usr/bin/DEDatalogger"
$InitScriptDest = "/etc/init.d/DEDatalogger"
$Root = Split-Path -Parent $ScriptDir
$InitScript = Join-Path $ScriptDir "init.d\DEDatalogger"

$candidates = @(
    (Join-Path $Root "DEDatalogger\Debug\DEDatalogger"),
    (Join-Path $Root "Debug\DEDatalogger"),
    (Join-Path $Root "build\bin\DEDatalogger")
)
$Binary = $null
foreach ($c in $candidates) {
    if (Test-Path $c -PathType Leaf) { $Binary = $c; break }
}

if (-not $Binary) {
    Write-Host "No DEDatalogger binary found. Build first (Eclipse or Docker)." -ForegroundColor Red
    exit 1
}

$plink = $null
foreach ($p in @("$env:ProgramFiles\PuTTY\plink.exe", "plink.exe", "plink")) {
    if ($p -and (Test-Path $p)) { $plink = $p; break }
    $found = Get-Command $p -ErrorAction SilentlyContinue
    if ($found) { $plink = $found.Source; break }
}
if (-not $plink) {
    Write-Host "plink not found. Install PuTTY or use: .\deploy_to_omega_usr_bin.ps1 (then enter password when prompted)" -ForegroundColor Yellow
    exit 1
}
$pscp = [System.IO.Path]::Combine([System.IO.Path]::GetDirectoryName($plink), "pscp.exe")
if (-not (Test-Path $pscp)) { $pscp = $plink -replace "plink\.exe$", "pscp.exe" }
if (-not (Test-Path $pscp)) {
    Write-Host "pscp not found." -ForegroundColor Yellow
    exit 1
}

Write-Host "Using binary: $Binary" -ForegroundColor Cyan
Write-Host "Deploying to ${OmegaUser}@${OmegaIP}:$DestPath" -ForegroundColor Cyan

$env:PLINK_PROTOCOL = "ssh"
$cmd = "/etc/init.d/DEDatalogger stop 2>/dev/null; killall DEDatalogger 2>/dev/null; mkdir -p /usr/bin; true"
& $plink -ssh ${OmegaUser}@$OmegaIP -pw $Password -batch $cmd 2>&1 | Out-Null

& $pscp -pw $Password -scp $Binary "${OmegaUser}@${OmegaIP}:${DestPath}"
if ($LASTEXITCODE -ne 0) { Write-Host "Copy failed." -ForegroundColor Red; exit 1 }

& $plink -ssh ${OmegaUser}@$OmegaIP -pw $Password -batch "chmod +x $DestPath" 2>&1 | Out-Null

# Deploy init script so DEDatalogger starts automatically on Omega boot
if (Test-Path $InitScript -PathType Leaf) {
    Write-Host "Installing init script for autostart on boot..." -ForegroundColor Cyan
    & $pscp -pw $Password -scp $InitScript "${OmegaUser}@${OmegaIP}:${InitScriptDest}" 2>&1 | Out-Null
    if ($LASTEXITCODE -eq 0) {
        & $plink -ssh ${OmegaUser}@$OmegaIP -pw $Password -batch "chmod +x $InitScriptDest; $InitScriptDest enable" 2>&1 | Out-Null
        Write-Host "DEDatalogger enabled to start automatically on Omega boot." -ForegroundColor Green
    }
}

if ($StartNow) {
    Write-Host "Starting DEDatalogger now..." -ForegroundColor Cyan
    & $plink -ssh ${OmegaUser}@$OmegaIP -pw $Password -batch "/etc/init.d/DEDatalogger start" 2>&1
}

Write-Host "`nDone. DEDatalogger deployed to $DestPath on Omega." -ForegroundColor Green
Write-Host "Run on Omega: $DestPath" -ForegroundColor Gray
Write-Host "Autostart on boot: enabled. Start now: plink -ssh root@$OmegaIP -pw <pwd> -batch '/etc/init.d/DEDatalogger start'" -ForegroundColor Gray
