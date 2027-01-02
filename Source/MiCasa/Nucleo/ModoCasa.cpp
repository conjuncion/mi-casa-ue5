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

void APantallaCasa::DibujarCarta(const FCartaCasa& C, float X, float Y, float W, float H, float K, bool bClara)
{
	static const FLinearColor DeUno[] = {FLinearColor(0.58f, 0.03f, 0.03f), FLinearColor(0.69f, 0.38f, 0.01f), FLinearColor(0.03f, 0.25f, 0.06f), FLinearColor(0.02f, 0.12f, 0.45f)};
	const TCHAR P = C.Palo.IsEmpty() ? TEXT('x') : C.Palo[0];
	const bool bUno = (P >= TEXT('0') && P <= TEXT('3')) || P == TEXT('n');
	const float A = bClara ? 1.f : 0.72f;
	FLinearColor Papel(0.93f, 0.88f, 0.76f, A), Tinta(0.05f, 0.05f, 0.05f, A);
	FString Abajo;
	if (bUno)
	{
		Papel = P == TEXT('n') ? FLinearColor(0.015f, 0.015f, 0.02f) : DeUno[P - TEXT('0')];
		Tinta = FLinearColor::White;
		Papel.A = Tinta.A = A;
	}
	else
	{
		Abajo = P == TEXT('e') ? TEXT("espada") : P == TEXT('b') ? TEXT("basto") : P == TEXT('o') ? TEXT("oro") : TEXT("copa");
		Tinta = P == TEXT('e') ? FLinearColor(0.02f, 0.1f, 0.35f) : P == TEXT('b') ? FLinearColor(0.02f, 0.2f, 0.04f) : P == TEXT('o') ? FLinearColor(0.5f, 0.24f, 0.f) : FLinearColor(0.45f, 0.02f, 0.02f);
		Tinta.A = A;
	}
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.5f), X + 3.f * K, Y + 4.f * K, W, H);
	DrawRect(Papel, X, Y, W, H);
	const float B = 5.f * K, G = 1.5f * K;
	DrawRect(Tinta, X + B, Y + B, W - 2 * B, G);
	DrawRect(Tinta, X + B, Y + H - B, W - 2 * B, G);
	DrawRect(Tinta, X + B, Y + B, G, H - 2 * B);
	DrawRect(Tinta, X + W - B, Y + B, G, H - 2 * B);
	UFont* F = GEngine->GetLargeFont();
	auto Poner = [&](const FString& T, float CY, float Escala)
	{
		float TW = 0.f, TH = 0.f;
		GetTextSize(T, TW, TH, F, Escala);
		DrawText(T, Tinta, X + (W - TW) * 0.5f, CY - TH * 0.5f, F, Escala);
	};
	Poner(C.Valor, Y + H * (Abajo.IsEmpty() ? 0.5f : 0.42f), (C.Valor.Len() > 2 ? 1.f : 2.1f) * K);
	if (!Abajo.IsEmpty()) Poner(Abajo, Y + H * 0.74f, 0.85f * K);
}

void APantallaCasa::DibujarDialogo(const APersonajeCasa& P, float K)
{
	const FDialogoCasa& D = P.GetDialogo();
	const FLinearColor Claro(0.93f, 0.9f, 0.83f, 0.95f), Apagado(0.8f, 0.78f, 0.72f, 0.55f);
	const float X0 = Canvas->ClipX * 0.5f - 480.f * K, Ancho = 960.f * K;

	TArray<int32> Cartas, Textos;
	for (int32 i = 0; i < D.Opciones.Num(); ++i) (D.Opciones[i].Carta.Palo.IsEmpty() ? Textos : Cartas).Add(i);
	const float AltoMesa = D.Mesa.Num() > 0 ? 150.f * K : 0.f, AltoCartas = Cartas.Num() > 0 ? 176.f * K : 0.f;
	const float Alto = 110.f * K + AltoMesa + AltoCartas + Textos.Num() * 32.f * K;
	float Y = Canvas->ClipY - Alto - 60.f * K;
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.62f), X0, Y, Ancho, Alto);
	Y += 14.f * K;
	Centrado(D.Titulo, Y, 1.f * K, Apagado);
	Y += 32.f * K;
	Centrado(D.Que, Y, 1.2f * K, Claro);
	Y += 42.f * K;

	if (AltoMesa > 0.f)
	{
		const float W = 76.f * K, Paso = 88.f * K;
		float X = Canvas->ClipX * 0.5f - Paso * D.Mesa.Num() * 0.5f;
		for (const FCartaCasa& C : D.Mesa)
		{
			DibujarCarta(C, X, Y + (C.Lado ? 0.f : 16.f * K), W, 114.f * K, K, true);
			X += Paso;
		}
		Y += AltoMesa;
	}
	if (AltoCartas > 0.f)
	{
		const float W = 90.f * K, Paso = FMath::Min(104.f * K, (Ancho - W - 30.f * K) / FMath::Max(1, Cartas.Num() - 1));
		float X = Canvas->ClipX * 0.5f - (Paso * (Cartas.Num() - 1) + W) * 0.5f;
		for (const int32 i : Cartas)
		{
			const bool bEsta = i == P.OpcionElegida();
			DibujarCarta(D.Opciones[i].Carta, X, Y + (bEsta ? 0.f : 18.f * K), W, 136.f * K, K, bEsta);
			X += Paso;
		}
		Y += AltoCartas;
	}
	for (const int32 i : Textos)
	{
		const bool bEsta = i == P.OpcionElegida();
		Centrado(FString::Printf(TEXT("%s%s"), bEsta ? TEXT("›  ") : TEXT(""), *D.Opciones[i].Texto), Y, 1.05f * K, bEsta ? Claro : Apagado);
		Y += 32.f * K;
	}
	Centrado(TEXT("Rueda: elegir     E o clic: aceptar     Q: irse"), Canvas->ClipY - 48.f * K, 0.8f * K, Apagado);
}

void APantallaCasa::DrawHUD()
{
	Super::DrawHUD();
	const APersonajeCasa* P = Cast<APersonajeCasa>(GetOwningPawn());
	const AEstadoCasa* S = AEstadoCasa::De(this);
	if (!P || !S || !Canvas) return;
	// En una ventana chica el texto no baja de un tamaño que se lea.
	const float K = FMath::Max(Canvas->ClipY / 1080.f, 0.72f), CX = Canvas->ClipX * 0.5f, CY = Canvas->ClipY * 0.5f;
	const FLinearColor Claro(0.93f, 0.9f, 0.83f, 0.92f);

	// Escondido se espía por una rendija: parada en los muebles, acostada abajo de la cama o del auto.
	if (P->Postura == EPostura::Escondido && P->AvancePaso() > 0.55f)
	{
		const float W = Canvas->ClipX, H = Canvas->ClipY;
		const bool bAbajo = P->Ojos().Z < 60.0;
		for (int32 i = 0; i < 12; ++i)
		{
			const float A = (i == 0 ? 0.97f : 0.35f * (1.f - i / 12.f)) * FMath::Min(1.f, (P->AvancePaso() - 0.55f) / 0.4f);
			const float G = (bAbajo ? H : W) * 0.012f;
			if (bAbajo)
			{
				const float Tapa = H * 0.27f;
				if (i == 0) { DrawRect(FLinearColor(0.f, 0.f, 0.f, A), 0.f, 0.f, W, Tapa); DrawRect(FLinearColor(0.f, 0.f, 0.f, A), 0.f, H - Tapa * 0.6f, W, Tapa * 0.6f); }
				else { DrawRect(FLinearColor(0.f, 0.f, 0.f, A), 0.f, Tapa + (i - 1) * G, W, G); DrawRect(FLinearColor(0.f, 0.f, 0.f, A), 0.f, H - Tapa * 0.6f - i * G, W, G); }
			}
			else
			{
				const float Tapa = W * 0.31f;
				if (i == 0) { DrawRect(FLinearColor(0.f, 0.f, 0.f, A), 0.f, 0.f, Tapa, H); DrawRect(FLinearColor(0.f, 0.f, 0.f, A), W - Tapa, 0.f, Tapa, H); }
				else { DrawRect(FLinearColor(0.f, 0.f, 0.f, A), Tapa + (i - 1) * G, 0.f, G, H); DrawRect(FLinearColor(0.f, 0.f, 0.f, A), W - Tapa - i * G, 0.f, G, H); }
			}
		}
	}
	if (P->EstaAcostado())
	{
		DrawRect(FLinearColor(0.f, 0.f, 0.f, S->Durmiendo() ? 0.82f : 0.35f), 0.f, 0.f, Canvas->ClipX, Canvas->ClipY);
		const int32 Min = FMath::FloorToInt(S->Hora() * 60.f);
		Centrado(S->Durmiendo() ? FString::Printf(TEXT("Durmiendo…  %02d:%02d"), Min / 60, Min % 60) : FString(S->NivelErnesto == ENivelErnesto::TeVio ? TEXT("No podés dormir. Hay alguien mirándote.") : TEXT("Falta que se acuesten los demás")), CY - 40.f * K, 1.2f * K, Claro);
	}

	DrawRect(FLinearColor(1.f, 1.f, 1.f, P->Mirado() ? 0.85f : 0.3f), CX - 1.5f * K, CY - 1.5f * K, 3.f * K, 3.f * K);

	if (P->EnDialogo())
	{
		DibujarDialogo(*P, K);
		return;
	}

	// La fuerza del tiro se llena mientras se mantiene el botón derecho.
	if (const float F = P->Fuerza(); F >= 0.f)
	{
		const float W = 190.f * K, H = 7.f * K, X = CX - W * 0.5f, Y = CY + 128.f * K;
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.55f), X - 2.f * K, Y - 2.f * K, W + 4.f * K, H + 4.f * K);
		DrawRect(FMath::Lerp(Claro, FLinearColor(0.75f, 0.12f, 0.06f, 0.95f), F), X, Y, W * F, H);
	}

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
