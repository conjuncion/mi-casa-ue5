#include "Mecanicas/VehiculoCasa.h"

#include "Components/BoxComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Ernesto/Ernesto.h"
#include "Net/UnrealNetwork.h"
#include "Nucleo/EstadoCasa.h"
#include "Nucleo/PersonajeCasa.h"
#include "Objetos/ObjetoCasa.h"

AVehiculoCasa::AVehiculoCasa()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	SetReplicatingMovement(true);
	SetNetUpdateFrequency(40.f);

	Cuerpo = CreateDefaultSubobject<UBoxComponent>(TEXT("Cuerpo"));
	SetRootComponent(Cuerpo);
	Cuerpo->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	Cuerpo->SetCanEverAffectNavigation(false);

	Malla = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Malla"));
	Malla->SetupAttachment(Cuerpo);
	Malla->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Vidrios = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Vidrios"));
	Vidrios->SetupAttachment(Malla);
	Vidrios->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	static const FName NombresRueda[] = {TEXT("Rueda0"), TEXT("Rueda1"), TEXT("Rueda2"), TEXT("Rueda3")};
	for (const FName& N : NombresRueda)
	{
		UStaticMeshComponent* R = CreateDefaultSubobject<UStaticMeshComponent>(N);
		R->SetupAttachment(Cuerpo);
		R->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Ruedas.Add(R);
	}
	static const FName NombresFaro[] = {TEXT("FaroIzq"), TEXT("FaroDer")};
	for (const FName& N : NombresFaro)
	{
		USpotLightComponent* F = CreateDefaultSubobject<USpotLightComponent>(N);
		F->SetupAttachment(Cuerpo);
		F->SetIntensityUnits(ELightUnits::Lumens);
		F->SetIntensity(2600.f);
		F->SetOuterConeAngle(32.f);
		F->SetAttenuationRadius(2500.f);
		F->SetVisibility(false);
		Faros.Add(F);
	}
}

void AVehiculoCasa::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AVehiculoCasa, Conductor);
	DOREPLIFETIME(AVehiculoCasa, Velocidad);
	DOREPLIFETIME(AVehiculoCasa, Giro);
}

void AVehiculoCasa::BeginPlay()
{
	// Al dar Play no se vuelve a construir: sin esto la altura quedaba en cero y el auto, medio enterrado.
	Altura = (Medida.Z + (bCerrado ? 22.f : 4.f)) * 0.5f;
	Super::BeginPlay();
}

void AVehiculoCasa::OnConstruction(const FTransform& T)
{
	Super::OnConstruction(T);
	// La caja deja un margen abajo para subir el cordón. El actor está a la altura de su centro.
	const float Margen = bCerrado ? 22.f : 4.f;
	Cuerpo->SetBoxExtent(FVector(Medida.X * 0.5f, Medida.Y * 0.5f, (Medida.Z - Margen) * 0.5f));
	Altura = (Medida.Z + Margen) * 0.5f;
	for (int32 i = 0; i < Faros.Num(); ++i) Faros[i]->SetRelativeLocation(FVector(Medida.X * 0.5f + 4.f, (i ? 1.f : -1.f) * Medida.Y * 0.34f, 66.f - Altura));
}

FText AVehiculoCasa::TextoUsar_Implementation(const APersonajeCasa* Quien) const
{
	if (bDeLinea || IsHidden()) return FText::GetEmpty();
	if (Conductor) return Conductor == Quien ? INVTEXT("Bajarte") : FText::GetEmpty();
	return FText::Format(INVTEXT("Subirte: {0}"), Nombre);
}

FVector AVehiculoCasa::Ojos() const
{
	return GetActorTransform().TransformPosition(FVector(Asiento.X, Asiento.Y, Asiento.Z - Altura));
}

void AVehiculoCasa::Usar_Implementation(APersonajeCasa* Quien)
{
	if (Conductor || Quien->Postura != EPostura::DePie) return;
	Conductor = Quien;
	bPasaSolo = false;
	Cuerpo->IgnoreActorWhenMoving(Quien, true);
	Teclas = FVector2D::ZeroVector;
	Quien->Ocupar(this, EPostura::Manejando, FTransform(GetActorRotation(), Ojos() - FVector(0.f, 0.f, 77.f)));
	Quien->AttachToActor(this, FAttachmentTransformRules::KeepWorldTransform);
}

void AVehiculoCasa::Bajo()
{
	if (Conductor)
	{
		Conductor->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
		Cuerpo->IgnoreActorWhenMoving(Conductor, false);
	}
	Conductor = nullptr;
	Teclas = FVector2D::ZeroVector;
	bBoton = false;
}

void AVehiculoCasa::Mandar(const FVector2D& T, bool b)
{
	Teclas = FVector2D(FMath::Clamp(T.X, -1.0, 1.0), FMath::Clamp(T.Y, -1.0, 1.0));
	if (b && !bBoton && !bCerrado && Subida == 0.f)
	{
		Subida = 290.f;
		if (AEstadoCasa* S = AEstadoCasa::De(this)) S->Ruido(GetActorLocation(), 0.25f, Conductor);
	}
	bBoton = b;
}

void AVehiculoCasa::PasarSolo(float Dt)
{
	const AEstadoCasa* S = AEstadoCasa::De(this);
	if (!S) return;
	if (EsperaSalir < 0.f && Salida.GetLocation().IsZero()) { Salida = GetActorTransform(); EsperaSalir = FMath::FRandRange(3.f, 15.f); }
	if (EsperaSalir > 0.f)
	{
		Velocidad = 0.f;
		if (!IsHidden()) { SetActorHiddenInGame(true); SetActorEnableCollision(false); }
		if ((EsperaSalir -= Dt) > 0.f) return;
		if (bDeLinea && S->HayToque()) { EsperaSalir = 20.f; return; }
		SetActorTransform(Salida, false, nullptr, ETeleportType::TeleportPhysics);
		bPisoLeido = false;
		SetActorHiddenInGame(false);
		SetActorEnableCollision(true);
		Velocidad = Crucero;
		EsperaSalir = 0.f;
	}
	if (FVector::Dist2D(GetActorLocation(), Salida.GetLocation()) > Recorrido) { EsperaSalir = FMath::FRandRange(20.f, 75.f); return; }

	// Mira adelante y frena si hay alguien.
	FHitResult H;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(MirarAdelante), false, this);
	const FVector A = GetActorLocation(), Ade = GetActorForwardVector();
	const double Largo = Medida.X * 0.5 + 180.0 + FMath::Square(Velocidad) / 900.0;
	const bool bTapado = GetWorld()->SweepSingleByObjectType(H, A, A + Ade * Largo, GetActorQuat(), FCollisionObjectQueryParams(FCollisionObjectQueryParams::AllDynamicObjects),
		FCollisionShape::MakeBox(FVector(10.0, Medida.Y * 0.5, 30.0)), Q);
	// De noche, al pasar por la casa, baja la velocidad. Nunca para.
	const float Quiere = bTapado ? 0.f : !bDeLinea && S->EsNoche() && FMath::Abs(A.Y) < 900.0 ? 105.f : Crucero;
	Velocidad = FMath::FInterpConstantTo(Velocidad, Quiere, Dt, Quiere < Velocidad ? 700.f : 180.f);
	Giro = 0.f;
}

float AVehiculoCasa::Piso() const
{
	FCollisionQueryParams Q(SCENE_QUERY_STAT(PisoVehiculo), false, this);
	if (Conductor) Q.AddIgnoredActor(Conductor);
	FHitResult H;
	const FVector A = GetActorLocation() + FVector(0.f, 0.f, 60.f);
	FCollisionObjectQueryParams Que(ECC_WorldStatic);
	return GetWorld()->LineTraceSingleByObjectType(H, A, A - FVector(0.f, 0.f, 400.f), Que, Q) ? FMath::Max(static_cast<float>(H.ImpactPoint.Z), -20.f) : FMath::Max(AlturaPiso, -20.f);
}

void AVehiculoCasa::Tick(float Dt)
{
	Super::Tick(Dt);

	if (HasAuthority())
	{
		if (Conductor && !IsValid(Conductor)) Conductor = nullptr;
		if (bPasaSolo) PasarSolo(Dt);
		if (IsHidden()) return;
		const float Acel = static_cast<float>(Teclas.Y > 0.0 ? Teclas.Y : Teclas.Y * 0.55);
		const bool bFreno = bBoton && bCerrado;
		Giro = FMath::FInterpTo(Giro, static_cast<float>(Teclas.X), Dt, 6.f);
		Velocidad += Acel * Aceleracion * Dt;
		if (!bPasaSolo) Velocidad -= Velocidad * FMath::Min(1.f, Dt * (Roce + (bFreno ? 4.f : 0.f) + (Conductor ? 0.f : 0.8f)));
		Velocidad = FMath::Clamp(Velocidad, -Maxima * 0.3f, Maxima);
		if (FMath::Abs(Velocidad) < 3.f && Acel == 0.f) Velocidad = 0.f;

		if (!bPisoLeido) { AlturaPiso = Piso(); bPisoLeido = true; }
		if (Velocidad != 0.f || Subida != 0.f)
		{
			const float V = FMath::Abs(Velocidad) / 100.f;
			const float Agarre = FMath::Min(1.f, V / (Medida.X * 0.008f + 0.4f));
			const float Cuanto = Giro * Doblado * Agarre * FMath::Sign(Velocidad) * Dt / (1.f + V * 0.045f);
			FHitResult H;
			AddActorWorldRotation(FRotator(0.f, FMath::RadiansToDegrees(Cuanto), 0.f), true, &H);
			AddActorWorldOffset(GetActorForwardVector() * Velocidad * Dt, true, &H);
			if (H.bBlockingHit) Chocar(H);

			AlturaPiso = FMath::FInterpTo(AlturaPiso, Piso(), Dt, 9.f);
		}
		// Salto de la patineta: sube y cae con la gravedad de siempre.
		static constexpr float Gravedad = 980.f;
		FVector L = GetActorLocation();
		const float Base = AlturaPiso + Altura;
		if (Subida != 0.f || L.Z > Base + 1.f)
		{
			Subida -= Gravedad * Dt;
			L.Z += Subida * Dt;
			if (L.Z <= Base) { L.Z = Base; Subida = 0.f; }
		}
		else L.Z = Base;
		SetActorLocation(L);

		if (FMath::Abs(Velocidad) > 100.f && (ProximoRuido -= Dt) <= 0.f)
		{
			ProximoRuido = 0.5f;
			if (AEstadoCasa* S = AEstadoCasa::De(this)) S->Ruido(L, bCerrado ? 0.55f : 0.3f, Conductor);
		}
		ProximoGolpe = FMath::Max(0.f, ProximoGolpe - Dt);
	}

	if (GetNetMode() == NM_DedicatedServer) return;
	Rodado = FMath::Fmod(Rodado - FMath::RadiansToDegrees(Velocidad * Dt / FMath::Max(RadioRueda, 1.f)), 360.f);
	for (int32 i = 0; i < Ruedas.Num(); ++i)
	{
		// Las dos primeras son las de adelante.
		const FQuat Dobla(FVector::UpVector, FMath::DegreesToRadians(i < 2 ? Giro * 24.f : 0.f));
		const FQuat Rueda(FVector::RightVector, FMath::DegreesToRadians(-Rodado));
		Ruedas[i]->SetRelativeRotation(Dobla * Rueda * FQuat(FVector::UpVector, i % 2 ? PI : 0.f));
	}
	if (!bCerrado) Malla->SetRelativeRotation(FRotator(0.f, Malla->GetRelativeRotation().Yaw, Giro * 9.f * FMath::Min(1.f, FMath::Abs(Velocidad) / 500.f)));
	const AEstadoCasa* S = AEstadoCasa::De(this);
	const bool bLuz = bCerrado && (Conductor || bPasaSolo) && S && S->EsNoche();
	for (USpotLightComponent* F : Faros)
	{
		if (F->IsVisible() != bLuz) F->SetVisibility(bLuz);
	}
}

void AVehiculoCasa::Chocar(const FHitResult& H)
{
	AActor* Otro = H.GetActor();
	const float V = FMath::Abs(Velocidad) / 100.f;
	AEstadoCasa* S = AEstadoCasa::De(this);

	if (Cast<AObjetoCasa>(Otro))
	{
		if (UPrimitiveComponent* C = H.GetComponent(); C && C->IsSimulatingPhysics())
		{
			C->SetPhysicsLinearVelocity(GetActorForwardVector() * Velocidad * 0.8f + FVector(0.f, 0.f, 240.f));
		}
		Velocidad *= bCerrado ? 0.97f : 0.8f;
		return;
	}
	if (ProximoGolpe <= 0.f && V > 2.2f)
	{
		ProximoGolpe = 1.5f;
		if (S) S->Ruido(H.ImpactPoint, FMath::Clamp(0.4f + V * 0.06f, 0.f, 1.f), Conductor);
		if (AErnesto* E = Cast<AErnesto>(Otro))
		{
			E->Dormir(14.f);
			Velocidad *= 0.4f;
			return;
		}
		if (APersonajeCasa* P = Cast<APersonajeCasa>(Otro))
		{
			P->Lastimar(V * (bCerrado ? 0.035f : 0.01f), TEXT("atropello"));
			P->LaunchCharacter(GetActorForwardVector() * Velocidad * 0.5f + FVector(0.f, 0.f, 180.f), true, true);
			Velocidad *= 0.4f;
			return;
		}
		if (V > 3.2f && Conductor)
		{
			APersonajeCasa* P = Conductor;
			P->Lastimar(V * (bCerrado ? 0.012f : 0.034f), TEXT("choque"));
			if (!bCerrado && P->Postura == EPostura::Manejando)
			{
				if (S) S->Decir(TEXT(""), TEXT("Te la pusiste."), 2.5f);
				Velocidad = 0.f;
				P->Levantarse();
				return;
			}
		}
	}
	Velocidad *= -0.25f;
}
