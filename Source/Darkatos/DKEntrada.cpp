#include "DKEntrada.h"
#include "DKControleHid.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/PlatformProcess.h"
#include "HAL/PlatformTime.h"
#include "InputCoreTypes.h"
#include "Misc/App.h"
#if PLATFORM_WINDOWS
#include "Windows/WindowsApplication.h"
#include "Windows/AllowWindowsPlatformTypes.h"
#include <Xinput.h>
#include "Windows/HideWindowsPlatformTypes.h"
#else
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "GenericPlatform/InputDeviceRegistry.h"
#endif

namespace
{
#if PLATFORM_WINDOWS
	/** nome do navegador para cada tecla, pelo lugar físico: Num Lock e Shift não trocam o teclado numérico por setas */
	const char* Codigo(uint32 Lugar, bool bExtra)
	{
		static const TMap<uint32, const char*> Simples = {
			{ 0x01, "Escape" }, { 0x0F, "Tab" }, { 0x1C, "Enter" }, { 0x39, "Space" }, { 0x2A, "ShiftLeft" }, { 0x36, "ShiftRight" },
			{ 0x10, "KeyQ" }, { 0x11, "KeyW" }, { 0x12, "KeyE" }, { 0x13, "KeyR" }, { 0x14, "KeyT" }, { 0x15, "KeyY" }, { 0x16, "KeyU" }, { 0x17, "KeyI" }, { 0x18, "KeyO" }, { 0x19, "KeyP" },
			{ 0x1E, "KeyA" }, { 0x1F, "KeyS" }, { 0x20, "KeyD" }, { 0x21, "KeyF" }, { 0x22, "KeyG" }, { 0x23, "KeyH" }, { 0x24, "KeyJ" }, { 0x25, "KeyK" }, { 0x26, "KeyL" },
			{ 0x2C, "KeyZ" }, { 0x2D, "KeyX" }, { 0x2E, "KeyC" }, { 0x2F, "KeyV" }, { 0x30, "KeyB" }, { 0x31, "KeyN" }, { 0x32, "KeyM" },
			{ 0x47, "Numpad7" }, { 0x48, "Numpad8" }, { 0x49, "Numpad9" }, { 0x4B, "Numpad4" }, { 0x4C, "Numpad5" }, { 0x4D, "Numpad6" }, { 0x4E, "NumpadAdd" }, { 0x4A, "NumpadSubtract" }, { 0x4F, "Numpad1" }, { 0x50, "Numpad2" }, { 0x51, "Numpad3" }, { 0x52, "Numpad0" }, { 0x53, "NumpadDecimal" }, { 0x37, "NumpadMultiply" },
			{ 0x3D, "F3" }, { 0x3E, "F4" }, { 0x40, "F6" } };
		static const TMap<uint32, const char*> Extras = { { 0x1C, "NumpadEnter" }, { 0x48, "ArrowUp" }, { 0x50, "ArrowDown" }, { 0x4B, "ArrowLeft" }, { 0x4D, "ArrowRight" }, { 0x47, "Home" }, { 0x4F, "End" }, { 0x49, "PageUp" }, { 0x51, "PageDown" } };
		const char* const* C = (bExtra ? Extras : Simples).Find(Lugar); return C ? *C : nullptr;
	}
	using FLeXInput = DWORD(WINAPI*)(DWORD, XINPUT_STATE*);
	FLeXInput XInput()
	{
		static const FLeXInput F = [] { void* D = nullptr; for (const TCHAR* N : { TEXT("xinput1_4.dll"), TEXT("xinput9_1_0.dll") }) if (!D) D = FPlatformProcess::GetDllHandle(N); return D ? reinterpret_cast<FLeXInput>(FPlatformProcess::GetDllExport(D, TEXT("XInputGetState"))) : nullptr; }();
		return F;
	}
	bool LerXbox(int32 Qual, dk::Controle& N)
	{
		XINPUT_STATE S; FMemory::Memzero(S); if (!XInput() || XInput()(Qual, &S) != ERROR_SUCCESS) return false;
		N = dk::Controle(); N.ligado = true; const XINPUT_GAMEPAD& G = S.Gamepad; static const WORD Mapa[16] = { XINPUT_GAMEPAD_A, XINPUT_GAMEPAD_B, XINPUT_GAMEPAD_X, XINPUT_GAMEPAD_Y, XINPUT_GAMEPAD_LEFT_SHOULDER, XINPUT_GAMEPAD_RIGHT_SHOULDER, 0, 0, XINPUT_GAMEPAD_BACK, XINPUT_GAMEPAD_START, XINPUT_GAMEPAD_LEFT_THUMB, XINPUT_GAMEPAD_RIGHT_THUMB, XINPUT_GAMEPAD_DPAD_UP, XINPUT_GAMEPAD_DPAD_DOWN, XINPUT_GAMEPAD_DPAD_LEFT, XINPUT_GAMEPAD_DPAD_RIGHT };
		for (int32 k = 0; k < 16; k++) N.b[k] = Mapa[k] && (G.wButtons & Mapa[k]);
		N.b[6] = G.bLeftTrigger > 76; N.b[7] = G.bRightTrigger > 76; // 0,3 do curso
		auto Eixo = [](SHORT V) { return FMath::Clamp(V / 32767.0, -1.0, 1.0); };
		N.eixo[0] = Eixo(G.sThumbLX); N.eixo[1] = -Eixo(G.sThumbLY); N.eixo[2] = Eixo(G.sThumbRX); N.eixo[3] = -Eixo(G.sThumbRY); // para cima é negativo, como no navegador
		return true;
	}
#else
	/** fora do Windows a tecla vem do próprio Unreal; aqui ela ganha o nome do navegador */
	const char* Codigo(const FKeyEvent& E)
	{
		if (E.GetKeyCode() == 0x40000058u) return "NumpadEnter"; // SDLK_KP_ENTER: o Unreal chama os dois de Enter
		static const TMap<FKey, const char*> Nomes = {
			{ EKeys::Escape, "Escape" }, { EKeys::Tab, "Tab" }, { EKeys::Enter, "Enter" }, { EKeys::SpaceBar, "Space" }, { EKeys::LeftShift, "ShiftLeft" }, { EKeys::RightShift, "ShiftRight" },
			{ EKeys::Q, "KeyQ" }, { EKeys::W, "KeyW" }, { EKeys::E, "KeyE" }, { EKeys::R, "KeyR" }, { EKeys::T, "KeyT" }, { EKeys::Y, "KeyY" }, { EKeys::U, "KeyU" }, { EKeys::I, "KeyI" }, { EKeys::O, "KeyO" }, { EKeys::P, "KeyP" },
			{ EKeys::A, "KeyA" }, { EKeys::S, "KeyS" }, { EKeys::D, "KeyD" }, { EKeys::F, "KeyF" }, { EKeys::G, "KeyG" }, { EKeys::H, "KeyH" }, { EKeys::J, "KeyJ" }, { EKeys::K, "KeyK" }, { EKeys::L, "KeyL" },
			{ EKeys::Z, "KeyZ" }, { EKeys::X, "KeyX" }, { EKeys::C, "KeyC" }, { EKeys::V, "KeyV" }, { EKeys::B, "KeyB" }, { EKeys::N, "KeyN" }, { EKeys::M, "KeyM" },
			{ EKeys::NumPadZero, "Numpad0" }, { EKeys::NumPadOne, "Numpad1" }, { EKeys::NumPadTwo, "Numpad2" }, { EKeys::NumPadThree, "Numpad3" }, { EKeys::NumPadFour, "Numpad4" }, { EKeys::NumPadFive, "Numpad5" }, { EKeys::NumPadSix, "Numpad6" }, { EKeys::NumPadSeven, "Numpad7" }, { EKeys::NumPadEight, "Numpad8" }, { EKeys::NumPadNine, "Numpad9" }, { EKeys::Add, "NumpadAdd" }, { EKeys::Subtract, "NumpadSubtract" }, { EKeys::Decimal, "NumpadDecimal" }, { EKeys::Multiply, "NumpadMultiply" },
			{ EKeys::Up, "ArrowUp" }, { EKeys::Down, "ArrowDown" }, { EKeys::Left, "ArrowLeft" }, { EKeys::Right, "ArrowRight" }, { EKeys::Home, "Home" }, { EKeys::End, "End" }, { EKeys::F3, "F3" }, { EKeys::F4, "F4" }, { EKeys::F6, "F6" }, { EKeys::PageUp, "PageUp" }, { EKeys::PageDown, "PageDown" } };
		const char* const* C = Nomes.Find(E.GetKey()); return C ? *C : nullptr;
	}
	bool LerXbox(int32, dk::Controle&) { return false; } // sem XInput: todos chegam por DoUnreal
#endif
	bool Algum(const FDKPad* Pads, int32 Fonte) { for (int32 i = 0; i < FDKEntrada::MaxPads; i++) if (Pads[i].Fonte == Fonte) return true; return false; }
	EDKAcao Pedido(const dk::Controle& C)
	{
		if (!C.ligado) return EDKAcao::Nada;
		if (C.b[0]) return EDKAcao::Ok;
		if (C.b[1]) return EDKAcao::Volta;
		if (C.b[9]) return EDKAcao::Menu;
		if (C.b[4]) return EDKAcao::NivelMenos;
		if (C.b[5]) return EDKAcao::NivelMais;
		if (C.b[3]) return EDKAcao::Ajuda;
		if (C.b[14] || C.eixo[0] < -0.6) return EDKAcao::Esq;
		if (C.b[15] || C.eixo[0] > 0.6) return EDKAcao::Dir;
		if (C.b[12] || C.eixo[1] < -0.6) return EDKAcao::Cima;
		if (C.b[13] || C.eixo[1] > 0.6) return EDKAcao::Baixo;
		return EDKAcao::Nada;
	}
}

#if PLATFORM_WINDOWS
/** ouve o Windows direto: só ele sabe em que lugar do teclado a tecla está */
class FDKTeclado : public IWindowsMessageHandler
{
public:
	explicit FDKTeclado(FDKEntrada* D) : Dono(D) {}
	FDKEntrada* Dono;
	virtual bool ProcessMessage(HWND, uint32 Msg, WPARAM, LPARAM L, int32&) override
	{
		const bool bDesce = Msg == WM_KEYDOWN || Msg == WM_SYSKEYDOWN; if (!bDesce && Msg != WM_KEYUP && Msg != WM_SYSKEYUP) return false;
		const char* C = Codigo((L >> 16) & 0xFF, (L >> 24) & 1);
		auto Baixa = [](int32 V) { return (::GetKeyState(V) & 0x8000) != 0; };
		if (C) Dono->Tecla(C, bDesce, bDesce && ((L >> 30) & 1), Baixa(VK_CONTROL) || Baixa(VK_MENU) || Baixa(VK_LWIN) || Baixa(VK_RWIN));
		return false;
	}
};
#else
class FDKTeclado {};

void FDKEntrada::BotaoDoUnreal(const FKeyEvent& E, bool bDesce)
{
	/* os gatilhos ficam de fora: valem pelo curso, em HandleAnalogInputEvent */
	static const TMap<FKey, int32> Mapa = {
		{ EKeys::Gamepad_FaceButton_Bottom, 0 }, { EKeys::Gamepad_FaceButton_Right, 1 }, { EKeys::Gamepad_FaceButton_Left, 2 }, { EKeys::Gamepad_FaceButton_Top, 3 },
		{ EKeys::Gamepad_LeftShoulder, 4 }, { EKeys::Gamepad_RightShoulder, 5 }, { EKeys::Gamepad_Special_Left, 8 }, { EKeys::Gamepad_Special_Right, 9 }, { EKeys::Gamepad_LeftThumbstick, 10 }, { EKeys::Gamepad_RightThumbstick, 11 },
		{ EKeys::Gamepad_DPad_Up, 12 }, { EKeys::Gamepad_DPad_Down, 13 }, { EKeys::Gamepad_DPad_Left, 14 }, { EKeys::Gamepad_DPad_Right, 15 } };
	if (const int32* B = Mapa.Find(E.GetKey())) Vindos.FindOrAdd(E.GetInputDeviceId().GetId()).b[*B] = bDesce;
}

TArray<FDKAparelho> FDKEntrada::DoUnreal()
{
	TArray<FDKAparelho> Sai; TArray<FInputDeviceId> Todos; IPlatformInputDeviceMapper::Get().GetAllConnectedInputDevices(Todos);
	Todos.Sort([](const FInputDeviceId& A, const FInputDeviceId& B) { return A.GetId() < B.GetId(); });
	TSet<int32> Presentes;
	for (const FInputDeviceId& D : Todos)
	{
		const TOptional<FInputDeviceDescriptor> F = FInputDeviceRegistry::FindDescriptor(D); if (!F || F->InputDeviceName != FName(TEXT("FLinuxApplication"))) continue; // teclado e mouse
		const int32 N = D.GetId(); Presentes.Add(N);
		FDKAparelho A; A.Id = 100 + N; A.Nome = F->HardwareDeviceIdentifier.ToString(); A.C = Vindos.FindOrAdd(N); A.C.ligado = true;
		for (const TCHAR* S : { TEXT("dualsense"), TEXT("dualshock"), TEXT("playstation"), TEXT("ps3"), TEXT("ps4"), TEXT("ps5") }) A.bPlaystation |= A.Nome.Contains(S);
		if (A.Nome.Contains(TEXT("xbox"))) A.Nome = TEXT("Controle de Xbox");
		Sai.Add(MoveTemp(A));
	}
	for (auto It = Vindos.CreateIterator(); It; ++It) if (!Presentes.Contains(It.Key())) It.RemoveCurrent(); // desligou: não volta com um botão preso
	return Sai;
}

void FDKEntrada::TeclaDoUnreal(const FKeyEvent& E, bool bDesce)
{
	if (E.GetKey().IsGamepadKey()) { BotaoDoUnreal(E, bDesce); return; }
	if (!bOuveTeclas) return;
	const uint32 K = E.GetKeyCode();
	if (bDesce) Embaixo.Add(K);
	else if (!Embaixo.Remove(K))
	{
		/* com o Num Lock desligado, 2, 4, 6 e 8 descem como seta e sobem como número: solta a seta, senão ela fica presa */
		const char* Seta = E.GetKey() == EKeys::NumPadEight ? "ArrowUp" : E.GetKey() == EKeys::NumPadTwo ? "ArrowDown" : E.GetKey() == EKeys::NumPadFour ? "ArrowLeft" : E.GetKey() == EKeys::NumPadSix ? "ArrowRight" : nullptr;
		if (Seta) Tecla(Seta, false);
	}
	if (const char* C = Codigo(E)) Tecla(C, bDesce, bDesce && E.IsRepeat(), E.IsControlDown() || E.IsAltDown() || E.IsCommandDown());
}
#endif

FDKEntrada::FDKEntrada() = default;
FDKEntrada::~FDKEntrada() = default;

void FDKEntrada::Ouvir()
{
	if (bOuvindo || !FSlateApplication::IsInitialized()) return;
	bOuvindo = true; FSlateApplication& A = FSlateApplication::Get(); A.RegisterInputPreProcessor(AsShared());
#if PLATFORM_WINDOWS
	Teclado = MakeUnique<FDKTeclado>(this);
	const bool bSoTesteCmd = FParse::Param(FCommandLine::Get(), TEXT("DKTeste"));
	if (const TSharedPtr<GenericApplication> W = A.GetPlatformApplication(); W && !bSoTesteCmd) static_cast<FWindowsApplication*>(W.Get())->AddMessageHandler(*Teclado);
	else Teclado.Reset();
#else
	bOuveTeclas = !FParse::Param(FCommandLine::Get(), TEXT("DKTeste"));
#endif
	OuveFoco = A.OnApplicationActivationStateChanged().AddRaw(this, &FDKEntrada::Foco);
}

void FDKEntrada::Parar()
{
	Hid.Reset();
	if (!bOuvindo || !FSlateApplication::IsInitialized()) return;
	bOuvindo = false; FSlateApplication& A = FSlateApplication::Get();
#if PLATFORM_WINDOWS
	if (Teclado) if (const TSharedPtr<GenericApplication> W = A.GetPlatformApplication()) static_cast<FWindowsApplication*>(W.Get())->RemoveMessageHandler(*Teclado);
#else
	bOuveTeclas = false; Embaixo.Reset();
#endif
	A.OnApplicationActivationStateChanged().Remove(OuveFoco); A.UnregisterInputPreProcessor(AsShared()); Teclado.Reset();
}

void FDKEntrada::Foco(bool bTem)
{
	if (bTem) return;
	bPerdeuFoco = true;
#if !PLATFORM_WINDOWS
	Embaixo.Reset();
#endif
}

void FDKEntrada::Tecla(const std::string& C, bool bDesce, bool bRepete, bool bAtalho)
{
	Teclas.Add({ C, bDesce, bRepete, bAtalho });
	if (bDesce && bControle && FPlatformTime::Seconds() - UltimoPad > 0.3) { bControle = false; bMudouAparelho = true; }
}

void FDKEntrada::Ler(float Dt, bool bTodos, const bool (&Usados)[MaxPads])
{
	const bool bNaFrente = !FSlateApplication::IsInitialized() || FSlateApplication::Get().IsActive();
	Procura -= Dt; const bool bProcura = Procura <= 0.f; if (bProcura) Procura = 1.f; // perguntar por um controle desligado é lento: só uma vez por segundo
	const bool bDeVerdade = !bFalso && !bSoTeste;
#if PLATFORM_WINDOWS
	if (bDeVerdade && !Hid) Hid = MakeUnique<FDKControlesHid>();
	const TArray<FDKAparelho> Outros = bDeVerdade ? Hid->Agora() : TArray<FDKAparelho>();
#else
	const TArray<FDKAparelho> Outros = bDeVerdade ? DoUnreal() : TArray<FDKAparelho>();
#endif
	/* cada controle fica no mesmo lugar enquanto estiver ligado; um novo pega o primeiro vazio */
	dk::Controle Lido[MaxPads];
	for (int32 i = 0; i < MaxPads; i++)
	{
		FDKPad& P = Pads[i]; bool bTem = false;
		if (bFalso && i == 0) { Lido[0] = Falso; bTem = Falso.ligado; P.Fonte = -1; P.bPlaystation = bFalsoPS; P.Nome = bFalsoPS ? TEXT("DualSense") : TEXT("Controle de Xbox"); }
		else if (bDeVerdade && P.Fonte >= 100) { if (const FDKAparelho* A = Outros.FindByPredicate([&P](const FDKAparelho& Q) { return Q.Id == P.Fonte; })) { Lido[i] = A->C; bTem = A->C.ligado; } }
		else if (bDeVerdade && P.Fonte >= 0) bTem = LerXbox(P.Fonte, Lido[i]);
		if (!bTem) P.Fonte = -1;
	}
	auto Ocupar = [&](int32 Fonte, const dk::Controle& C, const FString& Nome, bool bPS)
	{
		for (const FDKPad& P : Pads) if (P.Fonte == Fonte) return;
		for (int32 i = 0; i < MaxPads; i++) if (FDKPad& P = Pads[i]; P.Fonte < 0) { P.Fonte = Fonte; P.Nome = Nome; P.bPlaystation = bPS; Lido[i] = C; return; }
	};
	if (bDeVerdade)
	{
		if (bProcura) for (int32 k = 0; k < 4; k++) if (dk::Controle C; !Algum(Pads, k) && LerXbox(k, C)) Ocupar(k, C, TEXT("Controle de Xbox"), false);
		for (const FDKAparelho& A : Outros) if (A.C.ligado) Ocupar(A.Id, A.C, A.Nome, A.bPlaystation);
	}
	for (int32 i = 0; i < MaxPads; i++)
	{
		FDKPad& P = Pads[i]; P.Antes = P.C; const bool bTinha = P.C.ligado; dk::Controle N = Lido[i]; if (!bNaFrente && bDeVerdade) { N = dk::Controle(); N.ligado = Lido[i].ligado; }
		P.C = N;
		if (N.ligado != bTinha)
		{
			bMudouPads = true; if (!N.ligado) { Cairam |= 1 << i; bCaiuEmUso |= bControle && PadUsado == i; } Aviso = P.Nome + (N.ligado ? TEXT(" conectado") : TEXT(" desconectado")); AvisoEm = FPlatformTime::Seconds();
			if (N.ligado && (bTodos || Usados[i]) && (PadUsado == i || !Pads[PadUsado].C.ligado)) { PadUsado = i; bControle = bMudouAparelho = true; } // ligou o controle: as telas já mostram os botões dele
		}
		if (!N.ligado || !(bTodos || Usados[i])) continue;
		bool bMexe = false; for (bool b : N.b) bMexe |= b; for (double e : N.eixo) bMexe |= FMath::Abs(e) > 0.5;
		if (bMexe) { UltimoPad = FPlatformTime::Seconds(); if (!bControle || PadUsado != i) bMudouAparelho = true; bControle = true; PadUsado = i; }
	}
	if (bControle && !Ligados()) { bControle = false; bMudouAparelho = true; }
}

void FDKEntrada::Fechar() { Teclas.Reset(); Cairam = 0; bCaiuEmUso = false; bMouseMexeu = bClicou = bSoltou = bMudouAparelho = bPerdeuFoco = bMudouPads = false; Roda = 0.f; }

EDKAcao FDKEntrada::AcaoDoControle()
{
	EDKAcao Sai = EDKAcao::Nada;
	for (FDKPad& P : Pads) { const EDKAcao V = Pedido(P.C); if (V != P.Vista) { P.Vista = V; if (Sai == EDKAcao::Nada) Sai = V; } }
	return Sai;
}
void FDKEntrada::SegurarMenu() { for (FDKPad& P : Pads) P.Vista = Pedido(P.C); }

/* o Unreal não precisa das teclas: Alt+F4 e Alt+Enter continuam valendo */
bool FDKEntrada::HandleKeyDownEvent(FSlateApplication&, const FKeyEvent& E)
{
#if !PLATFORM_WINDOWS
	TeclaDoUnreal(E, true);
#endif
	return !E.IsAltDown() && E.GetKey() != EKeys::Tilde;
}
bool FDKEntrada::HandleKeyUpEvent(FSlateApplication&, const FKeyEvent& E)
{
#if !PLATFORM_WINDOWS
	TeclaDoUnreal(E, false);
#endif
	return !E.IsAltDown() && E.GetKey() != EKeys::Tilde;
}
bool FDKEntrada::HandleAnalogInputEvent(FSlateApplication&, const FAnalogInputEvent& E)
{
#if !PLATFORM_WINDOWS
	const FKey K = E.GetKey(); const double V = E.GetAnalogValue(); dk::Controle& C = Vindos.FindOrAdd(E.GetInputDeviceId().GetId());
	if (K == EKeys::Gamepad_LeftX) C.eixo[0] = V; else if (K == EKeys::Gamepad_LeftY) C.eixo[1] = -V; // para cima é negativo, como no navegador
	else if (K == EKeys::Gamepad_RightX) C.eixo[2] = V; else if (K == EKeys::Gamepad_RightY) C.eixo[3] = -V;
	else if (K == EKeys::Gamepad_LeftTriggerAxis) C.b[6] = V > 0.3; else if (K == EKeys::Gamepad_RightTriggerAxis) C.b[7] = V > 0.3;
#endif
	return true;
}
bool FDKEntrada::HandleMouseMoveEvent(FSlateApplication&, const FPointerEvent& E) { if (bSoTeste) return false; if (!E.GetScreenSpacePosition().Equals(Mouse, 0.5)) bMouseMexeu = true; Mouse = E.GetScreenSpacePosition(); return false; }
bool FDKEntrada::HandleMouseButtonDownEvent(FSlateApplication&, const FPointerEvent& E) { if (bSoTeste) return false; Mouse = E.GetScreenSpacePosition(); if (E.GetEffectingButton() == EKeys::LeftMouseButton) bClicou = bMouseBaixo = true; return false; }
bool FDKEntrada::HandleMouseButtonUpEvent(FSlateApplication&, const FPointerEvent& E) { if (E.GetEffectingButton() == EKeys::LeftMouseButton) { bSoltou = true; bMouseBaixo = false; } return false; }
bool FDKEntrada::HandleMouseWheelOrGestureEvent(FSlateApplication&, const FPointerEvent& E, const FPointerEvent*) { Roda += E.GetWheelDelta(); return false; }
