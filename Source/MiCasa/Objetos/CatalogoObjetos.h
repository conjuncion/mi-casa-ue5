#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "GameplayTagContainer.h"
#include "NativeGameplayTags.h"
#include "CatalogoObjetos.generated.h"

class AActor;
class UStaticMesh;

/** Para qué sirve cada cosa. Junto con CasaTags arma las condiciones de las reacciones. */
namespace UsoTags
{
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Filo);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Golpe);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Barreta);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Cinta);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Pegamento);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Soga);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Llave);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Masilla);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Crisol);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Lata);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Recipiente);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Olla);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Vaso);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Termo);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Somnifero);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(AireFrio);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Congelando);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Pinza);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Pila);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(APilas);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Linterna);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Grabadora);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Sensor);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Handy);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Cable);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Lampara);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Comida);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Yerba);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Contenedor);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Apaga);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Pinta);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Cera);
	/** Vela prendida o grabadora grabando. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Encendido);
	/** La grabadora tiene algo para escuchar. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Grabado);
	// Lo que se mira o lo que rodea al objeto.
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Objeto);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Vehiculo);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Puerta);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Tabla);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Candado);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Enchufe);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Boca);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Gancho);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(FuenteAgua);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Mate);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Hornalla);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Horno);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Microondas);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Fuego);
}

/** Una fila por tipo de objeto. La tabla es opcional: lo que falte sale de Catalogo::Defectos. */
USTRUCT(BlueprintType)
struct MICASA_API FFilaObjeto : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casa") FText Nombre;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casa") float Masa = 0.4f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casa") FGameplayTagContainer Propiedades;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casa") TSoftObjectPtr<UStaticMesh> Malla;
	/** Centímetros. Sólo se usa para el cubo provisorio. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casa") FVector Tamano = FVector(10.f);
	/** °C a los que funde. Cero: no funde. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casa") float Fusion = 0.f;
	/** Porciones de metal que rinde en el crisol. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casa") int32 Porciones = 0;
	/** Segundos que arde hasta consumirse. Cero: no se quema. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casa") float Quema = 0.f;
	/** Veces que se puede usar. Cero: no se gasta. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casa") int32 Usos = 0;
	/** Lo que trae adentro: Gas, Pila… y cuánto (0 a 1, o porciones). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casa") FName Contenido;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casa") float Cuanto = 0.f;
	/** Pila o presión que gasta: por segundo en los aparatos, por uso en los aerosoles. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casa") float Gasto = 0.f;
	/** Cuántas cosas entran si es un bolso. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casa") int32 Capacidad = 0;
	/** °C por segundo al fuego y al aire, y tope. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casa") float Calienta = 20.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casa") float Enfria = 4.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casa") float Tope = 400.f;
};

/** Ajustes de DefaultGame.ini: [/Script/MiCasa.AjustesMecanicas]. Todo puede quedar vacío. */
UCLASS(Config = Game, DefaultConfig)
class MICASA_API UAjustesMecanicas : public UObject
{
	GENERATED_BODY()

public:
	UPROPERTY(Config, EditAnywhere, Category = "Casa") TSoftObjectPtr<UDataTable> TablaObjetos;
	/** Filas FReglaReaccion que se prueban antes que las de fábrica. */
	UPROPERTY(Config, EditAnywhere, Category = "Casa") TSoftObjectPtr<UDataTable> TablaReglas;
	UPROPERTY(Config, EditAnywhere, Category = "Casa") TSoftClassPtr<AActor> ClaseEfectos;
	UPROPERTY(Config, EditAnywhere, Category = "Casa") TSoftClassPtr<AActor> ClaseFuego;
};

namespace Catalogo
{
	MICASA_API const TMap<FName, FFilaObjeto>& Defectos();
	/** Tabla primero, valores de fábrica después. Nunca devuelve nulo. */
	MICASA_API const FFilaObjeto& Buscar(FName Tipo);
	/** "Dormilón (gotas)" del plano pasa a "Dormilon"; "Llave azul" a "LlaveAzul". */
	MICASA_API FName TipoDe(const FString& Nombre);
}
