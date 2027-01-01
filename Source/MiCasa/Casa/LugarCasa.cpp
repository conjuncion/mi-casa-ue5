#include "Casa/LugarCasa.h"

#include "Components/BoxComponent.h"
#include "EngineUtils.h"

ALugarCasa::ALugarCasa()
{
	bReplicates = true;
	Zona = CreateDefaultSubobject<UBoxComponent>(TEXT("Zona"));
	SetRootComponent(Zona);
	Zona->SetBoxExtent(FVector(30.f));
	Zona->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Zona->SetCollisionResponseToAllChannels(ECR_Ignore);
	Zona->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	Zona->SetCanEverAffectNavigation(false);
}

FText ALugarCasa::TextoUsar_Implementation(const APersonajeCasa* Quien) const
{
	return Quien && Quien->LugarOcupado == this ? INVTEXT("Levantarte") : Texto;
}

bool ALugarCasa::PuedeUsar_Implementation(const APersonajeCasa* Quien) const
{
	for (TActorIterator<APersonajeCasa> It(GetWorld()); It; ++It)
	{
		if (*It != Quien && It->LugarOcupado == this) return false;
	}
	return true;
}

void ALugarCasa::Usar_Implementation(APersonajeCasa* Quien)
{
	if (Quien->LugarOcupado == this) Quien->Levantarse();
	else Quien->Ocupar(this, Postura, FTransform(FRotator(0.f, GetActorRotation().Yaw + Mira, 0.f), GetActorTransform().TransformPosition(Cuerpo)));
}
