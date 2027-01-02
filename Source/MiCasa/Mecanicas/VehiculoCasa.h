#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Nucleo/Interactuable.h"
#include "VehiculoCasa.generated.h"

class APersonajeCasa;
class UBoxComponent;
class USpotLightComponent;
class UStaticMeshComponent;

/** Auto y patineta. Manejo simple, igual al de la V37: el servidor mueve y choca; el que maneja manda teclas. +X es adelante. */
UCLASS()
class MICASA_API AVehiculoCasa : public AActor, public IInteractuable
{
	GENERATED_BODY()

public:
	AVehiculoCasa();
	virtual void OnConstruction(const FTransform& T) override;
	virtual void BeginPlay() override;
	virtual void Tick(float Dt) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual FText TextoUsar_Implementation(const APersonajeCasa* Quien) const override;
	virtual bool PuedeUsar_Implementation(const APersonajeCasa* Quien) const override { return Conductor == nullptr && !bDeLinea && !IsHidden(); }
	virtual void Usar_Implementation(APersonajeCasa* Quien) override;

	/** Servidor. X: doblar, Y: acelerar; bBoton: freno de mano o salto. */
	void Mandar(const FVector2D& Teclas, bool bBoton);
	/** Servidor: el conductor se bajó. */
	void Bajo();
	FVector Ojos() const;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Casa") TObjectPtr<UBoxComponent> Cuerpo;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Casa") TObjectPtr<UStaticMeshComponent> Malla;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Casa") TObjectPtr<UStaticMeshComponent> Vidrios;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Casa") TArray<TObjectPtr<UStaticMeshComponent>> Ruedas;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Casa") TArray<TObjectPtr<USpotLightComponent>> Faros;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casa") FText Nombre;
	/** Largo, ancho y alto en cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casa") FVector Medida = FVector(360.f, 160.f, 140.f);
	/** cm/s, cm/s², roce por segundo y radianes por segundo. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casa") float Maxima = 1500.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casa") float Aceleracion = 620.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casa") float Roce = 0.4f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casa") float Doblado = 1.5f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casa") FVector Asiento = FVector(-22.f, -35.f, 113.f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casa") float DistanciaCamara = 500.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casa") float RadioRueda = 32.f;
	/** Carrocería y motor. Sin esto es una patineta: salta y si chocás te caés. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casa") bool bCerrado = true;
	/** Pasa solo por la calle, derecho, desde donde lo pusieron. Si alguien se sube deja de hacerlo. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casa") bool bPasaSolo = false;
	/** El colectivo: no se maneja y no pasa después de las diez. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casa") bool bDeLinea = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casa") float Crucero = 460.f;
	/** Cuánto recorre antes de desaparecer a lo lejos. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casa") float Recorrido = 15000.f;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Casa") TObjectPtr<APersonajeCasa> Conductor;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Casa") float Velocidad = 0.f;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Casa") float Giro = 0.f;

private:
	void Chocar(const FHitResult& H);
	float Piso() const;
	void PasarSolo(float Dt);

	FVector2D Teclas = FVector2D::ZeroVector;
	bool bBoton = false;
	float Altura = 0.f, Subida = 0.f, Rodado = 0.f, ProximoRuido = 0.f, ProximoGolpe = 0.f, AlturaPiso = 0.f;
	bool bPisoLeido = false;
	FTransform Salida;
	float EsperaSalir = -1.f, Frenado = 0.f;
};
