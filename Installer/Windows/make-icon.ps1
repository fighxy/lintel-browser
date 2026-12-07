# Builds a multi-resolution .ico for the Windows installer from the application artwork.
#
# Windows accepts PNG-compressed images inside an .ico from Vista onwards. Keeping several sizes avoids the blurry
# 16 px and 32 px icons that a single downscaled 256 px image would produce.

[CmdletBinding()]
param(
    [string]$SourcePng = "",
    [string]$OutputIco = ""
)

$ErrorActionPreference = "Stop"

$RepoRoot = (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path
if (-not $SourcePng) {
    $SourcePng = Join-Path $RepoRoot "UI\Icons\macos\app_icon.iconset\icon_256x256.png"
    if (-not (Test-Path -LiteralPath $SourcePng)) {
        $SourcePng = Join-Path $RepoRoot "Base\res\icons\48x48\app-browser.png"
    }
}
if (-not $OutputIco) {
    $OutputIco = Join-Path $PSScriptRoot "lintel.ico"
}
if (-not (Test-Path -LiteralPath $SourcePng)) {
    throw "Icon source not found: $SourcePng"
}

try {
    Add-Type -AssemblyName System.Drawing
} catch {
    try {
        Add-Type -AssemblyName System.Drawing.Common
    } catch {
        throw "System.Drawing is not available, so the installer icon cannot be generated."
    }
}

$sizes = @(16, 24, 32, 48, 64, 128, 256)
$images = @()
$source = [System.Drawing.Image]::FromFile($SourcePng)
try {
    foreach ($size in $sizes) {
        $bitmap = New-Object System.Drawing.Bitmap -ArgumentList $size, $size
        $graphics = [System.Drawing.Graphics]::FromImage($bitmap)
        try {
            $graphics.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
            $graphics.PixelOffsetMode = [System.Drawing.Drawing2D.PixelOffsetMode]::HighQuality
            $graphics.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::HighQuality
            $graphics.CompositingQuality = [System.Drawing.Drawing2D.CompositingQuality]::HighQuality
            $graphics.Clear([System.Drawing.Color]::Transparent)
            $graphics.DrawImage($source, 0, 0, $size, $size)
        } finally {
            $graphics.Dispose()
        }

        $stream = New-Object System.IO.MemoryStream
        try {
            $bitmap.Save($stream, [System.Drawing.Imaging.ImageFormat]::Png)
            $images += [pscustomobject]@{
                Size = $size
                Data = $stream.ToArray()
            }
        } finally {
            $stream.Dispose()
            $bitmap.Dispose()
        }
    }
} finally {
    $source.Dispose()
}

$outputDirectory = Split-Path -Parent $OutputIco
if ($outputDirectory -and -not (Test-Path -LiteralPath $outputDirectory)) {
    New-Item -ItemType Directory -Path $outputDirectory -Force | Out-Null
}

$stream = [System.IO.File]::Create($OutputIco)
$writer = New-Object System.IO.BinaryWriter -ArgumentList $stream
try {
    $writer.Write([UInt16]0)
    $writer.Write([UInt16]1)
    $writer.Write([UInt16]$images.Count)

    $offset = 6 + (16 * $images.Count)
    foreach ($image in $images) {
        $dimension = if ($image.Size -ge 256) { [byte]0 } else { [byte]$image.Size }
        $writer.Write($dimension)
        $writer.Write($dimension)
        $writer.Write([byte]0)
        $writer.Write([byte]0)
        $writer.Write([UInt16]1)
        $writer.Write([UInt16]32)
        $writer.Write([UInt32]$image.Data.Length)
        $writer.Write([UInt32]$offset)
        $offset += $image.Data.Length
    }

    foreach ($image in $images) {
        $writer.Write($image.Data)
    }
} finally {
    $writer.Dispose()
    $stream.Dispose()
}

Write-Host "Wrote $OutputIco"
