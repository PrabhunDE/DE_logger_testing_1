# Run DEDatalogger test cases (code flow).
# 1) Local checks: scripts exist, Python pending-logic tests (TC7).
# 2) Optional: run flow test on Omega (TC1-TC6) if -OmegaIP provided.
#
# Usage:
#   .\run_tests.ps1
#   .\run_tests.ps1 -OmegaIP "192.168.10.10"
#   .\run_tests.ps1 -OmegaIP "192.168.10.10" -Password "admin@123"
#
# See: doc/TEST_CASES_CODE_FLOW.md

param(
    [string]$OmegaIP = "",
    [string]$Password = "admin@123"
)

$ErrorActionPreference = "Continue"
$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$RepoRoot = (Resolve-Path (Join-Path $ScriptDir "..")).Path

Write-Host "==============================================" -ForegroundColor Cyan
Write-Host "  DEDatalogger test runner (code flow)" -ForegroundColor Cyan
Write-Host "==============================================" -ForegroundColor Cyan
Write-Host ""

$totalPass = 0
$totalFail = 0

# --- Local: deploy scripts exist ---
Write-Host "--- Local: Deploy scripts ---" -ForegroundColor Yellow
$scripts = @(
    "test_flow_manual.ps1",
    "test_flow_manual.sh",
    "test_flow_cases.sh",
    "check_mqtt_manual.ps1",
    "check_mqtt_manual.sh"
)
foreach ($s in $scripts) {
    $p = Join-Path $ScriptDir $s
    if (Test-Path $p) {
        Write-Host "  [PASS] $s exists" -ForegroundColor Green
        $totalPass++
    } else {
        Write-Host "  [FAIL] $s missing" -ForegroundColor Red
        $totalFail++
    }
}
Write-Host ""

# --- Local: Python pending logic tests (TC7) ---
Write-Host "--- TC7: Pending logic (Python) ---" -ForegroundColor Yellow
$pyTest = Join-Path $RepoRoot "DEDatalogger\server\tests\test_pending_logic.py"
if (Test-Path $pyTest) {
    try {
        $py = Get-Command python -ErrorAction SilentlyContinue
        if (-not $py) { $py = Get-Command python3 -ErrorAction SilentlyContinue }
        if (-not $py) { $py = Get-Command py -ErrorAction SilentlyContinue }
        if ($py) {
            $out = & $py.Source $pyTest 2>&1
            $code = $LASTEXITCODE
            $out | ForEach-Object { Write-Host $_ }
            if ($code -eq 0) {
                Write-Host "  [PASS] test_pending_logic.py exited 0" -ForegroundColor Green
                $totalPass++
            } else {
                Write-Host "  [FAIL] test_pending_logic.py exited $code" -ForegroundColor Red
                $totalFail++
            }
        } else {
            Write-Host "  [SKIP] python/python3/py not found" -ForegroundColor Gray
        }
    } catch {
        Write-Host "  [FAIL] $($_.Exception.Message)" -ForegroundColor Red
        $totalFail++
    }
} else {
    Write-Host "  [SKIP] $pyTest not found" -ForegroundColor Gray
}
Write-Host ""

# --- Local: Flow tests TC9–TC12 (state order, send path order) ---
Write-Host "--- TC9–TC12: Flow tests (state/send order) ---" -ForegroundColor Yellow
$flowTest = Join-Path $RepoRoot "DEDatalogger\server\tests\test_flow.py"
if (Test-Path $flowTest) {
    try {
        $py = Get-Command python -ErrorAction SilentlyContinue
        if (-not $py) { $py = Get-Command python3 -ErrorAction SilentlyContinue }
        if (-not $py) { $py = Get-Command py -ErrorAction SilentlyContinue }
        if ($py) {
            $out = & $py.Source $flowTest 2>&1
            $code = $LASTEXITCODE
            $out | ForEach-Object { Write-Host $_ }
            if ($code -eq 0) {
                Write-Host "  [PASS] test_flow.py exited 0" -ForegroundColor Green
                $totalPass++
            } else {
                Write-Host "  [FAIL] test_flow.py exited $code" -ForegroundColor Red
                $totalFail++
            }
        } else {
            Write-Host "  [SKIP] python not found" -ForegroundColor Gray
        }
    } catch {
        Write-Host "  [FAIL] $($_.Exception.Message)" -ForegroundColor Red
        $totalFail++
    }
} else {
    Write-Host "  [SKIP] $flowTest not found" -ForegroundColor Gray
}
Write-Host ""

# --- Optional: C pending data test (TC8) - run if gcc/make available ---
$serverDir = Join-Path $RepoRoot "DEDatalogger\server"
if (Test-Path (Join-Path $serverDir "Makefile.test_pending")) {
    $make = Get-Command make -ErrorAction SilentlyContinue
    $gcc = Get-Command gcc -ErrorAction SilentlyContinue
    if ($make -and $gcc) {
        Write-Host "--- TC8: Pending data (C unit test) ---" -ForegroundColor Yellow
        try {
            Push-Location $serverDir
            $out = & make -f Makefile.test_pending run_test 2>&1
            Pop-Location
            $code = $LASTEXITCODE
            $out | ForEach-Object { Write-Host $_ }
            if ($code -eq 0) {
                Write-Host '  [PASS] test_pending_data exited 0' -ForegroundColor Green
                $totalPass++
            } else {
                Write-Host ('  [FAIL] test_pending_data exited ' + $code) -ForegroundColor Red
                $totalFail++
            }
        } catch {
            Pop-Location -ErrorAction SilentlyContinue
            Write-Host ('  [SKIP] ' + $_.Exception.Message) -ForegroundColor Gray
        }
        Write-Host ""
    } else {
        Write-Host '--- TC8: skipped (gcc/make not in PATH; run manually in server: make -f Makefile.test_pending run_test) ---' -ForegroundColor Gray
        Write-Host ""
    }
}

# --- Optional: run flow test on Omega (TC1-TC6) ---
if ($OmegaIP) {
    Write-Host ('--- Omega: Flow test (TC1-TC6) on ' + $OmegaIP + ' ---') -ForegroundColor Yellow
    $hostFile = Join-Path $ScriptDir 'omega_host.txt'
    if (-not $OmegaIP -and (Test-Path $hostFile)) {
        $first = (Get-Content $hostFile -First 1).Trim()
        if ($first -and $first -notmatch '^\s*#') { $OmegaIP = $first }
    }
    $shPath = Join-Path $ScriptDir 'test_flow_cases.sh'
    if (-not (Test-Path $shPath)) {
        Write-Host '  [FAIL] test_flow_cases.sh not found' -ForegroundColor Red
        $totalFail++
    } else {
        $plink = $null
        $plinkCandidates = @(
            (Join-Path $env:ProgramFiles 'PuTTY\plink.exe'),
            'plink.exe'
        )
        foreach ($p in $plinkCandidates) {
            if ($p -and (Test-Path $p)) { $plink = $p; break }
            $found = Get-Command $p -ErrorAction SilentlyContinue
            if ($found) { $plink = $found.Source; break }
        }
        $pscp = if ($plink) { [System.IO.Path]::Combine([System.IO.Path]::GetDirectoryName($plink), 'pscp.exe') } else { $null }
        if ($plink -and (Test-Path $pscp)) {
            $env:PLINK_PROTOCOL = 'ssh'
            & $pscp -pw $Password -scp $shPath ('root@' + $OmegaIP + ':/tmp/test_flow_cases.sh') 2>&1 | Out-Null
            & $plink -ssh ('root@' + $OmegaIP) -pw $Password -batch 'sh /tmp/test_flow_cases.sh' 2>&1
            if ($LASTEXITCODE -eq 0) { $totalPass++ } else { $totalFail++ }
        } else {
            $scriptContent = Get-Content $shPath -Raw
            $sshOpts = @('-o', 'HostKeyAlgorithms=+ssh-rsa', '-o', 'PubkeyAcceptedAlgorithms=+ssh-rsa', '-o', 'StrictHostKeyChecking=accept-new')
            $sshTarget = 'root@' + $OmegaIP
            $scriptContent | & ssh @sshOpts $sshTarget 'sh -s' 2>&1
            if ($LASTEXITCODE -eq 0) { $totalPass++ } else { $totalFail++ }
        }
    }
    Write-Host ""
} else {
    Write-Host '--- Omega: skipped (no -OmegaIP). To run on device use: .\run_tests.ps1 -OmegaIP <IP> ---' -ForegroundColor Gray
    Write-Host ""
}

$sep = '=============================================='
Write-Host $sep -ForegroundColor Cyan
$color = if ($totalFail -eq 0) { 'Green' } else { 'Yellow' }
Write-Host ('  Total: ' + $totalPass + ' passed, ' + $totalFail + ' failed') -ForegroundColor $color
Write-Host $sep -ForegroundColor Cyan
exit $(if ($totalFail -eq 0) { 0 } else { 1 })
