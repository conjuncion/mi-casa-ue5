#include "Tension/PercepcionCasa.h"

#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "Interfaz/AjustesCasa.h"
#include "Nucleo/EstadoCasa.h"
#include "Nucleo/PersonajeCasa.h"
#include "Tension/MusicaCasa.h"

namespace PercepcionCasaPriv
{
	static float Hacia(float V, float Meta, float Sube, float Baja, float Dt)
	{
		return V + (Meta - V) * (1.f - FMath::Exp(-Dt / (Meta > V ? Sube : Baja)));
	}

	static float Suave(float A, float B, float V)
	{
		const float X = FMath::Clamp((V - A) / (B - A), 0.f, 1.f);
		return X * X * (3.f - 2.f * X);
	}
}

UPercepcionCasa::UPercepcionCasa()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
	PrimaryComponentTick.bTickEvenWhenPaused = true; // para ver los ajustes de imagen desde el menú
	ProximaDuda = FMath::FRandRange(70.f, 130.f);
	Reloj = FMath::FRand() * 99.f;
}

void UPercepcionCasa::EndPlay(const EEndPlayReason::Type Razon)
{
	if (Fondo) Fondo->Stop();
	Super::EndPlay(Razon);
}

void UPercepcionCasa::TickComponent(float Dt, ELevelTick Tipo, FActorComponentTickFunction* Funcion)
{
	using namespace PercepcionCasaPriv;
	Super::TickComponent(Dt, Tipo, Funcion);
	APersonajeCasa* P = Cast<APersonajeCasa>(GetOwner());
	const AEstadoCasa* S = AEstadoCasa::De(this);
	if (!P || !S || !P->IsLocallyControlled() || !P->IsPlayerControlled()) return;

	const FOpcionesCasa& O = UAjustesCasa::Mis().Op;
	const bool bNoche = S->EsNoche(), bAtado = P->Postura == EPostura::Atado;
	const int32 Nivel = FMath::Clamp(static_cast<int32>(S->NivelErnesto), 0, 3);
	if (GetWorld()->IsPaused())
	{
		if (Zumbido) Zumbido->Ganancia = 0.f;
		if (Pitido) Pitido->Ganancia = 0.f;
		Ver(*P, Dt, O.PercepcionVision);
		return;
	}
	Reloj += Dt;

	// Cuánto lo afecta hoy: la misma distancia no siempre se siente igual.
	if ((CambioSensible -= Dt) < 0.f)
	{
		CambioSensible = FMath::FRandRange(25.f, 70.f);
		MetaSensible = FMath::FRand() < 0.22f ? FMath::FRandRange(0.1f, 0.3f) : FMath::FRandRange(0.55f, 1.f);
	}
	Sensible += (MetaSensible - Sensible) * FMath::Min(1.f, Dt * 0.12f);

	Cerca = Hacia(Cerca, bAtado ? 0.f : LeerCercania(*P, bNoche, Nivel, Dt), 2.6f, 6.5f, Dt);

	static const float PorNivel[] = {0.f, 0.19f, 0.45f, 0.75f};
	const float MetaEstres = FMath::Min(1.f, PorNivel[Nivel] + P->Miedo * 0.45f + (P->Vida < 0.4f ? 0.2f : 0.f) + (bAtado ? 0.4f : 0.f));
	Estres = Hacia(Estres, MetaEstres, 4.f, 16.f, Dt);

	const float Ritmo = P->EstaCorriendo() ? 0.035f : P->Postura != EPostura::DePie ? -0.03f : P->GetVelocity().SizeSquared2D() < 400.f ? -0.014f : -0.006f;
	Cansancio = FMath::Clamp(Cansancio + Dt * Ritmo, 0.f, 1.f);

	Dudar(*P, Dt, bNoche, Nivel, bAtado ? 0.f : O.RuidosFalsos);

	// Mezcla de todo, con un pulso lento propio que no depende de nada.
	const float Pulso = 0.86f + 0.14f * FMath::Sin(Reloj * 0.37f) * FMath::Sin(Reloj * 0.23f + 1.7f);
	const float Cuerpo = FMath::Min(1.f, Cansancio + (bNoche ? 0.15f : 0.f));
	const float Meta = FMath::Min(0.9f, (1.f - (1.f - Cerca * 0.8f) * (1.f - Estres * 0.42f) * (1.f - Cuerpo * 0.3f) * (1.f - Duda)) * Pulso);
	Total = Hacia(Total, Meta, 1.1f, 2.8f, Dt);

	Ver(*P, Dt, O.PercepcionVision);
	Oir(Dt, O.PercepcionOido);
}

float UPercepcionCasa::LeerCercania(const APersonajeCasa& P, bool bNoche, int32 Nivel, float Dt)
{
	using PercepcionCasaPriv::Suave;
	if ((ProximaLectura -= Dt) <= 0.f)
	{
		ProximaLectura = FMath::FRandRange(1.5f, 5.f);
		Lectura = EnEspera; // se usa la anterior: siempre llega tarde
		if (FMath::FRand() < 0.17f)
		{
			EnEspera = FMath::FRand() < 0.5f ? 0.f : FMath::FRandRange(0.2f, 0.6f);
		}
		else
		{
			const AActor* E = UMusicaCasa::Ernesto(this);
			const float D = E && !E->IsHidden() ? static_cast<float>(FVector::Dist2D(E->GetActorLocation(), P.GetActorLocation())) * FMath::FRandRange(0.7f, 1.4f) : 9999.f;
			EnEspera = 0.3f * (1.f - Suave(550.f, 1100.f, D)) + 0.4f * (1.f - Suave(240.f, 600.f, D)) + 0.3f * (1.f - Suave(110.f, 280.f, D));
		}
	}
	return FMath::Min(1.f, Lectura * (bNoche ? 1.f : 0.3f) * Sensible * (Nivel >= 2 ? 1.15f : 1.f));
}

void UPercepcionCasa::Dudar(const APersonajeCasa& P, float Dt, bool bNoche, int32 Nivel, float Falsos)
{
	if (DudaT < 0.f)
	{
		Duda = 0.f;
		if (Falsos <= 0.f || Nivel >= 2) return;
		ProximaDuda -= Dt * (0.35f + Estres * 1.1f + Cansancio * 0.7f + (bNoche ? 0.55f : 0.f));
		if (ProximaDuda > 0.f) return;
		ProximaDuda = FMath::FRandRange(75.f, 170.f);
		DudaT = 0.f;
		DudaDura = FMath::FRandRange(6.f, 14.f);
		DudaFuerza = FMath::FRandRange(0.22f, 0.55f);
		DudaCuando = FMath::FRandRange(0.25f, 0.6f);
		bDudaSono = false;
	}
	DudaT += Dt;
	Duda = Falsos * DudaFuerza * FMath::Pow(FMath::Max(0.f, FMath::Sin(UE_PI * FMath::Min(1.f, DudaT / DudaDura))), 1.4f);
	if (!bDudaSono && DudaT > DudaDura * DudaCuando)
	{
		bDudaSono = true;
		Inventar(P, Falsos * UAjustesCasa::Volumen(ECanalCasa::Efectos));
	}
	if (DudaT >= DudaDura) DudaT = -1.f;
}

/** Cosas que quizá no pasaron. Dos de cada cinco veces, nada. Nunca salen de donde está Ernesto. */
void UPercepcionCasa::Inventar(const APersonajeCasa& P, float Vol) const
{
	const FVector Ojos = P.Ojos();
	const float Atras = P.GetControlRotation().Yaw + 180.f;
	TArray<FNotaCasa> N;
	switch (FMath::RandRange(0, 4))
	{
	case 0: // tres pasos detrás
		for (int32 i = 0; i < 3; ++i)
		{
			N.Add(FNotaCasa::Soplo(0.09f, 230.f, 95.f, 0.22f + 0.05f * i, 1.f, i * 0.64f));
			N.Add(FNotaCasa::Tono(64.f, 0.07f, 0.12f, i * 0.64f));
		}
		SinteCasa::TocarEn(this, Ojos + FRotator(0.f, Atras + FMath::FRandRange(-40.f, 40.f), 0.f).Vector() * 400.f - FVector(0.f, 0.f, 155.f), N, Vol);
		break;
	case 1: // una respiración cerca de la nuca
		N = {FNotaCasa::Soplo(0.8f, 620.f, 980.f, 0.09f, 1.1f), FNotaCasa::Soplo(0.9f, 900.f, 420.f, 0.08f, 1.f, 1.f)};
		SinteCasa::TocarEn(this, Ojos + FRotator(0.f, Atras, 0.f).Vector() * 140.f, N, Vol);
		break;
	case 2: // algo que se apoya en otro cuarto
		N = {FNotaCasa::Soplo(0.5f, 420.f, 180.f, 0.1f, 2.f), FNotaCasa::Tono(92.f, 0.5f, 0.05f)};
		SinteCasa::TocarEn(this, Ojos + FVector(FMath::FRandRange(-500.f, 500.f), FMath::FRandRange(-500.f, 500.f), -45.f), N, Vol);
		break;
	default:
		break;
	}
}

void UPercepcionCasa::Oir(float Dt, float Oido)
{
	using PercepcionCasaPriv::Suave;
	if (!Fondo && (Reintento -= Dt) <= 0.f)
	{
		Reintento = 2.f;
		const FCapasCasa Nuevas = SinteCasa::NuevasCapas();
		Zumbido = SinteCasa::Agregar(Nuevas, {36.5f, 37.1f}, EOndaCasa::Seno, 110.f);
		Pitido = SinteCasa::Agregar(Nuevas, {5230.f}, EOndaCasa::Seno, 9000.f);
		Zumbido->Tau = 1.4f;
		Pitido->Tau = 2.f;
		Capas = Nuevas;
		Fondo = SinteCasa::Continuo(this, Nuevas);
	}
	const float Vol = Oido * UAjustesCasa::Volumen(ECanalCasa::Efectos);
	if (Fondo)
	{
		Zumbido->Ganancia = 0.16f * Suave(0.12f, 0.85f, Total) * Vol;
		Pitido->Ganancia = 0.0035f * Suave(0.45f, 0.9f, Total) * Vol;
	}

	// Respiración propia: crece con todo, no sólo con él.
	const float Agitado = FMath::Max(Total * 0.8f, Cansancio * 0.9f);
	if ((Respiro -= Dt) > 0.f) return;
	Respiro = (bInhala ? 1.5f : 1.9f) * (1.25f - 0.62f * Agitado);
	const float G = 0.085f * Suave(0.2f, 0.9f, Agitado);
	if (G * Vol > 0.004f)
	{
		SinteCasa::Tocar(this, {bInhala ? FNotaCasa::Soplo(0.75f - 0.25f * Agitado, 520.f, 900.f, G, 1.1f)
			: FNotaCasa::Soplo(0.95f - 0.3f * Agitado, 820.f, 380.f, G * 0.9f, 1.f)}, Vol);
	}
	bInhala = !bInhala;
}

void UPercepcionCasa::Ver(APersonajeCasa& P, float Dt, float Vision) const
{
	using PercepcionCasaPriv::Suave;
	const FOpcionesCasa& O = UAjustesCasa::Mis().Op;
	const float X = Total * Vision, Fuerte = Suave(0.24f, 0.9f, Total) * Vision;
	UCameraComponent* C = P.Camara;
	if (!C) return;

	// Base: los valores de ACieloCasa (viñeta 0,22; grano 0,06; saturación 0,94). La cámara los pisa.
	FPostProcessSettings& F = C->PostProcessSettings;
	F.bOverride_VignetteIntensity = true;
	F.VignetteIntensity = 0.22f + 0.5f * X;
	F.bOverride_FilmGrainIntensity = true;
	F.FilmGrainIntensity = 0.06f * O.Grano + 0.22f * X;
	F.bOverride_SceneFringeIntensity = true;
	F.SceneFringeIntensity = 1.8f * Fuerte;
	F.bOverride_ColorSaturation = true;
	const double Sat = 0.94 - 0.3 * X;
	F.ColorSaturation = FVector4(Sat, Sat, Sat, 1.0);

	// El ángulo se cierra hasta 3 grados y se mece apenas.
	const float Angulo = O.CampoVision - 3.f * X + 0.5f * Fuerte * FMath::Sin(Reloj * 0.9f);
	C->SetFieldOfView(FMath::FInterpTo(C->FieldOfView, Angulo, Dt, 6.f));
}
