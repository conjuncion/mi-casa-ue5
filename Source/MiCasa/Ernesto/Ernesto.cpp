#include "Ernesto/Ernesto.h"

#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Ernesto/CabezaErnesto.h"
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

	GetCapsuleComponent()->InitCapsuleSize(28.f, 90.f);
	// El rayo con que se mira para usar tiene que dar con él.
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	GetMesh()->SetRelativeLocation(FVector(0.f, 0.f, -90.f));
	GetMesh()->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));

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
