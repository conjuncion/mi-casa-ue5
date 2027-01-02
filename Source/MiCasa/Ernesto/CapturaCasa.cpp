#include "Ernesto/CapturaCasa.h"

#include "Casa/PiezaMovil.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Ernesto/CabezaErnesto.h"
#include "Ernesto/Ernesto.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Net/UnrealNetwork.h"
#include "Nucleo/EstadoCasa.h"
#include "Nucleo/PersonajeCasa.h"
#include "Objetos/InventarioCasa.h"
#include "TimerManager.h"

namespace
{
	constexpr float LimiteAtado = 118.f;
	constexpr float SegundosDesatar = 3.4f;
	constexpr float CercaDesatar = 170.f;
}

ACapturaCasa::ACapturaCasa()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Raiz")));
	Silla = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Silla"));
	Silla->SetupAttachment(RootComponent);
	Zona = CreateDefaultSubobject<UBoxComponent>(TEXT("Zona"));
	Zona->SetupAttachment(RootComponent);
	Zona->SetRelativeLocation(FVector(0.f, 0.f, 65.f));
	Zona->SetBoxExtent(FVector(60.f, 110.f, 65.f));
	Zona->SetCollisionResponseToAllChannels(ECR_Ignore);
	Zona->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	Zona->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Zona->SetCanEverAffectNavigation(false);
}

ACapturaCasa* ACapturaCasa::De(const UObject* Contexto)
{
	UWorld* W = Contexto ? Contexto->GetWorld() : nullptr;
	if (!W) return nullptr;
	TActorIterator<ACapturaCasa> It(W);
	return It ? *It : nullptr;
}

void ACapturaCasa::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ACapturaCasa, Cuantos);
}

void ACapturaCasa::BeginPlay()
{
	Super::BeginPlay();
	AEstadoCasa* S = AEstadoCasa::De(this);
	if (HasAuthority() && S) S->AlAmanecer.AddUObject(this, &ACapturaCasa::AlAmanecer);
}

void ACapturaCasa::OnRep_Cuantos()
{
	Zona->SetCollisionEnabled(Cuantos > 0 ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
}

void ACapturaCasa::DecirA_Implementation(APersonajeCasa* P, const FString& Que, float Segundos)
{
	AEstadoCasa* S = AEstadoCasa::De(this);
	if (S && P && P->IsLocallyControlled()) S->AlDecir.Broadcast(FString(), Que, Segundos);
}

void ACapturaCasa::Fundir(const APersonajeCasa* P, bool bANegro, float Segundos)
{
	APlayerController* PC = P ? Cast<APlayerController>(P->GetController()) : nullptr;
	if (PC) PC->ClientSetCameraFade(true, FColor::Black, bANegro ? FVector2D(0.0, 1.0) : FVector2D(1.0, 0.0), Segundos, false, bANegro);
}

void ACapturaCasa::Tironear(float& Nudo, float& Ruido, double DesdeElAnterior)
{
	const bool bSuave = DesdeElAnterior > 0.43;
	Nudo = FMath::Min(1.f, Nudo + (bSuave ? 0.032f : 0.02f));
	Ruido = FMath::Min(1.f, Ruido + (bSuave ? 0.02f : 0.13f));
}

bool ACapturaCasa::TodosAtados() const
{
	int32 Libres = 0;
	for (TActorIterator<APersonajeCasa> It(GetWorld()); It; ++It) Libres += It->Postura == EPostura::Atado ? 0 : 1;
	return Cautivos.Num() > 0 && Libres == 0;
}

ACapturaCasa::FCautivo* ACapturaCasa::Cautivo(const APersonajeCasa* P)
{
	return Cautivos.FindByPredicate([P](const FCautivo& C) { return C.P.Get() == P; });
}

APiezaMovil* ACapturaCasa::PuertaFondo() const
{
	for (TActorIterator<APiezaMovil> It(GetWorld()); It; ++It) if (It->Clave == FName(TEXT("fondo"))) return *It;
	return nullptr;
}

FTransform ACapturaCasa::Puesto(int32 i) const
{
	// Una silla y, para los que siguen, el piso al lado.
	static const FVector Lugares[] = {{0, 0, 0}, {0, -80, 0}, {0, 80, 0}, {75, -45, 0}, {75, 45, 0}};
	const FVector P = GetActorTransform().TransformPosition(Lugares[i % UE_ARRAY_COUNT(Lugares)]);
	return FTransform(FRotator(0.f, GetActorRotation().Yaw, 0.f), P + FVector(0.0, 0.0, 80.0));
}

/* ---- captura ---- */

void ACapturaCasa::Atrapar(APersonajeCasa* P)
{
	AEstadoCasa* S = AEstadoCasa::De(this);
	if (!HasAuthority() || !S || !IsValid(P) || P->Postura == EPostura::Atado || Cautivo(P)) return;

	FCautivo C;
	C.P = P;
	while (Cautivos.ContainsByPredicate([&C](const FCautivo& O) { return O.Puesto == C.Puesto; })) ++C.Puesto;
	C.bLinterna = P->Inventario->Tiene(TEXT("Linterna"));
	C.Soga = P->AlTironear.AddUObject(this, &ACapturaCasa::AlTirar);
	Cautivos.Add(C);
	Anotar();

	P->Ocupar(this, EPostura::Atado, P->GetActorTransform());
	P->Nudo = P->RuidoNudo = 0.f;
	P->Miedo = 0.9f;
	Fundir(P, true, 0.9f);

	// Siete tirones de arrastre, del lugar donde te agarró hasta el fondo.
	const FVector De = P->GetActorLocation(), A = GetActorLocation();
	for (int32 i = 0; i < 7; ++i)
	{
		FTimerHandle H;
		GetWorldTimerManager().SetTimer(H, FTimerDelegate::CreateWeakLambda(this, [this, De, A, i]
		{
			if (AErnesto* E = AErnesto::De(this)) E->Sonar(i % 2 ? TEXT("respira") : TEXT("arrastre"), FMath::Lerp(De, A, i / 7.f), 0.5f);
		}), 0.9f + i * 0.82f, false);
	}
	const FString Nombre = P->GetPlayerState() ? P->GetPlayerState()->GetPlayerName() : FString(TEXT("Alguien"));
	for (TActorIterator<APersonajeCasa> It(GetWorld()); It; ++It)
	{
		if (*It != P) DecirA(*It, FString::Printf(TEXT("Un golpe seco. Después, algo que se arrastra. %s no contesta."), *Nombre), 5.f);
	}
}

void ACapturaCasa::Sentar(FCautivo& C)
{
	APersonajeCasa* P = C.P.Get();
	C.bSentado = true;
	const FTransform D = Puesto(C.Puesto);
	P->Ocupar(this, EPostura::Atado, D);
	if (APlayerController* PC = Cast<APlayerController>(P->GetController())) PC->ClientSetRotation(D.Rotator());
	// Lo que llevabas queda en el piso, a la vista y fuera de alcance.
	if (P->Inventario->Arrastrando()) P->Inventario->Soltar(0.f, FVector::ZeroVector);
	for (int32 i = 0; i < UInventarioCasa::Lugares; ++i)
	{
		P->Inventario->Elegir(i);
		if (P->Inventario->EnLugar(i)) P->Inventario->Soltar(0.f, FVector::ZeroVector);
	}
	if (AErnesto* E = AErnesto::De(this)) E->Sonar(TEXT("llave"), FVector(-1040.0, 9.0, 100.0), 0.7f);
}

void ACapturaCasa::AlTirar(APersonajeCasa* P, int32)
{
	FCautivo* C = Cautivo(P);
	if (!C || C->Momento != EMomento::Atado) return;
	const double N = GetWorld()->GetTimeSeconds();
	Tironear(P->Nudo, P->RuidoNudo, N - C->UltimoTiron);
	C->UltimoTiron = N;
	if (PasoVisita == 2) C->bMovio = true;
	// El nudo se resuelve en Tick: acá todavía se está repartiendo el aviso del tirón.
}

void ACapturaCasa::Tick(float Dt)
{
	Super::Tick(Dt);
	if (!HasAuthority() || Cautivos.Num() == 0) return;

	for (int32 i = Cautivos.Num() - 1; i >= 0; --i)
	{
		if (!Cautivos.IsValidIndex(i)) continue;
		FCautivo& C = Cautivos[i];
		APersonajeCasa* P = C.P.Get();
		if (!P) { Cautivos.RemoveAt(i); Anotar(); continue; }
		C.T += Dt;
		switch (C.Momento)
		{
		case EMomento::Arrastre:
			if (C.T >= 6.6f && !C.bSentado) Sentar(C);
			if (C.T >= 8.2f)
			{
				C.Momento = EMomento::Atado;
				C.T = 0.f;
				if (PasoVisita == 0) RelojVisita = FMath::FRandRange(24.f, 34.f);
				Fundir(P, false, 2.6f);
				DecirA(P, TEXT("Las muñecas atadas a la silla. Alterná A y D, despacio, sin apuro."), 6.f);
			}
			break;

		case EMomento::Atado:
			P->RuidoNudo = FMath::Max(0.f, P->RuidoNudo - Dt * 0.13f);
			if (P->RuidoNudo > 0.75f)
			{
				P->RuidoNudo = 0.4f;
				if (PasoVisita == 0) RelojVisita = FMath::Min(RelojVisita, 2.5f);
			}
			if (P->Nudo >= 1.f) Soltar(P, TEXT("El nudo cede. La puerta, de este lado, no tiene llave."));
			else if (C.T > LimiteAtado)
			{
				C.Momento = EMomento::Silencio;
				C.T = 0.f;
				Fundir(P, true, 3.5f);
			}
			break;

		case EMomento::Silencio:
			if (C.T >= 9.5f) Despertar(C);
			break;
		}
	}
	TickVisita(Dt);
	TickRescate(Dt);
}

/* ---- la visita ---- */

void ACapturaCasa::MoverPuerta(bool bAbrir)
{
	APiezaMovil* D = PuertaFondo();
	if (!D) return;
	AErnesto* E = AErnesto::De(this);
	if (bAbrir)
	{
		// Él tiene cómo pasar aunque siga tapiada del otro lado.
		if (D->EstaAbierta()) return;
		TrabaFondo = D->MotivoTraba;
		D->Trabar(FText::GetEmpty());
		D->Abrir(true, E);
		bAbrioVisita = true;
	}
	else if (bAbrioVisita)
	{
		bAbrioVisita = false;
		D->Abrir(false, E);
		if (!TrabaFondo.IsEmpty()) D->Trabar(TrabaFondo);
		TrabaFondo = FText::GetEmpty();
	}
}

void ACapturaCasa::TickVisita(float Dt)
{
	const bool bHay = Cautivos.ContainsByPredicate([](const FCautivo& C) { return C.Momento == EMomento::Atado; });
	ACabezaErnesto* E = ACabezaErnesto::De(this);
	// Se fue el último, o él vio a otro y dejó la visita.
	if (PasoVisita > 0 && (!bHay || !E || !E->EstaVisitando()))
	{
		MoverPuerta(false);
		if (E) E->TerminarVisita();
		PasoVisita = 0;
		RelojVisita = FMath::FRandRange(26.f, 40.f);
		return;
	}
	if (!bHay || !E) return;

	AEstadoCasa* S = AEstadoCasa::De(this);
	switch (PasoVisita)
	{
	case 0:
		if ((RelojVisita -= Dt) > 0.f) return;
		if (E->Visitar()) { PasoVisita = 1; RelojVisita = 0.f; }
		else RelojVisita = 5.f;
		break;

	case 1:
		RelojVisita += Dt;
		if (!E->LlegoVisita()) break;
		PasoVisita = 2;
		RelojVisita = 0.f;
		MoverPuerta(true);
		for (FCautivo& C : Cautivos) C.bMovio = GetWorld()->GetTimeSeconds() - C.UltimoTiron < 0.5;
		break;

	case 2:
		if ((RelojVisita += Dt) < 3.4f) break;
		PasoVisita = 3;
		{
			bool bAlguno = false;
			for (FCautivo& C : Cautivos)
			{
				if (!C.bMovio || C.Momento != EMomento::Atado || !C.P.IsValid()) continue;
				C.P->Nudo = FMath::Max(0.f, C.P->Nudo - 0.45f);
				C.bMovio = false;
				bAlguno = true;
			}
			static const TCHAR* Frases[] = {TEXT("—Ya falta poco."), TEXT("—Tranquilo."), TEXT("—…")};
			if (S) S->Decir(TEXT("Ernesto"), bAlguno ? TEXT("—No. Así no.") : Frases[FMath::RandRange(0, 2)], 3.f);
		}
		break;

	default:
		if ((RelojVisita += Dt) < 6.3f) break;
		MoverPuerta(false);
		PasoVisita = 0;
		RelojVisita = FMath::FRandRange(26.f, 40.f);
		E->TerminarVisita();
		break;
	}
}

/* ---- salir ---- */

void ACapturaCasa::Sacar(APersonajeCasa* P)
{
	const int32 i = Cautivos.IndexOfByPredicate([P](const FCautivo& C) { return C.P.Get() == P; });
	if (i == INDEX_NONE) return;
	P->AlTironear.Remove(Cautivos[i].Soga);
	Cautivos.RemoveAt(i);
	P->Nudo = P->RuidoNudo = 0.f;
	Anotar();
}

void ACapturaCasa::Soltar(APersonajeCasa* P, const FString& Texto)
{
	AEstadoCasa* S = AEstadoCasa::De(this);
	if (!Cautivo(P) || !S) return;
	Sacar(P);
	P->Levantarse();
	DecirA(P, Texto, 5.f);
	S->AnotarPrueba(TEXT("silla"), TEXT("Hay una silla en el cuarto del fondo. Las sogas están gastadas de antes."));

	// De este lado la puerta abre. Al amanecer, si nadie la resolvió, vuelve a quedar como estaba.
	if (APiezaMovil* D = PuertaFondo())
	{
		bAbrioVisita = false;
		if (D->EstaTrabada()) { TrabaFondo = D->MotivoTraba; D->Trabar(FText::GetEmpty()); }
	}
	if (ACabezaErnesto* E = ACabezaErnesto::De(this)) E->Solto();
}

void ACapturaCasa::AlAmanecer(int32)
{
	const AEstadoCasa* S = AEstadoCasa::De(this);
	APiezaMovil* D = PuertaFondo();
	if (TrabaFondo.IsEmpty() || PasoVisita > 0 || !D || !S) return;
	if (!S->Pruebas.Contains(FName(TEXT("puerta"))) && !D->EstaTrabada())
	{
		// Si queda alguien adentro no se lo encierra.
		for (TActorIterator<APersonajeCasa> It(GetWorld()); It; ++It) if (Casa::Cuarto(It->GetActorLocation()) == ECuarto::Fondo) return;
		D->Abrir(false, this, true);
		D->Trabar(TrabaFondo);
	}
	TrabaFondo = FText::GetEmpty();
}

/** Nadie llegó: silencio, y a la mañana siguiente nadie menciona nada. */
void ACapturaCasa::Despertar(FCautivo C)
{
	APersonajeCasa* P = C.P.Get();
	AEstadoCasa* S = AEstadoCasa::De(this);
	if (!P || !S) return;
	S->NocheDesaparecido = S->GetNoche();
	S->Desaparecido = P->GetPlayerState() ? P->GetPlayerState()->GetPlayerName() : FString();
	S->SubirBarrio(0.3f);
	// El reloj es de todos: sólo salta al amanecer si no queda nadie jugando la noche.
	bool bSolo = true;
	for (TActorIterator<APersonajeCasa> It(GetWorld()); It; ++It)
	{
		if (*It != P && It->Postura != EPostura::Atado && !It->EstaAcostado()) bSolo = false;
	}
	Sacar(P);
	P->Levantarse();
	P->TeleportTo(FVector(-350.0, -300.0 + C.Puesto * 45.0, 92.0), FRotator(0.f, 90.f, 0.f), false, true);
	if (APlayerController* PC = Cast<APlayerController>(P->GetController())) PC->ClientSetRotation(FRotator(0.f, 90.f, 0.f));
	P->Miedo = 0.1f;
	if (bSolo) S->PonerHora(5.995f);
	Fundir(P, false, 5.f);
	DecirA(P, TEXT("Tu cama. Las sábanas son otras. Te duelen las muñecas."), 6.f);
	S->AnotarPrueba(NAME_None, TEXT("Me desperté en mi cama. No me acuerdo de haberme acostado. Tengo marcas en las muñecas."));
	if (!C.bLinterna) return;
	FTimerHandle H;
	GetWorldTimerManager().SetTimer(H, FTimerDelegate::CreateWeakLambda(this, [this, Quien = C.P]
	{
		if (Quien.IsValid()) DecirA(Quien.Get(), TEXT("Tu linterna no está."), 4.f);
	}), 9.f, false);
}

/* ---- otro jugador desata ---- */

FText ACapturaCasa::TextoUsar_Implementation(const APersonajeCasa* Quien) const
{
	return PuedeUsar_Implementation(Quien) ? NSLOCTEXT("MiCasa", "Desatar", "Desatar") : FText::GetEmpty();
}

bool ACapturaCasa::PuedeUsar_Implementation(const APersonajeCasa* Quien) const
{
	return Cuantos > 0 && Quien && Quien->Postura == EPostura::DePie;
}

void ACapturaCasa::Usar_Implementation(APersonajeCasa* Quien)
{
	if (Rescatista.IsValid()) return;
	APersonajeCasa* Mejor = nullptr;
	double Menor = FMath::Square(static_cast<double>(CercaDesatar));
	for (const FCautivo& C : Cautivos)
	{
		if (C.Momento != EMomento::Atado || !C.P.IsValid()) continue;
		const double D = FVector::DistSquared2D(C.P->GetActorLocation(), Quien->GetActorLocation());
		if (D < Menor) { Menor = D; Mejor = C.P.Get(); }
	}
	if (!Mejor) { DecirA(Quien, TEXT("Acercate más."), 2.f); return; }
	Rescatista = Quien;
	Rescatado = Mejor;
	RelojRescate = 0.f;
	DecirA(Quien, TEXT("Desatando… no te muevas"), SegundosDesatar);
}

void ACapturaCasa::TickRescate(float Dt)
{
	if (!Rescatista.IsValid()) return;
	APersonajeCasa* Quien = Rescatista.Get();
	APersonajeCasa* A = Rescatado.Get();
	const FCautivo* C = A ? Cautivo(A) : nullptr;
	if (!C || C->Momento != EMomento::Atado || Quien->Postura != EPostura::DePie
		|| FVector::DistSquared2D(A->GetActorLocation(), Quien->GetActorLocation()) > FMath::Square(static_cast<double>(CercaDesatar)))
	{
		Rescatista = nullptr;
		return;
	}
	if ((RelojRescate += Dt) < SegundosDesatar) return;
	Rescatista = nullptr;
	Soltar(A, TEXT("Te sacaron de ahí. No hablen."));
	DecirA(Quien, TEXT("Listo. Vámonos."), 2.f);
}
