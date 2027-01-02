#include "Interfaz/GuardadoCasa.h"

#include "Camera/PlayerCameraManager.h"
#include "Casa/PiezaMovil.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Kismet/GameplayStatics.h"
#include "Nucleo/EstadoCasa.h"
#include "Nucleo/PersonajeCasa.h"
#include "Objetos/InventarioCasa.h"
#include "Objetos/ObjetoCasa.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"
#include "Serialization/ObjectAndNameAsStringProxyArchive.h"
#include "TimerManager.h"

namespace GuardadoCasaPriv
{
	static const FName Etiqueta(TEXT("Guardar"));

	/** Lee y escribe sólo lo marcado SaveGame, y lo escribe siempre: un frasco vacío vale cero, igual que de fábrica. */
	struct FArchivo : public FObjectAndNameAsStringProxyArchive
	{
		FArchivo(FArchive& Ar, bool bCargarSiFalta) : FObjectAndNameAsStringProxyArchive(Ar, bCargarSiFalta)
		{
			ArIsSaveGame = true;
			ArNoDelta = true;
		}
	};

	static void LeerDatos(AActor* A, const TArray<uint8>& Datos)
	{
		if (Datos.Num() == 0) return;
		FMemoryReader Lector(Datos);
		FArchivo Ar(Lector, true);
		A->Serialize(Ar);
	}

	/** Lo que lleva cada uno en sus lugares. */
	static TMap<const AActor*, const APersonajeCasa*> Llevados(UWorld* W)
	{
		TMap<const AActor*, const APersonajeCasa*> M;
		for (TActorIterator<APersonajeCasa> It(W); It; ++It)
		{
			for (int32 i = 0; i < UInventarioCasa::Lugares; ++i)
			{
				if (const AObjetoCasa* O = It->Inventario->EnLugar(i)) M.Add(O, *It);
			}
		}
		return M;
	}

	static FString NombreJugador(const APersonajeCasa* P)
	{
		const APlayerState* J = P->GetPlayerState();
		return J ? J->GetPlayerName() : FString();
	}
}

bool UPartidaCasa::Migrar()
{
	if (Version > VersionActual) return false;
	if (Version < 1)
	{
		// Archivos sin número, de antes del formato 1: las térmicas podían venir en cero.
		if (Termicas == 0) Termicas = 0x1F;
		Version = 1;
	}
	// El próximo cambio de formato va acá: if (Version < 2) { ...; Version = 2; }

	Hora = FMath::IsFinite(Hora) && Hora >= 0.f && Hora < 24.f ? Hora : 6.f;
	Noche = FMath::Max(0, Noche);
	Termicas &= 0x1F;
	for (TPair<FString, float>& V : Vidas) V.Value = FMath::IsFinite(V.Value) ? FMath::Clamp(V.Value, 0.05f, 1.f) : 1.f;
	return true;
}

bool UGuardadoCasa::DoesSupportWorldType(const EWorldType::Type Tipo) const
{
	return Tipo == EWorldType::Game || Tipo == EWorldType::PIE;
}

FString UGuardadoCasa::Ranura()
{
	return GIsEditor ? TEXT("MiCasa_Editor") : TEXT("MiCasa");
}

bool UGuardadoCasa::Hay()
{
	return UGameplayStatics::DoesSaveGameExist(Ranura(), 0);
}

void UGuardadoCasa::Borrar()
{
	UGameplayStatics::DeleteGameInSlot(Ranura(), 0);
}

UPartidaCasa* UGuardadoCasa::Leer()
{
	UPartidaCasa* G = Hay() ? Cast<UPartidaCasa>(UGameplayStatics::LoadGameFromSlot(Ranura(), 0)) : nullptr;
	return G && G->Migrar() ? G : nullptr;
}

void UGuardadoCasa::OnWorldBeginPlay(UWorld& Mundo)
{
	Super::OnWorldBeginPlay(Mundo);
	if (Mundo.GetNetMode() == NM_Client) return;
	if (AEstadoCasa* S = Mundo.GetGameState<AEstadoCasa>()) S->AlAmanecer.AddUObject(this, &UGuardadoCasa::AlAmanecer);
}

void UGuardadoCasa::AlAmanecer(int32)
{
	// Un momento después, para que los demás terminen lo que hacen al amanecer.
	FTimerHandle T;
	GetWorld()->GetTimerManager().SetTimer(T, FTimerDelegate::CreateWeakLambda(this, [this] { Guardar(); }), 1.f, false);
}

bool UGuardadoCasa::Guardar()
{
	UWorld* W = GetWorld();
	const AEstadoCasa* S = AEstadoCasa::De(this);
	if (!W || !S || !S->HasAuthority()) return false;

	UPartidaCasa* G = NewObject<UPartidaCasa>();
	G->Version = UPartidaCasa::VersionActual;
	G->Hora = S->Hora();
	G->Noche = S->GetNoche();
	G->Termicas = 0;
	for (uint8 i = 0; i < static_cast<uint8>(ECircuito::Ninguno); ++i)
	{
		if (S->TermicaArriba(static_cast<ECircuito>(i))) G->Termicas |= static_cast<uint8>(1 << i);
	}
	G->Pruebas = S->Pruebas;
	G->Cuaderno = S->Cuaderno;

	for (TActorIterator<APersonajeCasa> It(W); It; ++It)
	{
		if (!It->IsPlayerControlled()) continue;
		const FString Nombre = GuardadoCasaPriv::NombreJugador(*It);
		G->Vidas.Add(Nombre, It->Vida);
		if (It->IsLocallyControlled()) G->Anfitrion = Nombre;
	}
	for (TActorIterator<APiezaMovil> It(W); It; ++It)
	{
		FPiezaGuardada& P = G->Piezas.AddDefaulted_GetRef();
		P.Nombre = It->GetFName();
		P.Clave = It->Clave;
		P.bAbierta = It->EstaAbierta();
		P.Traba = It->MotivoTraba.ToString();
	}
	const TMap<const AActor*, const APersonajeCasa*> Llevados = GuardadoCasaPriv::Llevados(W);
	for (TActorIterator<AActor> It(W); It; ++It)
	{
		AActor* A = *It;
		if (!A->ActorHasTag(GuardadoCasaPriv::Etiqueta) || A->IsActorBeingDestroyed()) continue;
		FObjetoGuardado& O = G->Objetos.AddDefaulted_GetRef();
		O.Nombre = A->GetFName();
		O.Clase = FSoftClassPath(A->GetClass());
		O.Donde = A->GetActorTransform();
		// Lo que llevaba alguien queda en el piso, a sus pies.
		const AObjetoCasa* Cosa = Cast<AObjetoCasa>(A);
		if (const APersonajeCasa* const* P = Llevados.Find(A))
		{
			const float Giro = G->Objetos.Num() * 70.f;
			O.Donde.SetLocation((*P)->GetActorLocation() + FRotator(0.f, Giro, 0.f).Vector() * 30.f);
		}
		else if (Cosa)
		{
			O.bFijo = Cosa->GetEstado() == EEstadoObjeto::Fijo;
			const AActor* Bolso = Cosa->GetEstado() == EEstadoObjeto::Guardado ? Cosa->GetAttachParentActor() : nullptr;
			if (Bolso) O.Dentro = Bolso->GetFName();
		}
		FMemoryWriter Escritor(O.Datos);
		GuardadoCasaPriv::FArchivo Ar(Escritor, false);
		A->Serialize(Ar);
	}

	UGameplayStatics::AsyncSaveGameToSlot(G, Ranura(), 0, FAsyncSaveGameToSlotDelegate::CreateLambda([](const FString& Nombre, const int32, bool bBien)
	{
		if (bBien)
		{
			UE_LOG(LogMiCasa, Log, TEXT("Partida guardada en %s"), *Nombre);
		}
		else
		{
			UE_LOG(LogMiCasa, Error, TEXT("No se pudo guardar la partida en %s"), *Nombre);
		}
	}));
	return true;
}

bool UGuardadoCasa::Cargar()
{
	UWorld* W = GetWorld();
	AEstadoCasa* S = AEstadoCasa::De(this);
	UPartidaCasa* G = S && S->HasAuthority() ? Leer() : nullptr;
	if (!W || !G) return false;
	Pendiente = G;

	S->PonerHora(G->Hora, G->Noche);
	for (uint8 i = 0; i < static_cast<uint8>(ECircuito::Ninguno); ++i)
	{
		S->PonerTermica(static_cast<ECircuito>(i), (G->Termicas & (1 << i)) != 0);
	}
	S->Pruebas = G->Pruebas;
	S->Cuaderno = G->Cuaderno;

	// Primero puertas y cajones; recién cuando terminan de moverse, las cosas. Al revés, el cajón se las llevaría.
	for (TActorIterator<APiezaMovil> It(W); It; ++It)
	{
		APiezaMovil* A = *It;
		const FPiezaGuardada* P = G->Piezas.FindByPredicate([A](const FPiezaGuardada& X) { return X.Nombre == A->GetFName(); });
		if (!P && !A->Clave.IsNone()) P = G->Piezas.FindByPredicate([A](const FPiezaGuardada& X) { return X.Clave == A->Clave; });
		if (!P) continue;
		A->Trabar(FText::GetEmpty());
		A->Abrir(P->bAbierta, nullptr, true);
		A->Trabar(FText::FromString(P->Traba));
	}
	if (APlayerController* PC = W->GetFirstPlayerController())
	{
		if (PC->PlayerCameraManager) PC->PlayerCameraManager->StartCameraFade(1.f, 0.f, 3.f, FLinearColor::Black, false, false);
	}
	FTimerHandle T;
	W->GetTimerManager().SetTimer(T, this, &UGuardadoCasa::PonerObjetos, 2.f, false);
	W->GetTimerManager().SetTimer(RelojVidas, this, &UGuardadoCasa::PonerVidas, 1.f, true, 0.1f);
	return true;
}

void UGuardadoCasa::PonerObjetos()
{
	UWorld* W = GetWorld();
	if (!W || !Pendiente) return;

	const TMap<const AActor*, const APersonajeCasa*> Llevados = GuardadoCasaPriv::Llevados(W);
	TMap<FName, AActor*> Estan, Puestos;
	for (TActorIterator<AActor> It(W); It; ++It)
	{
		if (It->ActorHasTag(GuardadoCasaPriv::Etiqueta) && !Llevados.Contains(*It)) Estan.Add(It->GetFName(), *It);
	}
	for (const FObjetoGuardado& O : Pendiente->Objetos)
	{
		UClass* Clase = O.Clase.TryLoadClass<AActor>();
		if (!Clase) continue;
		AActor* A = Estan.FindRef(O.Nombre);
		if (A && A->GetClass() == Clase)
		{
			Estan.Remove(O.Nombre);
			GuardadoCasaPriv::LeerDatos(A, O.Datos);
			A->OnConstruction(O.Donde); // por si en la partida era otra cosa (vela ablandada, lata llena)
		}
		else
		{
			// Los datos van antes de BeginPlay, que los necesita, y después, porque los pisa.
			A = W->SpawnActorDeferred<AActor>(Clase, O.Donde, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
			if (!A) continue;
			GuardadoCasaPriv::LeerDatos(A, O.Datos);
			A->Tags.AddUnique(GuardadoCasaPriv::Etiqueta);
			A->FinishSpawning(O.Donde);
			GuardadoCasaPriv::LeerDatos(A, O.Datos);
		}
		AObjetoCasa* Cosa = Cast<AObjetoCasa>(A);
		if (Cosa && Cosa->GetEstado() != EEstadoObjeto::Suelto && !(O.bFijo && Cosa->GetEstado() == EEstadoObjeto::Fijo)) Cosa->Liberar(O.Donde.GetLocation(), FVector::ZeroVector);
		A->SetActorTransform(O.Donde, false, nullptr, ETeleportType::TeleportPhysics);
		A->ForceNetUpdate();
		Puestos.Add(O.Nombre, A);
	}
	for (const FObjetoGuardado& O : Pendiente->Objetos)
	{
		AObjetoCasa* Cosa = O.Dentro.IsNone() ? nullptr : Cast<AObjetoCasa>(Puestos.FindRef(O.Nombre));
		AActor* Bolso = Cosa ? Puestos.FindRef(O.Dentro) : nullptr;
		if (Bolso) Cosa->Guardar(Bolso);
	}
	// Lo que no figura en la partida ya se había gastado.
	for (const TPair<FName, AActor*>& Resto : Estan)
	{
		if (IsValid(Resto.Value)) Resto.Value->Destroy();
	}
}

void UGuardadoCasa::PonerVidas()
{
	UWorld* W = GetWorld();
	if (!W) return;
	if (!Pendiente || Pendiente->Vidas.Num() == 0)
	{
		W->GetTimerManager().ClearTimer(RelojVidas);
		return;
	}
	// Los amigos entran después: cada uno recupera lo suyo una sola vez, cuando aparece.
	for (TActorIterator<APersonajeCasa> It(W); It; ++It)
	{
		if (!It->IsPlayerControlled()) continue;
		const FString Nombre = It->IsLocallyControlled() ? Pendiente->Anfitrion : GuardadoCasaPriv::NombreJugador(*It);
		float V = 1.f;
		if (Pendiente->Vidas.RemoveAndCopyValue(Nombre, V)) It->Vida = V;
	}
}
