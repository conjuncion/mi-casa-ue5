#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "Mecanicas/ReglasPuras.h"
#include "Nucleo/CasaTipos.h"
#include "Nucleo/Interactuable.h"
#include "AparatoCasa.generated.h"

class AObjetoCasa;
class APiezaMovil;
class UBoxComponent;
class UInstancedStaticMeshComponent;
class UPointLightComponent;
class UStaticMesh;
class UPrimitiveComponent;
class UStaticMeshComponent;

/**
 * Artefacto fijo: se prende, puede tener una puerta y cosas adentro. +X del actor mira al que lo usa.
 * Cada subclase dice qué toca E según el punto que mirás y a qué Ambiente expone lo que tiene cerca.
 */
UCLASS()
class MICASA_API AAparatoCasa : public AActor, public IInteractuable
{
	GENERATED_BODY()

public:
	AAparatoCasa();
	virtual void OnConstruction(const FTransform& T) override;
	virtual void BeginPlay() override;
	virtual void Tick(float Dt) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual FText TextoUsar_Implementation(const APersonajeCasa* Quien) const override;
	virtual void Usar_Implementation(APersonajeCasa* Quien) override;

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Casa") void Prender(bool b);
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Casa") void Abrir(bool b);
	UFUNCTION(BlueprintPure, Category = "Casa") bool HayCorriente() const;
	/** Cosas apoyadas adentro. */
	TArray<AObjetoCasa*> Adentro() const;
	/** Servidor: false si está cerrado o lleno. */
	bool Meter(AObjetoCasa* O);
	/** Servidor: se apaga y larga humo un rato. */
	void Averiar(float Segundos);
	/** ¿Le llega su calor o su agua a este punto? Sólo cuenta si está prendido. */
	virtual bool Alcanza(const FVector& P) const { return false; }

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Casa") TObjectPtr<UStaticMeshComponent> Malla;
	/** Puerta o tapa: gira al abrir. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Casa") TObjectPtr<UStaticMeshComponent> Hoja;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Casa") TObjectPtr<USceneComponent> Interior;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casa") FText Nombre;
	/** Si no tiene malla usa un cubo de esta medida, en cm, marcado Provisorio. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casa") FVector Tamano = FVector(10.f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casa") ECircuito Circuito = ECircuito::Ninguno;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casa") int32 Capacidad = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casa") FRotator GiroHoja = FRotator(0.f, -100.f, 0.f);
	/** Distancia del origen al frente, en cm: plano donde están las teclas y perillas. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casa") float Frente = 0.f;

	UPROPERTY(Replicated, SaveGame, BlueprintReadOnly, Category = "Casa") FGameplayTagContainer Propiedades;
	UPROPERTY(ReplicatedUsing = OnRep_Aparato, Transient, BlueprintReadOnly, Category = "Casa") bool bPrendido = false;
	UPROPERTY(ReplicatedUsing = OnRep_Aparato, SaveGame, BlueprintReadOnly, Category = "Casa") bool bAbierto = false;
	UPROPERTY(Replicated, Transient, BlueprintReadOnly, Category = "Casa") bool bAveriado = false;
	/** Con qué regla de exposición trata a lo que alcanza. */
	FGameplayTag Ambiente;

	/** Llamas, chorro, luz interior: se arman en el Blueprint. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Casa") void AlCambiar(bool bAhoraPrendido, bool bAhoraAbierto);

protected:
	/** Servidor, cada cuadro mientras está prendido. */
	virtual void Funcionar(float Dt) {}
	/** Punto del frente que mira Quien: X hacia su derecha, Y hacia arriba, en cm desde el origen. */
	FVector2D PuntoMirado(const APersonajeCasa* Quien) const;
	void Ruido(float Fuerza) const;
	void Decir(const FString& Que, float Segundos = 3.f) const;
	/** Puerta: abrir, cerrar o, con la mano vacía, sacar lo que haya. */
	FText TextoHoja(const APersonajeCasa* Quien) const;
	void UsarHoja(APersonajeCasa* Quien);
	void Vestir();

private:
	UFUNCTION() void OnRep_Aparato();
	AObjetoCasa* ParaSacar(const APersonajeCasa* Quien) const;
	UPROPERTY() TObjectPtr<UStaticMesh> Cubo;
};

/** Abajo a la derecha: + 10 segundos y parar. El resto es la puerta. */
UCLASS()
class MICASA_API AMicroondas : public AAparatoCasa
{
	GENERATED_BODY()

public:
	AMicroondas();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual FText TextoUsar_Implementation(const APersonajeCasa* Quien) const override;
	virtual void Usar_Implementation(APersonajeCasa* Quien) override;

	UPROPERTY(EditAnywhere, Category = "Casa") FVector2D BotonSumar = FVector2D(46.f, -8.f);
	UPROPERTY(EditAnywhere, Category = "Casa") FVector2D BotonParar = FVector2D(39.f, -8.f);
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Casa") int32 Reloj = 0;

protected:
	virtual void Funcionar(float Dt) override;
	int32 Boton(const APersonajeCasa* Quien) const;
	float Resto = 0.f;
};

/** Artefacto con llama a la vista. La corona o las hileras van donde las tiene el modelo. */
UCLASS(Abstract)
class MICASA_API ALlamaCasa : public AAparatoCasa
{
	GENERATED_BODY()

public:
	ALlamaCasa();
	virtual void BeginPlay() override;
	virtual void Tick(float Dt) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Casa") TObjectPtr<UInstancedStaticMeshComponent> Llamas;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Casa") TObjectPtr<UPointLightComponent> Luz;
	/** Centro del quemador respecto del actor, en cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casa") FVector Quemador = FVector(0.f, 0.f, 2.f);
	/** X e Y: medio tamaño. Corona si bCorona; si no, dos hileras a lo largo de Y. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casa") FVector2D Boca = FVector2D(4.6f, 4.6f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casa") bool bCorona = true;
};

/** Horno a gas. La franja de arriba es la perilla. */
UCLASS()
class MICASA_API AHorno : public ALlamaCasa
{
	GENERATED_BODY()

public:
	AHorno();
	virtual FText TextoUsar_Implementation(const APersonajeCasa* Quien) const override;
	virtual void Usar_Implementation(APersonajeCasa* Quien) override;
	/** Desde esta altura, en cm sobre el origen, E mueve la perilla. */
	UPROPERTY(EditAnywhere, Category = "Casa") float AlturaPerilla = 28.f;
};

UCLASS()
class MICASA_API AHornalla : public ALlamaCasa
{
	GENERATED_BODY()

public:
	AHornalla();
	virtual bool Alcanza(const FVector& P) const override;
	virtual void Usar_Implementation(APersonajeCasa* Quien) override;
};

/** Algo de donde sale agua: chorro a la vista hasta lo que tenga abajo, salpicado, sonido y ruido. */
UCLASS(Abstract)
class MICASA_API AAguaCasa : public AAparatoCasa
{
	GENERATED_BODY()

public:
	AAguaCasa();
	virtual void BeginPlay() override;
	virtual void Tick(float Dt) override;
	virtual FText TextoUsar_Implementation(const APersonajeCasa* Quien) const override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Casa") TObjectPtr<UInstancedStaticMeshComponent> Chorro;
	/** Punta del pico respecto del actor, en cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casa") FVector Pico = FVector::ZeroVector;
	/** Radio en que se reparten los hilos de agua, y cuántos son. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casa") float Abre = 0.35f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casa") int32 Hilos = 3;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casa") float Grosor = 0.55f;

protected:
	virtual void Funcionar(float Dt) override;
	FVector Cae() const;
	static constexpr int32 Gotas = 14;
	float Suena = 0.f, Oyen = 0.f, Sale = 0.f;
};

/** Cocina, baño, garage. Se abre y se cierra con E; llena lo que tenga abajo, o lo de la mano con G. */
UCLASS()
class MICASA_API ACanilla : public AAguaCasa
{
	GENERATED_BODY()

public:
	ACanilla();
	virtual bool Alcanza(const FVector& P) const override;

protected:
	virtual void Funcionar(float Dt) override;
};

/** Bacha o lavatorio. Con el tapón puesto se llena mientras la canilla corre; si no, se vacía. Con agua, sirve para llenar cosas con G. */
UCLASS()
class MICASA_API APileta : public AAparatoCasa
{
	GENERATED_BODY()

public:
	APileta();
	virtual void BeginPlay() override;
	virtual void Tick(float Dt) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual FText TextoUsar_Implementation(const APersonajeCasa* Quien) const override;
	virtual void Usar_Implementation(APersonajeCasa* Quien) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Casa") TObjectPtr<UStaticMeshComponent> Agua;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casa") TObjectPtr<ACanilla> Canilla;
	/** Medio ancho y medio fondo del espejo de agua lleno, en cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casa") FVector2D Medio = FVector2D(20.f, 14.f);
	/** Altura del agua llena sobre el fondo. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casa") float Hondo = 14.f;
	/** Cuánto se angosta abajo: 1 es un cajón, 0,5 un lavatorio redondo. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casa") float Abajo = 0.95f;
	UPROPERTY(Replicated, SaveGame, BlueprintReadOnly, Category = "Casa") bool bTapon = false;
	UPROPERTY(Replicated, SaveGame, BlueprintReadOnly, Category = "Casa") float Nivel = 0.f;

private:
	float Visto = 0.f, Suena = 0.f;
	bool bAviso = false;
};

/** El origen va en la flor. Moja, apaga y hace ruido que tapa otros. */
UCLASS()
class MICASA_API ADucha : public AAguaCasa
{
	GENERATED_BODY()

public:
	ADucha();
	virtual bool Alcanza(const FVector& P) const override;
};

/** Tapa, disyuntor general y cuatro térmicas. */
UCLASS()
class MICASA_API ATablero : public AAparatoCasa
{
	GENERATED_BODY()

public:
	ATablero();
	virtual FText TextoUsar_Implementation(const APersonajeCasa* Quien) const override;
	virtual void Usar_Implementation(APersonajeCasa* Quien) override;

private:
	ECircuito Palanca(const APersonajeCasa* Quien) const;
};

/** Campana de la cocina: luz sobre las hornallas y un motor que tapa otros ruidos. */
UCLASS()
class MICASA_API ACampana : public AAparatoCasa
{
	GENERATED_BODY()

public:
	ACampana();
	virtual void Tick(float Dt) override;
	virtual void Usar_Implementation(APersonajeCasa* Quien) override;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Casa") TObjectPtr<UPointLightComponent> Luz;

protected:
	virtual void Funcionar(float Dt) override;
	float Zumba = 0.f, Suena = 0.f;
};

/** El timbre de la calle. Suena en toda la casa y Ernesto lo oye. */
UCLASS()
class MICASA_API ATimbreCasa : public AActor, public IInteractuable
{
	GENERATED_BODY()

public:
	ATimbreCasa();
	virtual FText TextoUsar_Implementation(const APersonajeCasa* Quien) const override { return INVTEXT("Tocar el timbre"); }
	virtual void Usar_Implementation(APersonajeCasa* Quien) override;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Casa") TObjectPtr<UBoxComponent> Caja;

private:
	UFUNCTION(NetMulticast, Reliable) void Sonar();
	double Ultima = -10.0;
	int32 Seguidas = 0;
};

UCLASS()
class MICASA_API AEnchufe : public AAparatoCasa
{
	GENERATED_BODY()

public:
	AEnchufe();
	virtual FText TextoUsar_Implementation(const APersonajeCasa* Quien) const override;
	virtual bool PuedeUsar_Implementation(const APersonajeCasa* Quien) const override { return false; }
};

/** Pelar, empalmar y poner la lámpara. A la mañana puede aparecer desarmada. */
UCLASS()
class MICASA_API ABocaLuz : public AAparatoCasa
{
	GENERATED_BODY()

public:
	ABocaLuz();
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Razon) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual FText TextoUsar_Implementation(const APersonajeCasa* Quien) const override;
	virtual bool PuedeUsar_Implementation(const APersonajeCasa* Quien) const override { return false; }
	void PonerPaso(int32 Nuevo);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Casa") TObjectPtr<UPointLightComponent> Luz;
	/** Dónde aparece la lámpara desenroscada: arriba del escritorio del living. */
	UPROPERTY(EditAnywhere, Category = "Casa") FVector DondeLaDejan = FVector(-445.f, 200.f, 84.f);
	/** 0 cables sin pelar, 1 pelados, 2 empalmados, 3 con lámpara. */
	UPROPERTY(ReplicatedUsing = Actualizar, SaveGame, BlueprintReadOnly, Category = "Casa") uint8 Paso = 0;

private:
	UFUNCTION() void Actualizar();
	FDelegateHandle OyenteCircuito, OyenteManana;
};

/** Gancho con polea de la viga. El origen va en la rueda. */
UCLASS()
class MICASA_API AGanchoPolea : public AAparatoCasa
{
	GENERATED_BODY()

public:
	AGanchoPolea();
	virtual bool PuedeUsar_Implementation(const APersonajeCasa* Quien) const override { return false; }
	virtual FText TextoUsar_Implementation(const APersonajeCasa* Quien) const override { return Nombre; }
};

/** Mate, paso a paso. Usa el agua de la pava o el termo que tengas en la mano o a menos de 1,5 m. */
UCLASS()
class MICASA_API AMateCasa : public AAparatoCasa
{
	GENERATED_BODY()

public:
	AMateCasa();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual FText TextoUsar_Implementation(const APersonajeCasa* Quien) const override;
	virtual void Usar_Implementation(APersonajeCasa* Quien) override;
	void YerbaNueva();

	UPROPERTY(Replicated, SaveGame, BlueprintReadOnly, Category = "Casa") FEstadoMate Mate;

private:
	float AguaCerca(const APersonajeCasa* Quien) const;
	float OcupadoHasta = 0.f;
};

/** Frasco colgado con la llave roja: se baja de un tiro. */
UCLASS()
class MICASA_API AFrascoColgado : public AAparatoCasa
{
	GENERATED_BODY()

public:
	AFrascoColgado();
	virtual void BeginPlay() override;
	virtual bool PuedeUsar_Implementation(const APersonajeCasa* Quien) const override { return false; }
	virtual FText TextoUsar_Implementation(const APersonajeCasa* Quien) const override { return INVTEXT("Frasco con una llave: está muy alto"); }

	UPROPERTY(EditAnywhere, Category = "Casa") FName Trae = TEXT("LlaveRoja");

private:
	UFUNCTION() void AlGolpear(UPrimitiveComponent* Propio, AActor* Otro, UPrimitiveComponent* OtroCuerpo, FVector Impulso, const FHitResult& Golpe);
};

UENUM(BlueprintType)
enum class ETraba : uint8 { Tabla, Teclado, Candado };

/** Algo que no deja abrir una puerta. La puerta muestra el motivo de la primera que quede puesta. */
UCLASS()
class MICASA_API ATrabaCasa : public AAparatoCasa
{
	GENERATED_BODY()

public:
	ATrabaCasa();
	virtual void OnConstruction(const FTransform& T) override;
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual FText TextoUsar_Implementation(const APersonajeCasa* Quien) const override;
	virtual bool PuedeUsar_Implementation(const APersonajeCasa* Quien) const override { return bPuesta; }
	virtual void Usar_Implementation(APersonajeCasa* Quien) override;

	/** Servidor: la saca (llave, barreta, fundida, quebrada, ariete). */
	void Quitar(const FString& Dice);
	/** Servidor: rehace el motivo de la puerta. Devuelve la primera traba puesta. */
	static ATrabaCasa* Revisar(APiezaMovil* Cual);

	UPROPERTY(EditAnywhere, Replicated, BlueprintReadOnly, Category = "Casa") ETraba Clase = ETraba::Candado;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casa") TObjectPtr<APiezaMovil> Puerta;
	/** Tipo de llave que lo abre, si es candado. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casa") FName Llave = TEXT("LlaveAzul");
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casa") FString Codigo = TEXT("729");
	/** Ancho y alto del teclado, en cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casa") FVector2D Medida = FVector2D(16.f, 24.f);

private:
	UFUNCTION() void OnRep_Puesta();
	void Medir();
	TCHAR Tecla(const APersonajeCasa* Quien) const;

	UPROPERTY(ReplicatedUsing = OnRep_Puesta, SaveGame) bool bPuesta = true;
	UPROPERTY(Replicated) FString Puesto;
};

/** Arma las cuatro trabas de la puerta del fondo: dos tablas, teclado 729 y candado rojo. Va al pie de la puerta. */
UCLASS()
class MICASA_API APuertaFondo : public AAparatoCasa
{
	GENERATED_BODY()

public:
	APuertaFondo();
	virtual void BeginPlay() override;
	virtual bool PuedeUsar_Implementation(const APersonajeCasa* Quien) const override { return false; }
	virtual FText TextoUsar_Implementation(const APersonajeCasa* Quien) const override { return FText::GetEmpty(); }

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casa") TObjectPtr<APiezaMovil> Puerta;
	/** Para poner mallas finales a las trabas. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casa") TSubclassOf<ATrabaCasa> ClaseTraba;
};
