#include "Casa/VidrioCasa.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInterface.h"
#include "Mecanicas/Reacciones.h"
#include "Net/UnrealNetwork.h"
#include "Nucleo/EstadoCasa.h"
#include "Nucleo/PersonajeCasa.h"
#include "Objetos/CatalogoObjetos.h"
#include "Objetos/InventarioCasa.h"
#include "Objetos/ObjetoCasa.h"
#include "Tension/SinteCasa.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

AVidrioCasa::AVidrioCasa()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	bReplicates = true;
	Malla = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Malla"));
	SetRootComponent(Malla);
	Malla->SetMobility(EComponentMobility::Movable);
	Malla->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	Malla->SetNotifyRigidBodyCollision(true);
	Malla->SetCanEverAffectNavigation(false);
	Pedazos = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Pedazos"));
	Pedazos->SetupAttachment(Malla);
	Pedazos->SetMobility(EComponentMobility::Movable);
	Pedazos->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Pedazos->SetUsingAbsoluteLocation(true);
	Pedazos->SetUsingAbsoluteRotation(true);
	Pedazos->SetUsingAbsoluteScale(true);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Plano(TEXT("/Engine/BasicShapes/Plane.Plane"));
	Pedazos->SetStaticMesh(Plano.Object);
}

void AVidrioCasa::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AVidrioCasa, Punto);
	DOREPLIFETIME(AVidrioCasa, Fuerza);
	DOREPLIFETIME(AVidrioCasa, bRoto);
}

void AVidrioCasa::BeginPlay()
{
	Super::BeginPlay();
	if (UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/MiCasa/Materiales/M_Esquirla.M_Esquirla"), nullptr, LOAD_NoWarn | LOAD_Quiet)) Pedazos->SetMaterial(0, M);
	if (HasAuthority()) Malla->OnComponentHit.AddDynamic(this, &AVidrioCasa::AlGolpear);
	if (bRoto) Desparramar(true);
}

bool AVidrioCasa::PuedeUsar_Implementation(const APersonajeCasa* Quien) const
{
	return !bRoto;
}

FText AVidrioCasa::TextoUsar_Implementation(const APersonajeCasa* Quien) const
{
	if (bRoto) return FText::GetEmpty();
	const AObjetoCasa* O = Quien ? Quien->Inventario->EnMano() : nullptr;
	return O ? FText::Format(INVTEXT("Romper el vidrio con {0}"), FText::FromString(O->NombreCorto())) : INVTEXT("Romper el vidrio de una piña");
}

void AVidrioCasa::Usar_Implementation(APersonajeCasa* Quien)
{
	const FVector Dir = Quien->HaciaDonde();
	// Con la mano vacía se rompe igual, pero te cortás.
	if (!Quien->Inventario->EnMano()) Quien->Lastimar(0.08f, TEXT("vidrio"));
	const FBox Caja = Malla->Bounds.GetBox();
	Romper(Caja.GetClosestPointTo(Quien->Ojos() + Dir * FVector::Dist(Quien->Ojos(), Caja.GetCenter())), Dir * 320.0, Quien);
}

void AVidrioCasa::AlGolpear(UPrimitiveComponent*, AActor* Otro, UPrimitiveComponent*, FVector Impulso, const FHitResult& Golpe)
{
	const AObjetoCasa* O = Cast<AObjetoCasa>(Otro);
	// Una almohada rebota; un vaso a 3 m/s ya lo rompe.
	if (bRoto || !O || O->Fila().Masa < 0.15f || Impulso.Size() < O->Fila().Masa * 150.f) return;
	const FVector Hacia = (GetActorLocation() - O->GetActorLocation()).GetSafeNormal2D() * 260.0;
	const TWeakObjectPtr<AActor> Con(Otro);
	GetWorldTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [this, Donde = FVector(Golpe.ImpactPoint), Hacia, Con] { Romper(Donde, Hacia, Con.Get()); }));
}

void AVidrioCasa::Romper(const FVector& Donde, const FVector& Golpe, AActor* Quien)
{
	if (!HasAuthority() || bRoto) return;
	Punto = Donde;
	Fuerza = Golpe;
	bRoto = true;
	if (UReacciones* R = UReacciones::De(this)) R->Efecto(EEfectoCasa::Vidrio, Donde);
	if (AEstadoCasa* S = AEstadoCasa::De(this)) S->Ruido(Donde, 1.f, Quien);
	OnRep_Roto();
	ForceNetUpdate();
}

void AVidrioCasa::OnRep_Roto()
{
	if (bRoto && HasActorBegunPlay()) Desparramar(false);
}

void AVidrioCasa::Desparramar(bool bYaEstaba)
{
	Malla->SetVisibility(false);
	Malla->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetActorTickEnabled(true);
	if (GetNetMode() == NM_DedicatedServer) return;

	const FBoxSphereBounds B = Malla->Bounds;
	// El paño es finito en X o en Y.
	const bool bFinoX = B.BoxExtent.X < B.BoxExtent.Y;
	const FVector Ancho = bFinoX ? FVector(0.0, B.BoxExtent.Y, 0.0) : FVector(B.BoxExtent.X, 0.0, 0.0), Cara = bFinoX ? FVector::ForwardVector : FVector::RightVector;
	const FQuat Parado = FRotationMatrix::MakeFromZ(Cara).ToQuat();
	TArray<FTransform> T;
	const int32 Sueltos = FMath::Clamp(FMath::RoundToInt32(B.BoxExtent.Size() * 0.8), 34, 90);
	for (int32 i = 0; i < Sueltos; ++i)
	{
		FPedazo E;
		E.P = B.Origin + Ancho * FMath::FRandRange(-0.95, 0.95) + FVector(0.0, 0.0, B.BoxExtent.Z * FMath::FRandRange(-0.95, 0.95));
		const double Cerca = FMath::Exp(-FVector::Dist(E.P, Punto) / 45.0);
		E.V = FVector(Fuerza) * (0.12 + Cerca * FMath::FRandRange(0.5, 1.1)) + FMath::VRand() * 45.0;
		E.W = FMath::VRand() * FMath::FRandRange(2.0, 9.0);
		E.Q = FQuat(Cara, FMath::FRandRange(0.0, 2.0 * PI)) * Parado;
		const double Talle = FMath::FRandRange(0.03, 0.15) * (1.2 - Cerca * 0.8);
		E.Escala = FVector(Talle, Talle * FMath::FRandRange(0.5, 1.0), 1.0);
		if (bYaEstaba) { E.P.Z = B.Origin.Z - B.BoxExtent.Z; E.P += Cara * FMath::FRandRange(-60.0, 60.0); }
		L.Add(E);
		T.Emplace(E.Q, E.P, E.Escala);
	}
	// Los dientes que quedan agarrados al marco.
	for (int32 i = 0; i < 26; ++i)
	{
		const double U = FMath::FRandRange(-1.0, 1.0);
		const int32 Lado = i % 4;
		const FVector P = Lado < 2 ? Ancho * U + FVector(0.0, 0.0, B.BoxExtent.Z * (Lado ? 0.97 : -0.97)) : Ancho * (Lado == 2 ? 0.97 : -0.97) + FVector(0.0, 0.0, B.BoxExtent.Z * U);
		const double Talle = FMath::FRandRange(0.06, 0.17);
		T.Emplace(FQuat(Cara, FMath::FRandRange(0.0, 2.0 * PI)) * Parado, B.Origin + P, FVector(Talle, Talle * 0.7, 1.0));
	}
	Pedazos->AddInstances(T, false, true);
	if (bYaEstaba) return;

	// El estallido y una lluvia de pedacitos contra el piso.
	TArray<FNotaCasa> N = {FNotaCasa::Soplo(0.12f, 5200.f, 2600.f, 0.9f, 0.8f), FNotaCasa::Soplo(0.5f, 7800.f, 5200.f, 0.35f, 1.5f, 0.04f), FNotaCasa::Tono(170.f, 0.1f, 0.35f)};
	for (int32 i = 0; i < 22; ++i) N.Add(FNotaCasa::Tono(FMath::FRandRange(2300.f, 6800.f), FMath::FRandRange(0.05f, 0.22f), FMath::FRandRange(0.03f, 0.13f), FMath::FRandRange(0.05f, 0.95f)));
	SinteCasa::TocarEn(this, Punto, N, 1.f, 420.f);
}

void AVidrioCasa::Tick(float Dt)
{
	Super::Tick(Dt);
	if (!bRoto) return;

	// Pisar los vidrios hace ruido: agachado, casi nada.
	if ((Pisada -= Dt) <= 0.f)
	{
		Pisada = 0.45f;
		const FVector Pie(Malla->Bounds.Origin.X, Malla->Bounds.Origin.Y, Malla->Bounds.Origin.Z - Malla->Bounds.BoxExtent.Z);
		for (TActorIterator<APersonajeCasa> It(GetWorld()); It; ++It)
		{
			if (It->bIsCrouched || It->Postura != EPostura::DePie || It->GetVelocity().SizeSquared2D() < 2500.0 || FVector::DistSquared2D(It->GetActorLocation(), Pie) > FMath::Square(110.0)) continue;
			if (AEstadoCasa* S = AEstadoCasa::De(this); S && HasAuthority()) S->Ruido(It->GetActorLocation(), 0.4f, *It);
			if (GetNetMode() != NM_DedicatedServer) SinteCasa::TocarEn(this, It->GetActorLocation() - FVector(0.0, 0.0, 85.0), {FNotaCasa::Soplo(0.09f, 4300.f, 2500.f, 0.22f, 1.2f), FNotaCasa::Tono(3900.f, 0.05f, 0.06f, 0.03f)}, 1.f, 130.f);
		}
	}

	Dt = FMath::Min(Dt, 0.05f);
	const FCollisionQueryParams Q(SCENE_QUERY_STAT(Esquirla), false, this);
	bool bCambio = false;
	for (int32 i = 0; i < L.Num(); ++i)
	{
		FPedazo& E = L[i];
		if (E.bQuieto) continue;
		bCambio = true;
		E.V.Z -= 980.0 * Dt;
		const FVector Va = E.P + E.V * Dt;
		FHitResult H;
		if (GetWorld()->LineTraceSingleByObjectType(H, E.P, Va, FCollisionObjectQueryParams(ECC_WorldStatic), Q) && !H.bStartPenetrating)
		{
			E.P = H.ImpactPoint + H.ImpactNormal * 0.4;
			E.V = E.V.MirrorByVector(H.ImpactNormal) * 0.28;
			E.W *= 0.5;
			if (H.ImpactNormal.Z > 0.6 && E.V.SizeSquared() < 2500.0)
			{
				// Queda acostado en el piso.
				E.bQuieto = true;
				E.Q = FQuat(FVector::UpVector, FMath::FRandRange(0.0, 2.0 * PI));
			}
		}
		else E.P = Va;
		if (E.P.Z < -200.0) E.bQuieto = true;
		if (!E.bQuieto && !E.W.IsNearlyZero()) E.Q = FQuat(E.W.GetSafeNormal(), E.W.Size() * Dt) * E.Q;
		Pedazos->UpdateInstanceTransform(i, FTransform(E.Q, E.P, E.Escala), true, false, true);
	}
	if (bCambio) Pedazos->MarkRenderStateDirty();
}
