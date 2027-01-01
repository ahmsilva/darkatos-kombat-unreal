# Regras do projeto

## Quem testa é o André

O Claude implementa com atenção para não errar e entrega. Quem testa é o André, no jogo. Testar tudo antes de entregar faz as mudanças demorarem a chegar.

- Não rode os testes do jogo (`-DKTeste`, `-DKEnsaio`, `-DKMedir`), não tire fotos nem meça desempenho, a não ser que o André peça.
- Capriche antes: leia o código em volta, entenda a causa e releia a própria mudança.
- Compile o que mudou, para o jogo abrir com a novidade. Erro de compilação se corrige antes de entregar.
- Ao entregar, diga em poucas linhas o que mudou, o que vale olhar no jogo e que não foi testado.

## Como abrir o jogo

- **NUNCA abra o jogo via `Ferramentas\jogar.ps1` nem `Jogar.bat`**: quando o PowerShell encerra, o processo filho é fechado ou fica invisível e o André não vê a janela.
- **Sempre abra o executável compilado diretamente** usando `Start-Process -FilePath "C:\Program Files\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe" -ArgumentList '"c:\Users\andre\darkatos-unreal\Darkatos.uproject" -game "-DisablePlugins=c:\Users\andre\darkatos-unreal\Ferramentas\sem_uso.txt"' -Wait` (sem `-windowed`: o André quer tela cheia), com `BypassSandbox: true` e `IsDaemon: true` (sem `-Wait`, o PowerShell termina na hora e o processo do jogo é encerrado antes da janela aparecer), confirmando depois via `Get-Process` que o `UnrealEditor` está aberto com `MainWindowHandle` válido.
