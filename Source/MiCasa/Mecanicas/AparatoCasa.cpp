#include "Mecanicas/AparatoCasa.h"

#include "Casa/PiezaMovil.h"
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Ernesto/Ernesto.h"
#include "Materials/MaterialInterface.h"
#include "Tension/SinteCasa.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Mecanicas/Reacciones.h"
#include "Net/UnrealNetwork.h"
#include "Nucleo/EstadoCasa.h"
#include "Nucleo/PersonajeCasa.h"
#include "Objetos/CatalogoObjetos.h"
#include "Objetos/InventarioCasa.h"
#include "Objetos/ObjetoCasa.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

AAparatoCasa::AAparatoCasa()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	bReplicates = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Raiz")));
	Malla = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Malla"));
	Malla->SetupAttachment(RootComponent);
	Malla->SetMobility(EComponentMobility::Movable);
	Malla->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	Hoja = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Hoja"));
	Hoja->SetupAttachment(RootComponent);
	Hoja->SetMobility(EComponentMobility::Movable);
	Hoja->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	Interior = CreateDefaultSubobject<USceneComponent>(TEXT("Interior"));
	Interior->SetupAttachment(RootComponent);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CuboMotor(TEXT("/Engine/BasicShapes/Cube.Cube"));
	Cubo = CuboMotor.Object;
}

void AAparatoCasa::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AAparatoCasa, Propiedades);
	DOREPLIFETIME(AAparatoCasa, bPrendido);
	DOREPLIFETIME(AAparatoCasa, bAbierto);
	DOREPLIFETIME(AAparatoCasa, bAveriado);
}

void AAparatoCasa::OnConstruction(const FTransform& T)
{
	Super::OnConstruction(T);
	Vestir();
	// Al cargar una partida se llama de nuevo con los datos ya puestos.
	if (HasActorBegunPlay()) OnRep_Aparato();
}

void AAparatoCasa::BeginPlay()
{
	Super::BeginPlay();
	if (bPrendido || bAbierto) OnRep_Aparato();
}

void AAparatoCasa::Vestir()
{
	static const FName Provisorio(TEXT("Provisorio"));
	if (Malla->GetStaticMesh() && Malla->GetStaticMesh() != Cubo)
	{
		if (Tags.Remove(Provisorio) > 0) Malla->SetRelativeScale3D(FVector::OneVector);
		return;
	}
	if (Tamano.IsNearlyZero()) return;
	Malla->SetStaticMesh(Cubo);
	Malla->SetRelativeScale3D(Tamano / 100.f);
	Tags.AddUnique(Provisorio);
}

/* ---- prender, abrir, guardar ---- */

bool AAparatoCasa::HayCorriente() const
{
	const AEstadoCasa* S = AEstadoCasa::De(this);
	return !S || S->HayCorriente(Circuito);
}

void AAparatoCasa::Prender(bool b)
{
	if (!HasAuthority() || b == bPrendido || (b && (bAveriado || !HayCorriente()))) return;
	bPrendido = b;
	OnRep_Aparato();
}

void AAparatoCasa::Abrir(bool b)
{
	if (!HasAuthority() || b == bAbierto) return;
	bAbierto = b;
	OnRep_Aparato();
}

void AAparatoCasa::OnRep_Aparato()
{
	SetActorTickEnabled(true);
	AlCambiar(bPrendido, bAbierto);
}

void AAparatoCasa::Averiar(float Segundos)
{
	Prender(false);
	bAveriado = true;
	FTimerHandle H;
	GetWorldTimerManager().SetTimer(H, FTimerDelegate::CreateWeakLambda(this, [this] { bAveriado = false; }), Segundos, false);
}

void AAparatoCasa::Tick(float Dt)
{
	Super::Tick(Dt);
	const FRotator Meta = bAbierto ? GiroHoja : FRotator::ZeroRotator;
	Hoja->SetRelativeRotation(FMath::RInterpConstantTo(Hoja->GetRelativeRotation(), Meta, Dt, 260.f));
	if (HasAuthority() && bPrendido)
	{
		if (HayCorriente()) Funcionar(Dt);
		else Prender(false);
	}
	if (!bPrendido && Hoja->GetRelativeRotation().Equals(Meta, 0.1f)) SetActorTickEnabled(false);
}

TArray<AObjetoCasa*> AAparatoCasa::Adentro() const
{
	TArray<AObjetoCasa*> R;
	if (Capacidad <= 0) return R;
	TArray<AActor*> Hijos;
	GetAttachedActors(Hijos);
	for (AActor* H : Hijos)
	{
		if (AObjetoCasa* O = Cast<AObjetoCasa>(H)) R.Add(O);
	}
	return R;
}

bool AAparatoCasa::Meter(AObjetoCasa* O)
{
	const int32 Van = Adentro().Num();
	if (!O || !bAbierto || Van >= Capacidad) return false;
	const FVector Lugar(-(Van / 3) * 13.f, (Van % 3 - 1) * 13.f, O->Malla->Bounds.BoxExtent.Z);
	O->SetActorLocationAndRotation(Interior->GetComponentTransform().TransformPositionNoScale(Lugar), GetActorRotation(), false, nullptr, ETeleportType::TeleportPhysics);
	O->Anclar(Interior);
	return true;
}

AObjetoCasa* AAparatoCasa::ParaSacar(const APersonajeCasa* Quien) const
{
	if (!bAbierto || !Quien || Quien->Inventario->EnMano()) return nullptr;
	const TArray<AObjetoCasa*> Cosas = Adentro();
	return Cosas.Num() > 0 ? Cosas.Last() : nullptr;
}

FText AAparatoCasa::TextoHoja(const APersonajeCasa* Quien) const
{
	if (const AObjetoCasa* O = ParaSacar(Quien)) return FText::Format(INVTEXT("Sacar: {0}"), O->NombreVisible());
	return FText::Format(bAbierto ? INVTEXT("Cerrar {0}") : INVTEXT("Abrir {0}"), FText::FromString(Nombre.ToString().ToLower()));
}

void AAparatoCasa::UsarHoja(APersonajeCasa* Quien)
{
	if (AObjetoCasa* O = ParaSacar(Quien))
	{
		Quien->Inventario->Agarrar(O);
		return;
	}
	Abrir(!bAbierto);
	Ruido(0.1f);
}

FText AAparatoCasa::TextoUsar_Implementation(const APersonajeCasa*) const
{
	if (!bPrendido && !HayCorriente()) return FText::Format(INVTEXT("{0}: no tiene corriente"), Nombre);
	return FText::Format(bPrendido ? INVTEXT("Apagar: {0}") : INVTEXT("Prender: {0}"), Nombre);
}

void AAparatoCasa::Usar_Implementation(APersonajeCasa*)
{
	Prender(!bPrendido);
	Ruido(0.05f);
}

FVector2D AAparatoCasa::PuntoMirado(const APersonajeCasa* Quien) const
{
	const FVector2D Lejos(10000.f, 10000.f);
	if (!Quien) return Lejos;
	const FVector De = Quien->Ojos(), Dir = Quien->HaciaDonde(), N = GetActorForwardVector();
	const float Contra = FVector::DotProduct(Dir, N);
	if (Contra > -0.05f) return Lejos;
	const float Largo = FVector::DotProduct(GetActorLocation() + N * Frente - De, N) / Contra;
	const FVector L = GetActorTransform().InverseTransformPositionNoScale(De + Dir * Largo);
	// El que mira está del lado de +X: su derecha es -Y.
	return FVector2D(-L.Y, L.Z);
}

void AAparatoCasa::Ruido(float Fuerza) const
{
	if (AEstadoCasa* S = AEstadoCasa::De(this)) S->Ruido(GetActorLocation(), Fuerza, nullptr);
}

void AAparatoCasa::Decir(const FString& Que, float Segundos) const
{
	if (AEstadoCasa* S = AEstadoCasa::De(this)) S->Decir(FString(), Que, Segundos);
}

/* ---- microondas ---- */

AMicroondas::AMicroondas()
{
	Nombre = INVTEXT("Microondas");
	Circuito = ECircuito::Cocina;
	Capacidad = 3;
	Tamano = FVector(34.f, 100.f, 37.f);
	Frente = 17.f;
	Ambiente = UsoTags::Microondas;
}

void AMicroondas::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AMicroondas, Reloj);
}

int32 AMicroondas::Boton(const APersonajeCasa* Quien) const
{
	const FVector2D P = PuntoMirado(Quien);
	return FVector2D::Distance(P, BotonSumar) < 3.5f ? 1 : FVector2D::Distance(P, BotonParar) < 3.5f ? 2 : 0;
}

FText AMicroondas::TextoUsar_Implementation(const APersonajeCasa* Quien) const
{
	switch (Boton(Quien))
	{
	case 1: return bAveriado ? INVTEXT("Está largando humo, esperá") : !HayCorriente() ? INVTEXT("No tiene corriente") : FText::Format(INVTEXT("+ 10 segundos ({0})"), Reloj);
	case 2: return INVTEXT("Parar");
	default: return TextoHoja(Quien);
	}
}

void AMicroondas::Usar_Implementation(APersonajeCasa* Quien)
{
	const int32 B = Boton(Quien);
	if (B == 0)
	{
		if (!bAbierto) { Resto = 0.f; Prender(false); }
		UsarHoja(Quien);
	}
	else if (B == 1 && !bAveriado && HayCorriente())
	{
		Abrir(false);
		Resto = FMath::Min(60.f, Resto + 10.f);
		Prender(true);
	}
	else if (B == 2)
	{
		Resto = 0.f;
		Prender(false);
	}
	Reloj = FMath::CeilToInt(Resto);
}

void AMicroondas::Funcionar(float Dt)
{
	Resto = FMath::Max(0.f, Resto - Dt);
	Reloj = FMath::CeilToInt(Resto);
	if (Resto > 0.f) return;
	Prender(false);
	Ruido(0.2f);
	if (UReacciones* R = UReacciones::De(this)) R->Efecto(EEfectoCasa::Pitido, GetActorLocation());
}

/* ---- horno, hornalla, canilla, ducha ---- */

ALlamaCasa::ALlamaCasa()
{
	Llamas = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Llamas"));
	Llamas->SetupAttachment(RootComponent);
	Llamas->SetMobility(EComponentMobility::Movable);
	Llamas->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Llamas->SetCastShadow(false);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cono(TEXT("/Engine/BasicShapes/Cone.Cone"));
	Llamas->SetStaticMesh(Cono.Object);
	Llamas->SetVisibility(false);
	Luz = CreateDefaultSubobject<UPointLightComponent>(TEXT("Luz"));
	Luz->SetupAttachment(RootComponent);
	Luz->SetRelativeLocation(FVector(0.f, 0.f, 9.f));
	Luz->SetIntensityUnits(ELightUnits::Lumens);
	Luz->SetIntensity(0.f);
	Luz->SetAttenuationRadius(160.f);
	Luz->SetCastShadows(false);
	Luz->SetLightColor(FLinearColor(0.18f, 0.42f, 1.f));
}

void ALlamaCasa::BeginPlay()
{
	Super::BeginPlay();
	if (UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/MiCasa/Materiales/M_Llama.M_Llama"), nullptr, LOAD_NoWarn | LOAD_Quiet)) Llamas->SetMaterial(0, M);
	Luz->SetRelativeLocation(Quemador + FVector(0.f, 0.f, 8.f));
	TArray<FTransform> T;
	T.Init(FTransform(FQuat::Identity, FVector::ZeroVector, FVector(0.001)), bCorona ? FMath::Clamp(FMath::RoundToInt32(Boca.X * 3.4), 12, 30) : 28);
	Llamas->AddInstances(T, false);
}

void ALlamaCasa::Tick(float Dt)
{
	Super::Tick(Dt);
	if (GetNetMode() == NM_DedicatedServer) return;
	const float Hora = GetWorld()->GetTimeSeconds();
	Llamas->SetVisibility(bPrendido);
	Luz->SetIntensity(bPrendido ? (bCorona ? 55.f : 130.f) + 9.f * FMath::PerlinNoise1D(Hora * 9.f) : 0.f);
	if (!bPrendido) return;
	const int32 N = Llamas->GetInstanceCount(), Mitad = N / 2;
	for (int32 i = 0; i < N; ++i)
	{
		const float Alto = (bCorona ? 0.022f : 0.032f) * (1.f + 0.3f * FMath::PerlinNoise1D(Hora * 7.f + i * 3.7f));
		const float G = 2.f * PI * i / N;
		const FVector P = bCorona ? FVector(FMath::Cos(G) * Boca.X, FMath::Sin(G) * Boca.Y, 0.f)
			: FVector(i < Mitad ? -Boca.X : Boca.X, FMath::Lerp(-Boca.Y, Boca.Y, static_cast<float>(i % Mitad) / FMath::Max(1, Mitad - 1)), 0.f);
		// El cono del motor mide 100 y tiene el origen en el medio: apoya la base en el quemador.
		const FQuat Abre = bCorona ? FQuat(FVector(-FMath::Sin(G), FMath::Cos(G), 0.f), 0.22f) : FQuat::Identity;
		Llamas->UpdateInstanceTransform(i, FTransform(Abre, Quemador + P + Abre.RotateVector(FVector(0.f, 0.f, Alto * 50.f)), FVector(0.0105f, 0.0105f, Alto)), false, i == N - 1, true);
	}
}

AHorno::AHorno()
{
	Nombre = INVTEXT("Horno");
	Capacidad = 8;
	Tamano = FVector(50.f, 55.f, 82.f);
	Frente = 25.f;
	GiroHoja = FRotator(-85.f, 0.f, 0.f);
	Ambiente = UsoTags::Horno;
	bCorona = false;
	Boca = FVector2D(9.f, 17.f);
	Quemador = FVector(0.f, 0.f, -7.f);
}

FText AHorno::TextoUsar_Implementation(const APersonajeCasa* Quien) const
{
	return PuntoMirado(Quien).Y > AlturaPerilla ? Super::TextoUsar_Implementation(Quien) : TextoHoja(Quien);
}

void AHorno::Usar_Implementation(APersonajeCasa* Quien)
{
	if (PuntoMirado(Quien).Y > AlturaPerilla) Super::Usar_Implementation(Quien);
	else UsarHoja(Quien);
}

AHornalla::AHornalla()
{
	Nombre = INVTEXT("Hornalla");
	Tamano = FVector(20.f, 20.f, 4.f);
	Ambiente = UsoTags::Hornalla;
	Propiedades.AddTag(UsoTags::Hornalla);
}

void AHornalla::Usar_Implementation(APersonajeCasa* Quien)
{
	Super::Usar_Implementation(Quien);
	Decir(bPrendido ? TEXT("La hornalla prende.") : TEXT("La hornalla se apaga."), 1.5f);
}

bool AHornalla::Alcanza(const FVector& P) const
{
	const FVector D = P - GetActorLocation();
	return D.SizeSquared2D() < FMath::Square(13.f) && D.Z > -10.f && D.Z < 50.f;
}

AAguaCasa::AAguaCasa()
{
	Propiedades.AddTag(UsoTags::FuenteAgua);
	Chorro = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Chorro"));
	Chorro->SetupAttachment(RootComponent);
	Chorro->SetMobility(EComponentMobility::Movable);
	Chorro->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Chorro->SetCastShadow(false);
	Chorro->SetUsingAbsoluteLocation(true);
	Chorro->SetUsingAbsoluteRotation(true);
	Chorro->SetUsingAbsoluteScale(true);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cilindro(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	Chorro->SetStaticMesh(Cilindro.Object);
	Chorro->SetVisibility(false);
}

void AAguaCasa::BeginPlay()
{
	Super::BeginPlay();
	if (UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/MiCasa/Materiales/M_Chorro.M_Chorro"), nullptr, LOAD_NoWarn | LOAD_Quiet)) Chorro->SetMaterial(0, M);
	TArray<FTransform> T;
	T.Init(FTransform(FQuat::Identity, GetActorLocation(), FVector(0.0001)), Hilos + Gotas);
	Chorro->AddInstances(T, false, true);
}

FText AAguaCasa::TextoUsar_Implementation(const APersonajeCasa*) const
{
	return FText::Format(bPrendido ? INVTEXT("Cerrar la {0}") : INVTEXT("Abrir la {0}"), FText::FromString(Nombre.ToString().ToLower()));
}

/** Dónde pega el agua: la bacha, una olla o el piso. */
FVector AAguaCasa::Cae() const
{
	const FVector A = GetActorTransform().TransformPositionNoScale(Pico);
	FCollisionQueryParams Q(SCENE_QUERY_STAT(ChorroCae), true, this);
	FHitResult H;
	return GetWorld()->LineTraceSingleByChannel(H, A - FVector(0.0, 0.0, 1.5), A - FVector(0.0, 0.0, 260.0), ECC_WorldStatic, Q) ? FVector(H.ImpactPoint) : A - FVector(0.0, 0.0, 60.0);
}

void AAguaCasa::Funcionar(float Dt)
{
	if ((Oyen -= Dt) > 0.f) return;
	Oyen = 1.5f;
	Ruido(0.14f);
}

void AAguaCasa::Tick(float Dt)
{
	// La base apaga este aviso cuando no hay nada andando: el agua termina de caer primero.
	Super::Tick(Dt);
	if (GetNetMode() == NM_DedicatedServer) return;
	Sale = FMath::FInterpConstantTo(Sale, bPrendido ? 1.f : 0.f, Dt, 5.f);
	if (!bPrendido && Sale > 0.f) SetActorTickEnabled(true);
	Chorro->SetVisibility(Sale > 0.f);
	if (Sale <= 0.f) { Suena = 0.f; return; }

	const float Hora = GetWorld()->GetTimeSeconds();
	const FVector A = GetActorTransform().TransformPositionNoScale(Pico), B = Cae();
	const double Largo = FMath::Max(0.5, A.Z - B.Z);
	for (int32 i = 0; i < Hilos; ++i)
	{
		const float G = 2.f * PI * i / FMath::Max(1, Hilos) * (i % 2 ? 1.f : 1.7f), D = Abre * (Hilos > 8 ? FMath::Sqrt((i + 0.5f) / Hilos) : 1.f);
		const FVector Lado(FMath::Cos(G) * D, FMath::Sin(G) * D, 0.0);
		const double Gordo = Grosor * Sale * (1.0 + 0.18 * FMath::PerlinNoise1D(Hora * 11.f + i * 5.3f)) * 0.01;
		// Al abrir baja desde el pico; al cerrar se corta desde arriba.
		const double Z0 = bPrendido ? 0.0 : Largo * (1.0 - Sale), Z1 = bPrendido ? Largo * Sale : Largo;
		Chorro->UpdateInstanceTransform(i, FTransform(FRotator(0.f, Hora * 190.f + i * 50.f, 0.f), A + Lado * 1.0 - FVector(0.0, 0.0, (Z0 + Z1) * 0.5), FVector(Gordo, Gordo, FMath::Max(0.001, (Z1 - Z0) * 0.01))), true, false, true);
	}
	for (int32 i = 0; i < Gotas; ++i)
	{
		// Gotitas que saltan de donde pega.
		const float K = FMath::Frac(Hora * 2.6f + i * 0.618f), G = i * 2.4f + FMath::FloorToFloat(Hora * 2.6f + i * 0.618f) * 1.9f;
		const double R = 1.0 + (3.0 + Abre * 1.1) * K;
		const FVector P = B + FVector(FMath::Cos(G) * R, FMath::Sin(G) * R, 0.3 + 9.0 * K * (1.0 - K) * (1.0 + i % 3) * 0.45);
		Chorro->UpdateInstanceTransform(Hilos + i, FTransform(FQuat::Identity, P, FVector(0.0028) * Sale), true, i == Gotas - 1, true);
	}
	if (bPrendido && (Suena -= Dt) <= 0.f)
	{
		Suena = 0.8f;
		const bool bLejos = Largo > 90.0;
		SinteCasa::TocarEn(this, B, {FNotaCasa::Soplo(1.05f, bLejos ? 2100.f : 1500.f, bLejos ? 1900.f : 1350.f, bLejos ? 0.2f : 0.13f, 0.7f), FNotaCasa::Soplo(1.05f, 620.f, 560.f, 0.07f, 1.5f)}, 1.f, 150.f);
	}
}

bool ACanilla::Alcanza(const FVector& P) const
{
	const FVector D = P - GetActorTransform().TransformPositionNoScale(Pico);
	return D.SizeSquared2D() < FMath::Square(14.f) && D.Z < 3.f && D.Z > -75.f;
}

void ACanilla::Funcionar(float Dt)
{
	const bool bToca = Oyen - Dt <= 0.f;
	Super::Funcionar(Dt);
	if (!bToca) return;
	// Lo que quede abajo del chorro se llena solo.
	for (TActorIterator<AObjetoCasa> It(GetWorld()); It; ++It)
	{
		if (!It->EstaEnMano() && It->Es(UsoTags::Recipiente) && It->Contenido.Cuanto <= 0.f && Alcanza(It->GetActorLocation()))
		{
			It->Contenido.Que = TEXT("Agua");
			It->Contenido.Cuanto = 1.f;
			It->Temperatura = 20.f;
		}
	}
}

ACanilla::ACanilla()
{
	Nombre = INVTEXT("Canilla");
	Tamano = FVector(16.f, 5.f, 30.f);
	// La del garage: un pico corto en la pared.
	Pico = FVector(9.f, 0.f, -3.f);
}

APileta::APileta()
{
	Nombre = INVTEXT("Pileta");
	Tamano = FVector(24.f, 24.f, 3.f);
	PrimaryActorTick.bStartWithTickEnabled = true;
	// La zona sólo se mira: el chorro y las cosas pasan y llegan al fondo.
	Malla->SetCollisionResponseToAllChannels(ECR_Ignore);
	Malla->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	Malla->SetVisibility(false);
	Hoja->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Agua = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Agua"));
	Agua->SetupAttachment(RootComponent);
	Agua->SetMobility(EComponentMobility::Movable);
	Agua->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Agua->SetCastShadow(false);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cilindro(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	Agua->SetStaticMesh(Cilindro.Object);
	Agua->SetVisibility(false);
}

void APileta::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(APileta, bTapon);
	DOREPLIFETIME(APileta, Nivel);
}

void APileta::BeginPlay()
{
	Super::BeginPlay();
	Malla->SetVisibility(false);
	if (UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/MiCasa/Materiales/M_Pileta.M_Pileta"), nullptr, LOAD_NoWarn | LOAD_Quiet)) Agua->SetMaterial(0, M);
}

FText APileta::TextoUsar_Implementation(const APersonajeCasa*) const { return bTapon ? INVTEXT("Sacar el tapón") : INVTEXT("Poner el tapón"); }

void APileta::Usar_Implementation(APersonajeCasa*)
{
	bTapon = !bTapon;
	Ruido(0.06f);
	Decir(bTapon ? TEXT("Ponés el tapón.") : Nivel > 0.05f ? TEXT("El agua se va en remolino.") : TEXT("Sacás el tapón."), 1.5f);
}

void APileta::Tick(float Dt)
{
	// No llama a la base: ésa se apaga sola y la pileta tiene que seguir llenándose.
	if (HasAuthority())
	{
		const bool bCorre = Canilla && Canilla->bPrendido;
		// Destapada igual junta un charquito si la canilla está a pleno.
		const float Meta = bTapon ? (bCorre ? 1.f : Nivel) : (bCorre ? 0.06f : 0.f);
		Nivel = FMath::FInterpConstantTo(Nivel, Meta, Dt, Meta > Nivel ? 1.f / 28.f : 1.f / 7.f);
		const bool bHay = Nivel > 0.15f;
		if (bHay != Propiedades.HasTag(UsoTags::FuenteAgua))
		{
			if (bHay) Propiedades.AddTag(UsoTags::FuenteAgua); else Propiedades.RemoveTag(UsoTags::FuenteAgua);
		}
		const bool bRebalsa = Nivel >= 0.995f && bCorre;
		if (bRebalsa && !bAviso) { Decir(TEXT("La pileta rebalsa. El agua cae al piso."), 3.f); Ruido(0.5f); }
		bAviso = bRebalsa;
	}
	if (GetNetMode() == NM_DedicatedServer) return;
	Visto = FMath::FInterpTo(Visto, Nivel, Dt, 6.f);
	const bool bVer = Visto > 0.02f;
	if (Agua->IsVisible() != bVer) Agua->SetVisibility(bVer);
	if (bVer)
	{
		const float Ancho = FMath::Lerp(Abajo, 1.f, FMath::Sqrt(Visto)), Mece = FMath::Sin(GetWorld()->GetTimeSeconds() * 2.3f) * 0.12f;
		Agua->SetRelativeLocation(FVector(0.f, 0.f, Visto * Hondo + Mece));
		Agua->SetRelativeScale3D(FVector(Medio.X * Ancho * 0.02, Medio.Y * Ancho * 0.02, 0.002));
	}
	// El gorgoteo del desagüe.
	if (!bTapon && Nivel > 0.07f && (Suena -= Dt) <= 0.f)
	{
		Suena = 0.55f;
		SinteCasa::TocarEn(this, GetActorLocation(), {FNotaCasa::Soplo(0.5f, 340.f, 190.f, 0.16f, 3.f), FNotaCasa::Tono(FMath::FRandRange(110.f, 210.f), 0.12f, 0.1f, 0.2f)}, 1.f, 130.f);
	}
}

ADucha::ADucha()
{
	Nombre = INVTEXT("Ducha");
	Tamano = FVector(12.f, 12.f, 4.f);
	Abre = 9.f;
	Hilos = 26;
	Grosor = 0.22f;
}

bool ADucha::Alcanza(const FVector& P) const
{
	const FVector D = P - GetActorLocation();
	return D.SizeSquared2D() < FMath::Square(55.f) && D.Z < 0.f && D.Z > -230.f;
}

/* ---- electricidad ---- */

ATablero::ATablero()
{
	Nombre = INVTEXT("Tablero");
	Tamano = FVector(9.5f, 40.f, 46.f);
	Frente = 5.f;
	GiroHoja = FRotator(0.f, -112.f, 0.f);
}

ECircuito ATablero::Palanca(const APersonajeCasa* Quien) const
{
	// Centro de cada palanca sobre el riel, en cm: general, luces, tomas, cocina, baño.
	static const float Lugares[] = {-11.8f, -4.6f, 1.f, 6.6f, 12.2f};
	const FVector2D P = PuntoMirado(Quien);
	if (!bAbierto || FMath::Abs(P.Y - 2.f) > 7.f) return ECircuito::Ninguno;
	for (int32 i = 0; i < 5; ++i)
	{
		if (FMath::Abs(P.X - Lugares[i]) < (i == 0 ? 3.6f : 2.8f)) return static_cast<ECircuito>(i);
	}
	return ECircuito::Ninguno;
}

FText ATablero::TextoUsar_Implementation(const APersonajeCasa* Quien) const
{
	const ECircuito C = Palanca(Quien);
	if (C == ECircuito::Ninguno) return bAbierto ? INVTEXT("Cerrar la tapa del tablero") : INVTEXT("Abrir la tapa del tablero");
	static const TCHAR* Nombres[] = {TEXT("el disyuntor general"), TEXT("la térmica de luces"), TEXT("la térmica de tomas"), TEXT("la térmica de cocina"), TEXT("la térmica del baño")};
	const AEstadoCasa* S = AEstadoCasa::De(this);
	return FText::FromString(FString(S && S->TermicaArriba(C) ? TEXT("Bajar ") : TEXT("Subir ")) + Nombres[static_cast<uint8>(C)]);
}

void ATablero::Usar_Implementation(APersonajeCasa* Quien)
{
	AEstadoCasa* S = AEstadoCasa::De(this);
	if (!S || Quien->EnDialogo()) return;
	if (!bAbierto) { Abrir(true); Ruido(0.12f); }
	static const TCHAR* Nombres[] = {TEXT("General"), TEXT("Luces"), TEXT("Tomas"), TEXT("Cocina"), TEXT("Baño")};
	FDialogoCasa D;
	D.Titulo = TEXT("Tablero eléctrico");
	D.Que = S->TermicaArriba(ECircuito::General) ? TEXT("Las térmicas zumban apenas.") : TEXT("Con la general abajo no hay corriente en ningún lado.");
	for (int32 i = 0; i < 5; ++i)
	{
		D.Opciones.Emplace(FString::Printf(TEXT("%s: %s"), Nombres[i], S->TermicaArriba(static_cast<ECircuito>(i)) ? TEXT("prendida") : TEXT("cortada")));
	}
	D.Opciones.Emplace(TEXT("Cerrar la tapa"));
	const TWeakObjectPtr<APersonajeCasa> Yo = Quien;
	Quien->Preguntar(MoveTemp(D), this, [this, Yo](int32 i)
	{
		AEstadoCasa* E = AEstadoCasa::De(this);
		if (!E || !Yo.IsValid() || i < 0 || i > 4) { Abrir(false); Ruido(0.12f); return; }
		const ECircuito C = static_cast<ECircuito>(i);
		E->PonerTermica(C, !E->TermicaArriba(C));
		Ruido(0.12f);
		// Se vuelve a mostrar con el cambio hecho.
		Yo->CerrarDialogo();
		Usar_Implementation(Yo.Get());
	});
}

ACampana::ACampana()
{
	Nombre = INVTEXT("Campana");
	Circuito = ECircuito::Cocina;
	Tamano = FVector(40.f, 50.f, 14.f);
	Luz = CreateDefaultSubobject<UPointLightComponent>(TEXT("Luz"));
	Luz->SetupAttachment(RootComponent);
	Luz->SetRelativeLocation(FVector(0.f, 0.f, -16.f));
	Luz->SetIntensityUnits(ELightUnits::Lumens);
	Luz->SetIntensity(0.f);
	Luz->SetAttenuationRadius(260.f);
	Luz->SetLightColor(FLinearColor(1.f, 0.83f, 0.62f));
}

void ACampana::Usar_Implementation(APersonajeCasa* Quien)
{
	Super::Usar_Implementation(Quien);
	if (!bPrendido && !HayCorriente()) Decir(TEXT("No anda. No hay corriente."), 2.f);
}

void ACampana::Tick(float Dt)
{
	Super::Tick(Dt);
	if (GetNetMode() == NM_DedicatedServer) return;
	Luz->SetIntensity(bPrendido ? 480.f : 0.f);
	if (bPrendido && (Suena -= Dt) <= 0.f)
	{
		Suena = 1.9f;
		SinteCasa::TocarEn(this, GetActorLocation(), {FNotaCasa::Soplo(2.2f, 360.f, 350.f, 0.16f, 0.8f), FNotaCasa::Soplo(2.2f, 1250.f, 1230.f, 0.05f, 1.2f)}, 1.f, 150.f);
	}
}

void ACampana::Funcionar(float Dt)
{
	if ((Zumba -= Dt) > 0.f) return;
	Zumba = 2.f;
	Ruido(0.16f);
}

/* ---- timbre ---- */

ATimbreCasa::ATimbreCasa()
{
	bReplicates = true;
	Caja = CreateDefaultSubobject<UBoxComponent>(TEXT("Caja"));
	SetRootComponent(Caja);
	Caja->SetBoxExtent(FVector(9.f, 11.f, 14.f));
	Caja->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Caja->SetCollisionResponseToAllChannels(ECR_Ignore);
	Caja->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	Caja->SetCanEverAffectNavigation(false);
}

void ATimbreCasa::Usar_Implementation(APersonajeCasa* Quien)
{
	const double Ahora = GetWorld()->GetTimeSeconds();
	if (Ahora - Ultima < 1.2) return;
	Seguidas = Ahora - Ultima < 8.0 ? Seguidas + 1 : 1;
	Ultima = Ahora;
	Sonar();
	AEstadoCasa* S = AEstadoCasa::De(this);
	if (!S) return;
	S->Ruido(GetActorLocation(), 0.7f, Quien);
	const AErnesto* E = AErnesto::De(this);
	if (!E || E->bDormido) return;
	FTimerHandle T;
	GetWorldTimerManager().SetTimer(T, FTimerDelegate::CreateWeakLambda(this, [this, Veces = Seguidas]
	{
		AEstadoCasa* Est = AEstadoCasa::De(this);
		if (!Est) return;
		if (Est->HayToque()) Est->Decir(TEXT(""), TEXT("Adentro se apaga una luz. Nadie pregunta quién es."), 3.5f);
		else Est->Decir(TEXT("Ernesto"), Veces >= 3 ? TEXT("—Ya te oí. Ya te oí la primera vez.") : TEXT("—Está abierto. Vos tenés llave, ¿no?"), 3.f);
	}), 1.8f, false);
}

void ATimbreCasa::Sonar_Implementation()
{
	if (GetNetMode() == NM_DedicatedServer) return;
	// Ding, dong: dos campanas que se apagan.
	SinteCasa::TocarEn(this, GetActorLocation(), {FNotaCasa::Tono(659.f, 1.1f, 0.5f), FNotaCasa::Tono(1318.f, 0.5f, 0.14f), FNotaCasa::Tono(523.f, 1.6f, 0.5f, 0.42f), FNotaCasa::Tono(1046.f, 0.7f, 0.14f, 0.42f)}, 1.f, 700.f);
}

AEnchufe::AEnchufe()
{
	Nombre = INVTEXT("Enchufe");
	Circuito = ECircuito::Tomas;
	Tamano = FVector(1.f, 8.f, 12.f);
	Propiedades.AddTag(UsoTags::Enchufe);
}

FText AEnchufe::TextoUsar_Implementation(const APersonajeCasa*) const { return INVTEXT("Enchufe: 220 V. Con la mano no"); }

ABocaLuz::ABocaLuz()
{
	Nombre = INVTEXT("Boca de luz");
	Circuito = ECircuito::Luces;
	Tamano = FVector(11.f, 11.f, 4.f);
	Propiedades.AddTag(UsoTags::Boca);
	Luz = CreateDefaultSubobject<UPointLightComponent>(TEXT("Luz"));
	Luz->SetupAttachment(RootComponent);
	Luz->SetMobility(EComponentMobility::Movable);
	Luz->SetRelativeLocation(FVector(0.f, 0.f, -15.f));
	Luz->SetIntensityUnits(ELightUnits::Lumens);
	Luz->SetIntensity(700.f);
	Luz->bUseTemperature = true;
	Luz->SetTemperature(2900.f);
	Luz->SetAttenuationRadius(600.f);
	Luz->SourceRadius = 3.f;
	Luz->SetVisibility(false);
}

void ABocaLuz::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ABocaLuz, Paso);
}

void ABocaLuz::BeginPlay()
{
	Super::BeginPlay();
	if (AEstadoCasa* S = AEstadoCasa::De(this))
	{
		OyenteCircuito = S->AlCircuito.AddWeakLambda(this, [this](ECircuito) { Actualizar(); });
		if (HasAuthority())
		{
			// A la mañana alguien la desenroscó y dejó la lámpara arriba del escritorio.
			OyenteManana = S->AlAmanecer.AddWeakLambda(this, [this](int32)
			{
				if (Paso >= 3 && FMath::FRand() > 0.75f) return;
				if (Paso >= 3)
				{
					AObjetoCasa::Crear(GetWorld(), TEXT("LamparaNueva"), DondeLaDejan);
					if (AEstadoCasa* E = AEstadoCasa::De(this)) E->AnotarPrueba(NAME_None, TEXT("La lámpara que puse apareció desenroscada, arriba del escritorio. El cable, enrollado prolijo."));
				}
				PonerPaso(0);
			});
		}
	}
	Actualizar();
}

void ABocaLuz::EndPlay(const EEndPlayReason::Type Razon)
{
	if (AEstadoCasa* S = AEstadoCasa::De(this))
	{
		S->AlCircuito.Remove(OyenteCircuito);
		S->AlAmanecer.Remove(OyenteManana);
	}
	Super::EndPlay(Razon);
}

void ABocaLuz::Actualizar() { Luz->SetVisibility(Paso >= 3 && HayCorriente()); }

void ABocaLuz::PonerPaso(int32 Nuevo)
{
	Paso = static_cast<uint8>(Nuevo);
	Actualizar();
}

FText ABocaLuz::TextoUsar_Implementation(const APersonajeCasa*) const
{
	static const TCHAR* Dice[] = {TEXT("Boca de luz: dos cables pelados a medias"), TEXT("Boca de luz: los cables están listos para empalmar"), TEXT("Boca de luz: falta la lámpara"), TEXT("Boca de luz: anda. Por ahora")};
	return FText::FromString(Dice[FMath::Min<int32>(Paso, 3)]);
}

AGanchoPolea::AGanchoPolea()
{
	Nombre = INVTEXT("Gancho con polea: pasale una soga");
	Tamano = FVector(4.f, 9.f, 14.f);
	Propiedades.AddTag(UsoTags::Gancho);
}

/* ---- mate ---- */

AMateCasa::AMateCasa()
{
	Nombre = INVTEXT("Mate");
	Tamano = FVector(8.f, 8.f, 9.f);
	Propiedades.AddTag(UsoTags::Mate);
}

void AMateCasa::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AMateCasa, Mate);
}

FText AMateCasa::TextoUsar_Implementation(const APersonajeCasa*) const
{
	static const TCHAR* Pasos[] = {TEXT("Echar yerba en el mate"), TEXT("Tapar y sacudir"), TEXT("Mojar con agua tibia"), TEXT("Clavar la bombilla"), TEXT("Cebar (agua entre 70 y 85 °C)")};
	return Mate.bLleno ? INVTEXT("Tomar el mate") : FText::FromString(Pasos[FMath::Min<int32>(Mate.Paso, 4)]);
}

float AMateCasa::AguaCerca(const APersonajeCasa* Quien) const
{
	const AObjetoCasa* Mano = Quien->Inventario->EnMano();
	if (Mano && Mano->Es(UsoTags::Recipiente) && Mano->Contenido.HayAgua()) return Mano->Temperatura;
	float Mejor = -1.f;
	for (TActorIterator<AObjetoCasa> It(GetWorld()); It; ++It)
	{
		if (It->EstaEnMano() || !It->Es(UsoTags::Recipiente) || !It->Contenido.HayAgua()) continue;
		if (FVector::DistSquared(It->GetActorLocation(), GetActorLocation()) < FMath::Square(150.f)) Mejor = FMath::Max(Mejor, It->Temperatura);
	}
	return Mejor;
}

void AMateCasa::Usar_Implementation(APersonajeCasa* Quien)
{
	const float Ahora = GetWorld()->GetTimeSeconds();
	if (!Quien || Ahora < OcupadoHasta) return;
	const Reglas::FPasoMate P = Reglas::AvanzarMate(Mate, AguaCerca(Quien));
	OcupadoHasta = Ahora + P.Dura;
	Decir(P.Dice, 2.6f);
	if (P.Vida > 0.f || P.Calma > 0.f) Quien->Curar(P.Vida, P.Calma);
	if (P.Dano > 0.f) Quien->Lastimar(P.Dano, TEXT("mate hervido"));
	UReacciones* R = UReacciones::De(this);
	if (R && P.bAvanzo) R->Efecto(EEfectoCasa::Mate, GetActorLocation());
}

void AMateCasa::YerbaNueva()
{
	Mate = FEstadoMate();
	Mate.Paso = 1;
}

/* ---- frasco y trabas ---- */

AFrascoColgado::AFrascoColgado()
{
	Nombre = INVTEXT("Frasco");
	Tamano = FVector(22.f, 22.f, 26.f);
	Malla->SetNotifyRigidBodyCollision(true);
}

void AFrascoColgado::BeginPlay()
{
	Super::BeginPlay();
	if (HasAuthority()) Malla->OnComponentHit.AddDynamic(this, &AFrascoColgado::AlGolpear);
}

void AFrascoColgado::AlGolpear(UPrimitiveComponent*, AActor* Otro, UPrimitiveComponent*, FVector Impulso, const FHitResult&)
{
	const AObjetoCasa* O = Cast<AObjetoCasa>(Otro);
	// Hay que pegarle a más de 1,5 m/s.
	if (!O || Impulso.Size() < O->Fila().Masa * 150.f) return;
	GetWorldTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [this]
	{
		if (UReacciones* R = UReacciones::De(this)) R->Efecto(EEfectoCasa::Vidrio, GetActorLocation());
		Ruido(0.7f);
		Decir(TEXT("Se rompió el frasco. Cayó una llave"));
		AObjetoCasa::Crear(GetWorld(), Trae, GetActorLocation() - FVector(0.f, 0.f, 10.f));
		Destroy();
	}));
}

ATrabaCasa::ATrabaCasa()
{
	Nombre = INVTEXT("Candado");
	Frente = 1.5f;
}

void ATrabaCasa::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ATrabaCasa, Clase);
	DOREPLIFETIME(ATrabaCasa, bPuesta);
	DOREPLIFETIME(ATrabaCasa, Puesto);
}

void ATrabaCasa::Medir()
{
	static const FVector Medidas[] = {FVector(3.f, 100.f, 13.f), FVector(3.f, 16.f, 24.f), FVector(5.f, 14.f, 13.f)};
	Tamano = Medidas[static_cast<uint8>(Clase)];
}

void ATrabaCasa::OnConstruction(const FTransform& T)
{
	Medir();
	Super::OnConstruction(T);
	if (!HasActorBegunPlay()) return;
	OnRep_Puesta();
	if (HasAuthority()) Revisar(Puerta);
}

void ATrabaCasa::BeginPlay()
{
	Super::BeginPlay();
	// En los clientes la clase llega después de construir.
	Medir();
	Vestir();
	OnRep_Puesta();
	if (!HasAuthority()) return;
	if (Clase == ETraba::Tabla) Propiedades.AddTag(UsoTags::Tabla);
	if (Clase == ETraba::Candado)
	{
		Propiedades.AddTag(UsoTags::Candado);
		Propiedades.AddTag(CasaTags::Metal);
	}
	Revisar(Puerta);
}

void ATrabaCasa::OnRep_Puesta()
{
	SetActorHiddenInGame(!bPuesta);
	SetActorEnableCollision(bPuesta);
}

ATrabaCasa* ATrabaCasa::Revisar(APiezaMovil* Cual)
{
	if (!Cual) return nullptr;
	ATrabaCasa* Primera = nullptr;
	for (TActorIterator<ATrabaCasa> It(Cual->GetWorld()); It; ++It)
	{
		if (It->Puerta == Cual && It->bPuesta && (!Primera || It->Clase < Primera->Clase)) Primera = *It;
	}
	static const TCHAR* Motivos[] = {TEXT("las tablas no dejan abrirla"), TEXT("falta el código del teclado"), TEXT("tiene un candado")};
	Cual->Trabar(Primera ? FText::FromString(Motivos[static_cast<uint8>(Primera->Clase)]) : FText::GetEmpty());
	return Primera;
}

void ATrabaCasa::Quitar(const FString& Dice)
{
	if (!HasAuthority() || !bPuesta) return;
	bPuesta = false;
	OnRep_Puesta();
	Revisar(Puerta);
	if (!Dice.IsEmpty()) Decir(Dice);
}

TCHAR ATrabaCasa::Tecla(const APersonajeCasa* Quien) const
{
	const FVector2D P = PuntoMirado(Quien);
	return Reglas::TeclaEn(P.X * 2.f / Medida.X, P.Y * 2.f / Medida.Y);
}

FText ATrabaCasa::TextoUsar_Implementation(const APersonajeCasa* Quien) const
{
	if (!bPuesta) return FText::GetEmpty();
	FString N;
	if (Clase == ETraba::Teclado)
	{
		const TCHAR T = Tecla(Quien);
		N = T == TEXT('<') ? FString(TEXT("Borrar")) : T ? FString::Printf(TEXT("Tecla %c"), T) : FString(TEXT("Teclado"));
		if (!Puesto.IsEmpty()) N += TEXT("   ") + Puesto;
		return FText::FromString(N);
	}
	N = Clase == ETraba::Tabla ? TEXT("Tabla clavada: está muy firme") : TEXT("Candado: ") + Catalogo::Buscar(Llave).Nombre.ToString().ToLower();
	if (Propiedades.HasTag(CasaTags::Congelado)) N += TEXT(", quebradizo");
	else if (Propiedades.HasTag(UsoTags::Congelando)) N += TEXT(", se está congelando");
	else if (Propiedades.HasTag(CasaTags::Mojado)) N += TEXT(", mojado");
	return FText::FromString(N);
}

void ATrabaCasa::Usar_Implementation(APersonajeCasa* Quien)
{
	UReacciones* R = UReacciones::De(this);
	if (!R) return;
	if (Clase == ETraba::Candado)
	{
		// E con la llave en la mano hace lo mismo que G.
		R->Combinar(Quien, Quien->Inventario->EnMano(), this);
		return;
	}
	if (Clase != ETraba::Teclado) return;
	const TCHAR T = Tecla(Quien);
	if (!T) return;
	const Reglas::ETeclado Dio = Reglas::Teclear(Codigo, Puesto, T);
	R->Efecto(Dio == Reglas::ETeclado::Mal ? EEfectoCasa::Error : EEfectoCasa::Clic, GetActorLocation());
	Ruido(Dio == Reglas::ETeclado::Mal ? 0.25f : 0.08f);
	if (Dio == Reglas::ETeclado::Bien) Quitar(TEXT("Código correcto"));
}

APuertaFondo::APuertaFondo()
{
	Tamano = FVector::ZeroVector;
}

void APuertaFondo::BeginPlay()
{
	Super::BeginPlay();
	if (!HasAuthority()) return;
	struct FLugarTraba { ETraba Clase; FVector Donde; float Ladeo; };
	static const FLugarTraba Trabas[] = {
		{ETraba::Tabla, FVector(0.f, 0.f, 82.f), 8.f},
		{ETraba::Tabla, FVector(0.f, 0.f, 152.f), -8.f},
		{ETraba::Teclado, FVector(-1.f, 63.f, 122.f), 0.f},
		{ETraba::Candado, FVector(1.f, 0.f, 112.f), 0.f},
	};
	UClass* Cual = ClaseTraba ? ClaseTraba.Get() : ATrabaCasa::StaticClass();
	int32 Van = 0;
	for (const FLugarTraba& L : Trabas)
	{
		// Nombre fijo y etiqueta: así la partida guardada sabe cuáles ya se sacaron.
		FActorSpawnParameters Como;
		Como.Name = FName(TEXT("TrabaFondo"), ++Van);
		Como.NameMode = FActorSpawnParameters::ESpawnActorNameMode::Requested;
		Como.Owner = this;
		Como.bDeferConstruction = true;
		Como.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		const FTransform T = FTransform(FRotator(0.f, 0.f, L.Ladeo), L.Donde) * FTransform(GetActorRotation(), GetActorLocation());
		ATrabaCasa* Nueva = GetWorld()->SpawnActor<ATrabaCasa>(Cual, T, Como);
		if (!Nueva) continue;
		Nueva->Clase = L.Clase;
		Nueva->Puerta = Puerta;
		Nueva->Llave = TEXT("LlaveRoja");
		Nueva->Tags.AddUnique(TEXT("Guardar"));
		Nueva->FinishSpawning(T);
	}
}
