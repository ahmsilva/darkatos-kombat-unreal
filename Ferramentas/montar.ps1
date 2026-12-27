# Compila o jogo e importa lutadores, sons e materiais. Feche o editor antes. Uso: powershell -ExecutionPolicy Bypass -File Ferramentas\montar.ps1 [-SoCompilar]
param([switch]$SoCompilar)
$projeto = Join-Path (Split-Path $PSScriptRoot -Parent) 'Darkatos.uproject'
$versao = (Get-Content $projeto -Raw | ConvertFrom-Json).EngineAssociation
$lista = 'C:\ProgramData\Epic\UnrealEngineLauncher\LauncherInstalled.dat'
$ue = $null
if (Test-Path $lista) { $ue = ((Get-Content $lista -Raw | ConvertFrom-Json).InstallationList | Where-Object { $_.AppName -eq "UE_$versao" } | Select-Object -First 1).InstallLocation }
if (-not $ue) { $ue = @((Get-ItemProperty "HKLM:\SOFTWARE\EpicGames\Unreal Engine\$versao" -ErrorAction SilentlyContinue).InstalledDirectory, "$env:ProgramFiles\Epic Games\UE_$versao") | Where-Object { $_ -and (Test-Path "$_\Engine\Binaries\Win64\UnrealEditor.exe") } | Select-Object -First 1 } # a lista do Launcher some de vez em quando
if (-not $ue) { Write-Host "Instale o Unreal Engine $versao pelo Epic Games Launcher."; exit 1 }
& "$ue\Engine\Build\BatchFiles\Build.bat" DarkatosEditor Win64 Development "-Project=$projeto" -WaitMutex
if ($LASTEXITCODE) { Write-Host 'A compilacao falhou.'; exit $LASTEXITCODE }
if ($SoCompilar) { exit 0 }
$script = (Join-Path $PSScriptRoot 'importar.py') -replace '\\', '/'
& "$ue\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" $projeto -run=pythonscript "-script=$script" -AllowCommandletRendering -unattended -nosplash -stdout -FullStdOutLogOutput | Select-String 'IMPORTAR:|Lutador |LogPython: Error'
