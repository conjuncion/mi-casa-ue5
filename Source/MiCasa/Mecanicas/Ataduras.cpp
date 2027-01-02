#include "Mecanicas/Ataduras.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Mecanicas/Reacciones.h"
#include "Mecanicas/ReglasPuras.h"
#include "Net/UnrealNetwork.h"
#include "Nucleo/PersonajeCasa.h"
#include "Objetos/ObjetoCasa.h"
#include "PhysicsEngine/PhysicsConstraintComponent.h"
#include "UObject/ConstructorHelpers.h"

AUnionCasa::AUnionCasa()
{
	bReplicates = true;
	bAlwaysRelevant = true;
	Junta = CreateDefaultSubobject<UPhysicsConstraintComponent>(TEXT("Junta"));
	SetRootComponent(Junta);
	Junta->SetDisableCollision(true);
	Junta->SetLinearXLimit(LCM_Locked, 0.f);
	Junta->SetLinearYLimit(LCM_Locked, 0.f);
	Junta->SetLinearZLimit(LCM_Locked, 0.f);
	Junta->SetAngularSwing1Limit(ACM_Locked, 0.f);
	Junta->SetAngularSwing2Limit(ACM_Locked, 0.f);
	Junta->SetAngularTwistLimit(ACM_Locked, 0.f);
}

void AUnionCasa::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AUnionCasa, Uno);
	DOREPLIFETIME(AUnionCasa, Otro);
}

void AUnionCasa::Montar()
{
	if (!HasAuthority()) return;
	if (!IsValid(Uno) || !IsValid(Otro))
	{
		Destroy();
		return;
	}
	Junta->BreakConstraint();
	if (Uno->GetEstado() != EEstadoObjeto::Suelto || Otro->GetEstado() != EEstadoObjeto::Suelto) return;
	SetActorLocation(Otro->GetActorLocation());
	Junta->SetConstrainedComponents(Uno->Malla, NAME_None, Otro->Malla, NAME_None);
}

ASogaCasa::ASogaCasa()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PrePhysics;
	bReplicates = true;
	bAlwaysRelevant = true;
	Tramos = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Tramos"));
	SetRootComponent(Tramos);
	Tramos->SetMobility(EComponentMobility::Movable);
	Tramos->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cilindro(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	Tramos->SetStaticMesh(Cilindro.Object);
	Tags.Add(TEXT("Provisorio"));
}

void ASogaCasa::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ASogaCasa, PuntaA);
	DOREPLIFETIME(ASogaCasa, PuntaB);
	DOREPLIFETIME(ASogaCasa, PuntoB);
	DOREPLIFETIME(ASogaCasa, Polea);
	DOREPLIFETIME(ASogaCasa, bPolea);
	DOREPLIFETIME(ASogaCasa, Largo);
}

namespace
{
	constexpr int32 TramosDeSoga = 14;

	UPrimitiveComponent* CuerpoDe(const AActor* A)
	{
		UPrimitiveComponent* C = A ? Cast<UPrimitiveComponent>(A->GetRootComponent()) : nullptr;
		return C && C->IsSimulatingPhysics() ? C : nullptr;
	}
}

void ASogaCasa::BeginPlay()
{
	Super::BeginPlay();
	for (int32 i = 0; i < TramosDeSoga; ++i) Tramos->AddInstance(FTransform(FQuat::Identity, FVector::ZeroVector, FVector(0.001f)), true);
}

FVector ASogaCasa::LugarDe(const AActor* A) const
{
	if (!IsValid(A)) return PuntoB;
	if (const APersonajeCasa* P = Cast<APersonajeCasa>(A)) return P->Ojos() + P->HaciaDonde().GetSafeNormal2D() * 35.f - FVector(0.f, 0.f, 35.f);
	return A->GetActorLocation();
}

float ASogaCasa::Distancia() const
{
	const FVector A = LugarDe(PuntaA), B = LugarDe(PuntaB);
	return bPolea ? FVector::Dist(A, Polea) + FVector::Dist(B, Polea) : FVector::Dist(A, B);
}

void ASogaCasa::Atar(AActor* A, AActor* B)
{
	PuntaA = A;
	PuntaB = B;
	Largo = 200.f;
}

void ASogaCasa::PasarPorPolea(const FVector& Donde)
{
	Polea = Donde;
	bPolea = true;
	Largo = Distancia() + 10.f;
}

void ASogaCasa::Cerrar(AActor* B, const FVector& Punto)
{
	PuntaB = B;
	PuntoB = Punto;
	Largo = bPolea ? Distancia() + 2.f : FMath::Max(50.f, Distancia() * 1.03f);
	for (AActor* P : {PuntaA.Get(), PuntaB.Get()})
	{
		if (UPrimitiveComponent* C = CuerpoDe(P)) C->WakeRigidBody();
	}
}

void ASogaCasa::Tirar(const FVector& A, const FVector& B)
{
	UPrimitiveComponent* CA = CuerpoDe(PuntaA);
	UPrimitiveComponent* CB = CuerpoDe(PuntaB);
	const FVector HaciaA = (bPolea ? Polea : B) - A, HaciaB = (bPolea ? Polea : A) - B;
	const float Exceso = (bPolea ? HaciaA.Size() + HaciaB.Size() : HaciaA.Size()) - Largo;
	// Si el que la tiene se va muy lejos, se le escapa de las manos.
	if (Exceso > 250.f && Cast<APersonajeCasa>(PuntaB))
	{
		Destroy();
		return;
	}
	if (Exceso <= 0.f || (!CA && !CB)) return;
	const float Ma = CA ? CA->GetMass() : 0.f, Mb = CB ? CB->GetMass() : 0.f;
	const float Reducida = 1.f / ((CA ? 1.f / FMath::Max(Ma, 0.05f) : 0.f) + (CB ? 1.f / FMath::Max(Mb, 0.05f) : 0.f));
	const FVector Da = HaciaA.GetSafeNormal(), Db = HaciaB.GetSafeNormal();
	const float Estira = -((CA ? FVector::DotProduct(CA->GetPhysicsLinearVelocity(), Da) : 0.f) + (CB ? FVector::DotProduct(CB->GetPhysicsLinearVelocity(), Db) : 0.f));
	// Resorte amortiguado sobre la masa reducida. Con polea se suma la tensión justa: así el contrapeso levanta.
	float Tension = Reducida * (400.f * FMath::Min(Exceso, 25.f) + 40.f * Estira);
	if (bPolea && CA && CB) Tension += Reglas::TensionPolea(Ma, Mb);
	Tension = FMath::Max(Tension, 0.f);
	// Al llegar a la polea se traba: no pasa del otro lado.
	if (CA && (!bPolea || HaciaA.Size() > 35.f)) CA->AddForce(Da * Tension);
	if (CB && (!bPolea || HaciaB.Size() > 35.f)) CB->AddForce(Db * Tension);
}

void ASogaCasa::Dibujar(const FVector& A, const FVector& B)
{
	// Lo que sobra cuelga.
	const float Floja = bPolea ? 0.f : FMath::Sqrt(FMath::Max(0.f, FMath::Square(Largo) - static_cast<float>(FVector::DistSquared(A, B)))) * 0.42f;
	auto Punto = [&](int32 i)
	{
		const float K = static_cast<float>(i) / TramosDeSoga;
		if (bPolea) return K < 0.5f ? FMath::Lerp(A, Polea, K * 2.f) : FMath::Lerp(Polea, B, K * 2.f - 1.f);
		return FMath::Lerp(A, B, K) - FVector(0.f, 0.f, Floja * FMath::Sin(PI * K));
	};
	for (int32 i = 0; i < TramosDeSoga; ++i)
	{
		const FVector P = Punto(i), D = Punto(i + 1) - P;
		const FTransform T(FQuat::FindBetweenVectors(FVector::UpVector, D.GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector)), P + D * 0.5f, FVector(0.013f, 0.013f, D.Size() / 100.f));
		Tramos->UpdateInstanceTransform(i, T, true, i == TramosDeSoga - 1, true);
	}
}

void ASogaCasa::Tick(float Dt)
{
	Super::Tick(Dt);
	if (HasAuthority() && (!IsValid(PuntaA) || (PuntaB && !IsValid(PuntaB))))
	{
		Destroy();
		return;
	}
	const FVector A = LugarDe(PuntaA), B = LugarDe(PuntaB);
	if (GetNetMode() != NM_DedicatedServer) Dibujar(A, B);
	if (HasAuthority()) Tirar(A, B);
}
