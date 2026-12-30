#pragma once
// Desenha as telas e o placar: formas, degradês, brilhos, letras com contorno e fotos, numa folha de 1080 de altura.
// Tudo fica em pontos dessa folha; as cores são as do navegador ("#rrggbb" ou "#rrggbbaa") e se misturam do mesmo jeito.
#include "CoreMinimal.h"
#include "Rendering/DrawElements.h"
#include "UObject/GCObject.h"

class UMaterialInstanceDynamic;
class UMaterialInterface;
struct FSlateBrush;

/** cor de tela, de 0 a 1 */
struct FDKCor
{
	float R = 1, G = 1, B = 1, A = 1;
	FDKCor() = default;
	FDKCor(float r, float g, float b, float a = 1.f) : R(r), G(g), B(b), A(a) {}
	FDKCor(const char* Hex);
	FDKCor Com(float Alfa) const { return FDKCor(R, G, B, A * Alfa); }
	FDKCor Mistura(const FDKCor& O, float K) const;
	FLinearColor Linear() const;
};
struct FDKParada { float Onde; FDKCor Cor; };
enum class EDKFonte : uint8 { Metal, Teko, Rajdhani, RajdhaniForte };
/** letra: tamanho e contorno em pontos da folha, espaço em milésimos do tamanho */
struct FDKLetra
{
	EDKFonte Fonte = EDKFonte::Rajdhani; float Tam = 18; FDKCor Cor = FDKCor("#ffffff"); float Contorno = 0; FDKCor CorContorno = FDKCor("#0a0607"); float Espaco = 0;
	float Lado = 0;  // 0 começa em x, 0,5 centro, 1 termina em x
	float SombraY = 0; FDKCor CorSombra = FDKCor("#000000"); float Halo = 0; FDKCor CorHalo = FDKCor("#000000"); // Halo: mancha atrás das letras
};

/** as letras e os materiais que as telas usam; um só para o jogo todo */
class FDKTintas : public FGCObject
{
public:
	static FDKTintas& Pega();
	/** solta tudo antes de o motor fechar */
	static void Larga();
	bool FontesProntas() const { return bFontes; }
	virtual void AddReferencedObjects(FReferenceCollector& C) override;
	virtual FString GetReferencerName() const override { return TEXT("FDKTintas"); }
	TSharedPtr<const FCompositeFont> Fontes[4];
	TSharedPtr<FSlateBrush> Tinta;
	/** pincel para um material próprio (fotos, céu) */
	TSharedPtr<FSlateBrush> Para(UMaterialInterface* M);
private:
	FDKTintas();
	bool bFontes = false;
	TMap<TObjectPtr<UMaterialInterface>, TSharedPtr<FSlateBrush>> Outros;
	TArray<TObjectPtr<UMaterialInterface>> Mats;
};

class FDKPincel
{
public:
	FDKPincel(const FGeometry& G, FSlateWindowElementList& L, int32 Camada);
	~FDKPincel() { Despeja(); }
	float Larg = 1920.f; static constexpr float Alt = 1080.f; // tamanho da folha
	int32 Camada;

	/* de onde se desenha: transformações que valem até Volta() */
	void Entra(const FTransform2D& T, float Alfa = 1.f);
	void Volta() { Pilha.Pop(EAllowShrinking::No); }
	/** inclina como o skewX do navegador: o alto vai para a direita */
	void Inclina(float Graus, float Yc, float Alfa = 1.f);
	void Aumenta(float K, float Xc, float Yc, float Alfa = 1.f);
	void Roda(float Graus, float Xc, float Yc, float Alfa = 1.f);
	void Anda(float X, float Y, float Alfa = 1.f) { Entra(FTransform2D(FVector2D(X, Y)), Alfa); }

	void Ret(float X, float Y, float W, float H, const FDKCor& C);
	/** moldura por dentro da caixa */
	void Borda(float X, float Y, float W, float H, float E, const FDKCor& C);
	void Degrade(float X, float Y, float W, float H, TArrayView<const FDKParada> P, bool bDeitado = true);
	/** degradê oval, recortado na caixa */
	void Radial(float X, float Y, float W, float H, float Cx, float Cy, float Rx, float Ry, TArrayView<const FDKParada> P, TFunctionRef<float(float)> AlfaY = [](float) { return 1.f; });
	/** só o que cair dentro da caixa aparece, até FimCorte() */
	void Corta(float X, float Y, float W, float H);
	void FimCorte();
	/** cantos: raios em cima à esquerda, em cima à direita, embaixo à direita, embaixo à esquerda */
	void Redondo(float X, float Y, float W, float H, const FVector4f& Raios, const FDKCor& C);
	void Circulo(float Cx, float Cy, float R, const FDKCor& C);
	void Anel(float Cx, float Cy, float R, float E, const FDKCor& C);
	void Forma(TArrayView<const FVector2f> P, const FDKCor& C); // convexa
	void Linha(TArrayView<const FVector2f> P, float E, const FDKCor& C, bool bFecha = false);
	/** desenho em texto SVG (M L H V C Q A Z), já no lugar e tamanho; Cheio pode ser um degradê deitado sobre a própria forma */
	void Caminho(const char* D, const FTransform2D& T, TArrayView<const FDKParada> Cheio, float Traco = 0.f, const FDKCor& CorTraco = FDKCor());
	/** brilho de caixa: Espalha para fora e Borra como o box-shadow */
	void Brilho(float X, float Y, float W, float H, float Espalha, float Borra, const FDKCor& C);
	/** a parte Uv do material, na caixa */
	void Foto(UMaterialInterface* M, float X, float Y, float W, float H, const FBox2f& Uv = FBox2f(FVector2f(0, 0), FVector2f(1, 1)), float Claro = 1.f, float Alfa = 1.f);

	/** só o pedaço da foto que cai dentro das quatro pontas (em cima à esquerda, em cima à direita, embaixo à esquerda, embaixo à direita); Caixa é onde a foto inteira ficaria */
	void Recorte(UMaterialInterface* M, const FVector2f (&Q)[4], const FBox2f& Caixa, bool bEspelho = false, float Claro = 1.f, float Alfa = 1.f);

	/** escreve com o meio da linha em Yc; devolve a largura. Símbolos que as letras não têm saem como desenho */
	float Texto(const FString& S, float X, float Yc, const FDKLetra& L);
	/** escreve quebrando em linhas dentro de W; Y é o alto da primeira. Devolve a altura */
	float Bloco(const FString& S, float X, float Y, float W, float AltLinha, const FDKLetra& L);
	/** as linhas em que o texto se divide dentro de W */
	static TArray<FString> Quebra(const FString& S, float W, const FDKLetra& L);
	static float Mede(const FString& S, const FDKLetra& L);
	void Seta(float Cx, float Cy, float T, int32 Lado, const FDKCor& C); // 0 esquerda, 1 direita, 2 cima, 3 baixo
	void Coroa(float Cx, float Cy, float T, const FDKCor& C);
	void Xis(float Cx, float Cy, float T, float E, const FDKCor& C);
private:
	struct FPonto { FTransform2D T; float Alfa; };
	void Ponto(const FVector2f& P, const FDKCor& C);
	void Tri(int32 A, int32 B, int32 C) { Ind.Add(A); Ind.Add(B); Ind.Add(C); }
	void Despeja();
	void Escreve(const FString& S, float X, float Yc, const FDKLetra& L);
	float Simbolo(TCHAR C, float X, float Yc, const FDKLetra& L, bool bDesenha);
	static bool EhSimbolo(TCHAR C);
	template<class F> void Grade(const TArray<float, TInlineAllocator<40>>& Xs, const TArray<float, TInlineAllocator<40>>& Ys, F Cor);
	void Tira(TArrayView<const FVector2f> P, bool bFecha, float A, float B, const FDKCor& Ca, const FDKCor& Cb);
	float Pixel() const; // um pixel da tela, em pontos da folha
	const FGeometry& G; FSlateWindowElementList& L; float E;
	TArray<FPonto> Pilha; TArray<FSlateVertex> Vert; TArray<SlateIndex> Ind;
	const FSlateBrush* Agora = nullptr;
	void Usa(const FSlateBrush* B) { if (B != Agora) { Despeja(); Agora = B; } }
};

namespace DKCurva
{
	/** curva de tempo do navegador (cubic-bezier) */
	float Bezier(float X, float X1, float Y1, float X2, float Y2);
	inline float Suave(float X) { return Bezier(X, .25f, .1f, .25f, 1.f); } // ease
	inline float Entra(float X) { return Bezier(X, .42f, 0.f, 1.f, 1.f); }  // ease-in
	inline float Sai(float X) { return Bezier(X, 0.f, 0.f, .58f, 1.f); }    // ease-out
}
