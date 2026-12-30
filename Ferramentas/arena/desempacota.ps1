# Compila desempacota.cpp na pasta pedida, com o Visual Studio e a biblioteca Oodle que vêm com o Unreal. Quem chama é arvore.mjs
param([string]$Saida, [string]$Unreal = "C:\Program Files\Epic Games\UE_5.9")
$vs = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -prerelease -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
$sdk = Get-ChildItem "$Unreal\Engine\Source\Runtime\OodleDataCompression\Sdks" -Directory | Sort-Object Name | Select-Object -Last 1 -ExpandProperty FullName
$bat = "@call `"$vs\VC\Auxiliary\Build\vcvars64.bat`" >nul 2>nul`r`n@cl /nologo /std:c++20 /EHsc /O2 /MD /utf-8 /I`"$sdk\include`" /Fo`"$Saida\\`" /Fe`"$Saida\desempacota.exe`" `"$PSScriptRoot\desempacota.cpp`" `"$sdk\lib\Win64\oo2core_win64.lib`""
[IO.File]::WriteAllText("$Saida\desempacota.bat", $bat, [Text.Encoding]::Default); & cmd /c "$Saida\desempacota.bat"; exit $LASTEXITCODE
