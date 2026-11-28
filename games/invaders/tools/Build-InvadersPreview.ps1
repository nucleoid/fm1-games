# SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
& (Join-Path $PSScriptRoot 'Build-Web.ps1') -LocalPreview
$wasm = [Convert]::ToBase64String([IO.File]::ReadAllBytes((Join-Path $root 'build/web/simulator.wasm')))
$html = [IO.File]::ReadAllText((Join-Path $PSScriptRoot 'Invaders.html.in')).Replace('__WASM__', $wasm)
$out = Join-Path $root 'build/preview/FM1-Invaders.html'
[IO.File]::WriteAllText($out, $html, (New-Object Text.UTF8Encoding $false))
Write-Host "Game simulator: $out"
