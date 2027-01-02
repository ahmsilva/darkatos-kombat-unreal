# Cria na area de trabalho o atalho do jogo, que abre sempre a versao atual (Jogar.bat). Uso: powershell -ExecutionPolicy Bypass -File Ferramentas\atalho.ps1
$raiz = Split-Path $PSScriptRoot -Parent
$onde = Join-Path ([Environment]::GetFolderPath('Desktop')) 'Darkatos Kombat.lnk'
$a = (New-Object -ComObject WScript.Shell).CreateShortcut($onde)
$a.TargetPath = "$env:SystemRoot\System32\cmd.exe" # o Windows nao deixa fixar na barra de tarefas um atalho que aponta direto para um .bat
$a.Arguments = '/c "' + (Join-Path $raiz 'Jogar.bat') + '"'
$a.WorkingDirectory = $raiz
$a.IconLocation = (Join-Path $PSScriptRoot 'telas\darkatos.ico') + ',0'
$a.Description = 'Darkatos Kombat, sempre na versao atual'
$a.Save()
Write-Host "Atalho criado: $onde"
