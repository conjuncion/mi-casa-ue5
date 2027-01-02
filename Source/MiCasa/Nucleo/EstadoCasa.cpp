#include "Nucleo/EstadoCasa.h"

#include "Engine/World.h"
#include "EngineUtils.h"
#include "Net/UnrealNetwork.h"
#include "Nucleo/PersonajeCasa.h"
#include "Perception/AISense_Hearing.h"

AEstadoCasa::AEstadoCasa()
{
	PrimaryActorTick.bCanEverTick = true;
}

AEstadoCasa* AEstadoCasa::De(const UObject* Contexto)
{
	const UWorld* W = Contexto ? Contexto->GetWorld() : nullptr;
	return W ? W->GetGameState<AEstadoCasa>() : nullptr;
}

void AEstadoCasa::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AEstadoCasa, HoraServidor);
	DOREPLIFETIME(AEstadoCasa, Noche);
	DOREPLIFETIME(AEstadoCasa, Apuro);
	DOREPLIFETIME(AEstadoCasa, bRelojQuieto);
	DOREPLIFETIME(AEstadoCasa, Termicas);
	DOREPLIFETIME(AEstadoCasa, NivelErnesto);
	DOREPLIFETIME(AEstadoCasa, AlertaErnesto);
	DOREPLIFETIME(AEstadoCasa, Pruebas);
	DOREPLIFETIME(AEstadoCasa, Cuaderno);
}

void AEstadoCasa::Tick(float Dt)
{
	Super::Tick(Dt);
	if (bRelojQuieto) return;

	if (HasAuthority())
	{
		// Si todos los que juegan están acostados, la noche entera pasa en unos quince segundos. De día también se adelanta.
		int32 Vivos = 0, Acostados = 0;
		for (TActorIterator<APersonajeCasa> It(GetWorld()); It; ++It)
		{
			if (!It->GetPlayerState()) continue;
			++Vivos;
			Acostados += It->EstaAcostado() ? 1 : 0;
		}
		const bool bDuermen = Vivos > 0 && Acostados == Vivos && NivelErnesto != ENivelErnesto::TeVio;
		Apuro = !bDuermen ? 1.f : EsNoche() ? 20.f : 8.f;
	}

	const float Segundos = EsNoche() ? Casa::SegundosHoraNoche : Casa::SegundosHoraDia;
	Avanzar(Dt * Apuro / Segundos);

	if (HasAuthority() && (Publicar -= Dt) <= 0.f)
	{
		Publicar = 1.f;
		HoraServidor = HoraLocal;
	}
}

void AEstadoCasa::Avanzar(float Horas)
{
	const float Antes = HoraLocal;
	HoraLocal = FMath::Fmod(HoraLocal + Horas, 24.f);
	if (!HasAuthority()) return;

	auto Cruza = [Antes, this](float H) { return Antes < H && HoraLocal >= H; };
	if (Cruza(Casa::HoraNoche)) { ++Noche; AlAnochecer.Broadcast(Noche); }
	if (Cruza(Casa::HoraToque)) AlToque.Broadcast(Noche);
	if (Cruza(Casa::HoraAmanecer)) { RarezasHoy = 0; AlertaBarrio *= 0.6f; AlAmanecer.Broadcast(Noche); }
}

void AEstadoCasa::PonerHora(float Nueva, int32 NuevaNoche)
{
	HoraLocal = HoraServidor = FMath::Fmod(Nueva + 24.f, 24.f);
	if (NuevaNoche >= 0) Noche = NuevaNoche;
}

void AEstadoCasa::OnRep_Hora()
{
	HoraLocal = HoraServidor;
}

bool AEstadoCasa::TermicaArriba(ECircuito C) const
{
	return C == ECircuito::Ninguno || (Termicas & (1 << static_cast<uint8>(C))) != 0;
}

bool AEstadoCasa::HayCorriente(ECircuito C) const
{
	return C == ECircuito::Ninguno || (TermicaArriba(ECircuito::General) && TermicaArriba(C));
}

void AEstadoCasa::PonerTermica(ECircuito C, bool bArriba)
{
	if (C == ECircuito::Ninguno || TermicaArriba(C) == bArriba) return;
	const uint8 Antes = Termicas;
	Termicas ^= 1 << static_cast<uint8>(C);
	OnRep_Termicas(Antes);
}

void AEstadoCasa::OnRep_Termicas(uint8 Antes)
{
	for (uint8 i = 0; i < static_cast<uint8>(ECircuito::Ninguno); ++i)
	{
		if ((Antes ^ Termicas) & (1 << i)) AlCircuito.Broadcast(static_cast<ECircuito>(i));
	}
}

void AEstadoCasa::Ruido(FVector Lugar, float Fuerza, AActor* Causa)
{
	if (!HasAuthority() || Fuerza <= 0.f) return;
	if (EsNoche() && Fuerza >= 0.6f && Casa::Cuarto(Lugar) == ECuarto::Calle) SubirBarrio(0.08f);
	AlRuido.Broadcast(Lugar, FMath::Min(Fuerza, 1.f), Causa);
	UAISense_Hearing::ReportNoiseEvent(GetWorld(), Lugar, FMath::Min(Fuerza, 1.f), Causa);
}

void AEstadoCasa::Decir_Implementation(const FString& Quien, const FString& Que, float Segundos)
{
	AlDecir.Broadcast(Quien, Que, Segundos);
}

void AEstadoCasa::AnotarPrueba(FName Prueba, const FString& Texto)
{
	if (!Prueba.IsNone())
	{
		if (Pruebas.Contains(Prueba)) return;
		Pruebas.Add(Prueba);
	}
	Cuaderno.Add(Texto);
}
