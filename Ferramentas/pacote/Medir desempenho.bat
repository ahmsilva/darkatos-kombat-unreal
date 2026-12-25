@echo off
chcp 65001 >nul
cd /d "%~dp0"
echo O jogo vai abrir e lutar sozinho por cerca de 1 minuto. Nao mexa em nada.
if exist resultado.txt del resultado.txt
start "" /wait Darkatos.exe -DKMedir
if exist resultado.txt (start "" notepad resultado.txt) else (echo O jogo fechou antes do fim. Tire uma foto desta tela e mande para quem te passou o jogo. & pause)
