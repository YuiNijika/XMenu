param(
    [ValidateSet("Debug", "Release")]
    [string]$Configuration = "Release",
    [switch]$NoPause,
    [switch]$Smoke
)

if ($args -contains "--no-pause" -or $args -contains "-no-pause") {
    $NoPause = $true
}
if ($args -contains "--smoke" -or $args -contains "-smoke") {
    $Smoke = $true
}

$ErrorActionPreference = "Stop"
$root = $PSScriptRoot
Push-Location $root

function Find-MSBuild {
    $candidates = @(
        "D:\SoftWare\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe",
        "D:\SoftWare\Microsoft Visual Studio\18\Professional\MSBuild\Current\Bin\MSBuild.exe",
        "D:\SoftWare\Microsoft Visual Studio\18\Enterprise\MSBuild\Current\Bin\MSBuild.exe"
    )
    foreach ($candidate in $candidates) {
        if (Test-Path -LiteralPath $candidate) { return $candidate }
    }
    $vswhere = Join-Path ${env:ProgramFiles(x86)} "Microsoft Visual Studio\Installer\vswhere.exe"
    if (Test-Path -LiteralPath $vswhere) {
        $found = & $vswhere -latest -products * -requires Microsoft.Component.MSBuild `
            -find "MSBuild\**\Bin\MSBuild.exe"
        if ($LASTEXITCODE -eq 0 -and $found) {
            return ($found | Select-Object -First 1)
        }
    }
    return $null
}

try {
    Write-Host "=========================================="
    Write-Host "   XMenuVI Builder (GTA VI / x64)"
    Write-Host "=========================================="
    Write-Host "Configuration: $Configuration"

    $premake = Join-Path $root "tools\premake5.exe"
    if (-not (Test-Path -LiteralPath $premake)) {
        throw "tools\premake5.exe not found."
    }
    foreach ($library in @("lib\XBaseVI.lib")) {
        if (-not (Test-Path -LiteralPath $library)) {
            throw "Missing $library. Run XBase BuildVI.bat Release first."
        }
    }
    $msbuild = Find-MSBuild
    if (-not $msbuild) { throw "MSBuild not found." }
    Write-Host "Using MSBuild: $msbuild"

    New-Item -ItemType Directory -Force -Path "build\vi" | Out-Null
    & $premake --file=vi\premake5.lua vs2022
    if ($LASTEXITCODE -ne 0) { throw "premake generation failed." }

    $props = @(
        "/p:Configuration=$Configuration",
        "/p:Platform=x64",
        "/p:PlatformToolset=v145",
        "/verbosity:minimal"
    )
    & $msbuild "build\vi\XMenuVI.sln" /m /t:XMenuVI /t:XMenuVILoader /t:XMenuVITests /t:XMenuVITestHost @props
    if ($LASTEXITCODE -ne 0) { throw "XMenuVI build failed." }

    Write-Host "Running XMenuVI tests..."
    & "build\bin\vi\XMenuVITests.exe"
    if ($LASTEXITCODE -ne 0) { throw "XMenuVI tests failed." }

    New-Item -ItemType Directory -Force -Path "build\vi\dist" | Out-Null
    Copy-Item -Force "build\bin\vi\XMenuVI.dll" "build\vi\dist\XMenuVI.dll"
    Copy-Item -Force "build\bin\vi\XMenuVILoader.exe" "build\vi\dist\XMenuVILoader.exe"
    if (Test-Path -LiteralPath "build\bin\vi\XMenuVI.pdb") {
        Copy-Item -Force "build\bin\vi\XMenuVI.pdb" "build\vi\dist\XMenuVI.pdb"
    }

    Write-Host ""
    Write-Host "XMenuVI build completed successfully."
    Write-Host "  build\bin\vi\XMenuVI.dll"
    Write-Host "  build\bin\vi\XMenuVILoader.exe"
    Write-Host "  build\bin\vi\XMenuVITests.exe"
    Write-Host "  build\vi\dist"

    if ($Smoke) {
        Write-Host "Running XMenuVI smoke test..."
        & "vi\tests\menu_smoke.ps1" -Loader "build\bin\vi\XMenuVILoader.exe" `
            -HostExe "build\bin\vi\XMenuVITestHost.exe" -Dll "build\bin\vi\XMenuVI.dll"
        if ($LASTEXITCODE -ne 0) { throw "XMenuVI smoke test failed." }
    }
    exit 0
} catch {
    Write-Host "[Error] $($_.Exception.Message)" -ForegroundColor Red
    exit 1
} finally {
    Pop-Location
    if (-not $NoPause) { Read-Host "Press Enter to continue" }
}
