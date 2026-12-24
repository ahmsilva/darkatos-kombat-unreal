# Confere se as regras do porte dao o mesmo resultado que o jogo do navegador, quadro a quadro.
# Uso: powershell -ExecutionPolicy Bypass -File Ferramentas\comparar\comparar.ps1 -Jogo <pasta do darkatos-kombat> [-Lutas 2]
param([Parameter(Mandatory)][string]$Jogo, [int]$Lutas = 2)
$vs = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -prerelease -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $vs) { Write-Host 'Falta o Visual Studio com C++.'; exit 1 }
$tmp = Join-Path $env:TEMP 'darkatos-comparar'
New-Item -ItemType Directory -Force "$tmp\obj" | Out-Null
$bat = "@call `"$vs\VC\Auxiliary\Build\vcvars64.bat`" >nul 2>nul`r`n@cl /nologo /std:c++20 /utf-8 /EHsc /O2 /MP /W4 /wd4458 /wd4459 /DDK_COMPARAR /Fo`"$tmp\obj\\`" /Fe`"$tmp\comparar.exe`" `"$PSScriptRoot\comparar.cpp`" `"$PSScriptRoot\..\..\Source\Darkatos\Regras\*.cpp`""
[IO.File]::WriteAllText("$tmp\compila.bat", $bat, [Text.Encoding]::Default)
& cmd /c "$tmp\compila.bat"
if ($LASTEXITCODE) { Write-Host 'Nao compilou.'; exit 1 }
$env:JOGO = (Resolve-Path $Jogo).Path -replace '\\', '/'
node "$PSScriptRoot\comparar.mjs" "$tmp\comparar.exe" $tmp $Lutas
exit $LASTEXITCODE
