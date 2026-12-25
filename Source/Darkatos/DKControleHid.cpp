#include "DKControleHid.h"
#include "HAL/PlatformTime.h"
#include "HAL/RunnableThread.h"
#include "Misc/ScopeLock.h"
#if PLATFORM_WINDOWS
#include "Windows/AllowWindowsPlatformTypes.h"
#include <hidsdi.h>
#include <cfgmgr32.h>
#include "Windows/HideWindowsPlatformTypes.h"
#endif

namespace
{
	constexpr uint16 Sony = 0x054C;
	double Alavanca(uint8 V) { const double E = FMath::Clamp((V - 127.5) / 127.5, -1.0, 1.0); return FMath::Abs(E) < 0.02 ? 0.0 : E; } // o descanso fica entre 127 e 128
	/** a cruz vem como um relógio de oito posições: 0 é para cima; fora disso, solta */
	void Cruz(int32 H, dk::Controle& C) { C.b[12] = H == 7 || H == 0 || H == 1; C.b[15] = H >= 1 && H <= 3; C.b[13] = H >= 3 && H <= 5; C.b[14] = H >= 5 && H <= 7; }
}

#if PLATFORM_WINDOWS
struct FDKControlesHid::FLigado
{
	FDKAparelho A; FString Caminho; HANDLE H = INVALID_HANDLE_VALUE; OVERLAPPED O = {}; PHIDP_PREPARSED_DATA Dados = nullptr;
	HIDP_CAPS Caps = {}; uint16 Marca = 0, Produto = 0; TArray<uint8> Pacote; TArray<HIDP_VALUE_CAPS> Valores; bool bVivo[4] = {};
	~FLigado()
	{
		if (H != INVALID_HANDLE_VALUE) { DWORD N; if (::CancelIoEx(H, &O)) ::GetOverlappedResult(H, &O, &N, 1); ::CloseHandle(H); }
		if (O.hEvent) ::CloseHandle(O.hEvent); if (Dados) HidD_FreePreparsedData(Dados);
	}
	bool Pedir() { ::ResetEvent(O.hEvent); return ::ReadFile(H, Pacote.GetData(), Pacote.Num(), nullptr, &O) || ::GetLastError() == ERROR_IO_PENDING; }
	const HIDP_VALUE_CAPS* Valor(USAGE U) const { return Valores.FindByPredicate([U](const HIDP_VALUE_CAPS& V) { return V.UsagePage == HID_USAGE_PAGE_GENERIC && (V.IsRange ? U >= V.Range.UsageMin && U <= V.Range.UsageMax : V.NotRange.Usage == U); }); }
	/** de 0 a 1; falso se o aparelho não tem */
	bool Fracao(USAGE U, int32 Lidos, double& Sai)
	{
		const HIDP_VALUE_CAPS* V = Valor(U); ULONG N = 0; if (!V || HidP_GetUsageValue(HidP_Input, HID_USAGE_PAGE_GENERIC, 0, U, &N, Dados, reinterpret_cast<PCHAR>(Pacote.GetData()), Lidos) != HIDP_STATUS_SUCCESS) return false;
		int64 De = V->LogicalMin, Ate = V->LogicalMax, X = N; if (Ate <= De) { De = 0; Ate = (int64(1) << V->BitSize) - 1; } // alguns declaram 65535 e o Windows lê -1
		if (De < 0 && V->BitSize < 32 && (X >> (V->BitSize - 1)) & 1) X -= int64(1) << V->BitSize;
		Sai = FMath::Clamp(double(X - De) / double(Ate - De), 0.0, 1.0); return true;
	}
};

FDKControlesHid::FDKControlesHid() { Fim = ::CreateEventW(nullptr, 1, 0, nullptr); Linha = FRunnableThread::Create(this, TEXT("DKControles"), 0, TPri_AboveNormal); }
FDKControlesHid::~FDKControlesHid() { if (Linha) { Linha->Kill(true); delete Linha; } ::CloseHandle(Fim); }
void FDKControlesHid::Stop() { ::SetEvent(Fim); }
TArray<FDKAparelho> FDKControlesHid::Agora() { FScopeLock L(&Trava); return Prontos; }

uint32 FDKControlesHid::Run()
{
	double Procura = 0.0;
	for (;;)
	{
		bool bMudou = false;
		if (const double T = FPlatformTime::Seconds(); T >= Procura) { Procura = T + 1.0; Procurar(); bMudou = true; }
		if (bMudou) { FScopeLock L(&Trava); Prontos.Reset(); for (const TUniquePtr<FLigado>& A : Ligados) Prontos.Add(A->A); bMudou = false; }
		HANDLE Es[9] = { Fim }; DWORD N = 1; for (const TUniquePtr<FLigado>& A : Ligados) Es[N++] = A->O.hEvent;
		const DWORD Q = ::WaitForMultipleObjects(N, Es, 0, 250); if (Q == WAIT_OBJECT_0) break;
		if (Q == WAIT_FAILED) { if (::WaitForSingleObject(Fim, 250) == WAIT_OBJECT_0) break; continue; }
		for (int32 i = Ligados.Num() - 1; i >= 0; i--)
		{
			FLigado& A = *Ligados[i]; if (::WaitForSingleObject(A.O.hEvent, 0) != WAIT_OBJECT_0) continue;
			DWORD Lidos = 0; const bool bLeu = ::GetOverlappedResult(A.H, &A.O, &Lidos, 0) != 0; if (bLeu) bMudou |= Entender(A, Lidos);
			if (!bLeu || !A.Pedir()) { Ligados.RemoveAt(i); bMudou = true; } // desligado ou sem sinal
		}
		if (bMudou) { FScopeLock L(&Trava); Prontos.Reset(); for (const TUniquePtr<FLigado>& A : Ligados) Prontos.Add(A->A); }
	}
	Ligados.Reset(); return 0;
}

void FDKControlesHid::Procurar()
{
	GUID G; HidD_GetHidGuid(&G); ULONG Tam = 0; if (CM_Get_Device_Interface_List_SizeW(&Tam, &G, nullptr, CM_GET_DEVICE_INTERFACE_LIST_PRESENT) != CR_SUCCESS || Tam < 2) return;
	TArray<WCHAR> Lista; Lista.SetNumZeroed(Tam + 64); if (CM_Get_Device_Interface_ListW(&G, nullptr, Lista.GetData(), Lista.Num(), CM_GET_DEVICE_INTERFACE_LIST_PRESENT) != CR_SUCCESS) return;
	TSet<FString> Presentes;
	for (const WCHAR* P = Lista.GetData(); *P; P += FCString::Strlen(P) + 1)
	{
		const FString Caminho(P); Presentes.Add(Caminho);
		if (Ligados.Num() >= 8 || Ignorados.Contains(Caminho) || Ligados.ContainsByPredicate([&](const TUniquePtr<FLigado>& A) { return A->Caminho == Caminho; })) continue;
		if (Caminho.Contains(TEXT("ig_"))) { Ignorados.Add(Caminho); continue; } // este já vem pelo XInput
		TUniquePtr<FLigado> A = MakeUnique<FLigado>(); A->Caminho = Caminho;
		const HANDLE Olha = ::CreateFileW(P, 0, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr); if (Olha == INVALID_HANDLE_VALUE) { Ignorados.Add(Caminho); continue; }
		HIDD_ATTRIBUTES At = { sizeof(At) }; WCHAR Nome[128] = {}; bool bServe = HidD_GetAttributes(Olha, &At) && HidD_GetPreparsedData(Olha, &A->Dados) && HidP_GetCaps(A->Dados, &A->Caps) == HIDP_STATUS_SUCCESS && A->Caps.UsagePage == HID_USAGE_PAGE_GENERIC && (A->Caps.Usage == HID_USAGE_GENERIC_GAMEPAD || A->Caps.Usage == HID_USAGE_GENERIC_JOYSTICK);
		if (bServe) HidD_GetProductString(Olha, Nome, sizeof(Nome) - sizeof(WCHAR)); ::CloseHandle(Olha);
		A->Marca = At.VendorID; A->Produto = At.ProductID; A->A.Nome = FString(Nome).TrimStartAndEnd();
		if (bServe)
		{
			USHORT N = A->Caps.NumberInputValueCaps; A->Valores.SetNumZeroed(N); if (N) HidP_GetValueCaps(HidP_Input, A->Valores.GetData(), &N, A->Dados); A->Valores.SetNum(N);
			bServe = A->Valor(HID_USAGE_GENERIC_X) && A->Valor(HID_USAGE_GENERIC_Y) && HidP_MaxUsageListLength(HidP_Input, HID_USAGE_PAGE_BUTTON, A->Dados) >= 8;
		}
		if (!bServe) { Ignorados.Add(Caminho); continue; }
		const FString& Q = A->A.Nome; A->A.bPlaystation = A->Marca == Sony; for (const TCHAR* S : { TEXT("dualsense"), TEXT("dualshock"), TEXT("playstation"), TEXT("ps3"), TEXT("ps4"), TEXT("ps5") }) A->A.bPlaystation |= Q.Contains(S);
		if (A->Marca == Sony) A->A.Nome = A->Produto == 0x0CE6 ? TEXT("DualSense") : A->Produto == 0x0DF2 ? TEXT("DualSense Edge") : A->Produto == 0x05C4 || A->Produto == 0x09CC || A->Produto == 0x0BA0 ? TEXT("DualShock 4") : TEXT("Controle de PlayStation"); else if (Q.IsEmpty()) A->A.Nome = TEXT("Controle");
		A->H = ::CreateFileW(P, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, FILE_FLAG_OVERLAPPED, nullptr); if (A->H == INVALID_HANDLE_VALUE) continue; // outro programa segurou: tenta de novo no próximo segundo
		A->O.hEvent = ::CreateEventW(nullptr, 1, 0, nullptr); A->Pacote.SetNumZeroed(A->Caps.InputReportByteLength); A->A.Id = Proximo++; A->A.C.ligado = A->Produto != 0x0BA0 || A->Marca != Sony; HidD_SetNumInputBuffers(A->H, 8);
		if (A->Pedir()) Ligados.Add(MoveTemp(A));
	}
	for (auto It = Ignorados.CreateIterator(); It; ++It) if (!Presentes.Contains(*It)) It.RemoveCurrent();
}

#else
/* fora do Windows os controles, de qualquer marca, vêm do próprio Unreal: ver FDKEntrada::DoUnreal. Aqui a lista fica vazia */
struct FDKControlesHid::FLigado {};
FDKControlesHid::FDKControlesHid() {}
FDKControlesHid::~FDKControlesHid() {}
void FDKControlesHid::Stop() {}
uint32 FDKControlesHid::Run() { return 0; }
TArray<FDKAparelho> FDKControlesHid::Agora() { return {}; }
#endif

bool FDKControlesHid::LerSony(const uint8* R, int32 Lidos, int32 Tam, uint16 Produto, dk::Controle& C)
{
	const bool bCinco = Produto == 0x0CE6 || Produto == 0x0DF2; if (Lidos < 10) return false;
	// onde começam as alavancas; e se o miolo é o do DualSense completo ou o simples, que o DualShock 4 também usa
	int32 I; bool bNovo = false;
	if (R[0] == 0x01) { I = 1; bNovo = bCinco && Tam == 64; } else if (bCinco && R[0] == 0x31) { I = 2; bNovo = true; } else if (!bCinco && R[0] >= 0x11 && R[0] <= 0x19) I = 3; else return false;
	if (Lidos < I + (bNovo ? 10 : 9)) return false;
	const uint8* D = R + I; const uint8 L2 = D[bNovo ? 4 : 7], R2 = D[bNovo ? 5 : 8], *B = D + (bNovo ? 7 : 4); dk::Controle N; N.ligado = Produto != 0x0BA0 || Lidos < 32 || !(R[31] & 4); // o adaptador sem fio continua lá com o controle desligado
	for (int32 i = 0; i < 4; i++) N.eixo[i] = Alavanca(D[i]);
	N.b[2] = B[0] & 0x10; N.b[0] = B[0] & 0x20; N.b[1] = B[0] & 0x40; N.b[3] = B[0] & 0x80; Cruz(B[0] & 0x0F, N);
	N.b[4] = B[1] & 0x01; N.b[5] = B[1] & 0x02; N.b[6] = L2 > 76; N.b[7] = R2 > 76; N.b[8] = B[1] & 0x10; N.b[9] = B[1] & 0x20; N.b[10] = B[1] & 0x40; N.b[11] = B[1] & 0x80;
	C = N; return true;
}

#if PLATFORM_WINDOWS
bool FDKControlesHid::Entender(FLigado& A, int32 Lidos)
{
	const uint16 P = A.Produto; if (A.Marca == Sony && (P == 0x0CE6 || P == 0x0DF2 || P == 0x05C4 || P == 0x09CC || P == 0x0BA0)) return LerSony(A.Pacote.GetData(), Lidos, A.Caps.InputReportByteLength, P, A.A.C);
	/* genérico: a ordem mais comum é X A B Y LB RB LT RT Back Start L3 R3 */
	dk::Controle N; N.ligado = true; USAGE U[64]; ULONG Q = 64; if (HidP_GetUsages(HidP_Input, HID_USAGE_PAGE_BUTTON, 0, U, &Q, A.Dados, reinterpret_cast<PCHAR>(A.Pacote.GetData()), Lidos) != HIDP_STATUS_SUCCESS) return false;
	static const int32 Mapa[12] = { 2, 0, 1, 3, 4, 5, 6, 7, 8, 9, 10, 11 }; for (ULONG i = 0; i < Q; i++) if (U[i] >= 1 && U[i] <= 12) N.b[Mapa[U[i] - 1]] = true;
	const bool bZ = A.Valor(HID_USAGE_GENERIC_Z) && A.Valor(HID_USAGE_GENERIC_RZ); const USAGE E[4] = { HID_USAGE_GENERIC_X, HID_USAGE_GENERIC_Y, bZ ? HID_USAGE_GENERIC_Z : HID_USAGE_GENERIC_RX, bZ ? HID_USAGE_GENERIC_RZ : HID_USAGE_GENERIC_RY };
	for (int32 i = 0; i < 4; i++) if (double F; A.Fracao(E[i], Lidos, F)) { const double V = F * 2 - 1; A.bVivo[i] |= FMath::Abs(V) < 0.25; if (A.bVivo[i]) N.eixo[i] = FMath::Abs(V) < 0.02 ? 0.0 : V; } // eixo que nunca passou pelo meio é pedal ou manete, não alavanca
	if (const HIDP_VALUE_CAPS* V = A.Valor(HID_USAGE_GENERIC_HATSWITCH)) if (ULONG H = 0; HidP_GetUsageValue(HidP_Input, HID_USAGE_PAGE_GENERIC, 0, HID_USAGE_GENERIC_HATSWITCH, &H, A.Dados, reinterpret_cast<PCHAR>(A.Pacote.GetData()), Lidos) == HIDP_STATUS_SUCCESS) { const int32 K = int32(H) - V->LogicalMin; Cruz(V->LogicalMax - V->LogicalMin == 3 && K >= 0 && K < 4 ? K * 2 : K, N); }
	A.A.C = N; return true;
}
#endif
