#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "Nucleo/Interactuable.h"
#include "ObjetoCasa.generated.h"

class UStaticMesh;
class UPrimitiveComponent;
class UStaticMeshComponent;
struct FFilaObjeto;

UENUM(BlueprintType)
enum class EEstadoObjeto : uint8 { Suelto, Fijo, EnMano, Guardado };

/** Qué tiene adentro y cuánto: agua, gas, metal, pila o el molde de una llave. */
USTRUCT(BlueprintType)
struct MICASA_API FContenidoCasa
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, SaveGame, BlueprintReadOnly, Category = "Casa") FName Que;
	UPROPERTY(EditAnywhere, SaveGame, BlueprintReadOnly, Category = "Casa") float Cuanto = 0.f;

	bool Hay(FName Cosa) const { return Que == Cosa && Cuanto > 0.f; }
	bool HayAgua() const { return Cuanto > 0.f && (Que == TEXT("Agua") || Que == TEXT("AguaDormilon")); }
	void Vaciar() { Que = NAME_None; Cuanto = 0.f; }
};

/** Cualquier cosa que se agarra. El tipo decide malla, masa y propiedades; lo demás son reacciones. */
UCLASS()
class MICASA_API AObjetoCasa : public AActor, public IInteractuable
{
	GENERATED_BODY()

public:
	AObjetoCasa();
	static AObjetoCasa* Crear(UWorld* Mundo, FName NuevoTipo, const FVector& Donde, const FRotator& Giro = FRotator::ZeroRotator);

	virtual void OnConstruction(const FTransform& T) override;
	virtual void BeginPlay() override;
	virtual void Destroyed() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual FText TextoUsar_Implementation(const APersonajeCasa* Quien) const override;
	virtual void Usar_Implementation(APersonajeCasa* Quien) override;

	/** Servidor: apaga la física y lo cuelga conservando la posición. Viaja con A. */
	void Anclar(USceneComponent* A);
	/** Servidor: lo devuelve a la física. No despega lo que está pegado con pegamento o cinta. */
	void Desanclar();
	/** Servidor: lo lleva alguien, a la vista o en otro lugar del inventario. */
	void Llevar(bool bALaVista);
	/** Servidor: queda oculto adentro de un bolso. */
	void Guardar(AActor* En);
	/** Servidor: vuelve al mundo con una velocidad en cm/s. */
	void Liberar(const FVector& Donde, const FVector& Velocidad);
	/** Servidor: pasa a ser otra cosa (vela que se ablanda, lata que se llena). Conserva el lugar. */
	void Cambiar(FName NuevoTipo);
	/** Servidor: descuenta un uso y lo destruye si se terminó. */
	void Gastar();

	UFUNCTION(BlueprintPure, Category = "Casa") bool EstaEnMano() const { return Estado == EEstadoObjeto::EnMano || Estado == EEstadoObjeto::Guardado; }
	UFUNCTION(BlueprintPure, Category = "Casa") EEstadoObjeto GetEstado() const { return Estado; }
	UFUNCTION(BlueprintPure, Category = "Casa") FText NombreVisible() const;
	/** Nombre en minúscula, sin cantidades: para armar frases. */
	FString NombreCorto() const;
	bool Es(const FGameplayTag& P) const { return Propiedades.HasTag(P); }
	const FFilaObjeto& Fila() const;
	/** Lo que hay guardado adentro, si es un bolso. Sirve también en los clientes. */
	TArray<AObjetoCasa*> Adentro() const;
	/** Cerradura que abre: la suya o la de la llave copiada. */
	FName LlaveDe() const { return Copia.IsNone() ? Tipo : Copia; }
	float Radio() const;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Casa") TObjectPtr<UStaticMeshComponent> Malla;

	/** Identificador del catálogo. También acepta el nombre del plano: "Llave azul". */
	UPROPERTY(EditAnywhere, ReplicatedUsing = OnRep_Tipo, SaveGame, BlueprintReadOnly, Category = "Casa") FName Tipo;
	/** Si el mapa le pone una malla propia, gana sobre la del catálogo. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casa") TSoftObjectPtr<UStaticMesh> MallaPropia;
	/** Arranca apoyado o colgado donde está, sin física, hasta que alguien lo agarra. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casa") bool bQuieto = false;
	/** Tipos que trae adentro al empezar, si es un bolso. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casa") TArray<FName> TraeAdentro;

	UPROPERTY(Replicated, SaveGame, BlueprintReadOnly, Category = "Casa") FGameplayTagContainer Propiedades;
	UPROPERTY(Replicated, SaveGame, BlueprintReadOnly, Category = "Casa") FContenidoCasa Contenido;
	/** °C. */
	UPROPERTY(Replicated, SaveGame, BlueprintReadOnly, Category = "Casa") float Temperatura = 20.f;
	UPROPERTY(Replicated, SaveGame, BlueprintReadOnly, Category = "Casa") int32 Usos = 0;
	/** 0 nuevo, 1 roto. Lo suman los golpes. */
	UPROPERTY(Replicated, SaveGame, BlueprintReadOnly, Category = "Casa") float Desgaste = 0.f;
	/** Llave original, si es una copia o un molde. */
	UPROPERTY(Replicated, SaveGame, BlueprintReadOnly, Category = "Casa") FName Copia;
	/** Lo primero que se eligió con la cinta. */
	UPROPERTY(Replicated, Transient, BlueprintReadOnly, Category = "Casa") TObjectPtr<AActor> Vinculo;
	/** Pegado a algo: no se suelta al abrir la puerta o el cajón. */
	UPROPERTY(Replicated, SaveGame, BlueprintReadOnly, Category = "Casa") bool bPegado = false;

	/** Servidor, para las reglas de exposición. */
	FGameplayTag Ambiente;
	float Expuesto = 0.f;
	double UltimaExposicion = 0.0;
	/** Servidor: lo que escuchó la grabadora. */
	TArray<FString> CintaGrabada;
	float Espera = 0.f;

private:
	UFUNCTION() void OnRep_Tipo();
	UFUNCTION() void AplicarEstado();
	UFUNCTION() void AlGolpear(UPrimitiveComponent* Propio, AActor* Otro, UPrimitiveComponent* OtroCuerpo, FVector Impulso, const FHitResult& Golpe);
	void PonerEstado(EEstadoObjeto Nuevo);
	void AplicarAspecto();
	void CargarFila();

	UPROPERTY(ReplicatedUsing = AplicarEstado, Transient) EEstadoObjeto Estado = EEstadoObjeto::Suelto;
	UPROPERTY() TObjectPtr<UStaticMesh> Cubo;
	float UltimoGolpe = -10.f;
};
