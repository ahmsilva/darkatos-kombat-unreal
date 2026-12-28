#include "DKJanela.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Widgets/SWindow.h"

void DKJanela::Acertar()
{
	if (GIsEditor || !GEngine || !GEngine->GameViewport) return;
	const TSharedPtr<SWindow> J = GEngine->GameViewport->GetWindow(); if (!J.IsValid() || !J->GetNativeWindow().IsValid() || J->IsWindowMinimized() || J->IsWindowMaximized() || J->GetWindowMode() != EWindowMode::Windowed) return;
	const FSlateRect M = J->GetFullScreenInfo(); const FVector2f Monitor(M.Right - M.Left, M.Bottom - M.Top), Tem = J->GetClientSizeInScreen(); if (Monitor.X < 64 || Monitor.Y < 64 || Tem.X < Monitor.X || Tem.Y < Monitor.Y) return;
	J->ReshapeWindow(FVector2f(M.Left, M.Top) + Monitor * 0.125f, Monitor * 0.75f);
	UE_LOG(LogTemp, Display, TEXT("TELA: janela maior que o espaço do monitor de %.0f x %.0f, passei para 3/4"), Monitor.X, Monitor.Y);
}
