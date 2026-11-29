param(
    [Parameter(Mandatory = $true)][string]$Loader,
    [Parameter(Mandatory = $true)][string]$HostExe,
    [Parameter(Mandatory = $true)][string]$Dll
)

$ErrorActionPreference = "Stop"
$hostProcess = $null

try {
    $hostProcess = Start-Process -FilePath $HostExe -PassThru -WindowStyle Hidden
    Start-Sleep -Milliseconds 1200

    & $Loader --pid $hostProcess.Id --dll $Dll
    if ($LASTEXITCODE -ne 0) {
        throw "DLL injection failed with exit code $LASTEXITCODE"
    }

    & $Loader --eject $hostProcess.Id
    if ($LASTEXITCODE -ne 0) {
        throw "DLL eject failed with exit code $LASTEXITCODE"
    }
    Write-Host "XMenuVI smoke test passed."
    exit 0
} catch {
    Write-Host "[FAIL] $($_.Exception.Message)" -ForegroundColor Red
    exit 1
} finally {
    if ($hostProcess -and -not $hostProcess.HasExited) {
        Stop-Process -Id $hostProcess.Id -Force
    }
}
