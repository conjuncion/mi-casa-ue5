#include "Casa/PiezaMovil.h"

#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Engine/OverlapResult.h"
#include "Net/UnrealNetwork.h"
#include "Nucleo/EstadoCasa.h"
#include "Nucleo/PersonajeCasa.h"
#include "Objetos/ObjetoCasa.h"
#include "Tension/SinteCasa.h"

#define LOCTEXT_NAMESPACE "MiCasa"

APiezaMovil::APiezaMovil()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	bReplicates = true;
	Raiz = CreateDefaultSubobject<USceneComponent>(TEXT("Raiz"));
	SetRootComponent(Raiz);
	Eje = CreateDefaultSubobject<USceneComponent>(TEXT("Eje"));
	Eje->SetupAttachment(Raiz);
	Malla = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Malla"));
	Malla->SetupAttachment(Eje);
	Malla->SetMobility(EComponentMobility::Movable);
	Malla->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	// Cerrada no corta la navegación: Ernesto la abre al llegar.
	Malla->SetCanEverAffectNavigation(false);
	Hueco = CreateDefaultSubobject<UBoxComponent>(TEXT("Hueco"));
	Hueco->SetupAttachment(Eje);
	Hueco->SetBoxExtent(FVector::ZeroVector);
	Hueco->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void APiezaMovil::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(APiezaMovil, bAbierta);
	DOREPLIFETIME(APiezaMovil, MotivoTraba);
}

void APiezaMovil::BeginPlay()
{
	Super::BeginPlay();
	Avance = bAbierta ? 1.f : 0.f;
	if (Clave.ToString().StartsWith(TEXT("heladera")) && Movimiento == EMovimiento::Gira && GetNetMode() != NM_DedicatedServer)
	{
		// El centro de la hoja cerrada, un poco para adentro y arriba: ahí va la lamparita.
		Eje->SetRelativeRotation(FRotator::ZeroRotator);
		const FVector Centro = Malla->Bounds.Origin - GetActorRightVector() * 20.0 + FVector(0.0, 0.0, Malla->Bounds.BoxExtent.Z * 0.55);
		LuzAdentro = NewObject<UPointLightComponent>(this, TEXT("LuzAdentro"));
		LuzAdentro->SetupAttachment(Raiz);
		LuzAdentro->SetMobility(EComponentMobility::Movable);
		LuzAdentro->SetIntensityUnits(ELightUnits::Lumens);
		LuzAdentro->SetAttenuationRadius(260.f);
		LuzAdentro->SetSourceRadius(3.f);
		LuzAdentro->bUseTemperature = true;
		LuzAdentro->SetTemperature(6200.f);
		LuzAdentro->SetIntensity(0.f);
		LuzAdentro->RegisterComponent();
		LuzAdentro->SetWorldLocation(Centro);
		if (AEstadoCasa* S = AEstadoCasa::De(this)) S->AlCircuito.AddWeakLambda(this, [this](ECircuito) { Aplicar(); });
	}
	Aplicar();
	// Espera a que las cosas del cajón terminen de apoyarse y las deja viajando con él.
	if (HasAuthority() && Hueco->GetUnscaledBoxExtent().X > 0.f && !bAbierta)
	{
		FTimerHandle T;
		GetWorldTimerManager().SetTimer(T, this, &APiezaMovil::Cargar, 1.5f, false);
	}
}

FText APiezaMovil::TextoUsar_Implementation(const APersonajeCasa*) const
{
	if (EstaTrabada()) return FText::Format(LOCTEXT("Trabada", "{0}: {1}"), Nombre, MotivoTraba);
	return FText::Format(bAbierta ? LOCTEXT("Cerrar", "Cerrar {0}") : LOCTEXT("Abrir", "Abrir {0}"), FText::FromString(Nombre.ToString().ToLower()));
}

void APiezaMovil::Usar_Implementation(APersonajeCasa* Quien)
{
	Abrir(!bAbierta, Quien);
}

void APiezaMovil::Trabar(const FText& Motivo)
{
	MotivoTraba = Motivo;
}

bool APiezaMovil::Abrir(bool bNueva, AActor* Quien, bool bSilencio)
{
	if (!HasAuthority() || bNueva == bAbierta) return true;
	AEstadoCasa* S = AEstadoCasa::De(this);
	if (EstaTrabada())
	{
		if (S && !bSilencio) S->Ruido(Malla->Bounds.Origin, 0.12f, Quien);
		return false;
	}
	Cargar();
	bAbierta = bNueva;
	OnRep_Abierta();
	if (S && !bSilencio) S->Ruido(Malla->Bounds.Origin, Ruido, Quien);
	if (Pareja && Pareja->bAbierta != bNueva) Pareja->Abrir(bNueva, Quien, true);
	return true;
}

void APiezaMovil::OnRep_Abierta()
{
	SetActorTickEnabled(true);
	Sonar(false);
}

void APiezaMovil::Aplicar()
{
	const float K = FMath::InterpEaseInOut(0.f, 1.f, Avance, 1.8f);
	if (LuzAdentro)
	{
		const AEstadoCasa* S = AEstadoCasa::De(this);
		LuzAdentro->SetIntensity(Avance > 0.03f && (!S || S->HayCorriente(ECircuito::Cocina)) ? 420.f * FMath::Min(1.f, Avance * 5.f) : 0.f);
	}
	if (Movimiento == EMovimiento::Gira) Eje->SetRelativeRotation(FRotator(0.f, Angulo * K, 0.f));
	else Eje->SetRelativeLocation(Recorrido * K);
}

bool APiezaMovil::Estorba(float Desde, float Hasta) const
{
	// Una persona en el medio frena la hoja; no la atraviesa ni sale despedida.
	const FBox Caja = Malla->Bounds.GetBox().ExpandBy(1.f);
	TArray<FOverlapResult> R;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(PuertaEstorbo), false, this);
	if (!GetWorld()->OverlapMultiByObjectType(R, Caja.GetCenter(), FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn), FCollisionShape::MakeBox(Caja.GetExtent()), Q)) return false;
	const FVector Centro = Malla->Bounds.Origin;
	FVector Rumbo = Movimiento == EMovimiento::Desliza
		? GetActorTransform().TransformVectorNoScale(Recorrido) * FMath::Sign(Hasta - Desde)
		: FVector::CrossProduct(FVector::UpVector, Centro - Eje->GetComponentLocation()) * FMath::Sign(Angulo * (Hasta - Desde));
	Rumbo = Rumbo.GetSafeNormal2D();
	for (const FOverlapResult& O : R)
	{
		if (O.GetActor() && FVector::DotProduct(O.GetActor()->GetActorLocation() - Centro, Rumbo) > 0.f) return true;
	}
	return false;
}

void APiezaMovil::Tick(float Dt)
{
	Super::Tick(Dt);
	const float Meta = bAbierta ? 1.f : 0.f;
	const float Nuevo = FMath::FInterpConstantTo(Avance, Meta, Dt, 1.f / FMath::Max(Segundos, 0.05f));
	if (Ruido > 0.1f && Estorba(Avance, Nuevo)) return;
	Avance = Nuevo;
	Aplicar();
	if (FMath::IsNearlyEqual(Avance, Meta))
	{
		SetActorTickEnabled(false);
		Sonar(true);
		if (HasAuthority() && bAbierta) Descargar();
	}
}

/** Riel, bisagra o cajón, y el golpecito del final. */
void APiezaMovil::Sonar(bool bLlego) const
{
	if (GetNetMode() == NM_DedicatedServer) return;
	const float V = FMath::Clamp(Ruido * 1.6f, 0.06f, 0.4f);
	const bool bGrande = Malla->Bounds.BoxExtent.Z > 80.f;
	TArray<FNotaCasa> N;
	if (bLlego)
	{
		N = {FNotaCasa::Soplo(0.07f, bGrande ? 420.f : 900.f, 160.f, V * (bAbierta ? 0.5f : 1.f)), FNotaCasa::Tono(bGrande ? 92.f : 190.f, 0.09f, V * 0.5f)};
		if (!bAbierta && bGrande) N.Add(FNotaCasa::Soplo(0.03f, 2600.f, 1500.f, V * 0.6f, 2.f, 0.05f));
	}
	else if (Movimiento == EMovimiento::Desliza) N = {FNotaCasa::Soplo(Segundos, bGrande ? 520.f : 800.f, bGrande ? 760.f : 1100.f, V * 0.55f, 1.6f)};
	else if (bGrande) N = {FNotaCasa::Soplo(0.05f, 2400.f, 1200.f, V * 0.6f, 2.f), FNotaCasa::Soplo(Segundos * 0.8f, 310.f, 420.f, V * 0.35f, 6.f, 0.06f)};
	if (N.Num() > 0) SinteCasa::TocarEn(this, Malla->Bounds.Origin, N, 1.f, 160.f);
}

void APiezaMovil::Cargar()
{
	if (Hueco->GetUnscaledBoxExtent().X <= 0.f) return;
	TArray<FOverlapResult> R;
	GetWorld()->OverlapMultiByObjectType(R, Hueco->GetComponentLocation(), Hueco->GetComponentQuat(),
		FCollisionObjectQueryParams(ECC_PhysicsBody), FCollisionShape::MakeBox(Hueco->GetScaledBoxExtent()));
	for (const FOverlapResult& O : R)
	{
		AObjetoCasa* Cosa = Cast<AObjetoCasa>(O.GetActor());
		if (Cosa && !Cosa->EstaEnMano()) Cosa->Anclar(Eje);
	}
}

void APiezaMovil::Descargar()
{
	TArray<AActor*> Hijos;
	GetAttachedActors(Hijos);
	for (AActor* A : Hijos)
	{
		if (AObjetoCasa* Cosa = Cast<AObjetoCasa>(A)) Cosa->Desanclar();
	}
}

#undef LOCTEXT_NAMESPACE
