# Abre o jogo direto, sem o editor. Opcional: argumentos extras do Unreal, por exemplo -windowed
$projeto = Join-Path (Split-Path $PSScriptRoot -Parent) 'Darkatos.uproject'
$versao = (Get-Content $projeto -Raw | ConvertFrom-Json).EngineAssociation
$lista = 'C:\ProgramData\Epic\UnrealEngineLauncher\LauncherInstalled.dat'
$ue = $null
if (Test-Path $lista) { $ue = ((Get-Content $lista -Raw | ConvertFrom-Json).InstallationList | Where-Object { $_.AppName -eq "UE_$versao" } | Select-Object -First 1).InstallLocation }
if (-not $ue) { Write-Host "Instale o Unreal Engine $versao pelo Epic Games Launcher."; exit 1 }
Start-Process "$ue\Engine\Binaries\Win64\UnrealEditor.exe" -ArgumentList (@("`"$projeto`"", '-game', '-fullscreen') + $args)
