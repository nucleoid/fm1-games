# SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
[CmdletBinding()]
param([string]$WasiSdk = $env:FM1_WASI_SDK)
$ErrorActionPreference = 'Stop'
$root = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..'))
if (!$WasiSdk) { $WasiSdk = Join-Path $root 'build/tools/wasi-sdk-27.0-x86_64-windows' }
Push-Location -LiteralPath $root
try {
    [IO.Directory]::CreateDirectory((Join-Path $root 'build')) | Out-Null
    & (Join-Path $WasiSdk 'bin/clang.exe') -std=c11 -O2 -Wall -Wextra -Werror -I app -I sdk/include app/extras.c tests/extras_test.c -o build/extras-test.wasm
    if ($LASTEXITCODE -ne 0) { throw 'Game rule test compilation failed.' }
    node -e "const fs=require('fs'),{WASI}=require('node:wasi');const w=new WASI({version:'preview1'});w.start(new WebAssembly.Instance(new WebAssembly.Module(fs.readFileSync('build/extras-test.wasm')),{wasi_snapshot_preview1:w.wasiImport}));"
    if ($LASTEXITCODE -ne 0) { throw 'Game rule tests failed.' }
    node tests/extras_simulator_test.cjs
    if ($LASTEXITCODE -ne 0) { throw 'Game simulator tests failed.' }
} finally { Pop-Location }
