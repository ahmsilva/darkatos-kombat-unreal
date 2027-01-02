# Abre o jogo direto, sem o editor, em tela cheia, sempre na versao atual: se o codigo mudou desde a ultima compilacao, compila antes. Opcional: argumentos extras do Unreal, por exemplo -windowed, para abrir em janela
$projeto = Join-Path (Split-Path $PSScriptRoot -Parent) 'Darkatos.uproject'
$versao = (Get-Content $projeto -Raw | ConvertFrom-Json).EngineAssociation
$lista = 'C:\ProgramData\Epic\UnrealEngineLauncher\LauncherInstalled.dat'
$ue = $null
if (Test-Path $lista) { $ue = ((Get-Content $lista -Raw | ConvertFrom-Json).InstallationList | Where-Object { $_.AppName -eq "UE_$versao" } | Select-Object -First 1).InstallLocation }
if (-not $ue) { $ue = @((Get-ItemProperty "HKLM:\SOFTWARE\EpicGames\Unreal Engine\$versao" -ErrorAction SilentlyContinue).InstalledDirectory, "$env:ProgramFiles\Epic Games\UE_$versao") | Where-Object { $_ -and (Test-Path "$_\Engine\Binaries\Win64\UnrealEditor.exe") } | Select-Object -First 1 } # a lista do Launcher some de vez em quando
if (-not $ue) { Write-Host "Instale o Unreal Engine $versao pelo Epic Games Launcher."; exit 1 }
$semUso = Join-Path $PSScriptRoot 'sem_uso.txt' # extensoes do Unreal que o jogo nao usa, uma por linha: so ficam desligadas aqui, no editor continua tudo igual
# as imagens, os sons e os modelos ja sao lidos direto de Content; so o codigo precisa virar DLL
$raiz = Split-Path $PSScriptRoot -Parent
$dll = Get-Item (Join-Path $raiz 'Binaries\Win64\UnrealEditor-Darkatos.dll') -ErrorAction SilentlyContinue
$novo = Get-ChildItem (Join-Path $raiz 'Source') -Recurse -File | Sort-Object LastWriteTime -Descending | Select-Object -First 1
if (-not $dll -or $novo.LastWriteTime -gt $dll.LastWriteTime) {
	if (Get-Process UnrealEditor -ErrorAction SilentlyContinue) { Write-Host 'O codigo mudou, mas o jogo ou o editor ja esta aberto e nao da para compilar. Feche-o e abra de novo para ver a novidade.'; Start-Sleep 4 }
	else {
		Write-Host 'O jogo tem novidade. Atualizando, pode levar alguns minutos...'
		& powershell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $PSScriptRoot 'montar.ps1') -SoCompilar
		if ($LASTEXITCODE) {
			if (-not $dll) { Write-Host 'Nao consegui compilar o jogo.'; exit 1 }
			Write-Host ''; Write-Host 'Nao consegui atualizar: o erro esta acima. Aperte Enter para jogar a versao anterior.'; [void](Read-Host)
		}
	}
}
Write-Host 'Abrindo o Darkatos...'
Start-Process "$ue\Engine\Binaries\Win64\UnrealEditor.exe" -ArgumentList (@("`"$projeto`"", '-game', "-DisablePlugins=`"$semUso`"") + $args)
