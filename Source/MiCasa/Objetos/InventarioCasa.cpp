#include "Objetos/InventarioCasa.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Mecanicas/Reacciones.h"
#include "Net/UnrealNetwork.h"
#include "Nucleo/PersonajeCasa.h"
#include "Objetos/ObjetoCasa.h"

UInventarioCasa::UInventarioCasa()
{
	PrimaryComponentTick.bCanEverTick = true;
	// Después de la cámara: lo que llevás no se queda un cuadro atrás.
	PrimaryComponentTick.TickGroup = TG_PostPhysics;
	SetIsReplicatedByDefault(true);
	Cosas.SetNum(Lugares);
}

void UInventarioCasa::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UInventarioCasa, Cosas);
	DOREPLIFETIME(UInventarioCasa, Arrastrado);
	DOREPLIFETIME(UInventarioCasa, Mano);
}

APersonajeCasa* UInventarioCasa::Dueno() const { return Cast<APersonajeCasa>(GetOwner()); }

AObjetoCasa* UInventarioCasa::EnLugar(int32 i) const
{
	AObjetoCasa* O = Cosas.IsValidIndex(i) ? Cosas[i].Get() : nullptr;
	return IsValid(O) ? O : nullptr;
}

bool UInventarioCasa::Tiene(const FString& Cual) const
{
	for (int32 i = 0; i < Lugares; ++i)
	{
		const AObjetoCasa* O = EnLugar(i);
		if (O && O->Tipo.ToString() == Cual) return true;
	}
	return false;
}

/* ---- servidor ---- */

void UInventarioCasa::Repartir()
{
	UReacciones* R = UReacciones::De(this);
	for (int32 i = 0; i < Lugares; ++i)
	{
		AObjetoCasa* O = EnLugar(i);
		if (!O) continue;
		O->Llevar(i == Mano);
		if (i == Mano) O->SetActorLocation(LugarDeMano(O), false, nullptr, ETeleportType::TeleportPhysics);
		if (R) R->ActualizarUnidos(O);
	}
}

void UInventarioCasa::Agarrar(AObjetoCasa* O)
{
	APersonajeCasa* P = Dueno();
	if (!P || !P->HasAuthority()) return;
	if (Arrastrado)
	{
		Arrastrado = nullptr;
		return;
	}
	if (!IsValid(O) || O->EstaEnMano()) return;
	UReacciones* R = UReacciones::De(this);
	if ((R ? R->MasaTotal(O) : 0.f) > MasaArrastre)
	{
		O->Desanclar();
		if (O->GetEstado() == EEstadoObjeto::Suelto) Arrastrado = O;
		return;
	}
	int32 Libre = EnMano() ? INDEX_NONE : Mano;
	for (int32 i = 0; i < Lugares && Libre == INDEX_NONE; ++i)
	{
		if (!EnLugar(i)) Libre = i;
	}
	if (Libre == INDEX_NONE)
	{
		Soltar(40.f, P->HaciaDonde());
		Libre = Mano;
	}
	Cosas[Libre] = O;
	Mano = Libre;
	Repartir();
}

bool UInventarioCasa::Sacar(AObjetoCasa* O)
{
	for (TObjectPtr<AObjetoCasa>& C : Cosas)
	{
		if (C != O) continue;
		C = nullptr;
		return true;
	}
	return false;
}

void UInventarioCasa::Soltar(float Impulso, FVector Dir)
{
	APersonajeCasa* P = Dueno();
	if (!P || !P->HasAuthority()) return;
	UReacciones* R = UReacciones::De(this);
	AObjetoCasa* O = Arrastrado ? Arrastrado.Get() : EnMano();
	if (!IsValid(O)) return;
	const float Masa = R ? R->MasaTotal(O) : 1.f;
	const FVector Vel = Dir.GetSafeNormal() * Impulso / FMath::Max(1.f, FMath::Sqrt(Masa / 1.5f));
	if (Arrastrado)
	{
		Arrastrado = nullptr;
		if (Impulso > 100.f) O->Malla->SetPhysicsLinearVelocity(Vel, true);
		return;
	}
	Sacar(O);
	O->Liberar(LugarDeMano(O), Vel + P->GetVelocity());
	if (R) R->ActualizarUnidos(O);
}

void UInventarioCasa::Elegir(int32 i)
{
	if (!Cosas.IsValidIndex(i) || i == Mano) return;
	Mano = i;
	Repartir();
}

void UInventarioCasa::Combinar(AActor* Con)
{
	if (UReacciones* R = UReacciones::De(this)) R->Combinar(Dueno(), EnMano(), Con);
}

FText UInventarioCasa::TextoCombinar(AActor* Con) const
{
	UReacciones* R = UReacciones::De(this);
	return R ? R->TextoCombinar(Dueno(), EnMano(), Con) : FText::GetEmpty();
}

void UInventarioCasa::EndPlay(const EEndPlayReason::Type Razon)
{
	// El que se desconecta deja sus cosas en el piso.
	if (Razon == EEndPlayReason::Destroyed && GetOwner() && GetOwner()->HasAuthority())
	{
		for (int32 i = 0; i < Lugares; ++i)
		{
			if (AObjetoCasa* O = EnLugar(i)) O->Liberar(GetOwner()->GetActorLocation() + FVector(0.f, 0.f, i * 12.f), FVector::ZeroVector);
		}
		Cosas.Init(nullptr, Lugares);
	}
	Super::EndPlay(Razon);
}

/* ---- cada cuadro ---- */

FVector UInventarioCasa::LugarDeMano(const AObjetoCasa* O) const
{
	const APersonajeCasa* P = Dueno();
	const FVector De = P->Ojos();
	const float R = O->Radio();
	const bool bGrande = R > 13.f;
	const FVector A = De + P->HaciaDonde().Rotation().RotateVector(bGrande ? FVector(45.f + R, 0.f, -30.f) : FVector(42.f, 15.f, -15.f));
	// Barrido desde los ojos: contra una pared se acerca, nunca la cruza.
	FCollisionQueryParams Q(SCENE_QUERY_STAT(ManoCasa), false, P);
	Q.AddIgnoredActor(O);
	FHitResult G;
	const float Bola = FMath::Clamp(R * 0.6f, 2.f, 14.f);
	return GetWorld()->SweepSingleByChannel(G, De, A, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(Bola), Q) ? G.Location : A;
}

void UInventarioCasa::Tirar(float Dt)
{
	// Resorte horizontal: pesa, se traba y no se levanta del piso.
	UStaticMeshComponent* M = Arrastrado->Malla;
	const APersonajeCasa* P = Dueno();
	FVector Hacia = P->GetActorLocation() + P->HaciaDonde().GetSafeNormal2D() * 85.f - M->GetComponentLocation();
	Hacia.Z = 0.f;
	if (Hacia.SizeSquared() > FMath::Square(220.f) || Arrastrado->GetEstado() != EEstadoObjeto::Suelto)
	{
		Arrastrado = nullptr;
		return;
	}
	const FVector Vel = M->GetPhysicsLinearVelocity();
	const FVector Acel = (Hacia * 60.f - FVector(Vel.X, Vel.Y, 0.f) * 14.f).GetClampedToMaxSize(2600.f);
	M->AddForce(Acel, NAME_None, true);
}

void UInventarioCasa::TickComponent(float Dt, ELevelTick Tipo, FActorComponentTickFunction* Esta)
{
	Super::TickComponent(Dt, Tipo, Esta);
	const APersonajeCasa* P = Dueno();
	if (!P) return;
	if (P->HasAuthority() && Arrastrado)
	{
		if (IsValid(Arrastrado)) Tirar(Dt);
		else Arrastrado = nullptr;
	}
	AObjetoCasa* O = EnMano();
	if (!O || O->GetEstado() != EEstadoObjeto::EnMano) return;
	const FRotator Giro(P->HaciaDonde().Rotation().Pitch * 0.5f, P->HaciaDonde().Rotation().Yaw, 0.f);
	O->SetActorLocationAndRotation(LugarDeMano(O), Giro, false, nullptr, ETeleportType::TeleportPhysics);
}
