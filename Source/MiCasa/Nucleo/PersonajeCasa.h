#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "InputActionValue.h"
#include "Ernesto/BrazoCasa.h"
#include "Nucleo/DialogoCasa.h"
#include "PersonajeCasa.generated.h"

class AObjetoCasa;
class UAnimSequence;
class UCameraComponent;
class UInputAction;
class UInputMappingContext;
class UInventarioCasa;
class UPercepcionCasa;
class USpotLightComponent;

UENUM(BlueprintType)
enum class EPostura : uint8 { DePie, Sentado, Acostado, Escondido, Atado, Manejando };

UENUM()
enum class EGestoCasa : uint8 { Pilas, Golpear, Saltear, Clima };

/** El inquilino. El cliente mira y pide; el servidor resuelve. */
UCLASS()
class MICASA_API APersonajeCasa : public ACharacter
{
	GENERATED_BODY()

public:
	APersonajeCasa();
	virtual void BeginPlay() override;
	virtual void Tick(float Dt) override;
	/** Lo que muestra el cuerpo, en cada máquina. */
	UAnimSequence* AnimacionDeAhora(float& Ritmo) const;
	/** Derecho e izquierdo, en el mundo. Los lee la animación. */
	FBrazoCasa Brazos[2];
	/** Lo llama el inventario después de ubicar lo que llevás. */
	void TickManos(const AObjetoCasa* O, float Dt);
	/** Cómo se sostiene una cosa: las largas, paradas y por el mango; las demás, por el medio. Largo y grueso son medias medidas. */
	static bool Alargado(const AObjetoCasa* O, FVector& EjeLocal, double& Largo, double& Grueso);
	/** Giro con que va en la mano. */
	FQuat GiroEnMano(const AObjetoCasa* O) const;
	/** Cuando la pose ya está lista, pega la cosa a la palma. */
	void PegarALaMano();
	/** Sólo hace sombra: el cuerpo entero, con cabeza, para el que juega en primera persona. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Casa") TObjectPtr<USkeletalMeshComponent> Sombra;
	/** 0 a 1: cuánto falta para terminar de meterse o salir. */
	float AvancePaso() const { return PasoK; }
	virtual void SetupPlayerInputComponent(UInputComponent* Entrada) override;
	virtual void PawnClientRestart() override;
	virtual void Landed(const FHitResult& Golpe) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintPure, Category = "Casa") AActor* Mirado() const { return ActorMirado.Get(); }
	UFUNCTION(BlueprintPure, Category = "Casa") FText TextoMirado() const;
	UFUNCTION(BlueprintPure, Category = "Casa") bool EstaAcostado() const { return Postura == EPostura::Acostado; }
	UFUNCTION(BlueprintPure, Category = "Casa") bool EstaEscondido() const { return Postura == EPostura::Escondido; }
	UFUNCTION(BlueprintPure, Category = "Casa") bool EstaCorriendo() const { return bCorre && GetVelocity().SizeSquared2D() > 2500.f; }
	UFUNCTION(BlueprintPure, Category = "Casa") bool LinternaPrendida() const { return bLinterna; }
	UFUNCTION(BlueprintPure, Category = "Casa") FVector Ojos() const;
	UFUNCTION(BlueprintPure, Category = "Casa") FVector HaciaDonde() const;

	/** Servidor: ocupa un lugar (silla, cama, escondite). Cualquier tecla de movimiento lo saca, salvo atado. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Casa") void Ocupar(AActor* Lugar, EPostura Nueva, const FTransform& Donde);
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Casa") void Levantarse();
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Casa") void Lastimar(float Cuanto, const FString& Por);
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Casa") void Curar(float CuantaVida, float CuantaCalma);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Casa") TObjectPtr<UCameraComponent> Camara;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Casa") TObjectPtr<USpotLightComponent> Linterna;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Casa") TObjectPtr<UInventarioCasa> Inventario;

	UPROPERTY(ReplicatedUsing = OnRep_Postura, BlueprintReadOnly, Category = "Casa") EPostura Postura = EPostura::DePie;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Casa") TObjectPtr<AActor> LugarOcupado;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Casa") float Vida = 1.f;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Casa") float Miedo = 0.f;
	/** Pilas de la linterna, 0 a 1. Se gastan en unos 10 minutos. */
	UPROPERTY(Replicated, BlueprintReadWrite, Category = "Casa") float Pilas = 1.f;

	/** Nudo de la silla del fondo, 0 a 1, y ruido hecho al aflojarlo. Los maneja ACapturaCasa. */
	UPROPERTY(Replicated, BlueprintReadWrite, Category = "Casa") float Nudo = 0.f;
	UPROPERTY(Replicated, BlueprintReadWrite, Category = "Casa") float RuidoNudo = 0.f;
	/** Servidor: tirón de soga al alternar A y D (-1 o 1). */
	TMulticastDelegate<void(APersonajeCasa*, int32)> AlTironear;

	/* ---- conversaciones y cartas ---- */

	/** Servidor: muestra opciones y espera. F recibe el número elegido, o -1 si se fue o se alejó de Con. */
	void Preguntar(FDialogoCasa Nuevo, AActor* Con, TFunction<void(int32)> F);
	void CerrarDialogo();
	bool EnDialogo() const { return Dialogo.Serie > 0; }
	const FDialogoCasa& GetDialogo() const { return Dialogo; }
	/** 0 a 1: cuánto juntó de fuerza para lanzar. Negativo: no está cargando. */
	float Fuerza() const;
	int32 OpcionElegida() const { return Opcion; }

protected:
	void Mover(const FInputActionValue& V);
	void MoverFin(const FInputActionValue& V);
	void Mirar(const FInputActionValue& V);
	void Correr(bool b);
	void Agachar();
	void TeclaUsar();
	void TeclaAgarrar();
	void TeclaLanzar();
	void SoltarLanzar();
	void TeclaSoltar();
	void TeclaCombinar();
	void TeclaLinterna();
	void TeclaLugar(int32 i);
	void Rueda(const FInputActionValue& V);

	UFUNCTION(Server, Reliable) void ServidorUsar(AActor* Que);
	UFUNCTION(Server, Reliable) void ServidorAgarrar(AActor* Que);
	UFUNCTION(Server, Reliable) void ServidorSoltar(float Impulso, FVector_NetQuantizeNormal Dir);
	UFUNCTION(Server, Reliable) void ServidorElegir(int32 i);
	UFUNCTION(Server, Reliable) void ServidorCombinar(AActor* Con);
	UFUNCTION(Server, Reliable) void ServidorCorrer(bool b);
	UFUNCTION(Server, Reliable) void ServidorLinterna(bool b);
	UFUNCTION(Server, Reliable) void ServidorLevantarse();
	UFUNCTION(Server, Reliable) void ServidorOpcion(int32 Serie, int32 i);
	UFUNCTION() void OnRep_Dialogo();
	void Elegir(int32 i);
	UFUNCTION(Server, Reliable) void ServidorGesto(EGestoCasa Gesto);
	UFUNCTION(Server, Unreliable) void ServidorTironear(int32 Lado);
	UFUNCTION(Server, Unreliable) void ServidorManejar(FVector2D Teclas, bool bBoton);
	void CamaraVehiculo(float Dt);
	UFUNCTION() void OnRep_Linterna();
	UFUNCTION() void OnRep_Postura();

	bool AlAlcance(const AActor* Que) const;
	void AplicarVelocidad();
	void RearmarTeclas();

	UPROPERTY(Transient) TObjectPtr<UInputMappingContext> Mapa;
	UPROPERTY(Transient) TMap<FName, TObjectPtr<UInputAction>> Acciones;
	UPROPERTY(Transient) TObjectPtr<UPercepcionCasa> Percepcion;
	/** Cuál de los cinco cuerpos le tocó. */
	UPROPERTY(ReplicatedUsing = Vestir) uint8 Cuerpo = 255;
	UPROPERTY(Transient) TMap<FName, TObjectPtr<UAnimSequence>> Animaciones;
	UFUNCTION() void Vestir();
	void TickCuerpo();
	void CabezaVisible(bool b);
	bool bCabeza = true;
	bool bTirado = false;
	UFUNCTION(NetMulticast, Unreliable) void Alcanzar(FVector_NetQuantize Donde);
	FVector PuntoToque = FVector::ZeroVector;
	float Toque = 0.f;
	/** Muñecas respecto de la vista: así acompañan la cámara sin quedarse atrás. */
	FVector ManoVista[2] = {FVector(20.0, 24.0, -34.0), FVector(20.0, -24.0, -34.0)};
	float RitmoManos = 0.f;
	/** Dónde tendría que estar la muñeca derecha para la cosa que lleva. */
	FVector MunecaPedida = FVector::ZeroVector;
	bool bPegada = false;
	/** Entrar o salir de un lugar: la vista viaja, no salta. */
	void TickPaso(float Dt);
	FVector PasoDe = FVector::ZeroVector;
	FRotator GiroDe = FRotator::ZeroRotator, GiroA = FRotator::ZeroRotator;
	float PasoK = 1.f, DuraPaso = 0.7f;
	/** Último lugar firme donde estuvo parado. */
	FVector Firme = FVector::ZeroVector;
	double CargaDesde = -1.0;
	/** La tecla de caminar que ya venía apretada no te levanta del asiento. */
	bool bSoltoTeclas = true;
	TWeakObjectPtr<AActor> ActorMirado;

	UPROPERTY(Replicated) bool bCorre = false;
	UPROPERTY(ReplicatedUsing = OnRep_Linterna) bool bLinterna = false;
	/** De dónde vino al sentarse o esconderse: ahí vuelve. */
	FVector LugarPrevio = FVector::ZeroVector;
	float AlturaCaida = 0.f;
	float ProximoPaso = 0.f;
	float Balanceo = 0.f;
	FVector2D TeclasVehiculo = FVector2D::ZeroVector;
	bool bBotonVehiculo = false;
	bool bCamaraLejos = true;
	float ProximoMando = 0.f;
	float GiroVehiculo = 1000.f;
	int32 UltimoTiron = 0;

	UPROPERTY(ReplicatedUsing = OnRep_Dialogo) FDialogoCasa Dialogo;
	TWeakObjectPtr<AActor> DialogoCon;
	TFunction<void(int32)> AlElegir;
	int32 UltimaSerie = 0;
	int32 Opcion = 0;
};
