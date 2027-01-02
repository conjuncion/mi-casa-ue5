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
				TEXT("—Está bien. Llevátelo."), TEXT("celular"), FVector(-1235.0, 72.0, 6.0)},
			{TEXT("Osvaldo"), TEXT("Don Osvaldo"), {TEXT("SensorDeMovimiento"), TEXT("AireComprimido")}, {TEXT("Soga"), TEXT("LataVacia"), TEXT("CintaAdhesiva"), TEXT("Ladrillo")},
				{TEXT("—Cuarenta años en la cuadra llevo."), TEXT("—Ese muchacho Ernesto es muy correcto. Muy correcto.")},
				{TEXT("—A las diez ya estaba acostado, como todos."), TEXT("—Vos no estuviste anoche en la vereda, ¿no?")},
				TEXT("—…"), TEXT("zapato"), FVector(-1110.0, 35.0, 6.0)},
			{TEXT("Lucas"), TEXT("Lucas"), {TEXT("Handy"), TEXT("Handy")}, {TEXT("Pelota"), TEXT("Desodorante"), TEXT("AerosolDePintura"), TEXT("Mochila")},
				{TEXT("—¡Hola! ¿Vos sos el que alquila la pieza?"), TEXT("—El anterior también era simpático.")},
				{TEXT("—Tenía los auriculares puestos."), TEXT("—Mejor no preguntes esas cosas acá afuera.")},
				TEXT("—No me hables más."), TEXT("celular"), FVector(-1235.0, 85.0, 6.0)}};
		const FFicha* F = Todas.FindByPredicate([Clave](const FFicha& Q) { return Clave == FName(Q.Clave); });
		return F ? *F : Todas[0];
	}

	const TCHAR* AlAzar(const TArray<const TCHAR*>& L) { return L[FMath::RandRange(0, L.Num() - 1)]; }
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
}

void AVecinoCasa::BeginPlay()
{
	Super::BeginPlay();
	YawBase = static_cast<float>(GetActorRotation().Yaw);
	Gesto = FMath::FRandRange(2.f, 8.f);
	static const TCHAR* Juego[][2] = {{TEXT("quieto"), TEXT("idle_breathe_01")}, {TEXT("mirar"), TEXT("idle_look_around_01")}, {TEXT("hablar"), TEXT("gestic_talk_neutral_01")}};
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
	if (AEstadoCasa* S = AEstadoCasa::De(this)) S->AlAmanecer.AddUObject(this, &AVecinoCasa::AlAmanecer);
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
	const TObjectPtr<UAnimSequence>* S = Animaciones.Find(bHabla ? FName(TEXT("hablar")) : GestoActual);
	if (!S) S = Animaciones.Find(TEXT("quieto"));
	return S ? S->Get() : nullptr;
}

void AVecinoCasa::Tick(float Dt)
{
	Super::Tick(Dt);
	const AEstadoCasa* S = AEstadoCasa::De(this);
	if (!S) return;

	if (HasAuthority())
	{
		const bool bNoche = S->EsNoche();
		if (Vela > 0.f && bNoche) Vela -= Dt;
		const bool bQuiere = !bAusente && (!bNoche || Vela > 0.f);
		if (bQuiere != bAfuera) { bAfuera = bQuiere; OnRep_Afuera(); }
		Hablando = FMath::Max(0.f, Hablando - Dt);
		bHabla = Hablando > 0.f;

		// Con mala fama, de noche y cerca de su puerta: sale, ilumina y avisa. No dice una palabra.
		bool bVe = false;
		if (bNoche && !bAusente && Fama < -0.15f)
		{
			APersonajeCasa* Cerca = nullptr;
			double Menor = FMath::Square(1100.0);
			for (TActorIterator<APersonajeCasa> It(GetWorld()); It; ++It)
			{
				const double D = FVector::DistSquared2D(It->GetActorLocation(), GetActorLocation());
				if (D < Menor && Casa::Cuarto(It->GetActorLocation()) == ECuarto::Calle && !It->EstaEscondido()) { Menor = D; Cerca = *It; }
			}
			if (Cerca)
			{
				Sospecha = FMath::Min(4.f, Sospecha + Dt);
				bVe = Sospecha > 2.2f;
				Apuntado = Cerca;
				if (bVe)
				{
					ApuntaA = Cerca->GetActorLocation();
					if (NocheAviso != S->GetNoche())
					{
						NocheAviso = S->GetNoche();
						Vela = 14.f;
						Cerca->Curar(0.f, -0.3f);
						if (ACabezaErnesto* C = ACabezaErnesto::De(this)) C->Avisar();
						if (AEstadoCasa* E = AEstadoCasa::De(this)) E->AnotarPrueba(NAME_None, Nombre() + TEXT(" me iluminó con el reflector y señaló para la casa. No dijo una palabra."));
					}
				}
			}
			else Sospecha = FMath::Max(0.f, Sospecha - Dt);
		}
		bIlumina = bVe && Vela > 0.f;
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

	// Mira al que tenga cerca; cada máquina lo resuelve sola porque es sólo para ver.
	const APersonajeCasa* Mira = nullptr;
	double Menor = FMath::Square(bIlumina ? 1200.0 : 420.0);
	for (TActorIterator<APersonajeCasa> It(GetWorld()); It; ++It)
	{
		const double D = FVector::DistSquared(It->GetActorLocation(), GetActorLocation());
		if (D < Menor) { Menor = D; Mira = *It; }
	}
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
	MiradaYaw = FMath::FInterpTo(MiradaYaw, MetaYaw, Dt, 3.5f);
	MiradaPitch = FMath::FInterpTo(MiradaPitch, MetaPitch, Dt, 3.5f);
	if ((Gesto -= Dt) < 0.f)
	{
		Gesto = FMath::FRandRange(4.f, 10.f);
		GestoActual = !Mira && FMath::FRand() < 0.4f ? TEXT("mirar") : TEXT("quieto");
	}
}

/* ---- trato ---- */

void AVecinoCasa::Usar_Implementation(APersonajeCasa* P)
{
	AEstadoCasa* S = AEstadoCasa::De(this);
	if (!S || P->EnDialogo()) return;
	if (S->EsNoche()) { S->Decir(TEXT(""), TEXT("No contesta. Te sigue mirando."), 3.f); return; }

	const FFicha& F = Ficha(Quien);
	const AVecinoCasa* Falta = nullptr;
	for (TActorIterator<AVecinoCasa> It(GetWorld()); It; ++It)
	{
		if (It->bAusente) Falta = *It;
	}
	FString Frase;
	if (bResentido) Frase = F.Miedo;
	else if (Falta && FMath::FRand() < 0.4f) Frase = FString::Printf(TEXT("—¿%s? Se fue de viaje. Avisó, creo."), *Falta->Nombre());
	else if (Fama < -0.2f) Frase = TEXT("—Estoy apurado.");
	else Frase = AlAzar(F.Hola);
	Charlar(P, Frase);
}

FString AVecinoCasa::Entregar(APersonajeCasa* P)
{
	if (Tiene.Num() == 0) return FString();
	const FName T = Tiene[0];
	Tiene.RemoveAt(0);
	AObjetoCasa* O = AObjetoCasa::Crear(GetWorld(), T, P->GetActorLocation() + P->GetActorForwardVector() * 45.0);
	if (!O) return FString();
	O->Tags.AddUnique(TEXT("Guardar"));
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
	D.Que = Frase;
	const AObjetoCasa* Llevo = P->Inventario->EnMano();
	const bool bHay = Tiene.Num() > 0;
	const FString Da = bHay ? Catalogo::Buscar(Tiene[0]).Nombre.ToString().ToLower() : FString();
	auto Poner = [&](EQue Q, const FString& T) { Que.Add(Q); D.Opciones.Emplace(T); };
	if (bHay && Llevo) Poner(EQue::Cambiar, FString::Printf(TEXT("Ofrecerle %s por %s"), *Llevo->NombreCorto(), *Da));
	if (Deuda >= 0 && Llevo) Poner(EQue::Devolver, FString::Printf(TEXT("Devolverle el favor con %s"), *Llevo->NombreCorto()));
	if (bHay && Deuda < 0 && !bResentido) Poner(EQue::Fiado, FString::Printf(TEXT("Pedir fiado: %s"), *Da));
	if (bHay && !bResentido) Poner(EQue::Apretar, FString::Printf(TEXT("Apretarlo para que te dé %s"), *Da));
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
			if (bResentido && !bGusta) { Charlar(Yo, TEXT("Niega con la cabeza. No levanta la vista.")); return; }
			if (!bGusta && Fama <= 0.25f) { Charlar(Yo, TEXT("—No, eso no me sirve. Traeme otra cosa y vemos.")); return; }
			Quedarse();
			Subir(bGusta ? 0.25f : 0.08f);
			const FString Dio = Entregar(Yo);
			Charlar(Yo, FString::Printf(TEXT("%s (%s)"), bResentido ? TEXT("Lo deja en el escalón.") : TEXT("—Trato hecho."), *Dio));
			return;
		}
		case EQue::Devolver:
			if (!Doy) return;
			Quedarse();
			Deuda = -1;
			Subir(0.3f);
			Charlar(Yo, TEXT("—No hacía falta. Pero gracias."));
			return;
		case EQue::Fiado:
		{
			if (Fama < 0.3f) { Charlar(Yo, TEXT("—Todavía no te conozco tanto.")); return; }
			const FString Dio = Entregar(Yo);
			Deuda = S->GetNoche();
			Subir(-0.05f);
			Charlar(Yo, FString::Printf(TEXT("—Llevalo. Después arreglamos. (%s)"), *Dio));
			return;
		}
		case EQue::Apretar:
		{
			const FString Dio = Entregar(Yo);
			bResentido = true;
			Subir(-0.65f);
			S->AnotarPrueba(NAME_None, FString::Printf(TEXT("Le saqué %s a %s de mala manera. No protestó."), *Dio, *Nombre()));
			Charlar(Yo, FString::Printf(TEXT("Te lo pone en la mano sin discutir. Baja la mirada. (%s)"), *Dio));
			return;
		}
		case EQue::Anoche:
			if (S->GetNoche() == 0) { Charlar(Yo, TEXT("—¿Anoche? Una noche tranquila, como todas.")); return; }
			if (Fama > 0.55f && !bConto)
			{
				bConto = true;
				S->AnotarPrueba(TEXT("testigo"), Nombre() + TEXT(" dijo en voz baja: “No sos el primero que alquila esa pieza”."));
				Charlar(Yo, TEXT("Mira para los dos lados. —No sos el primero que alquila esa pieza."));
				return;
			}
			Charlar(Yo, bResentido ? TEXT("—No escuché nada.") : AlAzar(F.Anoche));
			return;
		}
	});
}

void AVecinoCasa::Golpearon(APersonajeCasa*)
{
	FTimerHandle T;
	GetWorldTimerManager().SetTimer(T, FTimerDelegate::CreateWeakLambda(this, [this]
	{
		AEstadoCasa* S = AEstadoCasa::De(this);
		if (!S) return;
		if (bAusente)
		{
			S->Decir(TEXT(""), TEXT("Nadie contesta. Adentro suena un teléfono que nadie atiende."), 4.f);
			if (!bSinContestar) S->AnotarPrueba(NAME_None, Nombre() + TEXT(" no abre. La persiana está igual que ayer."));
			bSinContestar = true;
		}
		else if (S->EsNoche()) S->Decir(TEXT(""), TEXT("La luz de adentro se apaga."), 3.f);
		else S->Decir(Nombre(), TEXT("—Acá estoy, acá."), 2.f);
	}), 1.5f, false);
}

void AVecinoCasa::AlAmanecer(int32 Noche)
{
	if (Deuda >= 0 && Noche - Deuda >= 2)
	{
		Deuda = -1;
		Subir(-0.35f);
	}
	static const TCHAR* Repone[] = {TEXT("Pilas"), TEXT("Pilas"), TEXT("Cable"), TEXT("LamparaNueva")};
	if (Tiene.Num() == 0 && !bAusente) Tiene.Add(Repone[FMath::RandRange(0, 3)]);
	Vela = 0.f;

	// Uno solo decide por todos quién falta: el que peor te ve. Nadie lo anuncia.
	TActorIterator<AVecinoCasa> Primero(GetWorld());
	if (!Primero || *Primero != this) return;
	int32 Faltan = 0;
	AVecinoCasa* Peor = nullptr;
	for (TActorIterator<AVecinoCasa> It(GetWorld()); It; ++It)
	{
		if (It->bAusente) ++Faltan;
		else if (!Peor || It->Fama < Peor->Fama) Peor = *It;
	}
	if (Peor && ((Noche >= 2 && Faltan < 1) || (Noche >= 4 && Faltan < 2))) Peor->Ausentar();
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

FText APruebaCasa::TextoUsar_Implementation(const APersonajeCasa*) const { return FText::Format(INVTEXT("Mirar: {0}"), FText::FromString(Cosa)); }

void APruebaCasa::Usar_Implementation(APersonajeCasa*)
{
	AEstadoCasa* S = AEstadoCasa::De(this);
	if (!S) return;
	S->Decir(TEXT(""), FString::Printf(TEXT("Esto es de %s."), *De), 4.f);
	S->AnotarPrueba(Clave, FString::Printf(TEXT("En el cuarto del fondo encontré algo de %s: %s. Dicen que se fue de viaje."), *De, *Cosa));
}
