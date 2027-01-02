#include "Ernesto/VecinoCasa.h"

#include "Animation/AnimSequence.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerState.h"
#include "Ernesto/CabezaErnesto.h"
#include "Ernesto/Ernesto.h"
#include "Net/UnrealNetwork.h"
#include "Nucleo/EstadoCasa.h"
#include "Nucleo/PersonajeCasa.h"
#include "Objetos/CatalogoObjetos.h"
#include "Objetos/InventarioCasa.h"
#include "Objetos/ObjetoCasa.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	struct FFicha
	{
		const TCHAR* Clave;
		const TCHAR* Nombre;
		TArray<FName> Da, Quiere;
		TArray<const TCHAR*> Hola, Anoche;
		const TCHAR* Miedo;
		const TCHAR* Cosa;
		FVector Donde;
	};

	const FFicha& Ficha(FName Clave)
	{
		static const TArray<FFicha> Todas = {
			{TEXT("Mario"), TEXT("Mario"), {TEXT("Pilas"), TEXT("Pilas")}, {TEXT("Olla"), TEXT("Cacerola"), TEXT("Vela"), TEXT("Maceta")},
				{TEXT("—Buen día, pibe. ¿Comiste?"), TEXT("—Pasá por la sombra, que hoy quema.")},
				{TEXT("—Yo me acuesto temprano, no escuché nada."), TEXT("—¿Ruidos? Estás muy perseguido últimamente.")},
				TEXT("—No me pidas eso de nuevo."), TEXT("anteojos"), FVector(-1135.0, 293.0, 60.0)},
			{TEXT("Ruben"), TEXT("Rubén"), {TEXT("Cable"), TEXT("LamparaNueva")}, {TEXT("Clavo"), TEXT("Destornillador"), TEXT("Barreta"), TEXT("Plomada")},
				{TEXT("—¿Qué hacés, pibe? ¿Arreglando algo?"), TEXT("—La instalación de esa casa es vieja. Muy vieja.")},
				{TEXT("—Dormí como un tronco."), TEXT("—Habrá sido el viento en la chapa.")},
				TEXT("—Tomá. Andate."), TEXT("llavero"), FVector(-1155.0, 150.0, 6.0)},
			{TEXT("Sergio"), TEXT("Sergio"), {TEXT("Grabadora")}, {TEXT("Leche"), TEXT("Almohada"), TEXT("Almohadon"), TEXT("Vaso")},
				{TEXT("—Recién salgo de la guardia."), TEXT("—Tenés ojeras. ¿Estás durmiendo?")},
				{TEXT("—Anoche trabajé, no estaba."), TEXT("—Yo que vos no me haría la cabeza.")},
				TEXT("—Está bien. Llevátelo."), TEXT("encendedor"), FVector(-1235.0, 72.0, 6.0)},
			{TEXT("Osvaldo"), TEXT("Don Osvaldo"), {TEXT("SensorDeMovimiento"), TEXT("AireComprimido")}, {TEXT("Soga"), TEXT("LataVacia"), TEXT("CintaAdhesiva"), TEXT("Ladrillo")},
				{TEXT("—Cuarenta años en la cuadra llevo."), TEXT("—Ese muchacho Ernesto es muy correcto. Muy correcto.")},
				{TEXT("—A las diez ya estaba acostado, como todos."), TEXT("—Vos no estuviste anoche en la vereda, ¿no?")},
				TEXT("—…"), TEXT("reloj"), FVector(-1110.0, 35.0, 6.0)},
			{TEXT("Lucas"), TEXT("Lucas"), {TEXT("Handy"), TEXT("Handy")}, {TEXT("Pelota"), TEXT("Desodorante"), TEXT("AerosolDePintura"), TEXT("Mochila")},
				{TEXT("—¡Hola! ¿Vos sos el que alquila la pieza?"), TEXT("—El anterior también era simpático.")},
				{TEXT("—Tenía los auriculares puestos."), TEXT("—Mejor no preguntes esas cosas acá afuera.")},
				TEXT("—No me hables más."), TEXT("celular"), FVector(-1235.0, 85.0, 6.0)}};
		const FFicha* F = Todas.FindByPredicate([Clave](const FFicha& Q) { return Clave == FName(Q.Clave); });
		return F ? *F : Todas[0];
	}

	const TCHAR* AlAzar(const TArray<const TCHAR*>& L) { return L[FMath::RandRange(0, L.Num() - 1)]; }

	/** La herramienta que sólo te da quien te quiere. */
	FName ItemClave(FName Q)
	{
		if (Q == TEXT("Ruben")) return TEXT("Pinza");
		if (Q == TEXT("Osvaldo")) return TEXT("CintaAdhesiva");
		return TEXT("Pilas");
	}

	bool LlevaAlgoRaro(const APersonajeCasa* P)
	{
		const AObjetoCasa* O = P->Inventario->EnMano();
		return O && (O->Tags.Contains(TEXT("Apretado")) || O->Tipo == TEXT("Barreta") || O->Tipo == TEXT("Cuchillo"));
	}
}

AVecinoCasa::AVecinoCasa()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	SetNetUpdateFrequency(10.f);

	Cuerpo = CreateDefaultSubobject<UCapsuleComponent>(TEXT("Cuerpo"));
	SetRootComponent(Cuerpo);
	Cuerpo->InitCapsuleSize(26.f, 90.f);
	Cuerpo->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	Cuerpo->SetCanEverAffectNavigation(false);

	Malla = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Malla"));
	Malla->SetupAttachment(Cuerpo);
	Malla->SetRelativeLocation(FVector(0.f, 0.f, -90.f));
	Malla->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
	Malla->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Malla->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
	Malla->SetAnimInstanceClass(UAnimErnesto::StaticClass());

	Reflector = CreateDefaultSubobject<USpotLightComponent>(TEXT("Reflector"));
	Reflector->SetupAttachment(Cuerpo);
	Reflector->SetRelativeLocation(FVector(20.f, 0.f, 190.f));
	Reflector->SetIntensityUnits(ELightUnits::Lumens);
	Reflector->SetIntensity(0.f);
	Reflector->SetOuterConeAngle(26.f);
	Reflector->SetInnerConeAngle(14.f);
	Reflector->SetAttenuationRadius(1900.f);
	Reflector->SetLightColor(FLinearColor(0.9f, 0.92f, 1.f));
	Reflector->SetVisibility(false);
}

void AVecinoCasa::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AVecinoCasa, bAusente);
	DOREPLIFETIME(AVecinoCasa, bAfuera);
	DOREPLIFETIME(AVecinoCasa, bIlumina);
	DOREPLIFETIME(AVecinoCasa, ApuntaA);
	DOREPLIFETIME(AVecinoCasa, bHabla);
	DOREPLIFETIME(AVecinoCasa, MiraA);
	DOREPLIFETIME(AVecinoCasa, bFijo);
	DOREPLIFETIME(AVecinoCasa, bCamina);
}

void AVecinoCasa::BeginPlay()
{
	Super::BeginPlay();
	YawBase = static_cast<float>(GetActorRotation().Yaw);
	Gesto = FMath::FRandRange(2.f, 8.f);
	Puesto = GetActorLocation();
	SetReplicateMovement(true);
	static const TCHAR* Juego[][2] = {{TEXT("quieto"), TEXT("idle_breathe_01")}, {TEXT("mirar"), TEXT("idle_look_around_01")}, {TEXT("hablar"), TEXT("gestic_talk_neutral_01")},
		{TEXT("telefono"), TEXT("cell_phone_listen_01")}, {TEXT("diario"), TEXT("newspaper_hand_idle")}, {TEXT("caminar"), TEXT("walk_slow_01")}};
	for (const auto& J : Juego)
	{
		const FString Ruta = FString::Printf(TEXT("/Game/ThirdParty/Rocketbox/Ernesto/AS_%s.AS_%s"), J[1], J[1]);
		if (UAnimSequence* S = LoadObject<UAnimSequence>(nullptr, *Ruta)) Animaciones.Add(J[0], S);
	}
	Malla->SetAnimationMode(EAnimationMode::AnimationBlueprint);
	Malla->SetAnimInstanceClass(UAnimErnesto::StaticClass());

	if (!HasAuthority()) return;
	if (!bPreparado)
	{
		bPreparado = true;
		Tiene = Ficha(Quien).Da;
	}
	// El estado se crea antes que los actores del mapa.
	if (AEstadoCasa* S = AEstadoCasa::De(this))
	{
		S->AlAmanecer.AddUObject(this, &AVecinoCasa::AlAmanecer);
		S->AlToque.AddUObject(this, &AVecinoCasa::AlToque);
	}
}

FString AVecinoCasa::Nombre() const { return Ficha(Quien).Nombre; }

FText AVecinoCasa::TextoUsar_Implementation(const APersonajeCasa*) const
{
	return bAfuera ? FText::Format(INVTEXT("Hablar con {0}"), FText::FromString(Nombre())) : FText::GetEmpty();
}

void AVecinoCasa::OnRep_Afuera()
{
	SetActorHiddenInGame(!bAfuera);
	SetActorEnableCollision(bAfuera);
}

UAnimSequence* AVecinoCasa::AnimacionDeAhora() const
{
	const TObjectPtr<UAnimSequence>* S = Animaciones.Find(bCamina ? FName(TEXT("caminar")) : bHabla ? FName(TEXT("hablar")) : GestoActual);
	if (!S) S = Animaciones.Find(TEXT("quieto"));
	return S ? S->Get() : nullptr;
}

ETrato AVecinoCasa::Escalon(float F)
{
	return F >= 40.f ? ETrato::Cercano : F >= -15.f ? ETrato::Neutro : F >= -60.f ? ETrato::Desconfiado : ETrato::Roto;
}

FString AVecinoCasa::Quienes(const APersonajeCasa* P)
{
	const APlayerState* Ps = P ? P->GetPlayerState() : nullptr;
	// Solo: una clave fija, porque el nombre puede cambiar de una partida a otra.
	if (!Ps || P->GetNetMode() == NM_Standalone) return TEXT("inquilino");
	// Dos con el mismo nombre no comparten la fama.
	for (TActorIterator<APlayerState> It(P->GetWorld()); It; ++It)
	{
		if (*It != Ps && It->GetPlayerName() == Ps->GetPlayerName()) return FString::Printf(TEXT("%s#%d"), *Ps->GetPlayerName(), Ps->GetPlayerId());
	}
	return Ps->GetPlayerName();
}

FTratoVecino& AVecinoCasa::De(const APersonajeCasa* P) { return Tratos.FindOrAdd(Quienes(P)); }

void AVecinoCasa::Subir(const APersonajeCasa* P, float Cuanto)
{
	FTratoVecino& T = De(P);
	// La confianza sube de a poco: hay un tope por día. Bajar no tiene tope.
	if (Cuanto > 0.f)
	{
		Cuanto = FMath::Min(Cuanto, 18.f - T.SubioHoy);
		if (Cuanto <= 0.f) return;
		T.SubioHoy += Cuanto;
	}
	T.Fama = FMath::Clamp(T.Fama + Cuanto, -100.f, 100.f);
}

void AVecinoCasa::Meterse(float Segundos)
{
	Adentro = FMath::Max(Adentro, Segundos);
	Hablando = 0.f;
	APersonajeCasa* P = HablaCon.Get();
	if (P && FVector::DistSquared2D(P->GetActorLocation(), GetActorLocation()) < FMath::Square(330.0)) P->CerrarDialogo();
	HablaCon.Reset();
}

bool AVecinoCasa::Cansar(const APersonajeCasa* P, float Cuanto)
{
	Charlas += Cuanto;
	if (Charlas <= 4.f) return false;
	Charlas = 0.f;
	Subir(P, -8.f);
	Meterse(40.f);
	return true;
}

void AVecinoCasa::Noche_(float Dt, AEstadoCasa* S)
{
	APersonajeCasa* Amigo = nullptr;
	APersonajeCasa* Malo = nullptr;
	APersonajeCasa* Escondido = nullptr;
	double DA = FMath::Square(900.0), DM = FMath::Square(1100.0);
	for (TActorIterator<APersonajeCasa> It(GetWorld()); It; ++It)
	{
		if (It->LugarOcupado == this) { Escondido = *It; continue; }
		if (Cast<AVecinoCasa>(It->LugarOcupado)) continue; // Lo tiene otro vecino.
		if (Casa::Cuarto(It->GetActorLocation()) != ECuarto::Calle) continue;
		const double D = FVector::DistSquared2D(It->GetActorLocation(), GetActorLocation());
		const ETrato E = Escalon(De(*It).Fama);
		if (E == ETrato::Cercano && D < DA) { DA = D; Amigo = *It; }
		// Al escondido sólo lo entrega el que está roto; el desconfiado se hace el que no lo vio.
		else if (E <= ETrato::Desconfiado && (E == ETrato::Roto || !It->EstaEscondido()) && D < DM) { DM = D; Malo = *It; }
	}

	// El que te quiere se queda en la puerta mientras estés cerca o escondido.
	if (Amigo || Escondido) Vela = FMath::Max(Vela, 3.f);

	const AErnesto* Casero = AErnesto::De(this);
	const double DE = Casero ? FVector::Dist2D(Casero->GetActorLocation(), GetActorLocation()) : 1.e9;
	ACabezaErnesto* Cabeza = ACabezaErnesto::De(this);
	if (Distrae <= 0.f && Escondido && DE < 900.0 && Cabeza && !Cabeza->EstaGuiando() && S->NivelErnesto != ENivelErnesto::TeVio && NocheDistrae != S->GetNoche())
	{
		NocheDistrae = S->GetNoche();
		Distrae = 9.f;
		Hablando = 8.f;
		Cabeza->IrAJugar(GetActorLocation() + GetActorForwardVector() * 130.0, GetActorLocation());
	}

	bool bVe = false;
	if (Malo && !Escondido)
	{
		Sospecha = FMath::Min(4.f, Sospecha + Dt);
		bVe = Sospecha > 2.2f;
		if (bVe)
		{
			Vela = FMath::Max(Vela, 10.f);
			ApuntaA = Malo->GetActorLocation();
			if (NocheAviso != S->GetNoche())
			{
				NocheAviso = S->GetNoche();
				Malo->Curar(0.f, -0.3f);
				S->AnotarPrueba(NAME_None, Nombre() + TEXT(" prendió el reflector y me quedó mirando. No dijo una palabra."));
				if (Escalon(De(Malo).Fama) == ETrato::Roto && Cabeza) Cabeza->Avisar();
			}
			// Roto: si el casero anda por la esquina, golpea la persiana donde estás.
			if (Escalon(De(Malo).Fama) == ETrato::Roto && DE < 1800.0 && NocheSenal != S->GetNoche())
			{
				NocheSenal = S->GetNoche();
				S->Ruido(Malo->GetActorLocation(), 0.9f, Malo);
			}
		}
	}
	else Sospecha = FMath::Max(0.f, Sospecha - Dt);
	bIlumina = bVe;
}

void AVecinoCasa::Mirada_(float Dt, AEstadoCasa* S)
{
	APersonajeCasa* Cerca = nullptr;
	APersonajeCasa* Marcado = nullptr;
	double DC = FMath::Square(450.0), DM = FMath::Square(800.0);
	int32 Encima = 0;
	APersonajeCasa* Luz = nullptr;
	const FVector Cabeza = GetActorLocation() + FVector(0.0, 0.0, 65.0);
	for (TActorIterator<APersonajeCasa> It(GetWorld()); It; ++It)
	{
		const double D = FVector::DistSquared2D(It->GetActorLocation(), GetActorLocation());
		if (It->EstaEscondido()) continue;
		if (D < FMath::Square(260.0)) ++Encima;
		if (D < DC) { DC = D; Cerca = *It; }
		if (D < DM && (Escalon(De(*It).Fama) <= ETrato::Desconfiado || LlevaAlgoRaro(*It))) { DM = D; Marcado = *It; }
		if (D < FMath::Square(450.0) && It->LinternaPrendida() && (It->GetBaseAimRotation().Vector() | (Cabeza - It->Ojos()).GetSafeNormal()) > 0.96) Luz = *It;
		if (D < FMath::Square(700.0) && LlevaAlgoRaro(*It)) De(*It).DeHoy.AddUnique(TEXT("lleva_algo_de_la_casa"));
	}

	if (!S->EsNoche() && Adentro <= 0.f)
	{
		// Patota: corta, sostiene la mirada dos segundos y se encierra hasta mañana.
		if (Encima >= 3 && NochePatota != S->GetNoche())
		{
			NochePatota = S->GetNoche();
			for (TActorIterator<APersonajeCasa> It(GetWorld()); It; ++It)
			{
				if (FVector::DistSquared2D(It->GetActorLocation(), GetActorLocation()) < FMath::Square(260.0))
				{
					Subir(*It, -15.f);
					De(*It).DeHoy.AddUnique(TEXT("hizo_patota"));
					It->CerrarDialogo();
				}
			}
			CierraEn = 2.f;
			Hablando = 0.f;
		}
		// La linterna a la cara.
		Linternazo = Luz ? Linternazo + Dt : 0.f;
		if (Linternazo > 1.2f)
		{
			Linternazo = 0.f;
			Subir(Luz, -12.f);
			Meterse(45.f);
		}
	}

	// Habla amable con uno, pero la cabeza queda clavada en el otro.
	APersonajeCasa* Nuevo = Marcado ? Marcado : Cerca;
	if (Nuevo)
	{
		MiraA = Nuevo;
		// Con el barrio alborotado miran fijo a cualquiera.
		bFijo = Marcado != nullptr || CierraEn > 0.f || S->BarrioAtento();
		if (bFijo) Sostiene = FMath::Max(Sostiene, 3.5f);
	}
	else if (Sostiene <= 0.f) { MiraA = nullptr; bFijo = false; }
	Sostiene = FMath::Max(0.f, Sostiene - Dt);
}

void AVecinoCasa::Tick(float Dt)
{
	Super::Tick(Dt);
	AEstadoCasa* S = AEstadoCasa::De(this);
	if (!S) return;

	if (HasAuthority())
	{
		const bool bNoche = S->EsNoche();
		if (Vela > 0.f && bNoche) Vela -= Dt;
		Adentro = FMath::Max(0.f, Adentro - Dt);
		Charlas = FMath::Max(0.f, Charlas - Dt * 0.25f);
		Hablando = FMath::Max(0.f, Hablando - Dt);
		bHabla = Hablando > 0.f;

		if (!bAusente && bNoche) Noche_(Dt, S); else bIlumina = false;
		if (!bAusente) Mirada_(Dt, S);

		// La patota: sostiene la mirada dos segundos y recién ahí cierra, hasta mañana.
		if (CierraEn > 0.f && (CierraEn -= Dt) <= 0.f) Adentro = 99999.f;
		// Va acá y no en la noche: si amanece en el medio, Ernesto igual tiene que quedar suelto.
		if (Distrae > 0.f && (Distrae -= Dt) <= 0.f)
		{
			if (ACabezaErnesto* C = ACabezaErnesto::De(this)) C->TerminarGuia();
		}

		// La rareza de la madrugada: parado en la esquina, y al otro día jura que no salió.
		Esquina = FMath::Max(0.f, Esquina - Dt);
		const bool bQuiere = !bAusente && (Esquina > 0.f || ((!bNoche || Vela > 0.f) && (Adentro <= 0.f || bNoche)));
		if (bQuiere != bAfuera) { bAfuera = bQuiere; OnRep_Afuera(); }

		// El que te quiere sale a la vereda.
		const bool bSale = !bNoche && !S->BarrioAtento() && MiraA && Escalon(De(MiraA).Fama) == ETrato::Cercano;
		if (Esquina <= 0.f)
		{
			const FVector Meta = Puesto + (bSale ? GetActorForwardVector() * 60.0 : FVector::ZeroVector);
			bCamina = false;
			if (!GetActorLocation().Equals(Meta, 1.0))
			{
				// Si no se lo ve, o viene de la esquina, no va patinando: ya está en su lugar.
				const bool bSalto = !bAfuera || FVector::DistSquared2D(GetActorLocation(), Meta) > FMath::Square(100.0);
				bCamina = !bSalto;
				SetActorLocation(bSalto ? Meta : FMath::VInterpConstantTo(GetActorLocation(), Meta, Dt, 60.f));
			}
		}

		// Uno solo lleva la cuenta del amontonamiento en la vereda.
		TActorIterator<AVecinoCasa> Primero(GetWorld());
		if (!bNoche && Primero && *Primero == this)
		{
			int32 EnCalle = 0;
			for (TActorIterator<APersonajeCasa> It(GetWorld()); It; ++It) EnCalle += Casa::Cuarto(It->GetActorLocation()) == ECuarto::Calle ? 1 : 0;
			if (EnCalle >= 4) S->SubirBarrio(Dt * 0.01f);
		}
	}

	if (GetNetMode() == NM_DedicatedServer) return;
	const float Luz = FMath::FInterpTo(Reflector->Intensity, bIlumina ? 5200.f : 0.f, Dt, bIlumina ? 14.f : 3.f);
	Reflector->SetVisibility(Luz > 5.f);
	if (Luz > 5.f)
	{
		Reflector->SetIntensity(Luz);
		if (!ApuntaA.IsZero()) Reflector->SetWorldRotation((ApuntaA - Reflector->GetComponentLocation()).Rotation());
	}
	else if (Reflector->Intensity > 0.f && !bIlumina) Reflector->SetIntensity(0.f);
	if (bIlumina && Luz <= 5.f) Reflector->SetIntensity(20.f);

	const APersonajeCasa* Mira = MiraA;
	float MetaYaw = 0.f, MetaPitch = 0.f;
	if (Mira && bAfuera)
	{
		const FRotator R = (Mira->Ojos() - (GetActorLocation() + FVector(0.0, 0.0, 65.0))).Rotation();
		const float G = static_cast<float>(FRotator::NormalizeAxis(R.Yaw - YawBase));
		if (FMath::Abs(G) < 95.f)
		{
			MetaYaw = FMath::Clamp(G, -65.f, 65.f);
			MetaPitch = FMath::Clamp(static_cast<float>(FRotator::NormalizeAxis(R.Pitch)), -25.f, 25.f);
		}
	}
	MiradaYaw = FMath::FInterpTo(MiradaYaw, MetaYaw, Dt, bFijo ? 1.2f : 3.5f);
	MiradaPitch = FMath::FInterpTo(MiradaPitch, MetaPitch, Dt, bFijo ? 1.2f : 3.5f);
	if ((Gesto -= Dt) < 0.f)
	{
		Gesto = FMath::FRandRange(4.f, 10.f);
		// Rutina común: mirar la calle, el celular, el diario.
		static const TCHAR* Rutina[] = {TEXT("quieto"), TEXT("quieto"), TEXT("mirar"), TEXT("telefono"), TEXT("diario")};
		GestoActual = Mira ? FName(TEXT("quieto")) : FName(Rutina[FMath::RandRange(0, 4)]);
	}
}

/* ---- trato ---- */

void AVecinoCasa::Usar_Implementation(APersonajeCasa* P)
{
	AEstadoCasa* S = AEstadoCasa::De(this);
	if (!S || P->EnDialogo() || bAusente || CierraEn > 0.f) return;
	if (Esquina > 0.f) { S->Decir(TEXT(""), TEXT("No contesta. No pestañea."), 3.f); return; }
	FTratoVecino& T = De(P);
	const ETrato E = Escalon(T.Fama);
	MiraA = P;
	Sostiene = 3.5f;

	if (S->EsNoche())
	{
		if (E == ETrato::Cercano)
		{
			if (T.NocheCubierto != S->GetNoche()) { T.NocheCubierto = S->GetNoche(); ++T.Cubierto; }
			Vela = FMath::Max(Vela, 20.f);
			Hablando = 2.f;
			S->Decir(Nombre(), TEXT("—Pasá. Callado."), 2.5f);
			P->Ocupar(this, EPostura::Escondido, FTransform(GetActorRotation(), GetActorLocation() - GetActorForwardVector() * 55.0));
		}
		else if (E == ETrato::Neutro) { Vela = 0.f; S->Decir(TEXT(""), TEXT("Cierra y apaga la luz."), 3.f); }
		else { bFijo = true; Sostiene = 6.f; S->Decir(TEXT(""), TEXT("Pasa la traba mirándote fijo."), 3.f); }
		return;
	}

	// Insistir sin parar también molesta.
	if (Cansar(P, 1.f)) return;
	if (E == ETrato::Roto)
	{
		S->Decir(TEXT(""), TEXT("Apenas te acercás, se da vuelta y cierra."), 3.f);
		Meterse(25.f);
		return;
	}

	const FFicha& F = Ficha(Quien);
	const AVecinoCasa* Falta = nullptr;
	for (TActorIterator<AVecinoCasa> It(GetWorld()); It; ++It)
	{
		if (It->bAusente) Falta = *It;
	}
	// Anoche se llevaron a alguien y nadie fue a buscarlo. Lo dice el primero que hable, una vez.
	const FString Yo = P->GetPlayerState() ? P->GetPlayerState()->GetPlayerName() : FString();
	const bool bCaido = !S->Desaparecido.IsEmpty() && S->NocheDesaparecido == S->GetNoche() && S->Desaparecido != Yo;
	auto Rareza = [S](float Chance) { return FMath::FRand() < Chance && S->GastarRareza(); };

	if (E == ETrato::Cercano && NocheClave != S->GetNoche())
	{
		NocheClave = S->GetNoche();
		if (!Tiene.Contains(ItemClave(Quien))) Tiene.Insert(ItemClave(Quien), 0);
	}

	FString Frase;
	if (bCaido && S->GastarRareza())
	{
		Frase = FString::Printf(TEXT("—¿Y tu amigo no vino hoy? Cómo se llamaba... ah, cierto, %s."), *S->Desaparecido);
		S->Desaparecido.Reset();
	}
	else if (bSalioAnoche) { bSalioAnoche = false; Frase = TEXT("—Yo no salí de casa en toda la semana."); }
	else if (T.Hechos.Remove(TEXT("me_amenazo")) > 0) Frase = F.Miedo;
	else if (T.Hechos.Remove(TEXT("hizo_patota")) > 0) Frase = TEXT("—Hoy de a uno, si no es molestia.");
	else if (T.Hechos.Remove(TEXT("lleva_algo_de_la_casa")) > 0) Frase = TEXT("—Linda herramienta la que paseabas. ¿Es tuya?");
	else if (Falta && FMath::FRand() < 0.4f) Frase = FString::Printf(TEXT("—¿%s? Se fue de viaje unos días."), *Falta->Nombre());
	else if (S->NocheHumo == S->GetNoche() && Rareza(0.35f)) Frase = TEXT("—Qué olor a cable quemado anoche, ¿no?");
	else if (E == ETrato::Desconfiado) Frase = Rareza(0.25f) ? TEXT("—Eso ya me lo preguntaste ayer. ¿No te acordás?") : TEXT("—Estoy apurado.");
	else if (E == ETrato::Cercano && Rareza(0.15f)) Frase = TEXT("—Si vas a tocar hielo, ponete guantes. Digo, nomás.");
	else if (S->BarrioAtento()) Frase = TEXT("—Hoy no es buen día para andar por la vereda.");
	else Frase = AlAzar(F.Hola);
	Charlar(P, Frase);
}

FString AVecinoCasa::Entregar(APersonajeCasa* P, bool bApretado)
{
	if (Tiene.Num() == 0) return FString();
	const FName T = Tiene[0];
	Tiene.RemoveAt(0);
	AObjetoCasa* O = AObjetoCasa::Crear(GetWorld(), T, P->GetActorLocation() + P->GetActorForwardVector() * 45.0);
	if (!O) return FString();
	O->Tags.AddUnique(TEXT("Guardar"));
	O->Tags.AddUnique(FName(*(FString(TEXT("Vecino_")) + Quien.ToString())));
	if (bApretado) O->Tags.AddUnique(TEXT("Apretado"));
	P->Inventario->Agarrar(O);
	return O->NombreCorto();
}

void AVecinoCasa::Charlar(APersonajeCasa* P, const FString& Frase)
{
	if (Frase.Contains(TEXT("—"))) Hablando = Frase.Len() * 0.055f;
	enum class EQue : uint8 { Cambiar, Devolver, Fiado, Apretar, Anoche };
	TArray<EQue> Que;
	FDialogoCasa D;
	D.Titulo = Nombre();
	HablaCon = P;
	const ETrato Nivel = Escalon(De(P).Fama);
	D.Que = Frase;
	const AObjetoCasa* Llevo = P->Inventario->EnMano();
	const bool bHay = Tiene.Num() > 0;
	const FString Da = bHay ? Catalogo::Buscar(Tiene[0]).Nombre.ToString().ToLower() : FString();
	auto Poner = [&](EQue Q, const FString& T) { Que.Add(Q); D.Opciones.Emplace(T); };
	if (bHay && Llevo) Poner(EQue::Cambiar, FString::Printf(TEXT("Ofrecerle %s por %s"), *Llevo->NombreCorto(), *Da));
	const int32 Deuda = De(P).Deuda;
	if (Deuda >= 0 && Llevo) Poner(EQue::Devolver, FString::Printf(TEXT("Devolverle el favor con %s"), *Llevo->NombreCorto()));
	if (bHay && Deuda < 0 && Nivel >= ETrato::Neutro) Poner(EQue::Fiado, FString::Printf(TEXT("Pedir fiado: %s"), *Da));
	if (bHay) Poner(EQue::Apretar, FString::Printf(TEXT("Apretarlo para que te dé %s"), *Da));
	Poner(EQue::Anoche, TEXT("Preguntar por anoche"));
	D.Opciones.Emplace(TEXT("Irte"));

	TWeakObjectPtr<APersonajeCasa> Debil = P;
	P->Preguntar(MoveTemp(D), this, [this, Debil, Que](int32 i)
	{
		APersonajeCasa* Yo = Debil.Get();
		AEstadoCasa* S = AEstadoCasa::De(this);
		if (!Yo || !S || !Que.IsValidIndex(i)) return;
		const FFicha& F = Ficha(Quien);
		AObjetoCasa* Doy = Yo->Inventario->EnMano();
		auto Quedarse = [&] { Yo->Inventario->Sacar(Doy); Doy->Destroy(); };
		switch (Que[i])
		{
		case EQue::Cambiar:
		{
			if (!Doy || Tiene.Num() == 0) { Charlar(Yo, TEXT("—¿Y qué me ofrecés?")); return; }
			const bool bGusta = F.Quiere.Contains(Doy->Tipo);
			const ETrato E = Escalon(De(Yo).Fama);
			if (E == ETrato::Desconfiado && Tiene[0] == TEXT("Pilas") && (S->GetNoche() + Quien.ToString().Len()) % 2 == 0) { Charlar(Yo, TEXT("—Pilas hoy no tengo.")); return; }
			if (!bGusta && E != ETrato::Cercano) { Charlar(Yo, TEXT("—No, eso no me sirve. Traeme otra cosa y vemos.")); return; }
			Quedarse();
			Subir(Yo, bGusta ? 10.f : 4.f);
			// Desconfiado pide el doble.
			if (E == ETrato::Desconfiado && !De(Yo).bAdelanto) { De(Yo).bAdelanto = true; Charlar(Yo, TEXT("—Con esto solo no alcanza.")); return; }
			De(Yo).bAdelanto = false;
			const FString Dio = Entregar(Yo);
			Charlar(Yo, FString::Printf(TEXT("—Trato hecho. (%s)"), *Dio));
			return;
		}
		case EQue::Devolver:
			if (!Doy) return;
			Quedarse();
			De(Yo).Deuda = -1;
			Subir(Yo, 15.f);
			Charlar(Yo, TEXT("—No hacía falta. Pero gracias."));
			return;
		case EQue::Fiado:
		{
			if (De(Yo).Fama < (S->BarrioAtento() ? 55.f : 30.f)) { Charlar(Yo, TEXT("—Todavía no te conozco tanto.")); return; }
			const FString Dio = Entregar(Yo);
			De(Yo).Deuda = S->GetNoche();
			Subir(Yo, -3.f);
			Charlar(Yo, FString::Printf(TEXT("—Llevalo. Después arreglamos. (%s)"), *Dio));
			return;
		}
		case EQue::Apretar:
		{
			const FString Dio = Entregar(Yo, true);
			// Resuelve hoy y condena la noche: nunca queda mejor que desconfiado.
			De(Yo).Fama = FMath::Clamp(FMath::Min(De(Yo).Fama - 50.f, -25.f), -100.f, 100.f);
			De(Yo).DeHoy.AddUnique(TEXT("me_amenazo"));
			S->AnotarPrueba(NAME_None, FString::Printf(TEXT("Le saqué %s a %s de mala manera. No protestó."), *Dio, *Nombre()));
			S->Decir(TEXT(""), FString::Printf(TEXT("Te lo pone en la mano sin discutir. Baja la mirada. (%s)"), *Dio), 4.f);
			return;
		}
		case EQue::Anoche:
			if (S->GetNoche() == 0) { Charlar(Yo, TEXT("—¿Anoche? Una noche tranquila, como todas.")); return; }
			if (De(Yo).Fama >= 40.f && !bConto)
			{
				bConto = true;
				S->AnotarPrueba(TEXT("testigo"), Nombre() + TEXT(" dijo en voz baja: “No sos el primero que alquila esa pieza”."));
				Charlar(Yo, TEXT("Mira para los dos lados. —No sos el primero que alquila esa pieza."));
				return;
			}
			Charlar(Yo, Escalon(De(Yo).Fama) <= ETrato::Desconfiado ? TEXT("—No escuché nada.") : AlAzar(F.Anoche));
			return;
		}
	});
}

void AVecinoCasa::Golpearon(APersonajeCasa* P)
{
	if (!bAusente) Cansar(P, 1.6f);
	const ETrato E = Escalon(De(P).Fama);
	FTimerHandle T;
	GetWorldTimerManager().SetTimer(T, FTimerDelegate::CreateWeakLambda(this, [this, E]
	{
		AEstadoCasa* S = AEstadoCasa::De(this);
		if (!S) return;
		if (bAusente)
		{
			S->Decir(TEXT(""), TEXT("Nadie contesta. Adentro suena un teléfono que nadie atiende."), 4.f);
			if (!bSinContestar) S->AnotarPrueba(NAME_None, Nombre() + TEXT(" no abre. La persiana está igual que ayer."));
			bSinContestar = true;
		}
		else if (S->EsNoche())
		{
			if (E == ETrato::Cercano) Vela = FMath::Max(Vela, 12.f);
			else S->Decir(TEXT(""), E == ETrato::Neutro ? TEXT("La luz de adentro se apaga.") : FMath::RandBool() ? TEXT("Del otro lado pasan la traba.") : TEXT("Nadie contesta. Abajo de la puerta se ven dos pies, quietos."), 3.f);
		}
		else if (Adentro > 0.f) S->Decir(TEXT(""), TEXT("Está adentro. No abre."), 3.f);
		else S->Decir(Nombre(), TEXT("—Acá estoy, acá."), 2.f);
	}), 1.5f, false);
}

void AVecinoCasa::AlAmanecer(int32 Noche)
{
	for (auto& T : Tratos)
	{
		FTratoVecino& V = T.Value;
		V.SubioHoy = 0.f;
		V.bAdelanto = false;
		for (const FName& H : V.DeHoy) V.Hechos.AddUnique(H);
		V.DeHoy.Reset();
		// El favor que no volvió lo paga el que lo pidió.
		if (V.Deuda >= 0 && Noche - V.Deuda >= 2) { V.Deuda = -1; V.Fama = FMath::Max(-100.f, V.Fama - 20.f); }
	}
	// El que pasó la noche escondido acá ya puede salir.
	for (TActorIterator<APersonajeCasa> It(GetWorld()); It; ++It)
	{
		if (It->LugarOcupado == this) It->Levantarse();
	}
	static const TCHAR* Repone[] = {TEXT("Pilas"), TEXT("Pilas"), TEXT("Cable"), TEXT("LamparaNueva")};
	if (Tiene.Num() == 0 && !bAusente) Tiene.Add(Repone[FMath::RandRange(0, 3)]);
	Vela = Adentro = Charlas = CierraEn = Esquina = 0.f;

	// Uno solo decide por toda la cuadra: la rareza del día y quién falta.
	TActorIterator<AVecinoCasa> Primero(GetWorld());
	if (!Primero || *Primero != this) return;
	TArray<AVecinoCasa*> Todos;
	for (TActorIterator<AVecinoCasa> It(GetWorld()); It; ++It)
	{
		if (It->bAusente) return; // Falta uno como mucho.
		Todos.Add(*It);
	}
	// Desaparece el que te cubrió de más, o el que te dio algo que quedó tirado adentro.
	AVecinoCasa* Elegido = nullptr;
	for (AVecinoCasa* V : Todos)
	{
		int32 Cubrio = 0;
		for (const auto& T : V->Tratos) Cubrio += T.Value.Cubierto;
		if (Cubrio >= 2) Elegido = V;
		const FName Marca(*(FString(TEXT("Vecino_")) + V->Quien.ToString()));
		for (TActorIterator<AObjetoCasa> O(GetWorld()); O && !Elegido && Noche >= 2; ++O)
		{
			if (O->ActorHasTag(Marca) && O->Tipo == ItemClave(V->Quien) && !O->EstaEnMano() && Casa::Cuarto(O->GetActorLocation()) != ECuarto::Calle) Elegido = V;
		}
	}
	// Caso avanzado: alguno, aunque nadie haya hecho nada.
	if (!Elegido && Noche >= 4 && Todos.Num() > 0) Elegido = Todos[FMath::RandRange(0, Todos.Num() - 1)];
	if (Elegido) Elegido->Ausentar();
}

/** Alguna noche uno queda un rato parado en la esquina, quieto. Al otro día jura que no salió. */
void AVecinoCasa::AlToque(int32 Noche)
{
	AEstadoCasa* S = AEstadoCasa::De(this);
	if (!S || bAusente || Noche < 1 || FMath::FRand() > 0.08f || !S->GastarRareza()) return;
	Esquina = 60.f;
	bSalioAnoche = true;
	// En su misma vereda y nunca en la calle: el corrimiento anterior dejaba a dos en medio del asfalto.
	FVector En(Puesto.X > 800.0 ? 1062.0 : 560.0, Puesto.Y + (Puesto.Y > 0.0 ? -260.0 : 260.0), Puesto.Z);
	FHitResult Piso;
	FCollisionQueryParams Sin(NAME_None, false, this);
	if (GetWorld()->LineTraceSingleByChannel(Piso, En + FVector(0.0, 0.0, 60.0), En - FVector(0.0, 0.0, 300.0), ECC_WorldStatic, Sin)) En.Z = Piso.ImpactPoint.Z + 91.0;
	SetActorLocation(En);
}

void AVecinoCasa::Ausentar()
{
	if (!HasAuthority() || bAusente) return;
	bAusente = true;
	const FFicha& F = Ficha(Quien);
	APruebaCasa* P = GetWorld()->SpawnActor<APruebaCasa>(F.Donde, FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f));
	if (!P) return;
	P->Cosa = F.Cosa;
	P->De = F.Nombre;
	P->Clave = FName(*(FString(TEXT("cosa")) + F.Clave));
	P->Tags.Add(TEXT("Guardar"));
	P->Vestir();
}

/* ---- puerta y cosas olvidadas ---- */

APuertaVecino::APuertaVecino()
{
	bReplicates = true;
	Caja = CreateDefaultSubobject<UBoxComponent>(TEXT("Caja"));
	SetRootComponent(Caja);
	Caja->SetBoxExtent(FVector(8.f, 50.f, 105.f));
	Caja->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Caja->SetCollisionResponseToAllChannels(ECR_Ignore);
	Caja->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	Caja->SetCanEverAffectNavigation(false);
}

void APuertaVecino::Usar_Implementation(APersonajeCasa* Quien)
{
	if (GetWorld()->GetTimeSeconds() - Ultima < 3.0) return;
	Ultima = GetWorld()->GetTimeSeconds();
	if (AEstadoCasa* S = AEstadoCasa::De(this)) S->Ruido(GetActorLocation(), 0.35f, Quien);
	for (TActorIterator<AVecinoCasa> It(GetWorld()); It; ++It)
	{
		if (It->Quien == Vecino) It->Golpearon(Quien);
	}
}

APruebaCasa::APruebaCasa()
{
	bReplicates = true;
	Malla = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Malla"));
	SetRootComponent(Malla);
	// Forma provisoria hasta tener un modelo por cosa.
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cubo(TEXT("/Engine/BasicShapes/Cube"));
	Malla->SetStaticMesh(Cubo.Object);
	Malla->SetRelativeScale3D(FVector(0.14f, 0.07f, 0.015f));
	Malla->SetMobility(EComponentMobility::Movable);
	Malla->SetCollisionResponseToAllChannels(ECR_Ignore);
	Malla->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	Malla->SetCanEverAffectNavigation(false);
}

void APruebaCasa::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(APruebaCasa, Cosa);
}

void APruebaCasa::Vestir()
{
	const FString Ruta = FString::Printf(TEXT("/Game/MiCasa/Cosas/SM_%s.SM_%s"), *Cosa, *Cosa);
	if (UStaticMesh* M = LoadObject<UStaticMesh>(nullptr, *Ruta, nullptr, LOAD_NoWarn | LOAD_Quiet))
	{
		Malla->SetStaticMesh(M);
		Malla->SetRelativeScale3D(FVector::OneVector);
	}
}

FText APruebaCasa::TextoUsar_Implementation(const APersonajeCasa*) const { return FText::Format(INVTEXT("Mirar: {0}"), FText::FromString(Cosa)); }

void APruebaCasa::Usar_Implementation(APersonajeCasa*)
{
	AEstadoCasa* S = AEstadoCasa::De(this);
	if (!S) return;
	S->Decir(TEXT(""), FString::Printf(TEXT("Esto es de %s."), *De), 4.f);
	S->AnotarPrueba(Clave, FString::Printf(TEXT("En el cuarto del fondo encontré algo de %s: %s. Dicen que se fue de viaje."), *De, *Cosa));
}
