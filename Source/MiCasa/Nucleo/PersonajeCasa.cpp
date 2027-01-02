#include "Nucleo/PersonajeCasa.h"

#include "Animation/AnimSequence.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Engine/LocalPlayer.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Net/UnrealNetwork.h"
#include "Casa/LugarCasa.h"
#include "Ernesto/Ernesto.h"
#include "Components/StaticMeshComponent.h"
#include "Mecanicas/AparatoCasa.h"
#include "Mecanicas/VehiculoCasa.h"
#include "Nucleo/EstadoCasa.h"
#include "Ernesto/VisitaInicial.h"
#include "Interfaz/AjustesCasa.h"
#include "Nucleo/Interactuable.h"
#include "Objetos/InventarioCasa.h"
#include "Objetos/ObjetoCasa.h"
#include "Tension/PercepcionCasa.h"

namespace
{
	constexpr float Alcance = 230.f;
	constexpr float Caminar = 190.f;
	constexpr float CorrerVel = 370.f;
	constexpr float Agachado = 95.f;
	constexpr float OjosDePie = 165.f;
	constexpr float MediaAltura = 88.f;
}

APersonajeCasa::APersonajeCasa()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	GetCapsuleComponent()->InitCapsuleSize(26.f, MediaAltura);

	Camara = CreateDefaultSubobject<UCameraComponent>(TEXT("Camara"));
	Camara->SetupAttachment(GetCapsuleComponent());
	Camara->SetRelativeLocation(FVector(6.f, 0.f, OjosDePie - MediaAltura));
	Camara->bUsePawnControlRotation = true;
	Camara->FieldOfView = 78.f;

	Linterna = CreateDefaultSubobject<USpotLightComponent>(TEXT("Linterna"));
	Linterna->SetupAttachment(Camara);
	Linterna->SetRelativeLocation(FVector(12.f, 18.f, -22.f));
	Linterna->SetIntensityUnits(ELightUnits::Lumens);
	Linterna->SetIntensity(220.f);
	Linterna->SetInnerConeAngle(9.f);
	Linterna->SetOuterConeAngle(24.f);
	Linterna->SetAttenuationRadius(1400.f);
	Linterna->SetTemperature(4300.f);
	Linterna->bUseTemperature = true;
	Linterna->SetVisibility(false);

	Inventario = CreateDefaultSubobject<UInventarioCasa>(TEXT("Inventario"));

	// El cuerpo se pone en Vestir(), según el número de inquilino.
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GetMesh()->SetRelativeLocation(FVector(-14.f, 0.f, -MediaAltura));
	GetMesh()->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
	GetMesh()->bCastHiddenShadow = true;
	Sombra = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Sombra"));
	Sombra->SetupAttachment(GetMesh());
	Sombra->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Sombra->SetHiddenInGame(true);
	Sombra->bCastHiddenShadow = true;
	Sombra->SetCastShadow(false);

	UCharacterMovementComponent* M = GetCharacterMovement();
	M->NavAgentProps.bCanCrouch = true;
	M->SetCrouchedHalfHeight(52.f);
	M->MaxWalkSpeed = Caminar;
	M->MaxWalkSpeedCrouched = Agachado;
	M->JumpZVelocity = 300.f;
	M->AirControl = 0.25f;
	M->MaxStepHeight = 26.f;
	M->BrakingDecelerationWalking = 1400.f;
	M->bPushForceScaledToMass = true;
	M->PushForceFactor = 12000.f;
}

void APersonajeCasa::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(APersonajeCasa, Postura);
	DOREPLIFETIME(APersonajeCasa, LugarOcupado);
	DOREPLIFETIME(APersonajeCasa, Vida);
	DOREPLIFETIME_CONDITION(APersonajeCasa, Dialogo, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(APersonajeCasa, Miedo, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(APersonajeCasa, Pilas, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(APersonajeCasa, Nudo, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(APersonajeCasa, RuidoNudo, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(APersonajeCasa, bCorre, COND_SkipOwner);
	DOREPLIFETIME(APersonajeCasa, bLinterna);
	DOREPLIFETIME(APersonajeCasa, Cuerpo);
}

/* ---- cuerpo propio ---- */

void APersonajeCasa::BeginPlay()
{
	Super::BeginPlay();
	if (!HasAuthority()) { if (Cuerpo != 255) Vestir(); return; }
	// El primer cuerpo que no esté usando otro.
	int32 Usados = 0;
	for (TActorIterator<APersonajeCasa> It(GetWorld()); It; ++It)
	{
		if (*It != this && It->Cuerpo < 5) Usados |= 1 << It->Cuerpo;
	}
	Cuerpo = 0;
	while (Cuerpo < 4 && (Usados & (1 << Cuerpo))) ++Cuerpo;
	Vestir();
}

void APersonajeCasa::Vestir()
{
	if (GetNetMode() == NM_DedicatedServer) return;
	const FString N = FString::Printf(TEXT("Inquilino%d"), Cuerpo + 1);
	USkeletalMesh* M = LoadObject<USkeletalMesh>(nullptr, *FString::Printf(TEXT("/Game/ThirdParty/Rocketbox/%s/SK_%s.SK_%s"), *N, *N, *N), nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (!M) return;
	static const TCHAR* Juego[][2] = {{TEXT("quieto"), TEXT("idle_breathe_01")}, {TEXT("caminar"), TEXT("walk_neutral_01")}, {TEXT("correr"), TEXT("run_neutral_01")},
		{TEXT("agachado"), TEXT("crouch_idle")}, {TEXT("sentado"), TEXT("sit_chair_breathe_01")}};
	for (const auto& J : Juego)
	{
		const FString Ruta = FString::Printf(TEXT("/Game/ThirdParty/Rocketbox/Ernesto/AS_%s.AS_%s"), J[1], J[1]);
		if (UAnimSequence* S = LoadObject<UAnimSequence>(nullptr, *Ruta, nullptr, LOAD_NoWarn | LOAD_Quiet)) Animaciones.Add(J[0], S);
	}
	GetMesh()->SetSkeletalMesh(M);
	Sombra->SetSkeletalMesh(M);
	Sombra->SetLeaderPoseComponent(GetMesh());
	GetMesh()->SetAnimationMode(EAnimationMode::AnimationBlueprint);
	GetMesh()->SetAnimInstanceClass(UAnimErnesto::StaticClass());
	bCabeza = true;
	// Primero la vista, después lo que llevás y al final el cuerpo: la mano nunca queda un cuadro atrás.
	Inventario->AddTickPrerequisiteActor(this);
	GetMesh()->AddTickPrerequisiteComponent(Inventario);
	GetMesh()->RegisterOnBoneTransformsFinalizedDelegate(FOnBoneTransformsFinalizedMultiCast::FDelegate::CreateWeakLambda(this, [this] { PegarALaMano(); }));
}

UAnimSequence* APersonajeCasa::AnimacionDeAhora(float& Ritmo) const
{
	auto Busca = [this](const TCHAR* Cual) -> UAnimSequence*
	{
		const TObjectPtr<UAnimSequence>* S = Animaciones.Find(Cual);
		if (!S) S = Animaciones.Find(TEXT("quieto"));
		return S ? S->Get() : nullptr;
	};
	Ritmo = 1.f;
	if (Postura == EPostura::Sentado || Postura == EPostura::Atado) return Busca(TEXT("sentado"));
	if (Postura != EPostura::DePie) return Busca(TEXT("quieto"));
	if (bIsCrouched) return Busca(TEXT("agachado"));
	const float Vel = GetVelocity().Size2D();
	if (Vel < 15.f) return Busca(TEXT("quieto"));
	if (Vel > 260.f) { Ritmo = FMath::Clamp(Vel / 340.f, 0.7f, 1.4f); return Busca(TEXT("correr")); }
	Ritmo = FMath::Clamp(Vel / 135.f, 0.5f, 1.6f);
	return Busca(TEXT("caminar"));
}

/** Adentro de tu propia cabeza no se ve la cabeza. */
void APersonajeCasa::CabezaVisible(bool b)
{
	if (b == bCabeza) return;
	bCabeza = b;
	// Se apagan la cara y el pelo, no el hueso: así la sombra la hace la copia entera.
	const TArray<FName> Partes = GetMesh()->GetMaterialSlotNames();
	for (int32 i = 0; i < Partes.Num(); ++i)
	{
		const FString N = Partes[i].ToString();
		if (N.Contains(TEXT("head")) || N.Contains(TEXT("opacity")) || N.Contains(TEXT("hair"))) GetMesh()->ShowMaterialSection(i, 0, b, 0);
	}
	GetMesh()->SetCastShadow(b);
	Sombra->SetCastShadow(!b);
}

void APersonajeCasa::Alcanzar_Implementation(FVector_NetQuantize Donde)
{
	PuntoToque = Donde;
	Toque = 1.f;
}

bool APersonajeCasa::Alargado(const AObjetoCasa* O, FVector& EjeLocal, double& Largo, double& Grueso)
{
	const FVector E = O->Malla->CalcBounds(FTransform::Identity).BoxExtent * O->Malla->GetComponentScale().GetAbs();
	const int32 i = E.X >= E.Y && E.X >= E.Z ? 0 : E.Y >= E.Z ? 1 : 2;
	EjeLocal = FVector::ZeroVector;
	EjeLocal[i] = 1.0;
	Largo = E[i];
	Grueso = FMath::Max(E[(i + 1) % 3], E[(i + 2) % 3]);
	return Largo > 7.0 && Largo > Grueso * 2.0 && Grueso < 6.0;
}

FQuat APersonajeCasa::GiroEnMano(const AObjetoCasa* O) const
{
	const FRotator Ve = (IsLocallyControlled() ? GetControlRotation() : GetBaseAimRotation());
	const FQuat Base = FRotator(FRotator::NormalizeAxis(Ve.Pitch) * 0.5f, Ve.Yaw, 0.f).Quaternion();
	FVector Eje;
	double Largo = 0.0, Grueso = 0.0;
	if (!Alargado(O, Eje, Largo, Grueso)) return Base;
	// Como se agarra una linterna o un martillo: cerrado el puño, con la punta arriba y adelante.
	const FVector Hacia = Ve.Quaternion().RotateVector(FVector(0.62, 0.0, 0.78));
	return FQuat::FindBetweenVectors(Base.RotateVector(Eje), Hacia) * Base;
}

void APersonajeCasa::PegarALaMano()
{
	if (!bPegada) return;
	AObjetoCasa* O = Inventario->EnMano();
	if (!O || !O->EstaEnMano() || Brazos[0].Peso < 0.9f) return;
	for (const TCHAR* N : {TEXT("Bip01-R-Hand"), TEXT("Bip01 R Hand"), TEXT("Bip01_R_Hand")})
	{
		if (GetMesh()->GetBoneIndex(N) == INDEX_NONE) continue;
		const FVector Falta = GetMesh()->GetSocketLocation(N) - MunecaPedida;
		if (Falta.SizeSquared() < FMath::Square(40.0)) O->SetActorLocation(O->GetActorLocation() + Falta, false, nullptr, ETeleportType::TeleportPhysics);
		return;
	}
}

void APersonajeCasa::TickManos(const AObjetoCasa* O, float Dt)
{
	bPegada = false;
	if (GetNetMode() == NM_DedicatedServer) return;
	const FQuat Q = (IsLocallyControlled() ? GetControlRotation() : GetBaseAimRotation()).Quaternion();
	const FVector Ade = Q.GetForwardVector(), Der = Q.GetRightVector(), Arr = Q.GetUpVector();
	const bool bPuede = Postura == EPostura::DePie || Postura == EPostura::Sentado;
	Toque = FMath::Max(0.f, Toque - Dt / 0.5f);
	float Quiere[2] = {0.f, 0.f};
	FBrazoCasa Va[2] = {Brazos[0], Brazos[1]};

	// En primera persona las dos manos están siempre a la vista, abajo, y se mueven al caminar y al respirar.
	if (IsLocallyControlled() && bPuede)
	{
		const float Vel = GetVelocity().Size2D(), Anda = FMath::Clamp(Vel / 370.f, 0.f, 1.f);
		RitmoManos += Dt * (1.5f + Vel * 0.031f);
		for (int32 i = 0; i < 2; ++i)
		{
			const double Lado = i == 0 ? 1.0 : -1.0, Va1 = FMath::Sin(RitmoManos + (i == 0 ? 0.0 : PI));
			const double Sube = (Anda > 0.05f ? Va1 * 4.5 * Anda : Va1 * 0.35) + (GetCharacterMovement()->IsFalling() ? 4.0 : 0.0);
			// La altura sale del campo de visión: con cualquier ajuste quedan dentro del cuadro.
			const double Cuadro = FMath::Tan(FMath::DegreesToRadians(Camara->FieldOfView * 0.5f)) / 1.78;
			Va[i].Meta = Ojos() + Ade * (32.0 + Va1 * 4.0 * Anda) + Der * Lado * (17.5 - 2.5 * Anda) + Arr * (-32.0 * Cuadro * 0.60 + Sube);
			Va[i].Dedos = (Ade + Arr * 0.22 - Der * Lado * 0.28).GetSafeNormal();
			Va[i].Palma = (-Der * Lado * 0.8 - Arr * 0.6).GetSafeNormal();
			Va[i].Cierra = FMath::Lerp(0.32f, 0.85f, Anda);
			Quiere[i] = 1.f;
		}
	}
	bool bLleva[2] = {false, false};
	if (O && bPuede)
	{
		// Medio ancho de la cosa hacia cada lado, según cómo está girada.
		const FBoxSphereBounds L = O->Malla->CalcBounds(FTransform::Identity);
		const FTransform T = O->Malla->GetComponentTransform();
		const FVector C = T.TransformPosition(L.Origin), E = L.BoxExtent * T.GetScale3D().GetAbs();
		auto Medio = [&](const FVector& N) { return FMath::Abs(N | T.GetUnitAxis(EAxis::X)) * E.X + FMath::Abs(N | T.GetUnitAxis(EAxis::Y)) * E.Y + FMath::Abs(N | T.GetUnitAxis(EAxis::Z)) * E.Z; };
		const double Ancho = Medio(Der), Fondo = Medio(Ade);
		const bool bDos = O->Radio() > 13.f;
		for (int32 i = 0; i < (bDos ? 2 : 1); ++i)
		{
			const double Lado = i == 0 ? 1.0 : -1.0;
			// La palma se apoya en el costado: la muñeca queda una mano más atrás y apenas por fuera.
			Va[i].Meta = C + Der * Lado * (FMath::Min(Ancho, 26.0) + 2.6) - Ade * (bDos ? FMath::Min(Fondo * 0.35, 9.0) + 8.0 : 8.5) - Arr * (bDos ? Medio(Arr) * 0.35 : 1.5);
			Va[i].Palma = (-Der * Lado + Arr * (bDos ? 0.35 : 0.2)).GetSafeNormal();
			Va[i].Dedos = (Ade + Arr * 0.15 - Der * Lado * 0.12).GetSafeNormal();
			Va[i].Cierra = bDos ? 0.3f : FMath::Clamp(static_cast<float>(1.3 - Ancho * 0.13), 0.35f, 1.15f);
			FVector Eje;
			double Largo = 0.0, Grueso = 0.0;
			if (!bDos && Alargado(O, Eje, Largo, Grueso))
			{
				// Por el mango: el palo cruza la palma y los dedos lo rodean.
				const FVector Punta = T.TransformVectorNoScale(Eje);
				Va[i].Meta = C - Punta * Largo * 0.5 + Der * (Grueso + 2.2) - Ade * 8.0;
				Va[i].Palma = -Der;
				Va[i].Dedos = (Ade - Punta * FVector::DotProduct(Ade, Punta)).GetSafeNormal();
				Va[i].Cierra = FMath::Clamp(static_cast<float>(1.25 - Grueso * 0.09), 0.7f, 1.2f);
			}
			if (i == 0 && !bDos) { MunecaPedida = Va[i].Meta; bPegada = true; }
			Quiere[i] = 1.f;
			bLleva[i] = true;
		}
	}
	if (Toque > 0.f && bPuede && !bLleva[1])
	{
		// Estira la mano hasta lo que toca: la libre, si la otra está ocupada.
		const int32 i = bLleva[0] ? 1 : 0;
		const FVector Hacia = (PuntoToque - GetActorLocation() - FVector(0.0, 0.0, 50.0)).GetSafeNormal();
		// Va y vuelve desde donde estaba la mano.
		const float Estira = FMath::Sin(Toque * PI);
		Va[i].Meta = Quiere[i] > 0.f ? FMath::Lerp(Va[i].Meta, PuntoToque - Hacia * 15.0, static_cast<double>(Estira)) : PuntoToque - Hacia * 15.0;
		Va[i].Dedos = Hacia;
		Va[i].Palma = (FVector::DownVector + Der * (i == 0 ? -0.5 : 0.5)).GetSafeNormal();
		Va[i].Cierra = 0.22f;
		Quiere[i] = FMath::Max(Quiere[i], Estira);
	}
	for (int32 i = 0; i < 2; ++i)
	{
		const float Antes = Brazos[i].Peso;
		const double K = FMath::Min(1.f, Dt * 20.f);
		if (Quiere[i] > 0.f) ManoVista[i] = FMath::Lerp(ManoVista[i], Q.UnrotateVector(Va[i].Meta - Ojos()), K);
		Brazos[i].Meta = Ojos() + Q.RotateVector(ManoVista[i]);
		Brazos[i].Dedos = FMath::Lerp(Brazos[i].Dedos, Va[i].Dedos, K).GetSafeNormal();
		Brazos[i].Palma = FMath::Lerp(Brazos[i].Palma, Va[i].Palma, K).GetSafeNormal();
		Brazos[i].Cierra = FMath::FInterpTo(Brazos[i].Cierra, Va[i].Cierra, Dt, 14.f);
		Brazos[i].Codo = (FVector::DownVector + GetActorRightVector() * (i == 0 ? 0.55 : -0.55) - GetActorForwardVector() * 0.35).GetSafeNormal();
		Brazos[i].Peso = FMath::FInterpTo(Antes, Quiere[i], Dt, Quiere[i] > Antes ? 15.f : 8.f);
	}
}

/** Al esconderse, acostarse o levantarse la vista recorre el camino, agachando un poco la cabeza en el medio. */
void APersonajeCasa::TickPaso(float Dt)
{
	if (PasoK >= 1.f) return;
	PasoK = FMath::Min(1.f, PasoK + Dt / DuraPaso);
	const float K = FMath::SmoothStep(0.f, 1.f, PasoK);
	const FVector Meta = Camara->GetComponentLocation();
	const double Baja = FMath::Sin(K * PI) * (Postura == EPostura::Escondido ? 16.0 : 7.0);
	Camara->SetWorldLocation(FMath::Lerp(PasoDe, Meta, static_cast<double>(K)) - FVector(0.0, 0.0, Baja));
	// En un cliente el giro ya viene del servidor.
	if (Controller && HasAuthority()) Controller->SetControlRotation(FQuat::Slerp(GiroDe.Quaternion(), GiroA.Quaternion(), K).Rotator());
}

void APersonajeCasa::TickCuerpo()
{
	USkeletalMeshComponent* M = GetMesh();
	if (!M->GetSkeletalMeshAsset()) return;
	const bool bMio = IsLocallyControlled();
	const AVehiculoCasa* V = Postura == EPostura::Manejando ? Cast<AVehiculoCasa>(LugarOcupado) : nullptr;
	const bool bAfuera = V && bCamaraLejos;
	CabezaVisible(!bMio || bAfuera);
	// Escondido no se ve a nadie. Agachado, atado o sentado, el propio cuerpo taparía la vista.
	bool bVer = Postura != EPostura::Escondido && !(V && V->bCerrado);
	if (bMio && !bAfuera && (Postura != EPostura::DePie && Postura != EPostura::Acostado)) bVer = false;
	M->SetVisibility(bVer);
	// Primera persona: el cuerpo se corre para que el cuello quede siempre atrás y abajo de los ojos.
	// Al caminar, correr o agacharse la animación inclina el torso y lo metía adelante de la cámara.
	if (bMio && !bAfuera && Postura == EPostura::DePie)
	{
		int32 Cuello = INDEX_NONE;
		for (const TCHAR* N : {TEXT("Bip01-Neck"), TEXT("Bip01 Neck"), TEXT("Bip01_Neck")})
		{
			if (Cuello == INDEX_NONE) Cuello = M->GetBoneIndex(N);
		}
		if (Cuello != INDEX_NONE && M->GetComponentSpaceTransforms().IsValidIndex(Cuello))
		{
			const FQuat DeFrente = FRotator(0.f, -90.f, 0.f).Quaternion();
			const FVector C = DeFrente.RotateVector(M->GetComponentSpaceTransforms()[Cuello].GetLocation());
			const float Abajo = FMath::Max(0.f, -FRotator::NormalizeAxis(GetControlRotation().Pitch)) / 90.f;
			const float Piso = -GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight();
			const FVector Ojo = Camara->GetRelativeLocation();
			const FVector Meta(Ojo.X - 17.f - 16.f * Abajo - C.X, -C.Y, FMath::Min(static_cast<double>(Piso), Ojo.Z - 19.0 - C.Z));
			M->SetRelativeLocationAndRotation(FMath::VInterpTo(M->GetRelativeLocation(), Meta, GetWorld()->GetDeltaSeconds(), 18.f), DeFrente);
		}
		bTirado = false;
		return;
	}
	// Boca arriba: la cabeza en la almohada y los pies para donde mira. Sólo al cambiar, para no pelear con el suavizado de la red.
	const bool bAhora = Postura == EPostura::Acostado;
	if (bAhora == bTirado) return;
	bTirado = bAhora;
	const FQuat DePie = FRotator(0.f, -90.f, 0.f).Quaternion();
	M->SetRelativeLocationAndRotation(bAhora ? FVector(168.f, 0.f, -2.f) : FVector(-14.f, 0.f, -MediaAltura), bAhora ? FRotator(90.f, 0.f, 0.f).Quaternion() * DePie : DePie);
	CacheInitialMeshOffset(M->GetRelativeLocation(), M->GetRelativeRotation());
}

/* ---- controles: se arman en código para que existan siempre; el menú los reasigna sobre el mapa ---- */

void APersonajeCasa::PawnClientRestart()
{
	Super::PawnClientRestart();
	const APlayerController* PC = Cast<APlayerController>(GetController());
	const ULocalPlayer* LP = PC ? PC->GetLocalPlayer() : nullptr;
	if (UEnhancedInputLocalPlayerSubsystem* S = LP ? LP->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>() : nullptr)
	{
		if (Mapa) S->AddMappingContext(Mapa, 0);
	}
	if (PC && PC->IsLocalController() && !Percepcion)
	{
		Percepcion = NewObject<UPercepcionCasa>(this, TEXT("Percepcion"));
		Percepcion->RegisterComponent();
		UAjustesCasa::Mis().AlCambiarTeclas.AddWeakLambda(this, [this] { RearmarTeclas(); });
	}
}

void APersonajeCasa::SetupPlayerInputComponent(UInputComponent* Entrada)
{
	Super::SetupPlayerInputComponent(Entrada);
	UEnhancedInputComponent* E = CastChecked<UEnhancedInputComponent>(Entrada);
	Mapa = NewObject<UInputMappingContext>(this);

	auto Nueva = [this](FName N, EInputActionValueType T)
	{
		UInputAction* A = NewObject<UInputAction>(Mapa, N);
		A->ValueType = T;
		Acciones.Add(N, A);
		return A;
	};
	auto Tecla = [this](UInputAction* A, FKey K, bool bNegar = false, bool bEjeY = false)
	{
		FEnhancedActionKeyMapping& M = Mapa->MapKey(A, UAjustesCasa::Tecla(A->GetFName(), K));
		if (bEjeY) M.Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(Mapa));
		if (bNegar) M.Modifiers.Add(NewObject<UInputModifierNegate>(Mapa));
	};

	UInputAction* IAMover = Nueva("IA_Mover", EInputActionValueType::Axis2D);
	Tecla(IAMover, EKeys::W, false, true);
	Tecla(IAMover, EKeys::S, true, true);
	Tecla(IAMover, EKeys::D);
	Tecla(IAMover, EKeys::A, true);
	Tecla(IAMover, EKeys::Gamepad_Left2D);
	E->BindAction(IAMover, ETriggerEvent::Triggered, this, &APersonajeCasa::Mover);
	E->BindAction(IAMover, ETriggerEvent::Completed, this, &APersonajeCasa::MoverFin);

	UInputAction* IAMirar = Nueva("IA_Mirar", EInputActionValueType::Axis2D);
	Tecla(IAMirar, EKeys::Mouse2D);
	Tecla(IAMirar, EKeys::Gamepad_Right2D);
	E->BindAction(IAMirar, ETriggerEvent::Triggered, this, &APersonajeCasa::Mirar);

	auto Boton = [&](FName N, TArray<FKey> Ks, auto&& F)
	{
		UInputAction* A = Nueva(N, EInputActionValueType::Boolean);
		for (const FKey& K : Ks) Mapa->MapKey(A, UAjustesCasa::Tecla(N, K));
		E->BindActionValueLambda(A, ETriggerEvent::Started, [F](const FInputActionValue&) { F(); });
		return A;
	};

	UInputAction* IACorrer = Boton("IA_Correr", {EKeys::LeftShift, EKeys::Gamepad_LeftThumbstick}, [this] { Correr(true); });
	E->BindActionValueLambda(IACorrer, ETriggerEvent::Completed, [this](const FInputActionValue&) { Correr(false); });
	Boton("IA_Agacharse", {EKeys::C, EKeys::LeftControl, EKeys::Gamepad_FaceButton_Right}, [this] { Agachar(); });
	UInputAction* IASaltar = Boton("IA_Saltar", {EKeys::SpaceBar, EKeys::Gamepad_FaceButton_Bottom}, [this] { if (Postura == EPostura::DePie) Jump(); bBotonVehiculo = true; });
	E->BindActionValueLambda(IASaltar, ETriggerEvent::Completed, [this](const FInputActionValue&) { bBotonVehiculo = false; });
	Boton("IA_Clima", {EKeys::Y}, [this] { ServidorGesto(EGestoCasa::Clima); });
	Boton("IA_Camara", {EKeys::V, EKeys::Gamepad_RightThumbstick}, [this] { bCamaraLejos = !bCamaraLejos; });
	Boton("IA_Usar", {EKeys::E, EKeys::Gamepad_FaceButton_Left}, [this] { TeclaUsar(); });
	Boton("IA_Agarrar", {EKeys::LeftMouseButton, EKeys::Gamepad_RightTrigger}, [this] { TeclaAgarrar(); });
	UInputAction* IALanzar = Boton("IA_Lanzar", {EKeys::RightMouseButton, EKeys::Gamepad_LeftTrigger}, [this] { TeclaLanzar(); });
	E->BindActionValueLambda(IALanzar, ETriggerEvent::Completed, [this](const FInputActionValue&) { SoltarLanzar(); });
	Boton("IA_Soltar", {EKeys::Q, EKeys::Gamepad_DPad_Down}, [this] { TeclaSoltar(); });
	Boton("IA_Combinar", {EKeys::G, EKeys::Gamepad_FaceButton_Top}, [this] { TeclaCombinar(); });
	Boton("IA_Linterna", {EKeys::L, EKeys::Gamepad_DPad_Up}, [this] { TeclaLinterna(); });
	Boton("IA_Lugar1", {EKeys::One}, [this] { TeclaLugar(0); });
	Boton("IA_Lugar2", {EKeys::Two}, [this] { TeclaLugar(1); });
	Boton("IA_Lugar3", {EKeys::Three}, [this] { TeclaLugar(2); });
	Boton("IA_Lugar4", {EKeys::Four}, [this] { TeclaLugar(3); });

	Boton("IA_Esconderse", {EKeys::F, EKeys::Gamepad_DPad_Left}, [this] { TeclaUsar(); });
	Boton("IA_Pilas", {EKeys::P}, [this] { ServidorGesto(EGestoCasa::Pilas); });
	Boton("IA_Golpear", {EKeys::B, EKeys::Gamepad_DPad_Right}, [this] { ServidorGesto(EGestoCasa::Golpear); });
	Boton("IA_Saltear", {EKeys::Enter}, [this] { ServidorGesto(EGestoCasa::Saltear); });

	UInputAction* IARueda = Nueva("IA_Rueda", EInputActionValueType::Axis1D);
	Mapa->MapKey(IARueda, EKeys::MouseWheelAxis);
	E->BindAction(IARueda, ETriggerEvent::Triggered, this, &APersonajeCasa::Rueda);
}

void APersonajeCasa::Mover(const FInputActionValue& V)
{
	const FVector2D D = V.Get<FVector2D>();
	if (Postura == EPostura::Atado)
	{
		const int32 Lado = D.X > 0.5f ? 1 : (D.X < -0.5f ? -1 : 0);
		if (Lado != 0 && Lado != UltimoTiron) { UltimoTiron = Lado; ServidorTironear(Lado); }
		return;
	}
	if (Postura == EPostura::Manejando) { TeclasVehiculo = D; return; }
	if (Postura != EPostura::DePie)
	{
		// De un escondite o de la cama se sale sólo con E: antes alcanzaba con traer la W apretada para salir al instante.
		if (Postura == EPostura::Sentado && bSoltoTeclas && D.SizeSquared() > 0.5f && LugarOcupado) ServidorLevantarse();
		return;
	}
	const FRotator Giro(0.f, GetControlRotation().Yaw, 0.f);
	AddMovementInput(Giro.RotateVector(FVector::ForwardVector), D.Y);
	AddMovementInput(Giro.RotateVector(FVector::RightVector), D.X);
}

void APersonajeCasa::MoverFin(const FInputActionValue&) { TeclasVehiculo = FVector2D::ZeroVector; bSoltoTeclas = true; }

void APersonajeCasa::ServidorManejar_Implementation(FVector2D Teclas, bool bBoton)
{
	AVehiculoCasa* V = Cast<AVehiculoCasa>(LugarOcupado);
	if (V && V->Conductor == this) V->Mandar(Teclas, bBoton);
}

void APersonajeCasa::Mirar(const FInputActionValue& V)
{
	const FVector2D D = UAjustesCasa::Mirada(V.Get<FVector2D>());
	AddControllerYawInput(D.X);
	AddControllerPitchInput(D.Y);
}

void APersonajeCasa::Correr(bool b)
{
	bCorre = b;
	AplicarVelocidad();
	if (!HasAuthority()) ServidorCorrer(b);
}
void APersonajeCasa::ServidorCorrer_Implementation(bool b) { bCorre = b; AplicarVelocidad(); }
void APersonajeCasa::AplicarVelocidad() { GetCharacterMovement()->MaxWalkSpeed = bCorre ? CorrerVel : Caminar; }

void APersonajeCasa::Agachar()
{
	if (Postura != EPostura::DePie) return;
	if (bIsCrouched) UnCrouch(); else Crouch();
}

/* ---- conversaciones y cartas ---- */

void APersonajeCasa::Preguntar(FDialogoCasa Nuevo, AActor* Con, TFunction<void(int32)> F)
{
	if (!HasAuthority()) return;
	Nuevo.Serie = ++UltimaSerie;
	Dialogo = MoveTemp(Nuevo);
	DialogoCon = Con;
	AlElegir = MoveTemp(F);
	OnRep_Dialogo();
}

void APersonajeCasa::CerrarDialogo()
{
	if (!HasAuthority()) return;
	Dialogo = FDialogoCasa();
	DialogoCon.Reset();
	AlElegir = nullptr;
	OnRep_Dialogo();
}

void APersonajeCasa::OnRep_Dialogo() { Opcion = 0; }

void APersonajeCasa::Elegir(int32 i)
{
	if (Dialogo.Opciones.IsValidIndex(i)) ServidorOpcion(Dialogo.Serie, i);
}

void APersonajeCasa::ServidorOpcion_Implementation(int32 Serie, int32 i)
{
	if (Serie <= 0 || Serie != Dialogo.Serie || !Dialogo.Opciones.IsValidIndex(i)) return;
	const int32 Antes = Dialogo.Serie;
	// Copia: la respuesta suele abrir otra pregunta y pisar esta función.
	const TFunction<void(int32)> F = AlElegir;
	if (F) F(i);
	// El que pregunta vuelve a preguntar o cierra; si no hizo nada, se cierra solo.
	if (Dialogo.Serie == Antes) CerrarDialogo();
}

void APersonajeCasa::TeclaUsar()
{
	if (EnDialogo()) { Elegir(Opcion); return; }
	if (Postura == EPostura::Atado) return;
	// Escondido o acostado, usar es siempre salir.
	if (Postura == EPostura::Escondido || Postura == EPostura::Acostado || Postura == EPostura::Manejando) { ServidorLevantarse(); return; }
	bSoltoTeclas = GetPendingMovementInputVector().IsNearlyZero() && GetLastMovementInputVector().IsNearlyZero();
	if (ActorMirado.IsValid()) ServidorUsar(ActorMirado.Get());
	else if (Postura != EPostura::DePie) ServidorLevantarse();
}
void APersonajeCasa::TeclaAgarrar() { if (EnDialogo()) { Elegir(Opcion); return; } if (Postura != EPostura::Atado && ActorMirado.IsValid()) ServidorAgarrar(ActorMirado.Get()); }
void APersonajeCasa::TeclaLanzar() { CargaDesde = !EnDialogo() && Postura != EPostura::Atado && Inventario->EnMano() ? GetWorld()->GetTimeSeconds() : -1.0; }
float APersonajeCasa::Fuerza() const { return CargaDesde < 0.0 ? -1.f : FMath::Clamp(static_cast<float>(GetWorld()->GetTimeSeconds() - CargaDesde) / 1.2f, 0.f, 1.f); }
void APersonajeCasa::SoltarLanzar()
{
	const float F = Fuerza();
	CargaDesde = -1.0;
	// Un toque lo deja caer cerca; a fondo cruza el patio. Un poco para arriba, como tira cualquiera.
	if (F >= 0.f && !EnDialogo()) ServidorSoltar(FMath::Lerp(220.f, 1600.f, F), (HaciaDonde() + FVector(0.0, 0.0, 0.12)).GetSafeNormal());
}
void APersonajeCasa::TeclaSoltar() { if (EnDialogo()) Elegir(Dialogo.Opciones.Num() - 1); else ServidorSoltar(40.f, HaciaDonde()); }
void APersonajeCasa::TeclaCombinar() { if (Postura != EPostura::Atado) ServidorCombinar(ActorMirado.Get()); }
void APersonajeCasa::TeclaLinterna() { ServidorLinterna(!bLinterna); }
void APersonajeCasa::TeclaLugar(int32 i) { if (EnDialogo()) { Elegir(i); return; } ServidorElegir(i); }
void APersonajeCasa::Rueda(const FInputActionValue& V)
{
	const int32 Paso = V.Get<float>() > 0.f ? -1 : 1;
	if (EnDialogo())
	{
		if (const int32 N = Dialogo.Opciones.Num()) Opcion = (Opcion + Paso + N) % N;
		return;
	}
	ServidorElegir((Inventario->Elegido() + Paso + UInventarioCasa::Lugares) % UInventarioCasa::Lugares);
}

void APersonajeCasa::RearmarTeclas()
{
	// Acciones nuevas sobre un componente de entrada nuevo: es lo más simple y no deja teclas viejas.
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC || !InputComponent) return;
	if (UEnhancedInputLocalPlayerSubsystem* S = PC->GetLocalPlayer() ? PC->GetLocalPlayer()->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>() : nullptr)
	{
		if (Mapa) S->RemoveMappingContext(Mapa);
	}
	DestroyPlayerInputComponent();
	PawnClientRestart();
}

void APersonajeCasa::ServidorGesto_Implementation(EGestoCasa Gesto)
{
	AEstadoCasa* S = AEstadoCasa::De(this);
	if (!S) return;
	switch (Gesto)
	{
	case EGestoCasa::Pilas:
		if (AObjetoCasa* O = Inventario->EnMano(); O && O->Tipo == TEXT("Pilas"))
		{
			Inventario->Soltar(0.f, FVector::ZeroVector);
			O->Destroy();
			Pilas = 1.f;
		}
		break;
	case EGestoCasa::Golpear:
		S->Ruido(GetActorLocation() + GetActorForwardVector() * 60.f, 0.6f, this);
		break;
	case EGestoCasa::Saltear:
		if (AVisitaInicial* V = AVisitaInicial::De(this)) V->Saltear();
		break;
	case EGestoCasa::Clima:
	{
		// Pasa al siguiente: el mismo ajuste que está en el menú.
		static const TCHAR* Nombres[] = {TEXT("según la noche"), TEXT("sin lluvia"), TEXT("garúa"), TEXT("lluvia"), TEXT("tormenta")};
		float& M = UAjustesCasa::Mis().Op.LluviaModo;
		const int32 Cual = (FMath::RoundToInt(M) + 1) % 5;
		M = static_cast<float>(Cual);
		S->Decir(FString(), FString(TEXT("Clima: ")) + Nombres[Cual], 2.5f);
		break;
	}
	}
}

/* ---- el servidor revisa distancia y condición antes de hacer nada ---- */

bool APersonajeCasa::AlAlcance(const AActor* Que) const
{
	if (!IsValid(Que)) return false;
	const FBox Caja = Que->GetComponentsBoundingBox(true);
	const float D2 = Caja.IsValid ? Caja.ComputeSquaredDistanceToPoint(Ojos()) : FVector::DistSquared(Ojos(), Que->GetActorLocation());
	return D2 <= FMath::Square(Alcance + 70.f);
}

void APersonajeCasa::ServidorUsar_Implementation(AActor* Que)
{
	if (Postura == EPostura::Atado || !AlAlcance(Que) || !Que->Implements<UInteractuable>()) return;
	if (!IInteractuable::Execute_PuedeUsar(Que, this)) return;
	Alcanzar(Que->GetComponentsBoundingBox(true).GetClosestPointTo(Ojos() + HaciaDonde() * 65.0));
	IInteractuable::Execute_Usar(Que, this);
}

void APersonajeCasa::ServidorAgarrar_Implementation(AActor* Que)
{
	AObjetoCasa* O = Cast<AObjetoCasa>(Que);
	if (!O || Postura == EPostura::Atado || !AlAlcance(O)) return;
	Alcanzar(O->GetActorLocation());
	Inventario->Agarrar(O);
}
void APersonajeCasa::ServidorSoltar_Implementation(float Impulso, FVector_NetQuantizeNormal Dir)
{
	if (Postura != EPostura::Atado) Inventario->Soltar(FMath::Clamp(Impulso, 0.f, 1600.f), Dir);
}
void APersonajeCasa::ServidorElegir_Implementation(int32 i) { Inventario->Elegir(i); }
void APersonajeCasa::ServidorCombinar_Implementation(AActor* Con)
{
	if (Postura != EPostura::Atado && (!Con || AlAlcance(Con))) Inventario->Combinar(Con);
}
void APersonajeCasa::ServidorLevantarse_Implementation() { if (Postura != EPostura::Atado) Levantarse(); }
void APersonajeCasa::ServidorTironear_Implementation(int32 Lado) { if (Postura == EPostura::Atado) AlTironear.Broadcast(this, FMath::Clamp(Lado, -1, 1)); }

void APersonajeCasa::ServidorLinterna_Implementation(bool b)
{
	bLinterna = b && Pilas > 0.f && Postura != EPostura::Atado && Inventario->Tiene(TEXT("Linterna"));
	OnRep_Linterna();
}
void APersonajeCasa::OnRep_Linterna() { Linterna->SetVisibility(bLinterna); }

void APersonajeCasa::Ocupar(AActor* Lugar, EPostura Nueva, const FTransform& Donde)
{
	// Agachado el centro del cuerpo está más bajo: se guarda la altura de parado para no volver adentro del piso.
	if (Postura == EPostura::DePie) LugarPrevio = GetActorLocation() + FVector(0.0, 0.0, MediaAltura - GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
	if (bIsCrouched) { UnCrouch(); GetCharacterMovement()->UnCrouch(false); }
	LugarOcupado = Lugar;
	Postura = Nueva;
	OnRep_Postura();
	GetCharacterMovement()->StopMovementImmediately();
	TeleportTo(Donde.GetLocation(), Donde.Rotator(), false, true);
	// Mover de golpe deja a Unreal en "cayendo"; sin choques, eso atravesaba el piso.
	GetCharacterMovement()->DisableMovement();
	if (APlayerController* PC = Cast<APlayerController>(GetController())) PC->ClientSetRotation(Donde.Rotator());
	GiroA = Donde.Rotator();
}

void APersonajeCasa::Levantarse()
{
	if (Postura == EPostura::DePie) return;
	if (AVehiculoCasa* V = Cast<AVehiculoCasa>(LugarOcupado))
	{
		V->Bajo();
		LugarPrevio = FVector::ZeroVector;
	}
	Postura = EPostura::DePie;
	const AActor* Lugar = LugarOcupado;
	LugarOcupado = nullptr;
	OnRep_Postura();
	// Vuelve a donde estaba; si alguien lo ocupó, busca un costado.
	if (!LugarPrevio.IsZero())
	{
		const FVector P = LugarPrevio + FVector(0.f, 0.f, 2.f);
		LugarPrevio = FVector::ZeroVector;
		if (TeleportTo(P, GetActorRotation())) return;
	}
	// Busca un costado libre para no aparecer adentro del mueble.
	const FVector Base = Lugar ? Lugar->GetActorLocation() : GetActorLocation();
	for (int32 i = 0; i < 16; ++i)
	{
		const float R = i < 8 ? 75.f : 130.f;
		const FVector P = FVector(Base.X, Base.Y, MediaAltura + 2.f) + FRotator(0.f, GetActorRotation().Yaw + i * 45.f, 0.f).Vector() * R;
		if (TeleportTo(P, GetActorRotation(), true)) { TeleportTo(P, GetActorRotation()); return; }
	}
	if (!Firme.IsZero()) TeleportTo(Firme, GetActorRotation(), false, true);
}

void APersonajeCasa::OnRep_Postura()
{
	if (IsLocallyControlled() && HasActorBegunPlay() && Postura != EPostura::Manejando && Postura != EPostura::Atado)
	{
		PasoDe = Camara->GetComponentLocation();
		GiroDe = GetControlRotation();
		GiroA = FRotator(FRotator::NormalizeAxis(GiroDe.Pitch) * 0.3f, GiroDe.Yaw, 0.f);
		DuraPaso = Postura == EPostura::Escondido ? 0.85f : Postura == EPostura::Acostado ? 1.1f : 0.65f;
		PasoK = 0.f;
	}
	const bool bLibre = Postura == EPostura::DePie;
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_WorldDynamic, bLibre ? ECR_Block : ECR_Ignore);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_WorldStatic, bLibre ? ECR_Block : ECR_Ignore);
	GetCharacterMovement()->SetMovementMode(bLibre ? MOVE_Walking : MOVE_None);
}

/* ---- vida ---- */

void APersonajeCasa::Lastimar(float Cuanto, const FString& Por)
{
	if (!HasAuthority() || Cuanto <= 0.f) return;
	Vida = FMath::Max(0.f, Vida - Cuanto);
	Miedo = FMath::Min(1.f, Miedo + Cuanto * 0.5f);
	if (Vida > 0.f) return;
	// Nunca un cartel de muerte: te desmayás y despertás en la casa.
	Vida = 0.35f;
	if (bLinterna) { bLinterna = false; OnRep_Linterna(); }
	TeleportTo(FVector(-330.f, -300.f, MediaAltura + 4.f), FRotator(0.f, 90.f, 0.f), false, true);
	if (AEstadoCasa* S = AEstadoCasa::De(this)) S->Decir(TEXT(""), TEXT("Te desmayaste. Alguien te trajo a tu pieza."), 5.f);
	UE_LOG(LogMiCasa, Log, TEXT("%s se desmayó: %s"), *GetName(), *Por);
}

void APersonajeCasa::Curar(float CuantaVida, float CuantaCalma)
{
	Vida = FMath::Clamp(Vida + CuantaVida, 0.f, 1.f);
	Miedo = FMath::Clamp(Miedo - CuantaCalma, 0.f, 1.f);
}

void APersonajeCasa::Landed(const FHitResult& Golpe)
{
	Super::Landed(Golpe);
	if (!HasAuthority()) return;
	const float Caida = (AlturaCaida - GetActorLocation().Z) / 100.f;
	if (AEstadoCasa* S = AEstadoCasa::De(this)) S->Ruido(GetActorLocation(), FMath::Clamp(0.12f + Caida * 0.25f, 0.f, 0.8f), this);
	if (Caida > 1.3f) Lastimar((Caida - 1.3f) * 0.28f, TEXT("caída"));
}

/* ---- cada cuadro ---- */

FVector APersonajeCasa::Ojos() const { return Camara->GetComponentLocation(); }
FVector APersonajeCasa::HaciaDonde() const { return GetBaseAimRotation().Vector(); }

FText APersonajeCasa::TextoMirado() const
{
	const AActor* A = ActorMirado.Get();
	if (Postura == EPostura::Escondido) return INVTEXT("Salir del escondite");
	if (Postura == EPostura::Acostado) return INVTEXT("Levantarte");
	if (Postura == EPostura::Manejando) return FText::GetEmpty();
	return A && A->Implements<UInteractuable>() ? IInteractuable::Execute_TextoUsar(A, this) : FText::GetEmpty();
}

void APersonajeCasa::CamaraVehiculo(float Dt)
{
	const AVehiculoCasa* V = Cast<AVehiculoCasa>(LugarOcupado);
	if (!V) return;
	if ((ProximoMando -= Dt) <= 0.f)
	{
		ProximoMando = 0.04f;
		ServidorManejar(TeclasVehiculo, bBotonVehiculo);
	}
	// La vista gira con el vehículo; el mouse se suma encima.
	const float Yaw = static_cast<float>(V->GetActorRotation().Yaw);
	if (GiroVehiculo < 999.f && Controller) Controller->SetControlRotation(GetControlRotation() + FRotator(0.f, FMath::FindDeltaAngleDegrees(GiroVehiculo, Yaw), 0.f));
	GiroVehiculo = Yaw;
	if (!bCamaraLejos) { Camara->SetWorldLocation(V->Ojos()); return; }
	FCollisionQueryParams Q(SCENE_QUERY_STAT(CamaraVehiculo), false, this);
	Q.AddIgnoredActor(V);
	const FVector Desde = V->GetActorLocation() + FVector(0.f, 0.f, V->bCerrado ? 110.f : 130.f);
	FVector Hasta = Desde - GetControlRotation().Vector() * V->DistanciaCamara;
	FHitResult H;
	if (GetWorld()->SweepSingleByChannel(H, Desde, Hasta, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(14.f), Q)) Hasta = H.Location;
	Camara->SetWorldLocation(Hasta);
}

void APersonajeCasa::Tick(float Dt)
{
	Super::Tick(Dt);

	if (Postura != EPostura::DePie)
	{
		if (GetCharacterMovement()->MovementMode != MOVE_None) GetCharacterMovement()->DisableMovement();
	}
	else if (HasAuthority())
	{
		if (GetActorLocation().Z < -150.0 && !Firme.IsZero())
		{
			GetCharacterMovement()->StopMovementImmediately();
			TeleportTo(Firme, GetActorRotation(), false, true);
		}
		else if (GetCharacterMovement()->IsMovingOnGround() && !bIsCrouched && GetActorLocation().Z > 40.0) Firme = GetActorLocation() + FVector(0.0, 0.0, 2.0);
	}

	if (GetCharacterMovement()->IsFalling()) AlturaCaida = FMath::Max(AlturaCaida, GetActorLocation().Z);
	else AlturaCaida = GetActorLocation().Z;

	const float Vel = GetVelocity().Size2D();
	if (IsLocallyControlled())
	{
		if (Postura == EPostura::Manejando) CamaraVehiculo(Dt);
		else GiroVehiculo = 1000.f;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(MirarCasa), true, this);
		if (AActor* Mano = Inventario->EnMano()) Q.AddIgnoredActor(Mano);
		if (LugarOcupado && Postura == EPostura::Escondido) Q.AddIgnoredActor(LugarOcupado);
		FHitResult G;
		const FVector De = Ojos(), A = De + HaciaDonde() * Alcance;
		AActor* Nuevo = nullptr;
		double Tope = Alcance;
		bool bPared = false;
		if (GetWorld()->LineTraceSingleByChannel(G, De, A, ECC_Visibility, Q))
		{
			Nuevo = G.GetActor();
			Tope = G.Distance;
			bPared = Nuevo && Nuevo->ActorHasTag(TEXT("Armado"));
		}
		// Lo chico cuesta apuntarlo: si el rayo fino no da con nada útil, prueba uno con 6 cm de margen.
		if (!Nuevo || !Nuevo->Implements<UInteractuable>())
		{
			if (GetWorld()->SweepSingleByChannel(G, De, Nuevo ? G.ImpactPoint : A, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(6.f), Q)
				&& G.GetActor() && G.GetActor()->Implements<UInteractuable>()) Nuevo = G.GetActor();
		}
		// Camas, asientos y escondites: el mueble suele tapar la zona que se usa, así que alcanza con apuntarle al mueble.
		if (!Nuevo || !Nuevo->Implements<UInteractuable>())
		{
			float Mejor = 1.f;
			for (TActorIterator<ALugarCasa> It(GetWorld()); It; ++It)
			{
				if (FVector::DistSquared(It->GetActorLocation(), De) > FMath::Square(420.0)) continue;
				const FBox Caja = It->Zona->Bounds.GetBox().ExpandBy(14.0);
				FVector Lugar, Cara;
				float Cuando = 1.f;
				if (Caja.IsInsideOrOn(De)) Cuando = 0.f;
				else if (!FMath::LineExtentBoxIntersection(Caja, De, A, FVector::ZeroVector, Lugar, Cara, Cuando)) continue;
				if (Cuando * Alcance > Tope + (bPared ? 0.0 : 70.0) || Cuando >= Mejor) continue;
				Mejor = Cuando;
				Nuevo = *It;
			}
			// Hornallas, tablero y demás: la zona que se usa está metida adentro del modelo que se ve.
			for (TActorIterator<AAparatoCasa> It(GetWorld()); It; ++It)
			{
				if (FVector::DistSquared(It->GetActorLocation(), De) > FMath::Square(320.0) || !IInteractuable::Execute_PuedeUsar(*It, this)) continue;
				const FBox Caja = It->Malla->Bounds.GetBox().ExpandBy(3.0);
				FVector Lugar, Cara;
				float Cuando = 1.f;
				if (Caja.IsInsideOrOn(De) || !FMath::LineExtentBoxIntersection(Caja, De, A, FVector::ZeroVector, Lugar, Cara, Cuando)) continue;
				if (Cuando * Alcance > Tope + (bPared ? 0.0 : 45.0) || Cuando >= Mejor) continue;
				Mejor = Cuando;
				Nuevo = *It;
			}
		}
		ActorMirado = Nuevo && Postura != EPostura::Manejando && Nuevo->Implements<UInteractuable>() ? Nuevo : nullptr;

		// Cámara: altura de ojos según la postura y un balanceo apenas perceptible.
		const float Ojo = Postura == EPostura::Acostado ? 30.f : Postura == EPostura::Sentado || Postura == EPostura::Atado ? 30.f
			: bIsCrouched ? 46.f : OjosDePie - MediaAltura;
		Balanceo += Dt * Vel * 0.062f;
		const float Peso = GetCharacterMovement()->IsMovingOnGround() ? FMath::Clamp(Vel / 400.f, 0.f, 1.f) : 0.f;
		FVector L = Camara->GetRelativeLocation();
		L.X = 6.f;
		L.Z = FMath::FInterpTo(L.Z, Ojo + FMath::Sin(Balanceo) * 1.3f * Peso, Dt, 11.f);
		L.Y = FMath::FInterpTo(L.Y, FMath::Sin(Balanceo * 0.5f) * 0.9f * Peso, Dt, 11.f);
		if (Postura != EPostura::Manejando)
		{
			if (PasoK < 1.f) L = FVector(6.f, 0.f, Ojo);
			Camara->SetRelativeLocation(L);
			TickPaso(Dt);
		}
	}

	if (HasAuthority() && EnDialogo())
	{
		const AActor* Con = DialogoCon.Get();
		if (!Con || Postura == EPostura::Atado || Vida <= 0.f || FVector::DistSquared2D(Con->GetActorLocation(), GetActorLocation()) > FMath::Square(330.f))
		{
			const int32 Antes = Dialogo.Serie;
			const TFunction<void(int32)> F = AlElegir;
			if (F) F(-1);
			if (Dialogo.Serie == Antes) CerrarDialogo();
		}
	}

	if (GetNetMode() != NM_DedicatedServer) TickCuerpo();
	if (!HasAuthority()) return;

	// Los pasos suenan: agachado casi nada, caminando poco, corriendo se oye en toda la casa.
	if (GetCharacterMovement()->IsMovingOnGround() && Vel > 30.f && (ProximoPaso -= Vel * Dt) <= 0.f)
	{
		ProximoPaso = EstaCorriendo() ? 105.f : 72.f;
		if (AEstadoCasa* S = AEstadoCasa::De(this)) S->Ruido(GetActorLocation(), bIsCrouched ? 0.03f : EstaCorriendo() ? 0.42f : 0.1f, this);
	}
	if (bLinterna)
	{
		Pilas = FMath::Max(0.f, Pilas - Dt / 600.f);
		if (Pilas <= 0.f || !Inventario->Tiene(TEXT("Linterna"))) { bLinterna = false; OnRep_Linterna(); }
	}
	const AEstadoCasa* S = AEstadoCasa::De(this);
	const float Meta = !S ? 0.f : S->NivelErnesto == ENivelErnesto::TeVio ? 0.9f : S->NivelErnesto == ENivelErnesto::Busca ? 0.5f : 0.f;
	Miedo = FMath::FInterpTo(Miedo, FMath::Max(Meta, Postura == EPostura::Atado ? 0.9f : 0.f), Dt, Meta > Miedo ? 0.6f : 0.05f);
}
