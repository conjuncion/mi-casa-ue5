#include "Ernesto/Ernesto.h"

#include "Animation/AnimSequence.h"
#include "AnimationRuntime.h"
#include "BoneContainer.h"
#include "BonePose.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Ernesto/CabezaErnesto.h"
#include "Ernesto/VecinoCasa.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "Nucleo/EstadoCasa.h"
#include "Nucleo/PersonajeCasa.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"

AErnesto::AErnesto()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
	AIControllerClass = ACabezaErnesto::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	bUseControllerRotationYaw = false;

	GetCapsuleComponent()->InitCapsuleSize(23.f, 90.f);
	// El rayo con que se mira para usar tiene que dar con él.
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	GetMesh()->SetRelativeLocation(FVector(0.f, 0.f, -90.f));
	GetMesh()->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
	GetMesh()->SetAnimInstanceClass(UAnimErnesto::StaticClass());

	UCharacterMovementComponent* M = GetCharacterMovement();
	M->bOrientRotationToMovement = true;
	M->RotationRate = FRotator(0.f, 170.f, 0.f);
	M->MaxWalkSpeed = 75.f;
	M->MaxAcceleration = 260.f;
	M->BrakingDecelerationWalking = 420.f;
	M->MaxStepHeight = 26.f;
}

AErnesto* AErnesto::De(const UObject* Contexto)
{
	UWorld* W = Contexto ? Contexto->GetWorld() : nullptr;
	if (!W) return nullptr;
	TActorIterator<AErnesto> It(W);
	return It ? *It : nullptr;
}

void AErnesto::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AErnesto, Gesto);
	DOREPLIFETIME(AErnesto, PuntoMira);
	DOREPLIFETIME(AErnesto, bSilbando);
	DOREPLIFETIME(AErnesto, bDormido);
	DOREPLIFETIME(AErnesto, bAdentro);
}

FVector AErnesto::OjosErnesto() const
{
	return GetActorLocation() + FVector(0.f, 0.f, 155.f - GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
}

void AErnesto::BeginPlay()
{
	Super::BeginPlay();
	// Si nadie le asignó animaciones a mano, usa las de Rocketbox.
	static const TCHAR* Juego[][2] = {{TEXT("caminar"), TEXT("walk_slow_01")}, {TEXT("quieto"), TEXT("idle_breathe_01")}, {TEXT("mirar"), TEXT("idle_look_around_01")},
		{TEXT("oreja"), TEXT("listen_door")}, {TEXT("telefono"), TEXT("cell_phone_listen_01")}, {TEXT("diario"), TEXT("newspaper_hand_idle")}, {TEXT("hablar"), TEXT("gestic_talk_neutral_01")}};
	for (const auto& J : Juego)
	{
		if (Animaciones.Contains(J[0])) continue;
		const FString Ruta = FString::Printf(TEXT("/Game/ThirdParty/Rocketbox/Ernesto/AS_%s.AS_%s"), J[1], J[1]);
		if (UAnimSequence* S = LoadObject<UAnimSequence>(nullptr, *Ruta)) Animaciones.Add(J[0], S);
	}
	GetMesh()->SetAnimationMode(EAnimationMode::AnimationBlueprint);
	GetMesh()->SetAnimInstanceClass(UAnimErnesto::StaticClass());
}

void AErnesto::Tick(float Dt)
{
	Super::Tick(Dt);

	if (HasAuthority() && bDormido && (RestoSueno -= Dt) <= 0.f) bDormido = false;

	// La cabeza va por su lado y más rápido que el cuerpo. Si el punto queda atrás, no se quiebra el cuello.
	float MetaYaw = 0.f, MetaPitch = 0.f;
	if (!bDormido && !PuntoMira.IsZero())
	{
		const FRotator R = (PuntoMira - OjosErnesto()).Rotation();
		const float Giro = static_cast<float>(FRotator::NormalizeAxis(R.Yaw - GetActorRotation().Yaw));
		if (FMath::Abs(Giro) < 100.f)
		{
			MetaYaw = FMath::Clamp(Giro, -72.f, 72.f);
			MetaPitch = FMath::Clamp(static_cast<float>(FRotator::NormalizeAxis(R.Pitch)), -35.f, 30.f);
		}
	}
	MiradaYaw = FMath::FInterpTo(MiradaYaw, MetaYaw, Dt, 4.5f);
	MiradaPitch = FMath::FInterpTo(MiradaPitch, MetaPitch, Dt, 4.5f);
}

void AErnesto::Dormir_Implementation(float Segundos)
{
	if (!HasAuthority() || bDormido || Segundos <= 0.f) return;
	bDormido = true;
	RestoSueno = Segundos;
	bSilbando = false;
	Gesto = TEXT("piso");
}

void AErnesto::PonerAdentro(bool b)
{
	if (!HasAuthority() || b == bAdentro) return;
	bAdentro = b;
	OnRep_Adentro();
}

void AErnesto::OnRep_Adentro()
{
	SetActorHiddenInGame(bAdentro);
	SetActorEnableCollision(!bAdentro);
	if (HasAuthority()) GetCharacterMovement()->SetMovementMode(bAdentro ? MOVE_None : MOVE_Walking);
}

void AErnesto::Sonar_Implementation(FName Cual, FVector Donde, float Volumen)
{
	const TObjectPtr<USoundBase>* S = Sonidos.Find(Cual);
	if (S && *S) UGameplayStatics::PlaySoundAtLocation(this, S->Get(), Donde, FRotator::ZeroRotator, Volumen, FMath::FRandRange(0.95f, 1.05f), 0.f, Atenuacion.Get());
}

FText AErnesto::TextoUsar_Implementation(const APersonajeCasa*) const
{
	return bDormido || bAdentro ? FText::GetEmpty() : NSLOCTEXT("MiCasa", "HablarErnesto", "Hablarle a Ernesto");
}

void AErnesto::Usar_Implementation(APersonajeCasa* Quien)
{
	AEstadoCasa* S = AEstadoCasa::De(this);
	ACabezaErnesto* C = Cast<ACabezaErnesto>(GetController());
	if (!S || (C && C->EstaGuiando())) return;
	if (C) C->Fijar(Quien, 2.5f);

	static const TCHAR* Dia[] = {
		TEXT("—¿Dormiste bien? Acá se duerme bárbaro."), TEXT("—Anoche no escuché nada. ¿Vos?"), TEXT("—La gente del barrio habla mucho."),
		TEXT("—Si te falta algo, me pedís. No busques."), TEXT("—Esa puerta está hinchada por la humedad."), TEXT("—Hoy arreglo la canilla. Siempre hay algo para arreglar.")};
	static const TCHAR* DeNoche[] = {TEXT("—No son horas."), TEXT("—Dormí.")};
	// El primer día todavía no hubo un "anoche".
	const FString Frase = S->EsNoche() ? DeNoche[FMath::RandRange(0, 1)] : Dia[FMath::RandRange(S->GetNoche() > 0 ? 0 : 3, 5)];
	S->Decir(TEXT("Ernesto"), Frase, 4.f);
}

/* ---- animación ---- */

UAnimSequence* AErnesto::AnimacionDeAhora(float& Ritmo) const
{
	auto Busca = [this](FName N) -> UAnimSequence*
	{
		const TObjectPtr<UAnimSequence>* S = Animaciones.Find(N);
		return S ? S->Get() : nullptr;
	};
	Ritmo = 1.f;
	const float Vel = GetVelocity().Size2D();
	if (Vel > 8.f)
	{
		Ritmo = FMath::Clamp(Vel / FMath::Max(VelocidadGrabada, 1.f), 0.5f, 1.7f);
		return Busca(TEXT("caminar"));
	}
	if (UAnimSequence* S = Busca(Gesto)) return S;
	return Busca(TEXT("quieto"));
}

void UAnimErnesto::NativeUpdateAnimation(float Dt)
{
	Super::NativeUpdateAnimation(Dt);
	const AErnesto* E = Cast<AErnesto>(GetOwningActor());
	const AVecinoCasa* V = E ? nullptr : Cast<AVecinoCasa>(GetOwningActor());
	const APersonajeCasa* J = E || V ? nullptr : Cast<APersonajeCasa>(GetOwningActor());
	if (!E && !V && !J) return;
	float Ritmo = 1.f;
	UAnimSequence* Nueva = E ? E->AnimacionDeAhora(Ritmo) : V ? V->AnimacionDeAhora() : J->AnimacionDeAhora(Ritmo);
	if (Nueva && Nueva != Ahora)
	{
		Antes = Ahora;
		TiempoAntes = TiempoAhora;
		Ahora = Nueva;
		TiempoAhora = 0.f;
		Peso = Antes ? 0.f : 1.f;
	}
	Peso = FMath::Min(1.f, Peso + Dt / 0.35f);
	auto Avanza = [](const UAnimSequence* S, float& T, float D)
	{
		if (S && S->GetPlayLength() > 0.f) T = FMath::Fmod(T + D, S->GetPlayLength());
	};
	Avanza(Antes, TiempoAntes, Dt);
	Avanza(Ahora, TiempoAhora, Dt * Ritmo);
	Yaw = E ? E->MiradaYaw : V ? V->MiradaYaw : 0.f;
	Pitch = E ? E->MiradaPitch : V ? V->MiradaPitch : FMath::Clamp(static_cast<float>(FRotator::NormalizeAxis(J->GetBaseAimRotation().Pitch)), -40.f, 40.f);
}

void FProxyErnesto::PreUpdate(UAnimInstance* I, float Dt)
{
	FAnimInstanceProxy::PreUpdate(I, Dt);
	const UAnimErnesto* E = CastChecked<UAnimErnesto>(I);
	A = E->Antes;
	B = E->Ahora;
	TiempoA = E->TiempoAntes;
	TiempoB = E->TiempoAhora;
	PesoB = FMath::SmoothStep(0.f, 1.f, E->Peso);
	Yaw = E->Yaw;
	Pitch = E->Pitch;
}

bool FProxyErnesto::Evaluate(FPoseContext& Salida)
{
	if (!B)
	{
		Salida.ResetToRefPose();
		return true;
	}
	FAnimationPoseData Final(Salida);
	B->GetAnimationPose(Final, FAnimExtractContext(static_cast<double>(TiempoB), true));
	if (A && PesoB < 0.999f)
	{
		FPoseContext Otra(Salida), Mezcla(Salida);
		FAnimationPoseData DatosOtra(Otra), DatosMezcla(Mezcla);
		A->GetAnimationPose(DatosOtra, FAnimExtractContext(static_cast<double>(TiempoA), true));
		FAnimationRuntime::BlendTwoPosesTogether(Final, DatosOtra, PesoB, DatosMezcla);
		Salida = Mezcla;
	}

	// La mirada se reparte entre cuello y cabeza, por encima de cualquier animación.
	const FBoneContainer& Huesos = Salida.Pose.GetBoneContainer();
	FCSPose<FCompactPose> CS;
	CS.InitPose(Salida.Pose);
	static const FName Nombres[] = {TEXT("Bip01-Neck"), TEXT("Bip01-Head"), TEXT("Bip01 Neck"), TEXT("Bip01 Head"), TEXT("Bip01_Neck"), TEXT("Bip01_Head")};
	const FQuat Giro = FRotator(0.f, Yaw * 0.5f, 0.f).Quaternion() * FQuat(FVector::ForwardVector, FMath::DegreesToRadians(Pitch * 0.5f));
	for (const FName& N : Nombres)
	{
		const int32 i = Huesos.GetPoseBoneIndexForBoneName(N);
		if (i == INDEX_NONE) continue;
		const FCompactPoseBoneIndex H = Huesos.MakeCompactPoseIndex(FMeshPoseBoneIndex(i));
		if (!H.IsValid()) continue;
		FTransform T = CS.GetComponentSpaceTransform(H);
		T.SetRotation((Giro * T.GetRotation()).GetNormalized());
		CS.SetComponentSpaceTransform(H, T);
	}
	FCSPose<FCompactPose>::ConvertComponentPosesToLocalPoses(MoveTemp(CS), Salida.Pose);
	return true;
}
