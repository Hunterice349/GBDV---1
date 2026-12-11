[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)]
    [string]$PluginBundlePath,

    [string]$InstallRoot = "D:\Hunterice Audio\VST3"
)

$ErrorActionPreference = "Stop"
$pluginName = "Hunterice Records - GBDV-1.vst3"
$systemVst3Root = Join-Path $env:ProgramFiles "Common Files\VST3"
$linkPath = Join-Path $systemVst3Root $pluginName

function Test-IsAdministrator {
    $identity = [Security.Principal.WindowsIdentity]::GetCurrent()
    $principal = [Security.Principal.WindowsPrincipal]::new($identity)
    return $principal.IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
}

if (-not (Test-IsAdministrator)) {
    throw "Run this installer from an elevated PowerShell window (Run as administrator)."
}

$source = (Resolve-Path -LiteralPath $PluginBundlePath).Path
if (-not (Test-Path -LiteralPath $source -PathType Container)) {
    throw "Plugin bundle folder not found: $PluginBundlePath"
}
if ((Split-Path -Leaf $source) -ne $pluginName) {
    throw "Expected the VST3 bundle '$pluginName'. Received: $(Split-Path -Leaf $source)"
}

$installRootFull = [IO.Path]::GetFullPath($InstallRoot)
$destination = Join-Path $installRootFull $pluginName
$staging = Join-Path $installRootFull ($pluginName + ".installing")
$backup = Join-Path $installRootFull ($pluginName + ".previous")

if ($source.StartsWith($destination, [StringComparison]::OrdinalIgnoreCase)) {
    throw "The source bundle cannot be inside the destination being replaced."
}

New-Item -ItemType Directory -Force -Path $installRootFull | Out-Null
New-Item -ItemType Directory -Force -Path $systemVst3Root | Out-Null

# Never overwrite an unrelated real folder in the system VST3 directory.
if (Test-Path -LiteralPath $linkPath) {
    $existing = Get-Item -LiteralPath $linkPath -Force
    if (($existing.Attributes -band [IO.FileAttributes]::ReparsePoint) -eq 0) {
        throw "A real VST3 folder already exists at '$linkPath'. It was left untouched. Remove or back it up manually before installing."
    }

    $target = $existing.Target
    if ($target -and ($target -ne $destination)) {
        throw "A different link already exists at '$linkPath' and points to '$target'. It was left untouched."
    }

    if ($target -eq $destination) {
        Remove-Item -LiteralPath $linkPath -Force
    }
}

if (Test-Path -LiteralPath $staging) { Remove-Item -LiteralPath $staging -Recurse -Force }
if (Test-Path -LiteralPath $backup) { Remove-Item -LiteralPath $backup -Recurse -Force }

Copy-Item -LiteralPath $source -Destination $staging -Recurse

if (Test-Path -LiteralPath $destination) {
    Move-Item -LiteralPath $destination -Destination $backup
}

try {
    Move-Item -LiteralPath $staging -Destination $destination
    New-Item -ItemType SymbolicLink -Path $linkPath -Target $destination | Out-Null
    if (Test-Path -LiteralPath $backup) { Remove-Item -LiteralPath $backup -Recurse -Force }
}
catch {
    if (Test-Path -LiteralPath $linkPath) { Remove-Item -LiteralPath $linkPath -Force }
    if (Test-Path -LiteralPath $destination) { Remove-Item -LiteralPath $destination -Recurse -Force }
    if (Test-Path -LiteralPath $backup) { Move-Item -LiteralPath $backup -Destination $destination }
    throw
}

# Copy the optional photo-skin library into the user-writable folder.
# Existing user files are never overwritten by an update.
$packageRoot = Split-Path -Parent $source
$bundledSkins = Join-Path $packageRoot "Skins"
$userSkinDirectory = Join-Path $env:APPDATA "Hunterice Audio\GBDV-1\Skins"
if (Test-Path -LiteralPath $bundledSkins -PathType Container) {
    New-Item -ItemType Directory -Force -Path $userSkinDirectory | Out-Null
    Get-ChildItem -LiteralPath $bundledSkins -File | ForEach-Object {
        $userFile = Join-Path $userSkinDirectory $_.Name
        if (-not (Test-Path -LiteralPath $userFile)) {
            Copy-Item -LiteralPath $_.FullName -Destination $userFile
        }
    }
    Write-Host "Photo skins installed to: $userSkinDirectory"
}

Write-Host ""
Write-Host "Hunterice Records - GBDV-1 installed successfully."
Write-Host "Real plugin files: $destination"
Write-Host "FL Studio VST3 link: $linkPath"
Write-Host "Next: open FL Studio > Options > Manage plugins > Find installed plugins."
Write-Host "The plugin files stay on the selected drive. The C: entry is only a symbolic link."
