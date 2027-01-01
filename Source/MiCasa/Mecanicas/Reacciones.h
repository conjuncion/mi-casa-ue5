#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "GameplayTagContainer.h"
#include "Mecanicas/EfectosCasa.h"
#include "Nucleo/CasaTipos.h"
#include "Subsystems/WorldSubsystem.h"
#include "Reacciones.generated.h"

class AAparatoCasa;
class AObjetoCasa;
class APersonajeCasa;
class APiezaMovil;
class ASogaCasa;
class AUnionCasa;

/** Combinar: tecla G. Tocar: un golpe. Exponer: estar un rato en un ambiente (horno, fuego…). */
UENUM(BlueprintType)
enum class EModoRegla : uint8 { Combinar, Tocar, Exponer };

/** Lo que pasa cuando una regla se cumple. */
UENUM(BlueprintType)
enum class EHecho : uint8
{
	Nada, Perforar, Guardar, Encintar, Engomar, Atar, Desatar, MeterMetal, HundirLlave, VolcarEnMolde, VolcarEnLata, FundirCandado, Soldar,
	Llenar, Trasvasar, Somnifero, ApagarConAgua, Beber, Mojar, Congelar, Quebrar, SacarTabla, AbrirCandado, Enchufar, ArreglarBoca,
	PonerPilas, Rociar, Grabar, Comer, PrenderVela, DarFuego, Apoyar, LavarCara, YerbaNueva,
	Pegar, SalirDelMicroondas, HacerCorto, Secar, Ablandar, RendirMas, ExplotarEnHorno, Derretir, Recalentar, Incendiar
};

/**
 * Una regla: lo que llevo + lo que miro (o lo que toca, o dónde está) → hecho.
 * Cada conjunto pide que esté alguna de sus propiedades. Llevo vacío: mano vacía. Miro vacío: cualquier cosa o nada.
 */
USTRUCT(BlueprintType)
struct MICASA_API FReglaReaccion : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Casa") EModoRegla Modo = EModoRegla::Combinar;
	UPROPERTY(EditAnywhere, Category = "Casa") FGameplayTagContainer Llevo;
	UPROPERTY(EditAnywhere, Category = "Casa") FGameplayTagContainer LlevoSin;
	UPROPERTY(EditAnywhere, Category = "Casa") FGameplayTagContainer Miro;
	UPROPERTY(EditAnywhere, Category = "Casa") FGameplayTagContainer MiroSin;
	UPROPERTY(EditAnywhere, Category = "Casa") EHecho Hecho = EHecho::Nada;
	/** {0} lo que miro, {1} lo que llevo. */
	UPROPERTY(EditAnywhere, Category = "Casa") FText Texto;
	/** Segundos de exposición, o fuerza del golpe. */
	UPROPERTY(EditAnywhere, Category = "Casa") float Umbral = 0.f;
};

struct FContextoReaccion;
DECLARE_MULTICAST_DELEGATE_TwoParams(FAlDormir, AActor* /*Quién*/, float /*Segundos*/);

/** Único sistema de mecánicas caseras. Las reglas están en datos; acá viven los verbos que usan. */
UCLASS()
class MICASA_API UReacciones : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UReacciones* De(const UObject* Contexto);
	virtual void OnWorldBeginPlay(UWorld& Mundo) override;
	virtual void Tick(float Dt) override;
	virtual TStatId GetStatId() const override;

	static const TArray<FReglaReaccion>& ReglasDeFabrica();
	/** Propiedades de lo que se mira, sea objeto, aparato, puerta o vehículo. */
	static FGameplayTagContainer PropiedadesDe(const AActor* A);

	/** Servidor. */
	bool Combinar(APersonajeCasa* Quien, AObjetoCasa* Mano, AActor* Con);
	FText TextoCombinar(APersonajeCasa* Quien, AObjetoCasa* Mano, AActor* Con);
	void Tocar(AObjetoCasa* O, AActor* Otro, USceneComponent* Cuerpo, float Impulso);
	void Exponer(AObjetoCasa* O, const FGameplayTag& Ambiente, AActor* Donde, float Dt);

	/* Verbos, todos en el servidor. Ernesto y los vehículos también pueden usarlos. */
	void Efecto(EEfectoCasa Cual, const FVector& Lugar, const FVector& Dir = FVector::UpVector, float Escala = 1.f);
	void Avisar(const FString& Que, float Segundos = 3.f) const;
	void Ruido(const FVector& Lugar, float Fuerza, AActor* Causa = nullptr) const;
	AFuegoCasa* Prender(const FVector& Lugar, float Medida = 1.f, float Vida = 9.f, AObjetoCasa* Quemando = nullptr);
	void Apagar(const FVector& Desde, const FVector& Dir, float Largo, float Coseno);
	bool HayLlama(const FVector& Lugar, float Cerca) const;
	void Explotar(const FVector& Lugar, float K, AActor* Causa = nullptr);
	void Fugar(AObjetoCasa* O, const FString& Causa, float Fuerza = 1.f);
	bool EstaFugando(const AObjetoCasa* O) const;
	/** false si no había corriente. */
	bool Corto(ECircuito C, const FVector& Lugar);
	void Soldar(APiezaMovil* Cual, float Segundos = 60.f);
	void Derribar(APiezaMovil* Cual);
	void Dormir(AActor* Quien, float Segundos);
	/** Sirve para el jugador y para el vaso que toma Ernesto. */
	void Beber(AObjetoCasa* Vaso, AActor* Quien);

	void Unir(AObjetoCasa* A, AObjetoCasa* B);
	void Separar(AObjetoCasa* O);
	void ActualizarUnidos(AObjetoCasa* O);
	TArray<AObjetoCasa*> Unidos(const AObjetoCasa* O) const;
	bool EstaAtado(const AObjetoCasa* O) const;
	float MasaTotal(const AObjetoCasa* O) const;
	ASogaCasa* SogaEnManoDe(const AActor* Quien) const;

	void Luego(float Segundos, TFunction<void()> Que);

	/** Ernesto, un vecino o un jugador cae dormido. En los jugadores es un mareo: lo resuelve quien escuche. */
	FAlDormir AlDormir;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type Clase) const override;

private:
	struct FFuga
	{
		TWeakObjectPtr<AObjetoCasa> Que;
		float Rumbo = 0.f, Giro = 0.f, Fuerza = 1.f, Escapa = 0.f, Antes = 0.f, Chorro = 0.f, Silbido = 0.f, Grito = 0.f;
		bool bPrendida = false;
	};

	/** Prueba las reglas en orden y corre (o sólo pregunta) la primera que sirva. */
	const FReglaReaccion* Buscar(FContextoReaccion& C, EModoRegla Modo, const FGameplayTagContainer& Miro, float Medida);
	void CargarReglas();
	void Paso(float Dt);
	void PasoAparatosAPilas(AObjetoCasa* O, float Dt);
	void PasoVapor(AObjetoCasa* O, float Dt);
	void PasoVaso(AObjetoCasa* O, float Dt);
	bool MoverFuga(FFuga& F, float Dt);

	TArray<FReglaReaccion> Lista;
	TArray<FFuga> Fugas;
	UPROPERTY(Transient) TObjectPtr<AEfectosCasa> Efectos;
	float Acumulado = 0.f;
};
