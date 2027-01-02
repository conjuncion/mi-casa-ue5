#include "Casa/CuadraCasa.h"

#include "Camera/PlayerCameraManager.h"
#include "Casa/CieloCasa.h"
#include "Components/AudioComponent.h"
#include "Components/DecalComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Interfaz/AjustesCasa.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Mecanicas/AparatoCasa.h"
#include "Mecanicas/VehiculoCasa.h"
#include "Net/UnrealNetwork.h"
#include "Nucleo/EstadoCasa.h"
#include "Nucleo/PersonajeCasa.h"
#include "Tension/SinteCasa.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr int32 MaxHuellas = 170;
	const FTransform Nada(FQuat::Identity, FVector(0.0, 0.0, -5000.0), FVector(0.001));
}

ACuadraCasa::ACuadraCasa()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Raiz")));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Plano(TEXT("/Engine/BasicShapes/Plane"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cubo(TEXT("/Engine/BasicShapes/Cube"));
	auto Nuevo = [this](const TCHAR* N, UStaticMesh* M)
	{
		UInstancedStaticMeshComponent* C = CreateDefaultSubobject<UInstancedStaticMeshComponent>(N);
		C->SetupAttachment(RootComponent);
		C->SetStaticMesh(M);
		C->SetMobility(EComponentMobility::Movable);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(false);
		C->SetCanEverAffectNavigation(false);
		C->bAffectDistanceFieldLighting = false;
		return C;
	};
	Hojas = Nuevo(TEXT("Hojas"), Plano.Object);
	Barro = Nuevo(TEXT("Barro"), Plano.Object);
	Agua = Nuevo(TEXT("Agua"), Plano.Object);
	Gotas = Nuevo(TEXT("Gotas"), Cubo.Object);
	Charcos = Nuevo(TEXT("Charcos"), Plano.Object);
	Salpica = Nuevo(TEXT("Salpica"), Plano.Object);
}

void ACuadraCasa::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ACuadraCasa, Lluvia);
	DOREPLIFETIME(ACuadraCasa, Mojado);
}

float ACuadraCasa::TechoEn(double X, double Y) const
{
	FHitResult H;
	const FCollisionQueryParams Q(SCENE_QUERY_STAT(TechoLluvia), false, this);
	return GetWorld()->LineTraceSingleByObjectType(H, FVector(X, Y, 1600.0), FVector(X, Y, -100.0), FCollisionObjectQueryParams(ECC_WorldStatic), Q) ? static_cast<float>(H.ImpactPoint.Z) : -40.f;
}

void ACuadraCasa::BeginPlay()
{
	Super::BeginPlay();
	if (GetNetMode() == NM_DedicatedServer) return;
	SetActorTransform(FTransform::Identity);

	// Sin material propio no se ven cuadrados sueltos: esa parte queda apagada.
	auto Vestir = [](UInstancedStaticMeshComponent* C, const TCHAR* N)
	{
		UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/MiCasa/Materiales/%s.%s"), N, N));
		if (M) C->SetMaterial(0, M);
		return M != nullptr;
	};
	if (Vestir(Charcos, TEXT("M_Charco")))
	{
		Espejo = UMaterialInstanceDynamic::Create(Charcos->GetMaterial(0), this);
		Charcos->SetMaterial(0, Espejo);
		BuscarCharcos();
	}
	Charcos->SetVisibility(false);
	Salpica->SetVisibility(false);
	auto Cargar = [](const TCHAR* N) { return LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/MiCasa/Materiales/%s.%s"), N, N), nullptr, LOAD_NoWarn | LOAD_Quiet); };
	if (UMaterialInterface* M = Cargar(TEXT("M_Cortina")))
	{
		UStaticMesh* Tubo = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
		for (const float Radio : {4.6f, 9.5f, 19.f})
		{
			UStaticMeshComponent* K = NewObject<UStaticMeshComponent>(this);
			K->SetupAttachment(RootComponent);
			K->SetMobility(EComponentMobility::Movable);
			K->SetStaticMesh(Tubo);
			K->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			K->SetCastShadow(false);
			K->RegisterComponent();
			K->SetWorldScale3D(FVector(Radio * 2.f, Radio * 2.f, 14.f));
			UMaterialInstanceDynamic* D = UMaterialInstanceDynamic::Create(M, this);
			D->SetScalarParameterValue(TEXT("Columnas"), Radio * 52.f);
			K->SetMaterial(0, D);
			K->SetVisibility(false);
			Telones.Add(K);
			Espejos.Add(D);
		}
	}
	if (UMaterialInterface* M = Cargar(TEXT("M_Mojado")))
	{
		struct FZona { FVector Centro, Medida; };
		for (const FZona& Z : {FZona{FVector(746.0, 0.0, -10.0), FVector(24.0, 2600.0, 374.0)}, FZona{FVector(-759.0, -271.0, 0.0), FVector(20.0, 172.0, 193.0)}})
		{
			UDecalComponent* K = NewObject<UDecalComponent>(this);
			K->SetupAttachment(RootComponent);
			K->DecalSize = Z.Medida;
			K->SetFadeScreenSize(0.f);
			K->RegisterComponent();
			K->SetWorldLocationAndRotation(Z.Centro, FRotator(-90.f, 0.f, 0.f));
			UMaterialInstanceDynamic* D = UMaterialInstanceDynamic::Create(M, this);
			K->SetDecalMaterial(D);
			K->SetVisibility(false);
			Brillos.Add(K);
			Espejos.Add(D);
		}
	}
	Refucilo = NewObject<UDirectionalLightComponent>(this);
	Refucilo->SetupAttachment(RootComponent);
	Refucilo->SetMobility(EComponentMobility::Movable);
	Refucilo->ForwardShadingPriority = -1;
	Refucilo->SetLightColor(FLinearColor(0.72f, 0.82f, 1.f));
	Refucilo->RegisterComponent();
	Refucilo->SetVisibility(false);
	if (Vestir(Salpica, TEXT("M_Salpica")))
	{
		Salpicos.SetNum(420);
		TArray<FTransform> Vacias;
		Vacias.Init(Nada, Salpicos.Num());
		Salpica->AddInstances(Vacias, false, true);
	}
	if (!Vestir(Hojas, TEXT("M_Hoja"))) CuantasHojas = 0;
	if (!Vestir(Gotas, TEXT("M_Lluvia")) && !Vestir(Gotas, TEXT("M_Gota"))) CuantasGotas = 0;
	const bool bBarro = Vestir(Barro, TEXT("M_HuellaBarro")), bAgua = Vestir(Agua, TEXT("M_HuellaAgua"));
	Barro->SetVisibility(bBarro);
	Agua->SetVisibility(bAgua);

	TArray<FTransform> T;
	for (int32 i = 0; i < CuantasHojas; ++i)
	{
		// Dos de cada tres en la vereda; el resto en la calle, contra el cordón.
		const bool bVereda = FMath::FRand() < 0.67f;
		FHoja H;
		// Si cae arriba de un auto, un techo o un cantero, busca otro lugar: así no queda metida adentro.
		for (int32 Vez = 0; Vez < 8; ++Vez)
		{
			H.P.X = bVereda ? FMath::FRandRange(390.f, 630.f) : FMath::FRandRange(660.f, 900.f);
			H.P.Y = FMath::FRandRange(-800.f, 900.f);
			H.Piso = TechoEn(H.P.X, H.P.Y) + 0.5f;
			if (H.Piso < 4.f) break;
		}
		if (H.Piso > 30.f) H.Piso = bVereda ? -1.5f : -16.5f; // cayó arriba de un techo o de un auto
		H.P.Z = H.Piso;
		H.Giro = FMath::FRandRange(0.f, 360.f);
		H.Talle = FMath::FRandRange(0.7f, 1.4f);
		L.Add(H);
		T.Emplace(FRotator(0.f, H.Giro, 0.f), H.P, FVector(0.075, 0.05, 1.0) * H.Talle);
	}
	if (T.Num() > 0) Hojas->AddInstances(T, false, true);
	T.Init(Nada, MaxHuellas);
	Barro->AddInstances(T, false, true);
	Agua->AddInstances(T, false, true);
	VidaAgua.SetNumZeroed(MaxHuellas);
	T.Init(Nada, CuantasGotas);
	if (T.Num() > 0) Gotas->AddInstances(T, false, true);
	Gotas->SetVisibility(false);
	G.SetNum(CuantasGotas);
}

void ACuadraCasa::EndPlay(const EEndPlayReason::Type Razon)
{
	if (Sonido) Sonido->Stop();
	Ruido = nullptr;
	Super::EndPlay(Razon);
}

void ACuadraCasa::Tick(float Dt)
{
	Super::Tick(Dt);
	if (HasAuthority())
	{
		const AEstadoCasa* S = AEstadoCasa::De(this);
		if (S && S->EsNoche())
		{
			if (NocheVista != S->GetNoche())
			{
				NocheVista = S->GetNoche();
				MetaLluvia = 0.f;
				CambiaLluvia = FMath::RandRange(1, 100) <= Chance ? FMath::FRandRange(5.f, 60.f) : -1.f;
			}
			if (CambiaLluvia > 0.f && (CambiaLluvia -= Dt) <= 0.f)
			{
				MetaLluvia = MetaLluvia > 0.f ? 0.f : FMath::FRandRange(0.45f, 1.f);
				CambiaLluvia = MetaLluvia > 0.f ? FMath::FRandRange(90.f, 220.f) : -1.f;
			}
		}
		else MetaLluvia = 0.f;
		// El menú del que creó la partida manda sobre la suerte de la noche.
		static constexpr float Fijas[] = {0.f, 0.f, 0.3f, 0.65f, 1.f};
		const int32 Modo = FMath::Clamp(FMath::RoundToInt(UAjustesCasa::Mis().Op.LluviaModo), 0, 4);
		Lluvia = FMath::FInterpConstantTo(Lluvia, Modo == 0 ? MetaLluvia : Fijas[Modo], Dt, Modo == 0 ? 0.06f : 0.5f);
		Mojado = FMath::Clamp(Mojado + Dt * (Modo == 0 ? 1.f : 3.f) * (Lluvia > 0.02f ? Lluvia / 75.f : -1.f / 200.f), 0.f, 1.f);
	}
	if (GetNetMode() == NM_DedicatedServer || Dt <= 0.f) return;
	TickHojas(FMath::Min(Dt, 0.05f));
	TickHuellas(Dt);
	TickGotas(FMath::Min(Dt, 0.05f));
	TickCharcos(FMath::Min(Dt, 0.05f));
	TickTormenta(FMath::Min(Dt, 0.1f));
}

void ACuadraCasa::TickHojas(float Dt)
{
	if (L.Num() == 0) return;
	if ((Rafaga -= Dt) < 0.f)
	{
		Rafaga = FMath::FRandRange(4.f, 11.f);
		Viento = (FMath::RandBool() ? 1.f : -1.f) * FMath::FRandRange(120.f, 280.f) * (1.f + Lluvia * 0.5f);
	}
	const float W = Viento * FMath::Max(0.f, FMath::Sin(FMath::Min(1.f, Rafaga / 3.f) * PI));

	struct FEmpuje { FVector P, V; float R; bool bAuto; };
	TArray<FEmpuje, TInlineAllocator<12>> Quien;
	for (TActorIterator<APersonajeCasa> It(GetWorld()); It; ++It)
	{
		if (It->Postura == EPostura::DePie && It->GetVelocity().SizeSquared2D() > 3600.0) Quien.Add({It->GetActorLocation() - FVector(0.0, 0.0, 90.0), It->GetVelocity(), 55.f, false});
	}
	for (TActorIterator<AVehiculoCasa> It(GetWorld()); It; ++It)
	{
		if (FMath::Abs(It->Velocidad) > 200.f) Quien.Add({It->GetActorLocation(), It->GetActorForwardVector() * It->Velocidad, static_cast<float>(It->Medida.X) * 0.58f, It->bCerrado});
	}

	FCollisionObjectQueryParams Solidos(ECC_WorldStatic);
	Solidos.AddObjectTypesToQuery(ECC_WorldDynamic);
	Solidos.AddObjectTypesToQuery(ECC_PhysicsBody);
	Solidos.AddObjectTypesToQuery(ECC_Vehicle);
	const FCollisionQueryParams Consulta(SCENE_QUERY_STAT(HojaChoca), false, this);
	for (int32 i = 0; i < L.Num(); ++i)
	{
		FHoja& H = L[i];
		for (const FEmpuje& Q : Quien)
		{
			const FVector D(H.P.X - Q.P.X, H.P.Y - Q.P.Y, 0.0);
			const double E = D.SizeSquared() / FMath::Square(Q.R);
			if (E >= 1.0 || (!Q.bAuto && FMath::Abs(H.P.Z - Q.P.Z) > 60.0)) continue;
			const double K = 0.75 * (1.0 - E);
			H.V += (Q.V * 0.35 + D * 2.2) * K * (Q.bAuto ? 0.4 : 1.0) * FMath::Min(1.f, Dt * 20.f);
			H.V.Z = FMath::Max(H.V.Z, Q.bAuto ? 140.0 : 110.0 * K);
			H.bQuieta = false;
		}
		if (FMath::Abs(W) > 90.f && FMath::FRand() < Dt * 1.4f)
		{
			H.V += FVector(FMath::FRandRange(-35.f, 35.f), W * 0.7f, FMath::FRandRange(50.f, 100.f) * (1.f - 0.7f * Lluvia));
			H.bQuieta = false;
		}
		if (H.bQuieta) continue;

		const float Roza = H.bApoyada ? 7.f : 1.2f;
		H.V.Z -= 260.0 * Dt;
		H.V.Y += (W * 0.35 - H.V.Y) * Dt * Roza;
		H.V.X -= H.V.X * Dt * Roza;
		// Chocan de verdad: paredes, árboles, tachos y autos las frenan, y se apoyan en lo que tengan abajo.
		H.bApoyada = false;
		const FVector Va = H.P + H.V * Dt;
		FHitResult Choque;
		const FVector Alto(0.0, 0.0, 1.0);
		if (GetWorld()->LineTraceSingleByObjectType(Choque, H.P + Alto, Va + (Va - H.P).GetSafeNormal() * 4.0, Solidos, Consulta) && !Choque.bStartPenetrating)
		{
			if (Choque.ImpactNormal.Z > 0.6)
			{
				// Corre apoyada: que el costado tampoco la deje pasar.
				const double Z = Choque.ImpactPoint.Z + 0.5;
				const FVector Lado = FVector(H.V.X, H.V.Y, 0.0).GetSafeNormal() * 4.0;
				if (GetWorld()->LineTraceSingleByObjectType(Choque, FVector(H.P.X, H.P.Y, Z + 1.0), FVector(Va.X, Va.Y, Z + 1.0) + Lado, Solidos, Consulta) && !Choque.bStartPenetrating)
				{
					H.V.X = H.V.Y = 0.0;
					H.P.Z = Z;
				}
				else H.P = FVector(Va.X, Va.Y, Z);
				H.Piso = static_cast<float>(H.P.Z);
				H.V.Z = 0.0;
				H.bApoyada = true;
			}
			else
			{
				H.P = Choque.ImpactPoint + Choque.ImpactNormal * 4.5;
				H.V -= Choque.ImpactNormal * FMath::Min(0.0, FVector::DotProduct(H.V, Choque.ImpactNormal)) * 1.2;
			}
		}
		else H.P = Va;
		// No entran a las casas ni se escapan de la cuadra.
		if (H.P.X < 385.0) { H.P.X = 385.0; H.V.X = FMath::Abs(H.V.X) * 0.3; }
		if (H.P.X > 1005.0) { H.P.X = 1005.0; H.V.X = -FMath::Abs(H.V.X) * 0.3; }
		if (H.P.Y > 900.0) H.P.Y -= 1700.0;
		if (H.P.Y < -800.0) H.P.Y += 1700.0;
		// Red de seguridad por si no hay piso abajo.
		const double Fondo = H.P.X > 655.0 && H.P.X < 1000.0 ? -16.5 : -1.5;
		if (H.P.Z < Fondo) { H.P.Z = Fondo; H.V.Z = 0.0; H.bApoyada = true; }
		if (H.bApoyada)
		{
			H.Vuelco *= 0.6f;
			if (H.V.SizeSquared2D() < 9.0) { H.bQuieta = true; H.Vuelco = 0.f; }
		}
		else
		{
			H.Giro += 290.f * Dt;
			H.Vuelco = FMath::Sin(FMath::DegreesToRadians(H.Giro * 1.3f)) * 60.f;
		}
		Hojas->UpdateInstanceTransform(i, FTransform(FRotator(H.Vuelco, H.Giro, H.Vuelco * 0.6f), H.P, FVector(0.075, 0.05, 1.0) * H.Talle), true, true, true);
	}
}

bool ACuadraCasa::DuchaPrendida()
{
	if ((RelojDucha -= GetWorld()->GetDeltaSeconds()) <= 0.f)
	{
		RelojDucha = 0.5f;
		bDucha = false;
		for (TActorIterator<ADucha> It(GetWorld()); It; ++It) bDucha |= It->bPrendido;
	}
	return bDucha;
}

void ACuadraCasa::Pisar(UInstancedStaticMeshComponent* En, int32& Cual, const FVector& P, float Yaw, int32 Lado)
{
	// El espejo del pie izquierdo sale de dar vuelta el ancho.
	En->UpdateInstanceTransform(Cual, FTransform(FRotator(0.f, Yaw, 0.f), P, FVector(0.27, 0.105 * Lado, 1.0)), true, true, true);
	Cual = (Cual + 1) % MaxHuellas;
}

void ACuadraCasa::TickHuellas(float Dt)
{
	const bool bBano = DuchaPrendida();
	for (TActorIterator<APersonajeCasa> It(GetWorld()); It; ++It)
	{
		const FVector P = It->GetActorLocation();
		FPie* Pie = Pies.Find(*It);
		if (!Pie)
		{
			Pies.Add(*It).Antes = P;
			continue;
		}
		const double Paso = FVector::Dist2D(P, Pie->Antes);
		const float Yaw = static_cast<float>((P - Pie->Antes).Rotation().Yaw);
		Pie->Antes = P;
		if (Paso > 100.0 || Paso < 0.01 || It->Postura != EPostura::DePie || FMath::Abs(It->GetVelocity().Z) > 60.0) continue;

		const ECuarto C = Casa::Cuarto(P);
		// La tierra de los canteros de la vereda: cinco, cada tres metros y medio.
		bool bTierra = false;
		for (int32 i = 0; i < 5; ++i) bTierra |= FMath::Abs(P.Y + 750.0 - i * 350.0) < 50.0 && FMath::Abs(P.X - 586.0) < 50.0;
		if (bTierra) Pie->Barro = FMath::Min(1.f, Pie->Barro + static_cast<float>(Paso) * 0.012f);
		if ((Lluvia > 0.25f && (C == ECuarto::Calle || C == ECuarto::Patio)) || (bBano && C == ECuarto::Bano && P.X > 190.0)) Pie->Agua = 1.f;

		if ((Pie->Acumulado += static_cast<float>(Paso)) < 42.f) continue;
		Pie->Acumulado = 0.f;
		Pie->Lado *= -1;
		const bool bBarro = Pie->Barro > 0.06f && !bTierra;
		if (!bBarro && Pie->Agua <= 0.06f) continue;
		FHitResult H;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(Huella), false, *It);
		const FVector Donde = P + FRotator(0.f, Yaw, 0.f).RotateVector(FVector(0.0, 9.0 * Pie->Lado, 0.0));
		if (!GetWorld()->LineTraceSingleByObjectType(H, Donde, Donde - FVector(0.0, 0.0, 130.0), FCollisionObjectQueryParams(ECC_WorldStatic), Q)) continue;
		if (bBarro)
		{
			Pisar(Barro, SigueBarro, H.ImpactPoint + FVector(0.0, 0.0, 0.25), Yaw, Pie->Lado);
			Pie->Barro = FMath::Max(0.f, Pie->Barro - 0.055f);
		}
		else
		{
			VidaAgua[SigueAgua] = 26.f;
			Pisar(Agua, SigueAgua, H.ImpactPoint + FVector(0.0, 0.0, 0.2), Yaw, Pie->Lado);
			Pie->Agua = FMath::Max(0.f, Pie->Agua - 0.05f);
		}
	}
	for (int32 i = 0; i < VidaAgua.Num(); ++i)
	{
		if (VidaAgua[i] > 0.f && (VidaAgua[i] -= Dt) <= 0.f) Agua->UpdateInstanceTransform(i, Nada, true, true, true);
	}
}

void ACuadraCasa::TickGotas(float Dt)
{
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (!PC || !PC->PlayerCameraManager) return;
	const FVector Ojo = PC->PlayerCameraManager->GetCameraLocation();

	// Adentro se oye apagada, contra el techo.
	if (Lluvia > 0.02f && !Ruido)
	{
		const FCapasCasa Nuevas = SinteCasa::NuevasCapas();
		Ruido = SinteCasa::Agregar(Nuevas, {1.f}, EOndaCasa::Ruido, 2600.f);
		Chapa = SinteCasa::Agregar(Nuevas, {1.f}, EOndaCasa::Ruido, 900.f, 1.6f);
		Capas = Nuevas;
		Sonido = SinteCasa::Continuo(this, Nuevas);
	}
	if (Ruido)
	{
		const bool bBajoTecho = TechoEn(Ojo.X, Ojo.Y) > Ojo.Z;
		Ruido->Ganancia = Lluvia * (bBajoTecho ? 0.05f : 0.11f) * UAjustesCasa::Volumen(ECanalCasa::Efectos) * UAjustesCasa::Mis().Op.LluviaVolumen;
		Ruido->Corte = bBajoTecho ? 700.f : 3400.f;
		Ruido->Tau = 0.4f;
		// El repiqueteo grave de la chapa y los techos, que adentro es lo que más se oye.
		Chapa->Ganancia = Lluvia * (bBajoTecho ? 0.12f : 0.045f) * UAjustesCasa::Volumen(ECanalCasa::Efectos) * UAjustesCasa::Mis().Op.LluviaVolumen;
		Chapa->Corte = bBajoTecho ? 420.f : 950.f;
		Chapa->Tau = 0.6f;
	}

	const bool bVer = Lluvia > 0.02f && G.Num() > 0;
	if (Gotas->IsVisible() != bVer) Gotas->SetVisibility(bVer);
	if (!bVer) return;

	constexpr double Radio = 850.0, Alto = 900.0;
	const int32 Vivas = FMath::Min(G.Num(), FMath::CeilToInt(G.Num() * Lluvia * 0.67f * UAjustesCasa::Mis().Op.LluviaGotas));
	// Cae inclinada según el viento, y las gotas lejanas son más largas.
	const double Ladeo = FMath::Clamp(Viento * 0.35, -130.0, 130.0);
	const FQuat Caida = FRotationMatrix::MakeFromZ(FVector(0.0, -Ladeo, 1250.0)).ToQuat();
	TArray<FTransform> T;
	T.Reserve(G.Num());
	for (int32 i = 0; i < G.Num(); ++i)
	{
		FGota& D = G[i];
		D.P.Z -= 1250.0 * Dt;
		D.P.Y += Ladeo * Dt;
		// Al tocar algo deja un salpicón.
		if (i < Vivas && Salpicos.Num() > 0 && D.P.Z <= D.Techo && D.P.Z > D.Techo - 1250.0 * Dt - 1.0 && FVector::DistSquared2D(D.P, Ojo) < FMath::Square(600.0))
		{
			Salpicos[SigueSalpico] = {FVector(D.P.X, D.P.Y, D.Techo + 0.6), 0.f};
			SigueSalpico = (SigueSalpico + 1) % Salpicos.Num();
		}
		const bool bLejos = FMath::Abs(D.P.X - Ojo.X) > Radio || FMath::Abs(D.P.Y - Ojo.Y) > Radio;
		if (i < Vivas && (bLejos || D.P.Z < FMath::Max<double>(D.Techo, Ojo.Z - 500.0)))
		{
			D.P = Ojo + FVector(FMath::FRandRange(-Radio, Radio), FMath::FRandRange(-Radio, Radio), FMath::FRandRange(0.0, Alto));
			D.Techo = TechoEn(D.P.X, D.P.Y);
		}
		const bool bMuestra = i < Vivas && D.P.Z > D.Techo;
		T.Add(bMuestra ? FTransform(Caida, D.P, FVector(0.0013, 0.0013, 0.34 + 0.34 * ((i * 37) % 10) / 10.0)) : Nada);
	}
	Gotas->BatchUpdateInstancesTransforms(0, T, true, true, true);
}

/* ---- charcos ---- */

/** Elige lugares planos y a cielo abierto en la vereda, la calle y el patio. */
void ACuadraCasa::BuscarCharcos()
{
	FRandomStream R(64);
	auto Probar = [&](double X0, double X1, double Y0, double Y1, float Tope, int32 Cuantos)
	{
		for (int32 Vez = 0, Van = 0; Vez < Cuantos * 12 && Van < Cuantos; ++Vez)
		{
			FCharco C;
			C.P = FVector(R.FRandRange(X0, X1), R.FRandRange(Y0, Y1), 0.0);
			C.Talle = R.FRandRange(0.35f, 1.f) * Tope;
			const float Z = TechoEn(C.P.X, C.P.Y);
			if (Z > 6.f || Z < -30.f) continue;
			bool bPlano = true;
			const double M = C.Talle * 50.0;
			for (const FVector2D& D : {FVector2D(M, 0), FVector2D(-M, 0), FVector2D(0, M), FVector2D(0, -M)}) bPlano &= FMath::Abs(TechoEn(C.P.X + D.X, C.P.Y + D.Y) - Z) < 0.8f;
			if (!bPlano || Lugares.ContainsByPredicate([&](const FCharco& O) { return FVector::DistSquared2D(O.P, C.P) < FMath::Square((O.Talle + C.Talle) * 42.0); })) continue;
			C.P.Z = Z + 0.35;
			C.Giro = R.FRandRange(0.f, 360.f);
			C.Desde = R.FRandRange(0.f, 0.45f);
			Lugares.Add(C);
			++Van;
		}
	};
	Probar(385.0, 630.0, -1500.0, 1500.0, 1.5f, 24);
	Probar(665.0, 990.0, -1800.0, 1800.0, 2.8f, 26);
	Probar(-945.0, -575.0, -430.0, -110.0, 1.4f, 9);
	TArray<FTransform> T;
	T.Init(Nada, Lugares.Num());
	if (T.Num() > 0) Charcos->AddInstances(T, false, true);
}

void ACuadraCasa::TickCharcos(float Dt)
{
	const FOpcionesCasa& Op = UAjustesCasa::Mis().Op;
	const float Ve = Mojado * Op.LluviaCharcos;
	if (Espejo) Espejo->SetScalarParameterValue(TEXT("Lluvia"), Lluvia * Op.LluviaOndas);
	if (Lugares.Num() > 0 && (RelojCharcos -= Dt) <= 0.f)
	{
		RelojCharcos = 0.2f;
		if (!FMath::IsNearlyEqual(Ve, MojadoVisto, 0.0005f))
		{
			MojadoVisto = Ve;
			Charcos->SetVisibility(Ve > 0.01f);
			TArray<FTransform> T;
			for (const FCharco& C : Lugares)
			{
				// No crecen todos a la vez: primero los bajos.
				const float K = FMath::Clamp((Ve - C.Desde * 0.6f) / 0.7f, 0.f, 1.4f);
				T.Add(K > 0.02f ? FTransform(FRotator(0.f, C.Giro, 0.f), C.P, FVector(C.Talle * FMath::Sqrt(K), C.Talle * FMath::Sqrt(K) * 0.72f, 1.f)) : Nada);
			}
			Charcos->BatchUpdateInstancesTransforms(0, T, true, true, true);
		}
	}

	if (Salpicos.Num() == 0) return;
	const bool bVer = Lluvia > 0.02f;
	if (Salpica->IsVisible() != bVer) Salpica->SetVisibility(bVer);
	if (!bVer) return;
	TArray<FTransform> T;
	T.Reserve(Salpicos.Num());
	for (FSalpico& E : Salpicos)
	{
		E.Vida += Dt / 0.24f;
		const double K = E.Vida;
		T.Add(K < 1.0 ? FTransform(FQuat::Identity, E.P, FVector(0.012 + 0.085 * K, 0.012 + 0.085 * K, 1.0)) : Nada);
	}
	Salpica->BatchUpdateInstancesTransforms(0, T, true, true, true);
}

/* ---- tormenta ---- */

void ACuadraCasa::Rayo_Implementation(float Lejos)
{
	Destello = 1.f;
	LejosRayo = Lejos;
	Trueno = 0.25f + Lejos * 3.2f;
	if (Refucilo) Refucilo->SetWorldRotation(FRotator(FMath::FRandRange(-62.f, -32.f), FMath::FRandRange(0.f, 360.f), 0.f));
}

void ACuadraCasa::TickTormenta(float Dt)
{
	if (HasAuthority() && Lluvia > 0.75f && (RelojRayo -= Dt) <= 0.f)
	{
		RelojRayo = FMath::FRandRange(9.f, 34.f);
		Rayo(FMath::FRand());
	}
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (!PC || !PC->PlayerCameraManager) return;
	const FVector Ojo = PC->PlayerCameraManager->GetCameraLocation();

	// Las cortinas sólo a cielo abierto: adentro de una pieza se verían flotando.
	const bool bAbierto = TechoEn(Ojo.X, Ojo.Y) < Ojo.Z;
	Cubierto = FMath::FInterpConstantTo(Cubierto, bAbierto ? 1.f : 0.f, Dt, 3.5f);
	const float Densa = Lluvia * Cubierto * UAjustesCasa::Mis().Op.LluviaGotas;
	for (UStaticMeshComponent* K : Telones)
	{
		if (K->IsVisible() != (Densa > 0.01f)) K->SetVisibility(Densa > 0.01f);
		K->SetWorldLocationAndRotation(Ojo, FRotator(0.f, 0.f, FMath::Clamp(Viento * 0.014f, -6.f, 6.f)));
	}
	for (UDecalComponent* K : Brillos)
	{
		if (K->IsVisible() != (Mojado > 0.01f)) K->SetVisibility(Mojado > 0.01f);
	}
	for (UMaterialInstanceDynamic* D : Espejos)
	{
		D->SetScalarParameterValue(TEXT("Lluvia"), Densa);
		// El piso se moja mucho antes de que se junten charcos.
		D->SetScalarParameterValue(TEXT("Mojado"), FMath::Min(1.f, Mojado * 4.f));
	}

	// El cielo se cierra y la niebla sube.
	for (TActorIterator<ACieloCasa> It(GetWorld()); It; ++It)
	{
		It->Nublado = Lluvia;
		It->Niebla->SetFogDensity(0.006f + 0.022f * Lluvia);
	}

	if (Destello > 0.f && Refucilo)
	{
		Destello = FMath::Max(0.f, Destello - Dt / 0.55f);
		// Dos o tres parpadeos seguidos, como los de verdad.
		const float F = FMath::Square(Destello) * (FMath::Sin(Destello * 31.f) > -0.25f ? 1.f : 0.12f);
		Refucilo->SetVisibility(Destello > 0.f);
		Refucilo->SetIntensity(F * FMath::Lerp(420.f, 110.f, LejosRayo));
	}
	if (Trueno > 0.f && (Trueno -= Dt) <= 0.f)
	{
		const float V = FMath::Lerp(1.f, 0.4f, LejosRayo) * UAjustesCasa::Mis().Op.LluviaVolumen;
		TArray<FNotaCasa> N = {FNotaCasa::Soplo(4.2f, 130.f, 42.f, V, 0.8f, 0.05f), FNotaCasa::Soplo(2.4f, 260.f, 70.f, V * 0.55f, 0.9f, 0.35f), FNotaCasa::Soplo(1.6f, 90.f, 50.f, V * 0.7f, 0.9f, 1.7f)};
		if (LejosRayo < 0.35f) N.Add(FNotaCasa::Soplo(0.35f, 2400.f, 260.f, V * 0.8f, 0.7f));
		SinteCasa::Tocar(this, N, UAjustesCasa::Volumen(ECanalCasa::Efectos));
	}
}
