#include "DKCarga.h"
#include "DKPincel.h"
#include "DKPonte.h"
#include "DKVisual.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/PackageName.h"
#include "UObject/Package.h"

using namespace DKVisual;

namespace
{
	const TCHAR* const TextoDicas[] = {
		TEXT("Segure o soco ou o chute para soltar o golpe esmagador."),
		TEXT("Defenda no instante em que o golpe chega: a defesa vira um Z Counter."),
		TEXT("Com o rival voando, aperte soco ou chute uma vez por etapa para continuar a sequência."),
		TEXT("Boris, Marcão e Mario não voam, mas pulam no ar e nas paredes, e caem com força."),
		TEXT("A Percepção desvia de golpes e poderes. Só o Ultimate passa por ela."),
		TEXT("Se o ataque especial for o golpe que fecha a luta, ele vira Ultimate."),
		TEXT("No choque de socos, aperte o botão que aparecer na hora em que o anel fechar."),
		TEXT("Nas duplas, troque de lutador acertando o rival: o parceiro emenda o combo."),
		TEXT("Apanhando? O passo rápido tira você do combo e gasta energia."),
		TEXT("No Treino dá para deixar o ki infinito e ver qualquer cena quando quiser.") };
	constexpr int32 NDicas = UE_ARRAY_COUNT(TextoDicas);
	constexpr float Margem = 96.f, DuraDica = 6.5f, LargCartaz = 1.25f, Claro = 1.35f; // Claro: a foto tem a luz baixa do menu, e aqui o fundo é mais escuro; LargCartaz: largura da foto em relação à altura (ADKPalco::Cartaz)
	float Chega(float T, float Espera, float Dura) { return DKCurva::Bezier(FMath::Clamp((T - Espera) / Dura, 0.f, 1.f), .16f, 1.f, .3f, 1.f); } // chega depressa e assenta devagar
	const dk::Ficha* Ficha(int32 i) { const dk::Dados* D = DK::Dados(); return D && i >= 0 && i < int32(D->fichas.size()) ? &D->fichas[i] : nullptr; }
	int32 Elenco() { const dk::Dados* D = DK::Dados(); return D ? int32(D->fichas.size()) : 0; }
}

void FDKCarga::Abrir(bool bLogo, int32 Lutador)
{
	if (!Cartazes.Num())
	{
		UMaterialInterface* const M = FPackageName::DoesPackageExist(TEXT("/Game/Materiais/M_Cartaz")) ? LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materiais/M_Cartaz.M_Cartaz")) : nullptr;
		if (!M) UE_LOG(LogTemp, Error, TEXT("Falta M_Cartaz: rode importar.py cartazes"));
#if WITH_EDITOR
		if (M) M->EnsureIsComplete(); // é a primeira coisa que aparece: sem isso sairia cinza
#endif
		for (int32 i = 0; i < Elenco(); i++)
		{
			const FString Id = DK::Texto(Ficha(i)->id), Nome = TEXT("T_Cartaz_") + Id.Left(1).ToUpper() + Id.Mid(1), Pacote = TEXT("/Game/Arena/") + Nome;
			UTexture2D* const T = M && FPackageName::DoesPackageExist(Pacote) ? LoadObject<UTexture2D>(nullptr, *(Pacote + TEXT(".") + Nome)) : nullptr; UMaterialInstanceDynamic* X = nullptr;
			if (T) { X = UMaterialInstanceDynamic::Create(M, GetTransientPackage()); X->SetTextureParameterValue("Foto", T); }
			Cartazes.Emplace(X);
		}
	}
	if (!Dicas.Num()) { for (int32 i = 0; i < NDicas; i++) Dicas.Add(i); for (int32 i = NDicas - 1; i > 0; i--) Dicas.Swap(i, FMath::RandRange(0, i)); }
	Feito = Vista = TQuem = TDica = 0.f; Antes = -1; TCortina = 9.f; Fase.Reset(); iDica = (iDica + 1) % NDicas; Quem = bLogo ? -1 : FMath::Clamp(Lutador, 0, FMath::Max(0, Elenco() - 1)); TLogo = bLogo ? 0.f : 9.f; Prontos = bLogo ? 0 : ~0u;
}

void FDKCarga::Mostrar(int32 i) { if (i == Quem || !Ficha(i)) return; Antes = Quem; Quem = i; TQuem = 0.f; }
void FDKCarga::Proximo() { if (Elenco()) Mostrar((Quem + 1) % Elenco()); }

void FDKCarga::Passo(float Dt)
{
	TCortina += FMath::Min(Dt, 0.05f); Dt = FMath::Min(Dt, 0.05f); Relogio += Dt; TQuem += Dt; TDica += Dt; if (Quem >= 0) TLogo += Dt;
	if (TDica >= DuraDica) { TDica = 0.f; iDica = (iDica + 1) % NDicas; }
	Vista += (Feito - Vista) * (1.f - FMath::Exp(-Dt * 7.f)); if (Feito - Vista < 0.002f) Vista = Feito;
}

/** um lutador na tela: a faixa de brasa, o nome enorme ao fundo, a foto e quem ele é. Entra e Sai em segundos; Sai abaixo de zero: não está saindo */
void FDKCarga::Lutador(FDKPincel& Pi, int32 i, float Entra, float Sai) const
{
	const dk::Ficha* const F = Ficha(i); if (!F) return; const float W = Pi.Larg, Some = Sai < 0.f ? 0.f : DKCurva::Entra(FMath::Min(1.f, Sai / 0.22f)), A = 1.f - Some; if (A <= 0.f) return;
	const float Anda = FMath::Min(Entra, 12.f) * 5.f, Faixa = Chega(Entra, 0.f, 0.55f), Corpo = Chega(Entra, 0.08f, 0.6f); const FString Nome = DK::Texto(F->nome);

	/* a faixa inclinada atrás dele */
	const float Xf = W * 0.47f + (1 - Faixa) * W * 0.6f - Some * 60; const FDKParada G[4] = { { 0, Sangue.Com(0.95f) }, { 0.3f, FDKCor("#3a0a12") }, { 0.75f, FDKCor("#1d0a0d") }, { 1, Noite } };
	Pi.Inclina(Pende, 540, A); Pi.Degrade(Xf, -20, W * 0.53f + 300, 1120, G); Pi.Brilho(Xf - 3, -40, 6, 1160, 0, 46, Brasa.Com(0.75f)); Pi.Ret(Xf - 3, -20, 6, 1120, Brasa); Pi.Ret(Xf - 22, -20, 2, 1120, Osso.Com(0.35f)); Pi.Volta();
	const float Cx = W * 0.735f + (1 - Corpo) * 190 - Anda * 0.6f - Some * 90; const FDKParada Luz[3] = { { 0, Brasa.Com(0.5f * Corpo * A) }, { 0.5f, Brasa.Com(0.16f * Corpo * A) }, { 1, Brasa.Com(0) } }; Pi.Radial(Cx - 620, 0, 1240, 1080, Cx, 430, 600, 560, Luz);
	{ const FDKLetra N = Letra(EDKFonte::Metal, 380, Osso.Com(0.055f)); Pi.Anda(0, 0, A * Corpo); Pi.Texto(DK::Maiusculas(Nome), W * 0.40f - Anda * 3.f, 300, N); Pi.Volta(); }

	/* a foto, que sobe de trás do chão escuro */
	if (Cartazes.IsValidIndex(i) && Cartazes[i].IsValid()) Pi.Foto(Cartazes[i].Get(), Cx - 540 * LargCartaz, 24 + (1 - Corpo) * 30, 1080 * LargCartaz, 1080, FBox2f(FVector2f(0, 0), FVector2f(1, 1)), Claro, Corpo * A);

	/* quem ele é: cada linha chega um pouco depois da outra */
	const float Lt = W * 0.46f - Margem; auto Linha = [&](float Espera) { const float K = Chega(Entra, Espera, 0.5f); Pi.Anda((K - 1) * 90 - Some * 50, 0, K * A); };
	Linha(0.06f); { const FDKLetra L = Letra(EDKFonte::RajdhaniForte, 20, Noite, 0.5f); const FString S = FString::Printf(TEXT("LUTADOR %d DE %d"), i + 1, Elenco()); const float Wp = FDKPincel::Mede(S, L) + 44; Lasca(Pi, Margem, 372, Wp, 30, Rubro); Pi.Texto(S, Margem + Wp / 2, 387, L); } Pi.Volta();
	Linha(0.12f); { FDKLetra L = Letra(EDKFonte::Metal, 128, Osso, 0, 4); L.Tam = FMath::Min(128.f, 128 * Lt / FMath::Max(1.f, FDKPincel::Mede(Nome, L))); L.Halo = 18; L.CorHalo = Brasa; Pi.Texto(Nome, Margem, 470, L); } Pi.Volta();
	Linha(0.20f); Pi.Ret(Margem, 540, 64, 4, Brasa); Pi.Texto(DK::Texto(F->estilo), Margem, 572, Letra(EDKFonte::RajdhaniForte, 32, Prata, 0, 2)); Pi.Volta();
	const std::string& H = !F->sopro.empty() ? F->sopro : !F->agarrao.empty() ? F->agarrao : F->trovao; const FString Poderes = DK::Texto(F->raio) + TEXT("  /  ") + DK::Texto(H) + TEXT("  /  ") + DK::Texto(F->especial);
	Linha(0.26f); Pi.Bloco(Poderes, Margem, 600, Lt, 30, Letra(EDKFonte::Rajdhani, 24, Nevoa, 0, 2)); Pi.Volta();
}

void FDKCarga::Desenha(FDKPincel& Pi) const
{
	const float W = Pi.Larg, Cx = W / 2; Pi.Ret(0, 0, W, 1080, Noite); // tudo preto: o resto nasce daqui
	if (Antes >= 0 && TQuem < 0.22f) Lutador(Pi, Antes, 9.f, TQuem); if (Quem >= 0) Lutador(Pi, Quem, TQuem, -1.f);
	const FDKParada Pe[3] = { { 0, Noite.Com(0) }, { 0.5f, Noite.Com(0.86f) }, { 1, Noite } }; if (Quem >= 0) Pi.Degrade(0, 640, W, 440, Pe, false);

	/* a logo: no meio, respirando, enquanto só há ela; depois sobe para o canto e dá lugar aos lutadores */
	{
		constexpr float Meio = 1.35f, Canto = 0.62f; const float K = DKCurva::Bezier(FMath::Min(1.f, TLogo / 0.7f), .5f, 0.f, .1f, 1.f), Respira = 0.5f + 0.5f * FMath::Sin(Relogio * 2.2f);
		const float X = FMath::Lerp(Cx, Margem, K), Y = FMath::Lerp(450.f, 130.f, K), T = FMath::Lerp(Meio, Canto, K), Base = K < 1.f ? Meio : Canto; // as letras ficam de um tamanho só enquanto encolhem: o Unreal refaria todas a cada quadro
		if (K < 1.f) { const FDKParada Luz[3] = { { 0, Brasa.Com((0.16f + 0.12f * Respira) * (1 - K)) }, { 0.5f, Brasa.Com(0.07f * (1 - K)) }, { 1, Brasa.Com(0) } }; Pi.Radial(Cx - 900, 0, 1800, 1000, Cx, 480, 880, 480, Luz); }
		Pi.Aumenta(T / Base, X, Y); Logo(Pi, X, Y, Base, 0.5f * (1 - K)); Pi.Volta();
	}

	/* a fileira do elenco: apagado quem falta, aceso quem já chegou, em brasa quem está na tela */
	if (const float K = Chega(TLogo, 0.25f, 0.6f); K > 0.f)
	{
		constexpr float L = 104, H = 96, Vao = 16, Y = 716; Pi.Anda(0, 0, K);
		for (int32 i = 0; i < Elenco(); i++)
		{
			const bool bEle = i == Quem, bTem = bEle || (Prontos >> i & 1); const float X = Margem + 12 + i * (L + Vao), Yc = Y + H / 2 + (1 - K) * 30, Es = bEle ? 4.f : 2.f; Pi.Inclina(Pende, Yc);
			if (bEle) Pi.Brilho(X, Yc - H / 2, L, H, 2, 30, Brasa.Com(0.55f + 0.25f * FMath::Sin(Relogio * 4.5f))); Pi.Ret(X - Es, Yc - H / 2 - Es, L + 2 * Es, H + 2 * Es, bEle ? Rubro : bTem ? Nevoa : Fio);
			const FDKParada Fundo[2] = { { 0, bEle ? Brasa : Aco2 }, { 1, Noite } }; Pi.Ret(X, Yc - H / 2, L, H, Noite); Pi.Degrade(X, Yc - H / 2, L, H, Fundo, false);
			if (Cartazes.IsValidIndex(i) && Cartazes[i].IsValid()) { constexpr float V = 0.30f, U = V * L / H / LargCartaz; Pi.Foto(Cartazes[i].Get(), X, Yc - H / 2, L, H, FBox2f(FVector2f(0.49f - U / 2, 0.07f), FVector2f(0.49f + U / 2, 0.07f + V)), Claro * (bEle ? 1.1f : bTem ? 0.7f : 0.12f)); }
			Pi.Volta();
		}
		Pi.Volta();
	}

	/* a dica */
	if (Quem >= 0)
	{
		const float A = FMath::Min3(1.f, TDica / 0.35f, (DuraDica - TDica) / 0.35f) * Chega(TLogo, 0.4f, 0.6f); const FDKLetra L = Letra(EDKFonte::RajdhaniForte, 19, Noite, 0.5f); const float Wp = FDKPincel::Mede(TEXT("DICA"), L) + 34;
		Pi.Anda(0, 0, FMath::Max(0.f, A)); Lasca(Pi, Margem, 868, Wp, 28, Osso); Pi.Texto(TEXT("DICA"), Margem + Wp / 2, 882, L); Pi.Texto(TextoDicas[Dicas[iDica]], Margem + Wp + 20, 882, Letra(EDKFonte::Rajdhani, 26, Osso, 0, 2)); Pi.Volta();
	}

	/* o que está sendo feito, quanto já foi e a barra, sempre no mesmo lugar */
	const float Wb = W - 2 * Margem, Yb = 992, Cheio = (Wb - 6) * Vista; if (!Fase.IsEmpty()) Dito(Pi, DK::Maiusculas(Fase), Margem, 956, Letra(EDKFonte::Teko, 28, Prata, 0, 2, 40));
	Dito(Pi, FString::Printf(TEXT("%d%%"), FMath::FloorToInt(Vista * 100 + 0.5f)), W - Margem, 950, Letra(EDKFonte::Teko, 52, Osso, 1, 3)); Vazada(Pi, Margem, Yb, Wb, 14, 1.5f, Fio, Aco);
	if (Cheio > 1.f)
	{
		const FDKParada G[3] = { { 0, Sangue }, { 0.6f, Brasa }, { 1, Rubro } }; Pi.Inclina(Pende, Yb + 7); Pi.Brilho(Margem + 3, Yb + 3, Cheio, 8, 0, 20, Brasa.Com(0.45f)); Pi.Degrade(Margem + 3, Yb + 3, Cheio, 8, G); Pi.Ret(Margem + 3, Yb + 3, Cheio, 1.5f, Branco.Com(0.3f));
		const float Ponta = Margem + 3 + Cheio; Pi.Brilho(Ponta - 6, Yb - 1, 6, 16, 1, 18, Rubro); Pi.Ret(Ponta - 4, Yb - 1, 4, 16, Branco); // a ponta em brasa viva
		const float Lr = 160, U = FMath::Fmod(Relogio, 2.2f) / 1.3f, De = Margem + 3 - Lr + (Cheio + Lr) * U, X0 = FMath::Max(De, Margem + 3), X1 = FMath::Min(De + Lr, Ponta); // o reflexo que corre: é ele que diz que o jogo não travou
		if (U < 1.f && X1 > X0) { const FDKParada R[3] = { { 0, Branco.Com(0) }, { 0.5f, Branco.Com(0.5f) }, { 1, Branco.Com(0) } }; Pi.Degrade(X0, Yb + 3, X1 - X0, 8, R); } Pi.Volta();
	}
}

void FDKCarga::Cortina(FDKPincel& Pi) const
{
	constexpr float Dura = 0.6f; if (TCortina >= Dura) return; const float W = Pi.Larg, Cx = W / 2, U = TCortina / Dura, D = DKCurva::Bezier(FMath::Max(0.f, (U - 0.12f) / 0.88f), .7f, 0.f, .25f, 1.f) * (Cx + 200);
	Pi.Inclina(Pende, 540); Pi.Ret(-300, -20, FMath::Max(0.f, Cx - D + 300), 1120, Noite); Pi.Ret(Cx + D, -20, FMath::Max(0.f, W + 300 - Cx - D), 1120, Noite);
	for (const float X : { Cx - D, Cx + D }) { Pi.Brilho(X - 4, -40, 8, 1160, 2, 44, Brasa.Com(1 - U * 0.5f)); Pi.Ret(X - 5, -20, 10, 1120, Brasa); Pi.Ret(X - 2, -20, 4, 1120, Osso); } Pi.Volta();
}
