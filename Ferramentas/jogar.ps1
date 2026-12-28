# Abre o jogo direto, sem o editor, em janela: em tela cheia a imagem some em PC com AMD e dois monitores. Opcional: argumentos extras do Unreal, por exemplo -fullscreen
$projeto = Join-Path (Split-Path $PSScriptRoot -Parent) 'Darkatos.uproject'
$versao = (Get-Content $projeto -Raw | ConvertFrom-Json).EngineAssociation
$lista = 'C:\ProgramData\Epic\UnrealEngineLauncher\LauncherInstalled.dat'
$ue = $null
if (Test-Path $lista) { $ue = ((Get-Content $lista -Raw | ConvertFrom-Json).InstallationList | Where-Object { $_.AppName -eq "UE_$versao" } | Select-Object -First 1).InstallLocation }
if (-not $ue) { $ue = @((Get-ItemProperty "HKLM:\SOFTWARE\EpicGames\Unreal Engine\$versao" -ErrorAction SilentlyContinue).InstalledDirectory, "$env:ProgramFiles\Epic Games\UE_$versao") | Where-Object { $_ -and (Test-Path "$_\Engine\Binaries\Win64\UnrealEditor.exe") } | Select-Object -First 1 } # a lista do Launcher some de vez em quando
if (-not $ue) { Write-Host "Instale o Unreal Engine $versao pelo Epic Games Launcher."; exit 1 }
$semUso = Join-Path $PSScriptRoot 'sem_uso.txt' # extensoes do Unreal que o jogo nao usa, uma por linha: so ficam desligadas aqui, no editor continua tudo igual
$modo = @(if ($args -notcontains '-fullscreen') { '-windowed' })
Start-Process "$ue\Engine\Binaries\Win64\UnrealEditor.exe" -ArgumentList (@("`"$projeto`"", '-game', "-DisablePlugins=`"$semUso`"") + $modo + $args)
