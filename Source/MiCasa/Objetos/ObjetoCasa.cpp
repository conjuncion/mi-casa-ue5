#include "Objetos/ObjetoCasa.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Mecanicas/Reacciones.h"
#include "Net/UnrealNetwork.h"
#include "Nucleo/CasaTipos.h"
#include "Nucleo/EstadoCasa.h"
#include "Nucleo/PersonajeCasa.h"
#include "Objetos/CatalogoObjetos.h"
#include "Objetos/InventarioCasa.h"
#include "UObject/ConstructorHelpers.h"

AObjetoCasa::AObjetoCasa()
{
	bReplicates = true;
	SetReplicateMovement(true);
	Malla = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Malla"));
	SetRootComponent(Malla);
	Malla->SetMobility(EComponentMobility::Movable);
	Malla->SetCollisionProfileName(TEXT("PhysicsActor"));
	Malla->BodyInstance.bUseCCD = true;
	Malla->SetNotifyRigidBodyCollision(true);
	Malla->SetLinearDamping(0.1f);
	Malla->SetAngularDamping(0.6f);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CuboMotor(TEXT("/Engine/BasicShapes/Cube.Cube"));
	Cubo = CuboMotor.Object;
}

AObjetoCasa* AObjetoCasa::Crear(UWorld* Mundo, FName NuevoTipo, const FVector& Donde, const FRotator& Giro)
{
	if (!Mundo || Mundo->GetNetMode() == NM_Client) return nullptr;
	const FTransform T(Giro, Donde);
	AObjetoCasa* O = Mundo->SpawnActorDeferred<AObjetoCasa>(AObjetoCasa::StaticClass(), T, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!O) return nullptr;
	O->Tipo = NuevoTipo;
	O->FinishSpawning(T);
	return O;
}

void AObjetoCasa::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AObjetoCasa, Tipo);
	DOREPLIFETIME(AObjetoCasa, Propiedades);
	DOREPLIFETIME(AObjetoCasa, Contenido);
	DOREPLIFETIME(AObjetoCasa, Temperatura);
	DOREPLIFETIME(AObjetoCasa, Usos);
	DOREPLIFETIME(AObjetoCasa, Desgaste);
	DOREPLIFETIME(AObjetoCasa, Copia);
	DOREPLIFETIME(AObjetoCasa, Vinculo);
	DOREPLIFETIME(AObjetoCasa, bPegado);
	DOREPLIFETIME(AObjetoCasa, Estado);
}

const FFilaObjeto& AObjetoCasa::Fila() const { return Catalogo::Buscar(Tipo); }

void AObjetoCasa::OnConstruction(const FTransform& T)
{
	Super::OnConstruction(T);
	AplicarAspecto();
}

void AObjetoCasa::AplicarAspecto()
{
	if (!Tipo.IsNone() && !Catalogo::Defectos().Contains(Tipo))
	{
		const FName Limpio = Catalogo::TipoDe(Tipo.ToString());
		if (Catalogo::Defectos().Contains(Limpio)) Tipo = Limpio;
	}
	const FFilaObjeto& F = Fila();
	UStaticMesh* M = !MallaPropia.IsNull() ? MallaPropia.LoadSynchronous() : F.Malla.LoadSynchronous();
	static const FName Provisorio(TEXT("Provisorio"));
	if (M)
	{
		if (Tags.Remove(Provisorio) > 0) Malla->SetRelativeScale3D(FVector::OneVector);
		Malla->SetStaticMesh(M);
	}
	else
	{
		// Sin modelo todavía: un cubo del motor con la medida real, marcado como pendiente.
		Malla->SetStaticMesh(Cubo);
		Malla->SetRelativeScale3D(F.Tamano / 100.f);
		Tags.AddUnique(Provisorio);
	}
	Malla->SetMassOverrideInKg(NAME_None, F.Masa, true);
	// Lo chico no frena ni sale pateado; sillas, cajas y macetas sí estorban.
	Malla->SetCollisionResponseToChannel(ECC_Pawn, F.Masa < 2.f ? ECR_Ignore : ECR_Block);
}

void AObjetoCasa::CargarFila()
{
	const FFilaObjeto& F = Fila();
	Propiedades = F.Propiedades;
	Propiedades.AddTag(UsoTags::Objeto);
	Contenido.Que = F.Contenido;
	Contenido.Cuanto = F.Cuanto;
	Usos = F.Usos;
}

void AObjetoCasa::BeginPlay()
{
	Super::BeginPlay();
	if (HasAuthority())
	{
		CargarFila();
		Malla->OnComponentHit.AddDynamic(this, &AObjetoCasa::AlGolpear);
		for (const FName& Cosa : TraeAdentro)
		{
			if (AObjetoCasa* O = Crear(GetWorld(), Cosa, GetActorLocation())) O->Guardar(this);
		}
	}
	if (HasAuthority() && bQuieto && Estado == EEstadoObjeto::Suelto) PonerEstado(EEstadoObjeto::Fijo);
	else AplicarEstado();
}

void AObjetoCasa::Destroyed()
{
	// Un bolso que se quema deja caer lo que tenía.
	if (HasAuthority() && GetWorld() && GetWorld()->IsGameWorld())
	{
		for (AObjetoCasa* O : Adentro()) O->Liberar(GetActorLocation(), FVector::ZeroVector);
	}
	Super::Destroyed();
}

void AObjetoCasa::OnRep_Tipo()
{
	AplicarAspecto();
}

void AObjetoCasa::Cambiar(FName NuevoTipo)
{
	Tipo = NuevoTipo;
	AplicarAspecto();
	CargarFila();
	ForceNetUpdate();
}

void AObjetoCasa::Gastar()
{
	if (Usos > 0 && --Usos == 0) Destroy();
}

/* ---- estado físico: suelto, fijo, en la mano o guardado ---- */

void AObjetoCasa::PonerEstado(EEstadoObjeto Nuevo)
{
	Estado = Nuevo;
	// En la mano lo ubica cada máquina; suelto manda la física del servidor.
	SetReplicateMovement(!EstaEnMano());
	AplicarEstado();
	ForceNetUpdate();
}

void AObjetoCasa::AplicarEstado()
{
	const bool bSuelto = Estado == EEstadoObjeto::Suelto;
	// Lo encintado a algo que llevás no tapa la mirada ni empuja.
	const bool bColgado = Cast<AObjetoCasa>(GetAttachParentActor()) != nullptr;
	if (!bSuelto) Malla->SetSimulatePhysics(false);
	SetActorEnableCollision(bSuelto || (Estado == EEstadoObjeto::Fijo && !bColgado));
	if (HasAuthority()) SetActorHiddenInGame(Estado == EEstadoObjeto::Guardado);
	if (bSuelto && !Malla->IsSimulatingPhysics()) Malla->SetSimulatePhysics(true);
}

void AObjetoCasa::Anclar(USceneComponent* A)
{
	if (!HasAuthority() || !A) return;
	Malla->SetSimulatePhysics(false);
	AttachToComponent(A, FAttachmentTransformRules::KeepWorldTransform);
	PonerEstado(EEstadoObjeto::Fijo);
}

void AObjetoCasa::Desanclar()
{
	if (!HasAuthority() || bPegado || Estado != EEstadoObjeto::Fijo) return;
	DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	PonerEstado(EEstadoObjeto::Suelto);
}

void AObjetoCasa::Llevar(bool bALaVista)
{
	if (!HasAuthority()) return;
	bPegado = false;
	Malla->SetSimulatePhysics(false);
	DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	PonerEstado(bALaVista ? EEstadoObjeto::EnMano : EEstadoObjeto::Guardado);
}

void AObjetoCasa::Guardar(AActor* En)
{
	if (!HasAuthority() || !En) return;
	Malla->SetSimulatePhysics(false);
	SetActorLocation(En->GetActorLocation(), false, nullptr, ETeleportType::TeleportPhysics);
	AttachToComponent(En->GetRootComponent(), FAttachmentTransformRules::KeepWorldTransform);
	PonerEstado(EEstadoObjeto::Guardado);
}

void AObjetoCasa::Liberar(const FVector& Donde, const FVector& Velocidad)
{
	if (!HasAuthority()) return;
	bPegado = false;
	DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	SetActorLocation(Donde, false, nullptr, ETeleportType::TeleportPhysics);
	PonerEstado(EEstadoObjeto::Suelto);
	Malla->SetPhysicsLinearVelocity(Velocidad);
}

/* ---- nombres ---- */

FString AObjetoCasa::NombreCorto() const
{
	if (!Copia.IsNone() && Es(UsoTags::Llave)) return TEXT("copia de ") + Catalogo::Buscar(Copia).Nombre.ToString().ToLower();
	const FText& N = Fila().Nombre;
	return N.IsEmpty() ? Tipo.ToString() : N.ToString().ToLower();
}

FText AObjetoCasa::NombreVisible() const
{
	FString N = NombreCorto();
	if (!N.IsEmpty()) N[0] = FChar::ToUpper(N[0]);
	const int32 Grados = FMath::RoundToInt(Temperatura);
	if (Es(UsoTags::Crisol)) N += Contenido.Cuanto > 0.f ? FString::Printf(TEXT(" · %d de metal · %d °C"), FMath::RoundToInt(Contenido.Cuanto), Grados) : TEXT(" vacío");
	else if (Es(UsoTags::Masilla) && !Copia.IsNone()) N += TEXT(" con molde de ") + Catalogo::Buscar(Copia).Nombre.ToString().ToLower();
	else if (Es(UsoTags::Recipiente)) N += Contenido.HayAgua() ? FString::Printf(TEXT(" con agua a %d °C"), Grados) : TEXT("");
	else if (Es(UsoTags::APilas)) N += Contenido.Cuanto > 0.02f ? FString::Printf(TEXT(" · pila %d %%"), FMath::RoundToInt(Contenido.Cuanto * 100.f)) : TEXT(" sin pilas");
	else if (Es(CasaTags::Presion)) N += Contenido.Cuanto > 0.03f ? TEXT("") : TEXT(" (vacío)");
	else if (Usos > 0) N += FString::Printf(TEXT(" (%d)"), Usos);
	if (Es(CasaTags::Mojado)) N += TEXT(", mojado");
	return FText::FromString(N);
}

FText AObjetoCasa::TextoUsar_Implementation(const APersonajeCasa*) const
{
	const int32 Capacidad = Fila().Capacidad;
	if (Capacidad > 0)
	{
		const TArray<AObjetoCasa*> Cosas = Adentro();
		if (Cosas.Num() > 0) return FText::Format(INVTEXT("Sacar {0} de {1} ({2}/{3})"), FText::FromString(Cosas.Last()->NombreCorto()), FText::FromString(NombreCorto()), Cosas.Num(), Capacidad);
	}
	return FText::Format(Es(CasaTags::Pesado) ? INVTEXT("Arrastrar: {0}") : INVTEXT("Agarrar: {0}"), NombreVisible());
}

void AObjetoCasa::Usar_Implementation(APersonajeCasa* Quien)
{
	if (!Quien || EstaEnMano()) return;
	const TArray<AObjetoCasa*> Cosas = Adentro();
	if (Cosas.Num() > 0)
	{
		Cosas.Last()->Liberar(GetActorLocation() + FVector(0.f, 0.f, 25.f), FVector::ZeroVector);
		Quien->Inventario->Agarrar(Cosas.Last());
		return;
	}
	Quien->Inventario->Agarrar(this);
}

TArray<AObjetoCasa*> AObjetoCasa::Adentro() const
{
	TArray<AObjetoCasa*> R;
	if (!Es(UsoTags::Contenedor)) return R;
	TArray<AActor*> Hijos;
	GetAttachedActors(Hijos);
	for (AActor* H : Hijos)
	{
		AObjetoCasa* O = Cast<AObjetoCasa>(H);
		if (O && O->Estado == EEstadoObjeto::Guardado) R.Add(O);
	}
	return R;
}

float AObjetoCasa::Radio() const { return Malla->Bounds.SphereRadius * 0.6f; }

/* ---- golpes ---- */

void AObjetoCasa::AlGolpear(UPrimitiveComponent*, AActor* Otro, UPrimitiveComponent* OtroCuerpo, FVector Impulso, const FHitResult&)
{
	const float Fuerza = Impulso.Size();
	const float Ahora = GetWorld()->GetTimeSeconds();
	const bool bPegajoso = Es(CasaTags::Pegajoso);
	if (!bPegajoso && (Fuerza < 60.f || Ahora - UltimoGolpe < 0.15f)) return;
	UltimoGolpe = Ahora;
	UReacciones* R = UReacciones::De(this);
	if (!R) return;
	// Un ladrillo desde un metro da unos 2200 kg·cm/s: se oye en toda la casa.
	if (AEstadoCasa* S = AEstadoCasa::De(this)) S->Ruido(GetActorLocation(), FMath::Min(Fuerza / 2800.f, 0.8f), this);
	Desgaste = FMath::Min(1.f, Desgaste + Fuerza / 200000.f);
	R->Efecto(EEfectoCasa::Golpe, GetActorLocation(), FVector::UpVector, FMath::Clamp(Fuerza / 1500.f, 0.1f, 1.5f));
	// Las reacciones pueden soltar o destruir cuerpos: se resuelven fuera del aviso de la física.
	const TWeakObjectPtr<AObjetoCasa> Yo(this);
	const TWeakObjectPtr<AActor> Con(Otro);
	const TWeakObjectPtr<USceneComponent> Cuerpo(OtroCuerpo);
	GetWorldTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(R, [R, Yo, Con, Cuerpo, Fuerza]
	{
		if (Yo.IsValid() && !Yo->EstaEnMano()) R->Tocar(Yo.Get(), Con.Get(), Cuerpo.Get(), Fuerza);
	}));
}
