# SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
[CmdletBinding()]
param([string]$WasiSdk = $env:FM1_WASI_SDK)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
Push-Location -LiteralPath $root
try {
    $hash = (Get-FileHash games/arcade/app/board/fm1_input.h).Hash
    foreach ($game in @('invaders','rhythm','blackout')) {
        if ((Get-FileHash "games/$game/app/board/fm1_input.h").Hash -ne $hash) { throw "Input decoder differs: $game" }
    }
    [IO.Directory]::CreateDirectory((Join-Path $root 'build')) | Out-Null
    & (Join-Path $WasiSdk 'bin/clang.exe') -std=c11 -O2 -DFM1_HOST_TEST -Wall -Wextra -Werror -Wno-unused-function -I games/arcade/sdk/include tests/encoder_test.c -o build/encoder-test.wasm
    if ($LASTEXITCODE -ne 0) { throw 'Encoder test compilation failed.' }
    node -e "const fs=require('fs'),{WASI}=require('node:wasi');const w=new WASI({version:'preview1'});w.start(new WebAssembly.Instance(new WebAssembly.Module(fs.readFileSync('build/encoder-test.wasm')),{wasi_snapshot_preview1:w.wasiImport}));"
    if ($LASTEXITCODE -ne 0) { throw 'Encoder tests failed.' }
} finally { Pop-Location }
