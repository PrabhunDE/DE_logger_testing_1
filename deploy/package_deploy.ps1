# Create deploy package from existing binary (no Docker, no device).
# Run after building in Eclipse. Binary expected at DEDatalogger\Debug\DEDatalogger.
# Usage: .\package_deploy.ps1

$ErrorActionPreference = "Stop"
$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$Root = Split-Path -Parent $ScriptDir
$DeployOutput = Join-Path $ScriptDir "output"

$candidates = @(
    (Join-Path $Root "DEDatalogger\Debug\DEDatalogger"),
    (Join-Path $Root "Debug\DEDatalogger"),
    (Join-Path $Root "build\bin\DEDatalogger")
)
$BinaryPath = $null
foreach ($c in $candidates) {
    if (Test-Path $c -PathType Leaf) { $BinaryPath = $c; break }
}

New-Item -ItemType Directory -Force -Path $DeployOutput | Out-Null

if ($BinaryPath) {
    Copy-Item -Path $BinaryPath -Destination (Join-Path $DeployOutput "DEDatalogger") -Force
    Write-Host "Copied binary: $BinaryPath -> output\DEDatalogger" -ForegroundColor Green
} else {
    Write-Host "No binary found. Build in Eclipse (Debug) or run .\build_only.ps1 with Docker." -ForegroundColor Yellow
    Write-Host "Expected: DEDatalogger\Debug\DEDatalogger" -ForegroundColor Gray
}

if (Test-Path (Join-Path $ScriptDir "init.d\DEDatalogger")) {
    Copy-Item -Path (Join-Path $ScriptDir "init.d\DEDatalogger") -Destination (Join-Path $DeployOutput "init.d_DEDatalogger") -Force
    Write-Host "Copied init script -> output\init.d_DEDatalogger" -ForegroundColor Green
}
if (Test-Path (Join-Path $ScriptDir "device.conf.example")) {
    Copy-Item -Path (Join-Path $ScriptDir "device.conf.example") -Destination (Join-Path $DeployOutput "device.conf.example") -Force
    Write-Host "Copied device.conf.example" -ForegroundColor Green
}

@"
DEDatalogger deploy package
--------------------------
Copy to Omega (replace <Omega_IP> with device IP):

  scp DEDatalogger root@<Omega_IP>:/usr/bin/DEDatalogger
  scp init.d_DEDatalogger root@<Omega_IP>:/etc/init.d/DEDatalogger
  ssh root@<Omega_IP> chmod +x /usr/bin/DEDatalogger /etc/init.d/DEDatalogger
  ssh root@<Omega_IP> /etc/init.d/DEDatalogger enable
  ssh root@<Omega_IP> /etc/init.d/DEDatalogger start

Device config: copy device.conf.example to Omega as /etc/Datalogger/settings/device.conf
"@ | Set-Content (Join-Path $DeployOutput "README.txt") -Encoding UTF8
Write-Host "Created output\README.txt" -ForegroundColor Green
Write-Host "`nDeploy package: $DeployOutput" -ForegroundColor Cyan
