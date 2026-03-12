# Deploy to /root/DEDatalogger_test on Omega, then run flow tests (test_flow_cases.sh).
# Uses /root/ path for test binary and pending_data.
#
# Usage:
#   .\deploy_root_and_run_tests_omega.ps1
#   .\deploy_root_and_run_tests_omega.ps1 -OmegaIP "192.168.10.10"
#   .\deploy_root_and_run_tests_omega.ps1 -OmegaIP "192.168.10.10" -Password "admin@123"
#   .\deploy_root_and_run_tests_omega.ps1 -OmegaIP "192.168.10.10" -SkipDeploy   # only run tests (binary already on Omega)
#
# See: doc/TEST_CASES_CODE_FLOW.md, deploy/README.md

param(
    [string]$OmegaIP = "",
    [string]$Password = "admin@123",
    [switch]$SkipDeploy = $false
)

$ErrorActionPreference = "Continue"
$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$Root = Split-Path -Parent $ScriptDir

# Resolve Omega IP
$hostFile = Join-Path $ScriptDir "omega_host.txt"
if (-not $OmegaIP -and (Test-Path $hostFile)) {
    $first = (Get-Content $hostFile -First 1).Trim()
    if ($first -and $first -notmatch "^\s*#") { $OmegaIP = $first }
}
if (-not $OmegaIP) { $OmegaIP = "192.168.10.10" }

Write-Host "==============================================" -ForegroundColor Cyan
Write-Host "  Deploy to /root/ and run tests on Omega" -ForegroundColor Cyan
Write-Host "  Omega: $OmegaIP" -ForegroundColor Cyan
Write-Host "==============================================" -ForegroundColor Cyan
Write-Host ""

# --- Step 1: Deploy to /root/DEDatalogger_test (unless -SkipDeploy) ---
if (-not $SkipDeploy) {
    Write-Host "--- Step 1: Deploy binary to /root/DEDatalogger_test ---" -ForegroundColor Yellow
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
        Write-Host "  [FAIL] No DEDatalogger binary found. Build with ROOT_TEST_DEPLOY first." -ForegroundColor Red
        Write-Host "  Expected: DEDatalogger\Debug\DEDatalogger or build\bin\DEDatalogger" -ForegroundColor Gray
        exit 1
    }
    Write-Host "  Using binary: $Binary" -ForegroundColor Gray

    $plink = $null
    foreach ($p in @("$env:ProgramFiles\PuTTY\plink.exe", "plink.exe")) {
        if ($p -and (Test-Path $p)) { $plink = $p; break }
        $found = Get-Command $p -ErrorAction SilentlyContinue
        if ($found) { $plink = $found.Source; break }
    }
    $pscp = if ($plink) { [System.IO.Path]::Combine([System.IO.Path]::GetDirectoryName($plink), "pscp.exe") } else { $null }

    $TestDir = "/root/DEDatalogger_test"
    if ($plink -and $pscp -and (Test-Path $pscp)) {
        $env:PLINK_PROTOCOL = "ssh"
        & $plink -ssh "root@$OmegaIP" -pw $Password -batch "mkdir -p $TestDir/pending_data; /etc/init.d/DEDatalogger stop 2>/dev/null; killall DEDatalogger 2>/dev/null; true" 2>&1 | Out-Null
        & $pscp -pw $Password -scp $Binary "root@${OmegaIP}:${TestDir}/DEDatalogger" 2>&1
        if ($LASTEXITCODE -ne 0) { Write-Host "  [FAIL] Copy failed." -ForegroundColor Red; exit 1 }
        & $plink -ssh "root@$OmegaIP" -pw $Password -batch "chmod +x $TestDir/DEDatalogger" 2>&1 | Out-Null
        Write-Host "  [PASS] Deployed to $TestDir/DEDatalogger" -ForegroundColor Green
    } else {
        # Fallback: ssh/scp (no password flag)
        & ssh -o StrictHostKeyChecking=accept-new "root@$OmegaIP" "mkdir -p $TestDir/pending_data; /etc/init.d/DEDatalogger stop 2>/dev/null; killall DEDatalogger 2>/dev/null; true" 2>&1 | Out-Null
        & scp $Binary "root@${OmegaIP}:${TestDir}/DEDatalogger" 2>&1
        if ($LASTEXITCODE -ne 0) { Write-Host "  [FAIL] scp failed." -ForegroundColor Red; exit 1 }
        & ssh "root@$OmegaIP" "chmod +x $TestDir/DEDatalogger" 2>&1 | Out-Null
        Write-Host "  [PASS] Deployed to $TestDir/DEDatalogger" -ForegroundColor Green
    }
    Write-Host ""
} else {
    Write-Host "--- Step 1: Skipped (SkipDeploy). Using existing binary at /root/DEDatalogger_test/DEDatalogger ---" -ForegroundColor Gray
    Write-Host ""
}

# --- Step 2: Run flow tests on Omega ---
Write-Host "--- Step 2: Run flow tests on Omega (test_flow_cases.sh) ---" -ForegroundColor Yellow
$shPath = Join-Path $ScriptDir "test_flow_cases.sh"
if (-not (Test-Path $shPath)) {
    Write-Host "  [FAIL] test_flow_cases.sh not found" -ForegroundColor Red
    exit 1
}

$plink = $null
foreach ($p in @("$env:ProgramFiles\PuTTY\plink.exe", "plink.exe")) {
    if ($p -and (Test-Path $p)) { $plink = $p; break }
    $found = Get-Command $p -ErrorAction SilentlyContinue
    if ($found) { $plink = $found.Source; break }
}
$pscp = if ($plink) { [System.IO.Path]::Combine([System.IO.Path]::GetDirectoryName($plink), "pscp.exe") } else { $null }

if ($plink -and $pscp -and (Test-Path $pscp)) {
    $env:PLINK_PROTOCOL = "ssh"
    & $pscp -pw $Password -scp $shPath "root@${OmegaIP}:/tmp/test_flow_cases.sh" 2>&1 | Out-Null
    & $plink -ssh "root@$OmegaIP" -pw $Password -batch "sh /tmp/test_flow_cases.sh" 2>&1
} else {
    $scriptContent = Get-Content $shPath -Raw
    $sshOpts = @("-o", "HostKeyAlgorithms=+ssh-rsa", "-o", "PubkeyAcceptedAlgorithms=+ssh-rsa", "-o", "StrictHostKeyChecking=accept-new")
    $scriptContent | & ssh @sshOpts "root@$OmegaIP" "sh -s" 2>&1
}

$testExit = $LASTEXITCODE
Write-Host ""
Write-Host "==============================================" -ForegroundColor Cyan
if ($testExit -eq 0) {
    Write-Host "  Tests completed. Run app on Omega: /root/DEDatalogger_test/DEDatalogger" -ForegroundColor Green
} else {
    Write-Host "  Tests reported failures (exit $testExit). Check output above." -ForegroundColor Yellow
}
Write-Host "==============================================" -ForegroundColor Cyan
exit $testExit
