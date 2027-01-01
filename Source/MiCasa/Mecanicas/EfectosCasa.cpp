#include "Mecanicas/EfectosCasa.h"

#include "Components/PointLightComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Net/UnrealNetwork.h"
#include "Nucleo/EstadoCasa.h"
#include "Nucleo/PersonajeCasa.h"
#include "Objetos/ObjetoCasa.h"
#include "Particles/ParticleSystem.h"
#include "Sound/SoundBase.h"

AEfectosCasa::AEfectosCasa()
{
	bReplicates = true;
	bAlwaysRelevant = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Raiz")));
}

void AEfectosCasa::Tocar_Implementation(EEfectoCasa Cual, FVector_NetQuantize Lugar, FVector_NetQuantizeNormal Dir, float Escala)
{
	if (GetNetMode() == NM_DedicatedServer) return;
	UFXSystemAsset* Recurso = nullptr;
	if (const TSoftObjectPtr<UFXSystemAsset>* P = Particulas.Find(Cual)) Recurso = P->LoadSynchronous();
	if (UParticleSystem* Viejo = Cast<UParticleSystem>(Recurso)) UGameplayStatics::SpawnEmitterAtLocation(GetWorld(), Viejo, Lugar, Dir.Rotation(), FVector(Escala));
	if (const TSoftObjectPtr<USoundBase>* S = Sonidos.Find(Cual))
	{
		if (USoundBase* Suena = S->LoadSynchronous()) UGameplayStatics::PlaySoundAtLocation(this, Suena, Lugar, FMath::Clamp(Escala, 0.1f, 1.5f));
	}
	AlEfecto(Cual, Lugar, Dir, Escala, Recurso);
}

AFuegoCasa::AFuegoCasa()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	Luz = CreateDefaultSubobject<UPointLightComponent>(TEXT("Luz"));
	SetRootComponent(Luz);
	Luz->SetMobility(EComponentMobility::Movable);
	Luz->SetIntensityUnits(ELightUnits::Lumens);
	Luz->SetLightColor(FLinearColor(1.f, 0.42f, 0.12f));
	Luz->SetAttenuationRadius(500.f);
	Luz->SourceRadius = 8.f;
}

void AFuegoCasa::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const
{
	Super::GetLifetimeReplicatedProps(Out);
	DOREPLIFETIME(AFuegoCasa, Medida);
}

void AFuegoCasa::BeginPlay()
{
	Super::BeginPlay();
	if (UParticleSystem* Viejo = Cast<UParticleSystem>(Llamas.LoadSynchronous())) UGameplayStatics::SpawnEmitterAttached(Viejo, Luz);
	if (USoundBase* Suena = Sonido.LoadSynchronous()) UGameplayStatics::SpawnSoundAttached(Suena, Luz);
	AlPrender(Medida);
}

void AFuegoCasa::EndPlay(const EEndPlayReason::Type Razon)
{
	if (Razon == EEndPlayReason::Destroyed && GetNetMode() != NM_DedicatedServer)
	{
		if (UMaterialInterface* M = Tizne.LoadSynchronous())
		{
			UGameplayStatics::SpawnDecalAtLocation(this, M, FVector(20.f, 28.f * Medida, 28.f * Medida), GetActorLocation(), FRotator(-90.f, 0.f, 0.f));
		}
	}
	Super::EndPlay(Razon);
}

void AFuegoCasa::Tick(float Dt)
{
	Super::Tick(Dt);
	const float T = GetWorld()->GetTimeSeconds();
	Luz->SetIntensity(900.f * Medida * (0.8f + 0.25f * FMath::PerlinNoise1D(T * 7.f + GetUniqueID())));
	if (!HasAuthority()) return;

	AObjetoCasa* Q = Quemando.Get();
	if (Q) SetActorLocation(Q->GetActorLocation());
	Resta -= Dt;
	if (Resta <= 0.f)
	{
		if (Q) Q->Destroy();
		Destroy();
		return;
	}
	if ((ProximoDano -= Dt) > 0.f) return;
	ProximoDano = 0.25f;
	const FVector Aca = GetActorLocation();
	if (AEstadoCasa* S = AEstadoCasa::De(this)) S->Ruido(Aca, 0.06f, this);
	for (TActorIterator<APersonajeCasa> It(GetWorld()); It; ++It)
	{
		const FVector D = It->GetActorLocation() - Aca;
		if (D.Size2D() < 45.f * Medida + 20.f && FMath::Abs(D.Z) < 130.f) It->Lastimar(0.16f * 0.25f, TEXT("fuego"));
	}
}
