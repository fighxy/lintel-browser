# Generates the singleton winget manifest for a built Lintel installer.
#
# The installer must already be published at -InstallerUrl before submitting the manifest, because winget records the
# URL and checks the SHA256 when it installs the package.

[CmdletBinding()]
param(
    [Parameter(Mandatory)]
    [string]$Version,

    [Parameter(Mandatory)]
    [string]$InstallerPath,

    [Parameter(Mandatory)]
    [string]$InstallerUrl,

    [string]$OutputPath = "",
    [switch]$SkipValidation
)

$ErrorActionPreference = "Stop"

if (-not $OutputPath) {
    $OutputPath = Join-Path (Get-Location) "Lintel.Browser.yaml"
}

$resolvedInstaller = (Resolve-Path -LiteralPath $InstallerPath).Path
$templatePath = Join-Path $PSScriptRoot "Lintel.Browser.yaml.in"
$template = Get-Content -LiteralPath $templatePath -Raw

$uri = [Uri]$InstallerUrl
if ($uri.Scheme -ne "https") {
    throw "winget requires an HTTPS InstallerUrl, got '$InstallerUrl'."
}

$sha256 = (Get-FileHash -LiteralPath $resolvedInstaller -Algorithm SHA256).Hash.ToUpperInvariant()
$content = $template.Replace("__VERSION__", $Version)
$content = $content.Replace("__URL__", $InstallerUrl)
$content = $content.Replace("__SHA256__", $sha256)

$outputDirectory = Split-Path -Parent $OutputPath
if ($outputDirectory -and -not (Test-Path -LiteralPath $outputDirectory)) {
    New-Item -ItemType Directory -Path $outputDirectory -Force | Out-Null
}

[System.IO.File]::WriteAllText($OutputPath, $content, [System.Text.UTF8Encoding]::new($false))
Write-Host "Wrote $OutputPath"
Write-Host "SHA256: $sha256"

if (-not $SkipValidation) {
    $winget = Get-Command winget.exe -ErrorAction SilentlyContinue
    if (-not $winget) {
        Write-Host "winget.exe is not on PATH; skipping validation."
        return
    }

    & $winget.Source validate --manifest $OutputPath
    if ($LASTEXITCODE -ne 0) {
        throw "winget validate failed with exit code $LASTEXITCODE"
    }
}
