#include "Ernesto/VisitaInicial.h"

#include "Casa/PiezaMovil.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Ernesto/CabezaErnesto.h"
#include "Ernesto/CapturaCasa.h"
#include "GameFramework/PlayerController.h"
#include "Net/UnrealNetwork.h"
#include "Nucleo/EstadoCasa.h"
#include "Nucleo/PersonajeCasa.h"
#include "TimerManager.h"

namespace
{
	enum class EPasoVisita : uint8 { Esperar, Lugar, Aclarar, Dice, Va, Senala, Objetivo, AbrirPieza, EnPieza, Leer };

	struct FPasoVisita
	{
		EPasoVisita Que;
		const TCHAR* Texto = TEXT("");
		const TCHAR* Detalle = TEXT("");
		/** Segundos, o pausa después de hablar. */
		float Seg = 0.f;
		FVector En = FVector::ZeroVector;
		FVector Mira = FVector::ZeroVector;
		float Radio = 0.f;
	};

	const FVector EntradaVisita(235.0, 190.0, 0.0);
	const FVector RecibeVisita(-135.0, 175.0, 0.0);

	const TArray<FPasoVisita>& GuionVisita()
	{
		using E = EPasoVisita;
		static const TArray<FPasoVisita> G = {
			{E::Esperar, TEXT(""), TEXT(""), 0.5f},
			{E::Lugar, TEXT("La Plata, calle 64"), TEXT("Jueves, seis y media de la tarde. Una pieza en alquiler."), 5.f},
			{E::Esperar, TEXT(""), TEXT(""), 2.2f},
			{E::Aclarar, TEXT(""), TEXT(""), 3.f},
			{E::Esperar, TEXT(""), TEXT(""), 2.6f},
			{E::Dice, TEXT("—Vos debés ser el de la pieza. Ernesto, mucho gusto."), TEXT(""), 0.6f},
			{E::Objetivo, TEXT("Seguí a Ernesto   (WASD caminar, mouse mirar)")},
			{E::Dice, TEXT("—Pasá, pasá. Te muestro rápido.")},
			{E::Va, TEXT(""), TEXT(""), 0.f, FVector(-430, 35, 0), FVector(-300, 35, 150), 230.f},
			{E::Lugar, TEXT("El living"), TEXT("Lo usan los dos."), 3.f},
			{E::Dice, TEXT("—Este es el living. Sentate cuando quieras."), TEXT(""), 0.6f},
			{E::Va, TEXT(""), TEXT(""), 0.f, FVector(-685, 135, 0), FVector(-560, 0, 150), 260.f},
			{E::Lugar, TEXT("La cocina"), TEXT("Al fondo hay una puerta con tablas."), 3.4f},
			{E::Dice, TEXT("—La cocina. Usá lo que necesites, acá no se mezquina nada."), TEXT(""), 0.6f},
			{E::Senala, TEXT(""), TEXT(""), 0.f, FVector(-890, 25, 0), FVector(-1040, 10, 130), 300.f},
			{E::Dice, TEXT("—Esa puerta está hinchada. No se abre desde hace años."), TEXT(""), 0.6f},
			{E::Va, TEXT(""), TEXT(""), 0.f, FVector(-890, 25, 0), FVector(-700, 25, 150), 300.f},
			{E::Dice, TEXT("—No la fuerces. ¿Sí?"), TEXT(""), 1.f},
			{E::AbrirPieza},
			{E::Va, TEXT(""), TEXT(""), 0.f, FVector(-355, -40, 0), FVector(-355, 60, 150), 260.f},
			{E::Dice, TEXT("—Y esta es tu pieza. Acá no entro: es tuya."), TEXT(""), 0.6f},
			{E::Objetivo, TEXT("Entrá a tu pieza")},
			{E::EnPieza, TEXT(""), TEXT(""), 60.f},
			{E::Lugar, TEXT("Tu pieza"), TEXT("El único lugar de la casa donde él no entra."), 5.f},
			{E::Esperar, TEXT(""), TEXT(""), 1.6f},
			{E::Dice, TEXT("—Las reglas están pegadas ahí, al lado de la puerta. Son pocas."), TEXT(""), 0.6f},
			{E::Objetivo, TEXT("Leé las reglas pegadas junto a la puerta   (E)")},
			{E::Leer, TEXT(""), TEXT(""), 135.f},
			{E::Dice, TEXT("—A las diez cierro. Que descanses."), TEXT(""), 0.2f},
		};
		return G;
	}
}

AVisitaInicial::AVisitaInicial()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Raiz")));
}

AVisitaInicial* AVisitaInicial::De(const UObject* Contexto)
{
	UWorld* W = Contexto ? Contexto->GetWorld() : nullptr;
	if (!W) return nullptr;
	TActorIterator<AVisitaInicial> It(W);
	return It ? *It : nullptr;
}

void AVisitaInicial::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AVisitaInicial, Objetivo);
	DOREPLIFETIME(AVisitaInicial, bEnCurso);
}

void AVisitaInicial::MostrarLugar_Implementation(const FString& Titulo, const FString& Detalle, float Segundos)
{
	AlLugar.Broadcast(Titulo, Detalle, Segundos);
}

APiezaMovil* AVisitaInicial::Puerta(FName Clave) const
{
	for (TActorIterator<APiezaMovil> It(GetWorld()); It; ++It) if (It->Clave == Clave) return *It;
	return nullptr;
}

void AVisitaInicial::FundirTodos(bool bANegro, float Segundos)
{
	for (TActorIterator<APersonajeCasa> It(GetWorld()); It; ++It) ACapturaCasa::Fundir(*It, bANegro, Segundos);
}

void AVisitaInicial::Ubicar(const FVector& Centro, float Yaw)
{
	static const FVector Corridas[] = {{0, 0, 0}, {0, -60, 0}, {0, 60, 0}, {-60, -30, 0}, {-60, 30, 0}};
	int32 i = 0;
	for (TActorIterator<APersonajeCasa> It(GetWorld()); It; ++It, ++i)
	{
		const FRotator R(0.f, Yaw, 0.f);
		if (It->Postura != EPostura::DePie) It->Levantarse();
		It->TeleportTo(Centro + Corridas[i % UE_ARRAY_COUNT(Corridas)] + FVector(0.0, 0.0, 92.0), R);
		if (APlayerController* PC = Cast<APlayerController>(It->GetController())) PC->ClientSetRotation(R);
	}
}

void AVisitaInicial::Empezar()
{
	ACabezaErnesto* E = ACabezaErnesto::De(this);
	if (!HasAuthority() || bEnCurso || !E) return;
	bEnCurso = true;
	bTerminada = false;
	Paso = 0;
	T = Espera = 0.f;
	bEntro = bPedido = bLeido = false;
	FundirTodos(true, 0.05f);
	for (const TCHAR* K : {TEXT("calle"), TEXT("hall"), TEXT("cocina")})
	{
		if (APiezaMovil* D = Puerta(K)) D->Abrir(true, nullptr, true);
	}
	Ubicar(EntradaVisita, 173.f);
	E->EmpezarGuia(RecibeVisita, 0.f);
}

void AVisitaInicial::Decir(const TCHAR* Que)
{
	if (AEstadoCasa* S = AEstadoCasa::De(this)) S->Decir(TEXT("Ernesto"), Que, FMath::Max(2.2f, FCString::Strlen(Que) * 0.062f) + 0.5f);
}

bool AVisitaInicial::Siguen(const FVector& Punto, float Radio) const
{
	// Alcanza con uno; a los demás los espera doce segundos.
	int32 Cerca = 0, Total = 0;
	for (TActorIterator<APersonajeCasa> It(GetWorld()); It; ++It)
	{
		++Total;
		Cerca += FVector::DistSquared2D(It->GetActorLocation(), Punto) < FMath::Square(static_cast<double>(Radio)) ? 1 : 0;
	}
	return Cerca > 0 && (Cerca == Total || Espera > 12.f);
}

/** true: el paso terminó. */
bool AVisitaInicial::AvanzarPaso(float Dt)
{
	const FPasoVisita& P = GuionVisita()[Paso];
	ACabezaErnesto* E = ACabezaErnesto::De(this);
	const bool bPrimera = !bEntro;
	bEntro = true;
	T = bPrimera ? 0.f : T + Dt;

	switch (P.Que)
	{
	case EPasoVisita::Esperar:
		return T >= P.Seg;

	case EPasoVisita::Lugar:
		MostrarLugar(P.Texto, P.Detalle, P.Seg);
		return true;

	case EPasoVisita::Aclarar:
		FundirTodos(false, P.Seg);
		return true;

	case EPasoVisita::Dice:
		if (bPrimera) Decir(P.Texto);
		return T >= FMath::Max(2.2f, FCString::Strlen(P.Texto) * 0.062f) + P.Seg;

	case EPasoVisita::Objetivo:
		Objetivo = P.Texto;
		return true;

	case EPasoVisita::AbrirPieza:
		if (APiezaMovil* D = Puerta(TEXT("pieza"))) D->Abrir(true, nullptr, true);
		return true;

	case EPasoVisita::Va:
	case EPasoVisita::Senala:
		if (bPrimera)
		{
			E->Guiar(P.En, P.Mira, P.Que == EPasoVisita::Senala);
			Espera = 0.f;
			return false;
		}
		if (!E->LlegoGuia())
		{
			// Si quedaste lejos se frena, se da vuelta y te espera.
			double Menor = TNumericLimits<double>::Max();
			for (TActorIterator<APersonajeCasa> It(GetWorld()); It; ++It) Menor = FMath::Min(Menor, FVector::Dist2D(It->GetActorLocation(), E->GetPawn()->GetActorLocation()));
			if (Menor > 480.0) E->EsperarGuia(true);
			else if (Menor < 300.0) E->EsperarGuia(false);
			return T > 120.f;
		}
		Espera += Dt;
		return Siguen(P.En, P.Radio) || Espera > 60.f;

	case EPasoVisita::EnPieza:
		for (TActorIterator<APersonajeCasa> It(GetWorld()); It; ++It) if (Casa::Cuarto(It->GetActorLocation()) == ECuarto::Pieza) return true;
		return T > P.Seg;

	case EPasoVisita::Leer:
		return bLeido || T > P.Seg;
	}
	return true;
}

void AVisitaInicial::Tick(float Dt)
{
	Super::Tick(Dt);
	if (!HasAuthority()) return;
	const AEstadoCasa* S = AEstadoCasa::De(this);
	if (!S) return;

	if (!bEnCurso)
	{
		if (!bAutomatica || bTerminada) return;
		if (S->GetNoche() > 0) { bTerminada = true; return; }
		const TActorIterator<APersonajeCasa> Alguien(GetWorld());
		// Un momento para que el jugador termine de entrar.
		if (Alguien && (T += Dt) > 0.7f) Empezar();
		return;
	}
	if (!ACabezaErnesto::De(this)) { Terminar(); return; }

	if (Saltando >= 0.f)
	{
		if ((Saltando += Dt) < 0.35f) return;
		Ubicar(FVector(-370.0, -190.0, 0.0), 90.f);
		if (!bLeido) MostrarLugar(TEXT("Tu pieza"), TEXT("Las reglas están pegadas al lado de la puerta."), 5.f);
		Terminar();
		return;
	}
	// Los pasos que no tardan corren seguidos.
	while (AvanzarPaso(Dt))
	{
		bEntro = false;
		if (++Paso < GuionVisita().Num()) continue;
		Terminar();
		return;
	}
}

void AVisitaInicial::Saltear()
{
	if (!HasAuthority() || !bEnCurso || Saltando >= 0.f) return;
	Saltando = 0.f;
	FundirTodos(true, 0.3f);
}

void AVisitaInicial::Terminar()
{
	bEnCurso = false;
	bTerminada = true;
	Saltando = -1.f;
	Objetivo.Reset();
	if (APiezaMovil* D = Puerta(TEXT("pieza"))) D->Abrir(false, nullptr, true);
	if (ACabezaErnesto* E = ACabezaErnesto::De(this)) E->TerminarGuia();
	FundirTodos(false, 0.6f);
	AEstadoCasa* S = AEstadoCasa::De(this);
	if (!S) return;
	if (S->Cuaderno.Num() == 0)
	{
		S->AnotarPrueba(NAME_None, TEXT("Ernesto es amable. Cierra todo a las diez. Hay una puerta al fondo de la cocina con tablas del lado de afuera."));
	}
	FTimerHandle H;
	GetWorldTimerManager().SetTimer(H, FTimerDelegate::CreateWeakLambda(this, [this]
	{
		if (AEstadoCasa* Est = AEstadoCasa::De(this)) Est->Decir(FString(), TEXT("En tu pieza: F te esconde en la cama o el ropero. Acostado, de noche, el tiempo pasa más rápido. J abre el cuaderno."), 9.f);
	}), 2.6f, false);
}

/* ---- el papel ---- */

AReglasCasa::AReglasCasa()
{
	bReplicates = true;
	Malla = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Malla"));
	SetRootComponent(Malla);
}

FText AReglasCasa::Texto()
{
	return NSLOCTEXT("MiCasa", "Reglas",
		"REGLAS DE LA CASA\n1. A las diez se cierra. Después, cada uno en su pieza.\n2. Adentro no se corre. Se escucha todo.\n3. La llave de la luz no se toca.\n4. Si se corta la luz, se espera en la pieza.\n5. La puerta del fondo de la cocina no se abre. Es la humedad.\nErnesto\n\nMientras silba, está tranquilo.\nSi deja de silbar, escondete.");
}

FText AReglasCasa::TextoUsar_Implementation(const APersonajeCasa*) const { return NSLOCTEXT("MiCasa", "LeerReglas", "Leer las reglas de la casa"); }

void AReglasCasa::Usar_Implementation(APersonajeCasa* Quien)
{
	if (AVisitaInicial* V = AVisitaInicial::De(this)) V->MarcarLeido();
	// Hasta que exista la hoja en pantalla, se lee como subtítulo.
	if (ACapturaCasa* C = ACapturaCasa::De(this)) C->DecirA(Quien, Texto().ToString(), 14.f);
}
