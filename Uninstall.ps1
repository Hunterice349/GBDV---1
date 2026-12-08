[CmdletBinding()]
param(
    [string]$InstallRoot = "D:\Hunterice Audio\VST3",
    [switch]$RemovePluginFiles
)

$ErrorActionPreference = "Stop"
$pluginName = "Hunterice Records - GBDV-1.vst3"
$destination = Join-Path ([IO.Path]::GetFullPath($InstallRoot)) $pluginName
$linkPath = Join-Path (Join-Path $env:ProgramFiles "Common Files\VST3") $pluginName

$identity = [Security.Principal.WindowsIdentity]::GetCurrent()
$principal = [Security.Principal.WindowsPrincipal]::new($identity)
if (-not $principal.IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)) {
    throw "Run this uninstaller from an elevated PowerShell window (Run as administrator)."
}

if (Test-Path -LiteralPath $linkPath) {
    $entry = Get-Item -LiteralPath $linkPath -Force
    if (($entry.Attributes -band [IO.FileAttributes]::ReparsePoint) -eq 0) {
        throw "The VST3 entry is not a symbolic link. It was left untouched: $linkPath"
    }
    if ($entry.Target -and ($entry.Target -ne $destination)) {
        throw "The link points somewhere else ('$($entry.Target)'). It was left untouched."
    }
    Remove-Item -LiteralPath $linkPath -Force
}

if ($RemovePluginFiles -and (Test-Path -LiteralPath $destination)) {
    Remove-Item -LiteralPath $destination -Recurse -Force
}

Write-Host "VST3 system link removed."
if ($RemovePluginFiles) {
    Write-Host "Plugin files removed from: $destination"
} else {
    Write-Host "Plugin files were kept at: $destination"
}
