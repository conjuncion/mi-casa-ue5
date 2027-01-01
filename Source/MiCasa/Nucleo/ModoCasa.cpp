#include "Nucleo/ModoCasa.h"

#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "GameFramework/PlayerController.h"
#include "Ernesto/VisitaInicial.h"
#include "Interfaz/AjustesCasa.h"
#include "Nucleo/EstadoCasa.h"
#include "Nucleo/PersonajeCasa.h"
#include "Objetos/InventarioCasa.h"
#include "Objetos/ObjetoCasa.h"

AModoCasa::AModoCasa()
{
	DefaultPawnClass = APersonajeCasa::StaticClass();
	GameStateClass = AEstadoCasa::StaticClass();
	HUDClass = APantallaCasa::StaticClass();
}

void AModoCasa::PreLogin(const FString& Opciones, const FString& Direccion, const FUniqueNetIdRepl& Id, FString& Error)
{
	Super::PreLogin(Opciones, Direccion, Id, Error);
	if (Error.IsEmpty() && GetNumPlayers() >= MaximoJugadores) Error = TEXT("La casa está llena: entran hasta 5.");
}

void APantallaCasa::BeginPlay()
{
	Super::BeginPlay();
	if (AEstadoCasa* S = AEstadoCasa::De(this))
	{
		S->AlDecir.AddWeakLambda(this, [this](FString A, FString B, float Seg)
		{
			Quien = MoveTemp(A);
			Que = MoveTemp(B);
			Hasta = GetWorld()->GetRealTimeSeconds() + Seg;
		});
	}
}

void APantallaCasa::Centrado(const FString& T, float Y, float Escala, const FLinearColor& C)
{
	float W = 0.f, H = 0.f;
	UFont* F = GEngine->GetLargeFont();
	GetTextSize(T, W, H, F, Escala);
	FCanvasTextItem I(FVector2D((Canvas->ClipX - W) * 0.5f, Y), FText::FromString(T), F, C);
	I.Scale = FVector2D(Escala);
	I.EnableShadow(FLinearColor(0.f, 0.f, 0.f, 0.8f), FVector2D(1.f, 1.f));
	Canvas->DrawItem(I);
}

void APantallaCasa::DrawHUD()
{
	Super::DrawHUD();
	const APersonajeCasa* P = Cast<APersonajeCasa>(GetOwningPawn());
	const AEstadoCasa* S = AEstadoCasa::De(this);
	if (!P || !S || !Canvas) return;
	const float K = Canvas->ClipY / 1080.f, CX = Canvas->ClipX * 0.5f, CY = Canvas->ClipY * 0.5f;
	const FLinearColor Claro(0.93f, 0.9f, 0.83f, 0.92f);

	DrawRect(FLinearColor(1.f, 1.f, 1.f, P->Mirado() ? 0.85f : 0.3f), CX - 1.5f * K, CY - 1.5f * K, 3.f * K, 3.f * K);

	FString Texto = P->TextoMirado().ToString();
	const FString Combo = P->Inventario->TextoCombinar(P->Mirado()).ToString();
	if (!Texto.IsEmpty()) Centrado(FString::Printf(TEXT("[E] %s"), *Texto), CY + 46.f * K, 1.05f * K, Claro);
	if (!Combo.IsEmpty()) Centrado(FString::Printf(TEXT("[G] %s"), *Combo), CY + 76.f * K, 1.05f * K, Claro);

	if (const AVisitaInicial* V = AVisitaInicial::De(this); V && !V->Objetivo.IsEmpty())
	{
		FCanvasTextItem I(FVector2D(44.f * K, 40.f * K), FText::FromString(V->Objetivo), GEngine->GetLargeFont(), Claro);
		I.Scale = FVector2D(0.95f * K);
		I.EnableShadow(FLinearColor::Black);
		Canvas->DrawItem(I);
	}

	if (P->Postura == EPostura::Atado)
	{
		Centrado(FString::Printf(TEXT("Nudo %d %%%s"), FMath::RoundToInt(P->Nudo * 100.f), P->RuidoNudo > 0.45f ? TEXT("  ·  demasiado ruido") : TEXT("")), CY + 120.f * K, 1.1f * K, Claro);
	}

	// Lo que llevás, abajo a la derecha y sin recuadros.
	for (int32 i = 0; i < UInventarioCasa::Lugares; ++i)
	{
		const AObjetoCasa* O = P->Inventario->EnLugar(i);
		if (!O) continue;
		const bool bEste = i == P->Inventario->Elegido();
		FCanvasTextItem I(FVector2D(Canvas->ClipX - 260.f * K, Canvas->ClipY - (150.f - i * 28.f) * K), FText::Format(INVTEXT("{0}  {1}"), i + 1, O->NombreVisible()),
			GEngine->GetLargeFont(), bEste ? Claro : FLinearColor(0.8f, 0.78f, 0.72f, 0.45f));
		I.Scale = FVector2D(0.9f * K);
		I.EnableShadow(FLinearColor::Black);
		Canvas->DrawItem(I);
	}

	if (UAjustesCasa::Mis().Op.bSubtitulos && GetWorld()->GetRealTimeSeconds() < Hasta && !Que.IsEmpty())
	{
		Centrado(Quien.IsEmpty() ? Que : Quien + TEXT(": ") + Que, Canvas->ClipY * 0.84f, 1.2f * K, Claro);
	}

	// El ojo: cerrado no se ve; entreabierto duda o busca; abierto te ve.
	static const float Metas[] = {0.f, 0.3f, 0.6f, 1.f};
	const float Meta = UAjustesCasa::Mis().Op.bOjo ? FMath::Max(Metas[static_cast<uint8>(S->NivelErnesto)], S->AlertaErnesto > 0.05f ? 0.12f : 0.f) : 0.f;
	Ojo = FMath::FInterpTo(Ojo, Meta, GetWorld()->GetDeltaSeconds(), 5.f);
	if (Ojo > 0.02f)
	{
		const float W = 34.f * K, H = 15.f * K * Ojo, Y = 62.f * K;
		FVector2D A(CX - W, Y), B(CX - W, Y);
		for (int32 i = 1; i <= 16; ++i)
		{
			const float T = i / 16.f, X = CX - W + 2.f * W * T, C = FMath::Sin(PI * T) * H;
			DrawLine(A.X, A.Y, X, Y - C, Claro, 1.6f * K);
			DrawLine(B.X, B.Y, X, Y + C, Claro, 1.6f * K);
			A = FVector2D(X, Y - C);
			B = FVector2D(X, Y + C);
		}
		const float R = FMath::Min(H * 0.75f, 7.f * K);
		DrawRect(Claro, CX - R * 0.5f, Y - R * 0.5f, R, R);
	}
}
