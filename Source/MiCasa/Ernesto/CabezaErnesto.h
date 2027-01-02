#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "Ernesto/RutinasErnesto.h"
#include "Nucleo/CasaTipos.h"
#include "CabezaErnesto.generated.h"

class AErnesto;
class ACapturaCasa;
class AEstadoCasa;
class APersonajeCasa;
class APiezaMovil;
class UAIPerceptionComponent;

/** Lo que hace falta para calcular cuánto se ve a alguien. Distancia en cm, ángulo en grados desde su frente. */
struct FOjeada
{
	float Distancia = 0.f;
	float Angulo = 0.f;
	bool bLinterna = false;
	bool bNoche = false;
	bool bAgachado = false;
	bool bCorre = false;
	bool bEscondido = false;
	bool bCalle = false;
};

/**
 * La cabeza de Ernesto. Sólo conoce lo que vio, lo que oyó y en qué ambientes hay gente.
 * La única posición de un jugador que guarda es UltimaVista: la última percibida.
 * Pensar() tiene todas las transiciones entre los cuatro estados, para poder envolverla en un State Tree.
 */
UCLASS()
class MICASA_API ACabezaErnesto : public AAIController
{
	GENERATED_BODY()

public:
	ACabezaErnesto();
	static ACabezaErnesto* De(const UObject* Contexto);
	virtual void Tick(float Dt) override;

	/* ---- cuentas puras ---- */

	/** 0: no lo ve. No incluye la línea de visión, que necesita el mundo. */
	static float Visibilidad(const FOjeada& O);
	/** Sube con lo que ve y baja 0,1 por segundo. Nunca salta de golpe. */
	static float AlertaNueva(float Antes, float CuantoVe, float Distancia, ENivelErnesto Estado, float Dt);
	/** Hasta cuántos cm llega un ruido de esa fuerza con esas paredes en el medio. */
	static float LlegaRuido(float Fuerza, int32 Muros);
	static bool Oye(float Fuerza, float Distancia, int32 Muros) { return Distancia < LlegaRuido(Fuerza, Muros); }
	/** De día y en la casa común no hay nada que esconder. El fondo, siempre. Tu pieza, nunca. */
	static bool Molesta(ECuarto C, bool bToque, bool bPorAviso);
	static float VelocidadPersigue(int32 Noche) { return 120.f + 7.f * FMath::Clamp(Noche, 0, 4); }

	/* ---- pedidos de otros sistemas. Todo en el servidor ---- */

	/** Mira a alguien unos segundos. */
	void Fijar(APersonajeCasa* Quien, float Segundos);
	/** Vuelve a lo suyo. Corto: descansa 15 s en vez de 55. */
	void Calmar(const FString& Frase, bool bCorto = false);
	void Gracia(float Segundos);
	/** Un vecino lo avisó: de noche, afuera también molesta, y cierra el portón. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Casa") void Avisar();

	void EmpezarGuia(const FVector& Donde, float Yaw);
	void Guiar(const FVector& En, const FVector& Mira, bool bSenala);
	/** Deja lo que hace y va caminando a la mesa de cartas. Se termina con TerminarGuia. */
	void IrAJugar(const FVector& En, const FVector& Mira);
	void EsperarGuia(bool b);
	void TerminarGuia();
	bool LlegoGuia() const { return bGuia && Fase == EFase::Haciendo; }
	bool EstaGuiando() const { return bGuia; }

	/** Va a mirar a los atados. false: está ocupado. */
	bool Visitar();
	bool EstaVisitando() const { return bVisita; }
	bool LlegoVisita() const { return bVisita && Fase == EFase::Haciendo; }
	void TerminarVisita();
	/** Alguien se soltó: destraba el camino de vuelta y da unos segundos. */
	void Solto();

	APiezaMovil* PuertaDe(FName Clave) const;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Casa") TObjectPtr<UAIPerceptionComponent> Sentidos;

private:
	enum class EFase : uint8 { Quieto, Yendo, Haciendo };
	struct FPasada { TWeakObjectPtr<APiezaMovil> Puerta; double Cuando; };

	void Conectar(AEstadoCasa* S);
	double Ahora() const;
	void Despues(float Segundos, TFunction<void()> Que);
	void Sonar(FName Cual, const FVector& Donde, float Volumen);

	// Sentidos
	void MirarAlrededor(const AEstadoCasa* S);
	bool LineaLibre(const APersonajeCasa* P) const;
	/** Algún jugador lo tiene a la vista: entonces no puede aparecer ni desaparecer. */
	bool LoVen() const;
	int32 ContarMuros(const FVector& Desde, const FVector& Hacia) const;
	void AlOir(FVector Lugar, float Fuerza, AActor* Causa);
	void AlAnochecer(int32 Noche);
	void AlToque(int32 Noche);
	void AlAmanecer(int32 Noche);

	// Estados
	void Pensar(float Dt);
	void Dudar();
	void Buscar(const FVector& Donde, const FString& Frase, bool bPerdio);
	void Verte();
	void EscucharPieza();
	void Acechar(float Dt);

	// Tareas
	void Hacer(FTareaErnesto T, bool bSigueCola = false);
	void HacerPorNombre(FName Clave);
	void Elegir();
	void Andar();
	void Llegar();
	void Seguir();
	void Atascado();
	void AlEntrar(FName Clave);
	void AlSalir(FName Clave);
	void TickTarea(float Dt);
	void TickPuertas();
	void TickMirada(float Dt);
	void TickNoche(AEstadoCasa* S, float Dt);
	void HacerEvento(FName Que);
	void Pasos(float Y0, float Y1, float X);
	FVector AlPiso(const FVector& P) const;
	FVector Cuerpo2D() const;
	bool Cruza(const APiezaMovil* D) const;
	TSet<ECuarto> Ocupados() const;
	AErnesto* Ernesto() const;

	ENivelErnesto Nivel = ENivelErnesto::Calma;
	float Alerta = 0.f;
	float Visto = 0.f;
	float DistanciaVisto = 0.f;
	FVector UltimaVista = FVector::ZeroVector;
	double VistoEn = -100.0;
	double HastaNivel = 0.0;
	double DescansoHasta = 0.0;
	double GraciaHasta = 0.0;
	double SordoHasta = 0.0;
	float RePaso = 0.f;
	float Corrida = 0.f;
	bool bEscuchaPieza = false;
	bool bAvisado = false;
	bool bApagoLuces = false;
	bool bConectado = false;

	FTareaErnesto Actual;
	TArray<FTareaErnesto> Cola;
	EFase Fase = EFase::Quieto;
	FVector Destino = FVector::ZeroVector;
	FVector Referencia = FVector::ZeroVector;
	float RelojReferencia = 2.5f;
	float Reintento = 0.f;
	float Resto = 0.f;
	float Pausa = 1.f;
	int32 Intentos = 0;
	int32 Fallas = 0;

	bool bGuia = false;
	bool bSenalaGuia = false;
	bool bEsperaGuia = false;
	bool bVisita = false;

	TWeakObjectPtr<APersonajeCasa> Fijado;
	float FijoResta = 0.f;
	float RelojMirada = 0.f;
	float RelojPuertas = 0.f;
	float RelojSilbo = 4.f;

	TArray<TWeakObjectPtr<APiezaMovil>> Puertas;
	/** Las que cerró él con llave. */
	TSet<TWeakObjectPtr<APiezaMovil>> Mias;
	TArray<FPasada> Pasadas;
	TSet<int32> Hechos;
	int32 NochePasillo = 0;
	int32 NocheRendija = 0;
	bool bGirandoTraba = false;
};
