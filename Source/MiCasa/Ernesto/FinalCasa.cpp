#include "Ernesto/FinalCasa.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Ernesto/CabezaErnesto.h"
#include "Ernesto/CapturaCasa.h"
#include "GameFramework/PlayerController.h"
#include "Net/UnrealNetwork.h"
#include "Nucleo/EstadoCasa.h"
#include "Nucleo/PersonajeCasa.h"

AFinalCasa::AFinalCasa()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Raiz")));
}

void AFinalCasa::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AFinalCasa, bTerminado);
}

AFinalCasa* AFinalCasa::De(const UObject* Contexto)
{
	UWorld* W = Contexto ? Contexto->GetWorld() : nullptr;
	if (!W) return nullptr;
	TActorIterator<AFinalCasa> It(W);
	return It ? *It : nullptr;
}

int32 AFinalCasa::CuantasPruebas() const
{
	const AEstadoCasa* S = AEstadoCasa::De(this);
	return S ? S->Pruebas.Num() : 0;
}

void AFinalCasa::Llamar()
{
	AEstadoCasa* S = AEstadoCasa::De(this);
	if (!HasAuthority() || !S || Paso > 0 || bTerminado) return;
	Paso = 1;
	T = 0.f;
	S->Decir(TEXT("911"), TEXT("—Repítame la dirección. … Quédese donde está."), 5.f);
	for (TActorIterator<APersonajeCasa> It(GetWorld()); It; ++It) ACapturaCasa::Fundir(*It, true, 5.f);
}

void AFinalCasa::Tick(float Dt)
{
	Super::Tick(Dt);
	AEstadoCasa* S = AEstadoCasa::De(this);
	if (!HasAuthority() || Paso == 0 || !S) return;
	T += Dt;
	// Todo en negro: el reloj pasa por el anochecer y el toque, así cada sistema se entera, y queda en las once.
	struct FMomento { float Cuando; const TCHAR* Texto; float Hora; };
	static const FMomento M[] = {
		{5.5f, nullptr, 20.595f},
		{6.5f, TEXT("El patrullero llegó a las once."), 21.998f},
		{11.f, TEXT("Ernesto les abrió, les ofreció mate y les mostró el fondo."), 23.f},
		{16.5f, TEXT("Las paredes estaban recién pintadas."), -1.f},
	};
	constexpr int32 N = UE_ARRAY_COUNT(M);
	if (Paso <= N)
	{
		const FMomento& A = M[Paso - 1];
		if (T < A.Cuando) return;
		if (A.Hora >= 0.f) S->PonerHora(A.Hora);
		if (A.Texto) S->Decir(FString(), A.Texto, 4.5f);
		if (ACabezaErnesto* E = ACabezaErnesto::De(this)) E->Gracia(60.f);
		++Paso;
		return;
	}
	if (T < 22.f) return;

	// Seguir en la casa: cada uno en su pieza.
	int32 i = 0;
	for (TActorIterator<APersonajeCasa> It(GetWorld()); It; ++It, ++i)
	{
		if (It->Postura == EPostura::Atado) continue;
		if (It->Postura != EPostura::DePie) It->Levantarse();
		It->TeleportTo(FVector(-370.0 - (i % 3) * 50.0, -190.0 - (i / 3) * 60.0, 92.0), FRotator(0.f, 90.f, 0.f));
		if (APlayerController* PC = Cast<APlayerController>(It->GetController())) PC->ClientSetRotation(FRotator(0.f, 90.f, 0.f));
		ACapturaCasa::Fundir(*It, false, 4.f);
	}
	Paso = 0;
	bTerminado = true;
}

ATelefonoPublico::ATelefonoPublico()
{
	bReplicates = true;
	Malla = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Malla"));
	SetRootComponent(Malla);
}

FText ATelefonoPublico::TextoUsar_Implementation(const APersonajeCasa*) const { return NSLOCTEXT("MiCasa", "Telefono", "Teléfono público"); }

void ATelefonoPublico::Usar_Implementation(APersonajeCasa*)
{
	AEstadoCasa* S = AEstadoCasa::De(this);
	if (!S) return;
	AFinalCasa* F = AFinalCasa::De(this);
	if (!F) F = GetWorld()->SpawnActor<AFinalCasa>();
	if (!F || F->EnCurso()) return;
	const int32 N = F->CuantasPruebas();
	if (S->EsNoche() || F->bTerminado) S->Decir(FString(), TEXT("No da tono."), 3.f);
	else if (N < AFinalCasa::PruebasNecesarias) S->Decir(TEXT("911"), N > 0 ? TEXT("—¿Y qué puede probar usted? … Señor, no llame por esto.") : TEXT("—¿Cuál es su emergencia? … ¿Hola?"), 5.f);
	else F->Llamar();
}
