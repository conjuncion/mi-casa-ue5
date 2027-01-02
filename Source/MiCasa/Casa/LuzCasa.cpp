#include "Casa/LuzCasa.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "Net/UnrealNetwork.h"
#include "Nucleo/EstadoCasa.h"

#define LOCTEXT_NAMESPACE "MiCasa"

ALuzCasa::ALuzCasa()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	bReplicates = true;
	Malla = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Malla"));
	SetRootComponent(Malla);
	Malla->SetMobility(EComponentMobility::Movable);
	Luz = CreateDefaultSubobject<UPointLightComponent>(TEXT("Luz"));
	Luz->SetupAttachment(Malla);
	Luz->SetMobility(EComponentMobility::Movable);
	Luz->SetIntensityUnits(ELightUnits::Lumens);
	Luz->bUseTemperature = true;
	Luz->SourceRadius = 3.f;
	Luz->SetVolumetricScatteringIntensity(0.4f);
}

void ALuzCasa::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ALuzCasa, bPrendida);
}

void ALuzCasa::OnConstruction(const FTransform& T)
{
	Super::OnConstruction(T);
	Luz->SetIntensity(Lumenes);
	Luz->SetTemperature(Kelvin);
	Luz->SetAttenuationRadius(Alcance);
	Luz->SetVisibility(bPrendida);
}

void ALuzCasa::BeginPlay()
{
	Super::BeginPlay();
	if (AEstadoCasa* S = AEstadoCasa::De(this)) Oyente = S->AlCircuito.AddWeakLambda(this, [this](ECircuito) { Actualizar(); });
	Actualizar();
}

void ALuzCasa::EndPlay(const EEndPlayReason::Type R)
{
	if (AEstadoCasa* S = AEstadoCasa::De(this)) S->AlCircuito.Remove(Oyente);
	Super::EndPlay(R);
}

bool ALuzCasa::EstaDando() const
{
	const AEstadoCasa* S = AEstadoCasa::De(this);
	return bPrendida && (!S || S->HayCorriente(Circuito));
}

void ALuzCasa::Actualizar()
{
	const bool b = EstaDando();
	Luz->SetVisibility(b);
	// La pantalla o la lamparita brillan sólo si hay luz: parámetro común a todos los materiales de lámpara.
	for (int32 i = 0; i < Malla->GetNumMaterials(); ++i) Malla->SetScalarParameterValueOnMaterials(TEXT("Encendida"), b ? 1.f : 0.f);
}

void ALuzCasa::Prender(bool b)
{
	if (!HasAuthority() || b == bPrendida) return;
	bPrendida = b;
	Actualizar();
}

FText ALuzCasa::TextoUsar_Implementation(const APersonajeCasa*) const
{
	if (!bTocable) return FText::GetEmpty();
	return FText::Format(bPrendida ? LOCTEXT("Apagar", "Apagar {0}") : LOCTEXT("Prender", "Prender {0}"), Nombre);
}

void ALuzCasa::Usar_Implementation(APersonajeCasa*) { Prender(!bPrendida); }

void ALuzCasa::Titilar_Implementation(float Seg)
{
	Resto = Seg;
	SetActorTickEnabled(true);
}

void ALuzCasa::Tick(float Dt)
{
	Super::Tick(Dt);
	Resto -= Dt;
	if (Resto <= 0.f)
	{
		SetActorTickEnabled(false);
		Luz->SetIntensity(Lumenes);
		Actualizar();
		return;
	}
	const float R = FMath::PerlinNoise1D(Resto * 14.f);
	Luz->SetIntensity(Lumenes * FMath::Clamp(0.55f + R, 0.05f, 1.f));
}

ALlaveLuz::ALlaveLuz()
{
	bReplicates = true;
	Malla = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Malla"));
	SetRootComponent(Malla);
}

FText ALlaveLuz::TextoUsar_Implementation(const APersonajeCasa*) const { return LOCTEXT("Llave", "Llave de la luz"); }

void ALlaveLuz::Usar_Implementation(APersonajeCasa* Quien)
{
	bool bAlguna = false;
	for (TActorIterator<ALuzCasa> It(GetWorld()); It; ++It) bAlguna |= It->Cuarto == Cuarto && !It->bTocable && It->bPrendida;
	for (TActorIterator<ALuzCasa> It(GetWorld()); It; ++It)
	{
		if (It->Cuarto == Cuarto && !It->bTocable) It->Prender(!bAlguna);
	}
	if (AEstadoCasa* S = AEstadoCasa::De(this)) S->Ruido(GetActorLocation(), 0.05f, nullptr);
}

#undef LOCTEXT_NAMESPACE
