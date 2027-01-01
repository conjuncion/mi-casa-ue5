#include "Tension/MusicaCasa.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Interfaz/AjustesCasa.h"
#include "Kismet/GameplayStatics.h"
#include "Math/RandomStream.h"
#include "Nucleo/EstadoCasa.h"

bool UMusicaCasa::ShouldCreateSubsystem(UObject* Afuera) const
{
	return !IsRunningDedicatedServer() && Super::ShouldCreateSubsystem(Afuera);
}

bool UMusicaCasa::DoesSupportWorldType(const EWorldType::Type Tipo) const
{
	return Tipo == EWorldType::Game || Tipo == EWorldType::PIE;
}

TStatId UMusicaCasa::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UMusicaCasa, STATGROUP_Tickables);
}

AActor* UMusicaCasa::Ernesto(const UObject* Contexto)
{
	TArray<AActor*> L;
	UGameplayStatics::GetAllActorsWithTag(Contexto, TEXT("Ernesto"), L);
	return L.Num() > 0 ? L[0] : nullptr;
}

void UMusicaCasa::Tick(float Dt)
{
	Super::Tick(Dt);
	const UWorld* W = GetWorld();
	const AEstadoCasa* S = AEstadoCasa::De(this);
	if (!W || !S || W->GetNetMode() == NM_DedicatedServer) return;

	if (!Musica)
	{
		if ((Reintento -= Dt) > 0.f) return;
		Reintento = 2.f;
		const FCapasCasa Nuevas = SinteCasa::NuevasCapas();
		Bajo = SinteCasa::Agregar(Nuevas, {48.9f, 49.3f, 73.6f}, EOndaCasa::Sierra, 150.f);
		Medio = SinteCasa::Agregar(Nuevas, {146.8f, 155.9f, 207.9f}, EOndaCasa::Triangulo, 520.f);
		Agudo = SinteCasa::Agregar(Nuevas, {1244.5f, 1318.5f, 1401.f, 1661.f}, EOndaCasa::Seno, 4000.f);
		Capas = Nuevas;
		Musica = SinteCasa::Continuo(this, Nuevas);
		if (!Musica) return;
	}

	const bool bPausa = W->IsPaused();
	const int32 Nivel = FMath::Clamp(static_cast<int32>(S->NivelErnesto), 0, 3);
	const float Vol = bPausa ? 0.f : 0.9f * UAjustesCasa::Volumen(ECanalCasa::Musica);
	static const float VolBajo[] = {0.f, 0.13f, 0.2f, 0.27f};
	static const float VolMedio[] = {0.f, 0.f, 0.035f, 0.05f};
	static const float VolAgudo[] = {0.f, 0.f, 0.f, 0.02f};

	Bajo->Ganancia = Vol * (Nivel == 0 && S->EsNoche() ? 0.035f : VolBajo[Nivel]);
	Bajo->Tau = bPausa || Nivel > 0 ? 0.5f : 2.2f;
	Medio->Ganancia = Vol * VolMedio[Nivel];
	Medio->Tau = bPausa || Nivel > 0 ? 0.9f : 1.6f;
	Medio->Corte = 300.f + 900.f * FMath::Clamp(S->AlertaErnesto, 0.f, 1.f);
	Agudo->Ganancia = Vol * VolAgudo[Nivel];
	Agudo->Tau = Nivel == 3 ? 0.25f : 0.8f;
	Agudo->Temblor = Nivel == 3 ? 0.012f * Vol : 0.f;

	if (Nivel > 0 && Silbido.IsValid())
	{
		// Si deja de silbar, algo notó: se corta en seco, a mitad de la nota.
		Silbido->FadeOut(0.05f, 0.f);
		Silbido.Reset();
	}
	if (bPausa) return;

	if (Nivel != NivelAntes)
	{
		const int32 Antes = NivelAntes;
		NivelAntes = Nivel;
		AlCambiarNivel(Antes, Nivel);
	}
	if (Nivel == 2 && (Latido -= Dt) < 0.f)
	{
		Latido = 1.15f;
		SinteCasa::Tocar(this, {FNotaCasa::Tono(61.f, 0.22f, 0.34f), FNotaCasa::Soplo(0.1f, 120.f, 60.f, 0.2f, 1.f)}, Vol);
	}
	if (Nivel == 0) Silbar(*S, 0.9f * UAjustesCasa::Volumen(ECanalCasa::Efectos));
}

void UMusicaCasa::AlCambiarNivel(int32 Antes, int32 Ahora)
{
	const float Vol = 0.9f * UAjustesCasa::Volumen(ECanalCasa::Musica);
	TArray<FNotaCasa> N;
	if (Ahora == 0)
	{
		// Alivio: se nota que pasó.
		N = {FNotaCasa::Soplo(1.5f, 900.f, 260.f, 0.16f, 0.8f), FNotaCasa::Tono(196.f, 1.6f, 0.06f, 0.2f),
			FNotaCasa::Tono(246.9f, 1.8f, 0.05f, 0.35f), FNotaCasa::Tono(293.7f, 2.2f, 0.05f, 0.5f)};
	}
	else if (Ahora < Antes) return;
	else if (Ahora == 3)
	{
		N = {FNotaCasa::Tono(98.f, 1.6f, 0.5f), FNotaCasa::Tono(104.f, 1.6f, 0.4f), FNotaCasa::Soplo(1.2f, 2600.f, 500.f, 0.28f, 2.f),
			FNotaCasa::Tono(1244.f, 1.3f, 0.05f), FNotaCasa::Tono(1318.f, 1.3f, 0.05f), FNotaCasa::Tono(1401.f, 1.3f, 0.05f)};
	}
	else if (Ahora == 2)
	{
		N = {FNotaCasa::Tono(73.f, 1.4f, 0.3f), FNotaCasa::Tono(77.8f, 1.4f, 0.2f), FNotaCasa::Soplo(0.9f, 300.f, 140.f, 0.2f, 2.f)};
	}
	else
	{
		N = {FNotaCasa::Tono(110.f, 0.9f, 0.16f), FNotaCasa::Tono(116.5f, 0.9f, 0.1f)};
	}
	SinteCasa::Tocar(this, N, Vol);
}

void UMusicaCasa::Silbar(const AEstadoCasa& S, float Vol)
{
	// Un turno cada 11 s y el comienzo corrido hasta 4 s: entre 7 y 15 s de uno a otro, igual en todas las máquinas.
	const double Ahora = S.GetServerWorldTimeSeconds();
	const int64 Turno = static_cast<int64>(Ahora / 11.0);
	if (Turno == TurnoHecho) return;
	FRandomStream Azar(static_cast<int32>(Turno * 7919 + 17));
	const double Pasado = Ahora - Turno * 11.0 - Azar.FRandRange(0.5f, 4.5f);
	if (Pasado < 0.0) return;
	TurnoHecho = Turno;
	if (Pasado > 1.0) return; // llegó tarde: no arranca a destiempo

	const AActor* E = Ernesto(this);
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (!E || !E->GetRootComponent() || E->IsHidden() || E->ActorHasTag(TEXT("Callado")) || !PC || !PC->PlayerCameraManager) return;
	const FVector Boca = E->GetActorLocation() + FVector(0.f, 0.f, 70.f);
	if (FVector::Dist2D(Boca, PC->PlayerCameraManager->GetCameraLocation()) > 1300.f) return;

	struct FPaso { float Hz, Dura; };
	static const TArray<FPaso> Melodias[] = {
		{{587.f, 0.28f}, {659.f, 0.2f}, {698.f, 0.5f}, {659.f, 0.24f}, {587.f, 0.62f}},
		{{698.f, 0.3f}, {784.f, 0.24f}, {880.f, 0.62f}, {784.f, 0.3f}, {698.f, 0.26f}, {659.f, 0.7f}},
		{{587.f, 0.26f}, {523.f, 0.24f}, {494.f, 0.3f}, {587.f, 0.72f}},
	};
	TArray<FNotaCasa> N;
	float T = 0.f;
	for (const FPaso& P : Melodias[Turno % 3])
	{
		N.Add(FNotaCasa::Silbo(P.Hz * 1.5f, P.Dura * 1.05f, 0.085f, T));
		N.Add(FNotaCasa::Silbo(P.Hz * 1.503f, P.Dura, 0.03f, T));
		N.Add(FNotaCasa::Soplo(P.Dura, P.Hz * 1.5f, P.Hz * 1.5f, 0.02f, 14.f, T));
		T += P.Dura + 0.03f;
	}
	Silbido = SinteCasa::TocarEn(this, Boca, N, Vol, 170.f, E->GetRootComponent());
}
