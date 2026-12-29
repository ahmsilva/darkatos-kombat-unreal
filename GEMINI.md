# Regras do projeto Darkatos (Unreal Engine 5.9)

## Como abrir o jogo

- **NUNCA abra o jogo via `Ferramentas\jogar.ps1` nem `Jogar.bat`**: o `Start-Process` dentro do script morre ou some assim que o PowerShell termina, e o André não consegue ver a janela.
- **Sempre abra o executável compilado diretamente**, usando `Start-Process ... -Wait` com `BypassSandbox: true` e `IsDaemon: true` (sem `-Wait`, o PowerShell encerra imediatamente após disparar o GUI e o Job Object fecha o processo do jogo antes da janela aparecer):
  ```powershell
  Start-Process -FilePath "C:\Program Files\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe" -ArgumentList '"c:\Users\andre\darkatos-unreal\Darkatos.uproject" -game "-DisablePlugins=c:\Users\andre\darkatos-unreal\Ferramentas\sem_uso.txt" -windowed' -Wait
  ```
- Antes de abrir, garanta que as alterações de C++ foram compiladas (`Ferramentas\montar.ps1 -SoCompilar`). Depois de iniciar, confira se o processo `UnrealEditor` permanece aberto com janela visível.

## Quem testa é o André

- Não rode os testes do jogo (`-DKTeste`, `-DKEnsaio`, `-DKMedir`), não tire fotos nem meça desempenho, a não ser que o André peça.
- Compile sempre o que mudou em C++ e corrija erros de compilação antes de entregar.
- Ao entregar, diga em poucas linhas o que mudou, o que vale olhar no jogo e que não foi testado em jogo.
