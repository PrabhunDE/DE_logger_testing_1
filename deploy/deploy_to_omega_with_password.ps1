# Deploy DEDatalogger to Omega at /root/DEDatalogger_test (for testing). Uses password (no SSH key).
# Stops the main /usr/bin DEDatalogger temporarily, then copies binary to test path.
# Requires: PuTTY plink.exe and pscp.exe in PATH.
# Usage: .\deploy_to_omega_with_password.ps1
#        .\deploy_to_omega_with_password.ps1 -OmegaIP "192.168.10.10" -Password "admin@123"

param(
    [string]$OmegaIP = "",
    [string]$Password = "admin@123"
)

$OmegaUser = "root"
$TestDir = "/root/DEDatalogger_test"
$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
if ([string]::IsNullOrWhiteSpace($OmegaIP) -and (Test-Path (Join-Path $ScriptDir "omega_host.txt"))) {
    $first = (Get-Content (Join-Path $ScriptDir "omega_host.txt") -First 1).Trim()
    if ($first -and $first -notmatch "^\s*#") { $OmegaIP = $first }
}
if ([string]::IsNullOrWhiteSpace($OmegaIP)) { $OmegaIP = "192.168.10.10" }
$Root = Split-Path -Parent $ScriptDir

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
    Write-Host "No DEDatalogger binary found. Build in Eclipse first (ROOT_TEST_DEPLOY, Debug)." -ForegroundColor Red
    exit 1
}

# Find plink/pscp (PuTTY)
$plink = $null
foreach ($p in @("$env:ProgramFiles\PuTTY\plink.exe", "plink.exe", "plink")) {
    if ($p -and (Test-Path $p)) { $plink = $p; break }
    $found = Get-Command $p -ErrorAction SilentlyContinue
    if ($found) { $plink = $found.Source; break }
}
if (-not $plink) {
    Write-Host "plink not found. Install PuTTY or run: .\deploy_to_omega.ps1 -OmegaIP $OmegaIP (then type password when prompted)" -ForegroundColor Yellow
    exit 1
}
$pscp = [System.IO.Path]::Combine([System.IO.Path]::GetDirectoryName($plink), "pscp.exe")
if (-not (Test-Path $pscp)) { $pscp = $plink -replace "plink\.exe$", "pscp.exe" }
if (-not (Test-Path $pscp)) {
    Write-Host "pscp not found. Use: .\deploy_to_omega.ps1 -OmegaIP $OmegaIP" -ForegroundColor Yellow
    exit 1
}

Write-Host "Using binary: $Binary"
Write-Host "Preparing Omega and copying binary..."

$env:PLINK_PROTOCOL = "ssh"
$cmd = "mkdir -p $TestDir/pending_data; /etc/init.d/DEDatalogger stop 2>/dev/null; killall DEDatalogger 2>/dev/null; true"
& $plink -ssh ${OmegaUser}@$OmegaIP -pw $Password -batch $cmd 2>&1 | Out-Null

& $pscp -pw $Password -scp $Binary "${OmegaUser}@${OmegaIP}:${TestDir}/DEDatalogger" 2>&1
if ($LASTEXITCODE -ne 0) { Write-Host "Copy failed." -ForegroundColor Red; exit 1 }

& $plink -ssh ${OmegaUser}@$OmegaIP -pw $Password -batch "chmod +x $TestDir/DEDatalogger" 2>&1 | Out-Null

Write-Host ""
Write-Host "Done. On Omega run: $TestDir/DEDatalogger" -ForegroundColor Green
