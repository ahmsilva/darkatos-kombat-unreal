# Gera em Pacote\ o jogo pronto para mandar aos amigos: roda sem o Unreal instalado.
$raiz = Split-Path $PSScriptRoot -Parent
$projeto = Join-Path $raiz 'Darkatos.uproject'
$versao = (Get-Content $projeto -Raw | ConvertFrom-Json).EngineAssociation
$lista = 'C:\ProgramData\Epic\UnrealEngineLauncher\LauncherInstalled.dat'
$ue = $null
if (Test-Path $lista) { $ue = ((Get-Content $lista -Raw | ConvertFrom-Json).InstallationList | Where-Object { $_.AppName -eq "UE_$versao" } | Select-Object -First 1).InstallLocation }
if (-not $ue) { $ue = @((Get-ItemProperty "HKLM:\SOFTWARE\EpicGames\Unreal Engine\$versao" -ErrorAction SilentlyContinue).InstalledDirectory, "$env:ProgramFiles\Epic Games\UE_$versao") | Where-Object { $_ -and (Test-Path "$_\Engine\Binaries\Win64\UnrealEditor.exe") } | Select-Object -First 1 } # a lista do Launcher some de vez em quando
if (-not $ue) { Write-Host "Instale o Unreal Engine $versao pelo Epic Games Launcher."; exit 1 }
$inicio = Get-Date
& "$ue\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun "-project=$projeto" -noP4 -platform=Win64 -clientconfig=Shipping -build -cook -stage -pak -iostore -compressed -prereqs -nodebuginfo -archive "-archivedirectory=$raiz\Pacote" -utf8output -unattended
if ($LASTEXITCODE) { Write-Host 'O pacote falhou.'; exit $LASTEXITCODE }
$mudou = @(Get-ChildItem (Join-Path $raiz 'Source') -Recurse -Filter *.h | Where-Object { $_.LastWriteTime -gt $inicio }) # ver montar.ps1
if ($mudou) { $mudou | ForEach-Object { $_.LastWriteTime = Get-Date }; Write-Host "Nao mande este pacote: mudou durante a compilacao $($mudou.Name -join ', '). Rode de novo."; exit 1 }
Copy-Item (Join-Path $PSScriptRoot 'pacote\*') "$raiz\Pacote\Windows" -Force
Write-Host "Pronto: $raiz\Pacote\Windows"
