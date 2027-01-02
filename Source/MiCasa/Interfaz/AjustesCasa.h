#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameUserSettings.h"
#include "InputCoreTypes.h"
#include "AjustesCasa.generated.h"

UENUM()
enum class ECalidadCasa : uint8 { Baja, Media, Alta, Ultra, Automatica };

enum class ECanalCasa : uint8 { Musica, Efectos, Voces };

/** Opciones propias. Las de pantalla (resolución, modo, cuadros, vsync) las guarda UGameUserSettings. */
USTRUCT()
struct MICASA_API FOpcionesCasa
{
	GENERATED_BODY()

	UPROPERTY() ECalidadCasa Calidad = ECalidadCasa::Automatica;
	/** Porcentaje de resolución interna, 50 a 100. Cero: el que trae la calidad. */
	UPROPERTY() float Escala = 0.f;
	UPROPERTY() float CampoVision = 78.f;
	/** -1 a 1. Mueve la gamma 0,15 como mucho: ajusta el monitor, no ilumina la casa. */
	UPROPERTY() float Brillo = 0.f;
	UPROPERTY() float Grano = 1.f;
	UPROPERTY() float PercepcionVision = 1.f;
	UPROPERTY() float PercepcionOido = 1.f;
	UPROPERTY() float RuidosFalsos = 1.f;
	/** 0 según la noche, 1 nunca, 2 garúa, 3 lluvia, 4 tormenta. Vale el del que crea la partida. */
	UPROPERTY() float LluviaModo = 0.f;
	/** Sólo para ver: cantidad de gotas, tamaño de los charcos y cuánto se mueven. */
	UPROPERTY() float LluviaGotas = 1.f;
	UPROPERTY() float LluviaCharcos = 1.f;
	UPROPERTY() float LluviaOndas = 1.f;
	UPROPERTY() float LluviaVolumen = 1.f;
	UPROPERTY() float VolumenGeneral = 1.f;
	UPROPERTY() float VolumenMusica = 0.8f;
	UPROPERTY() float VolumenEfectos = 1.f;
	UPROPERTY() float VolumenVoces = 1.f;
	UPROPERTY() float Sensibilidad = 1.f;
	UPROPERTY() bool bInvertirY = false;
	UPROPERTY() bool bOjo = true;
	UPROPERTY() bool bSubtitulos = true;
	/** Lumen por hardware. Sólo cuenta en Ultra y si el proyecto tiene r.RayTracing. */
	UPROPERTY() bool bTrazado = false;

	/** Mete todo en rango; lo no numérico vuelve al valor de fábrica. */
	void Acotar();
};

/** Una fila del menú de teclas. */
struct FTeclaCasa
{
	const TCHAR* Nombre;
	const TCHAR* Accion;
	FKey PorDefecto;
};

/**
 * Ajustes del juego, guardados en GameUserSettings.ini.
 *
 * REGLA: la calidad nunca da ventaja. Oscuridad, niebla, sombras, linterna, distancia de dibujado, escondites y
 * plantas son iguales en todos los niveles. Por eso iluminación global, reflejos y sombras no bajan de "High"
 * (más abajo el motor apaga Lumen, la niebla volumétrica y las sombras, y la casa se aclararía), y lo que Baja
 * abarata es resolución, texturas, suavizado, efectos y nitidez de las sombras. Ver AplicarCalidad.
 */
UCLASS()
class MICASA_API UAjustesCasa : public UGameUserSettings
{
	GENERATED_BODY()

public:
	/** Nunca falla. Si falta GameUserSettingsClassName en el ini devuelve los de fábrica. */
	static UAjustesCasa& Mis();

	virtual void SetToDefaults() override;
	virtual void LoadSettings(bool bForzar = false) override;
	virtual void ApplyNonResolutionSettings() override;

	/** Nivel en uso, 0 a 3, ya resuelta la automática. */
	int32 Nivel() const;
	/** Mide la placa si está en automática y todavía no se midió. bDeNuevo: mide otra vez. */
	void Medir(bool bDeNuevo = false);
	bool PuedeTrazado() const;

	/** Tecla que corresponde a una acción. Cada tecla de fábrica se reasigna por separado (IA_Mover tiene cuatro). */
	static FKey Tecla(FName Accion, FKey PorDefecto);
	/** Reasigna. Si otra acción usaba esa tecla, se la intercambian. */
	void PonerTecla(FName Accion, FKey PorDefecto, FKey Nueva);
	void TeclasDeFabrica();
	static const TArray<FTeclaCasa>& Catalogo();

	/** Aplica sensibilidad e inversión a la entrada de IA_Mirar. */
	static FVector2D Mirada(const FVector2D& Cruda);
	/** Volumen de un canal, 0 a 1. El general va aparte, sobre la clase de sonido maestra. */
	static float Volumen(ECanalCasa Canal);

	UPROPERTY(Config) FOpcionesCasa Op;
	/** "IA_Accion_TeclaDeFabrica" a tecla elegida. */
	UPROPERTY(Config) TMap<FName, FKey> Teclas;
	/** Resultado de la medición; -1: sin medir. */
	UPROPERTY(Config) int32 NivelMedido = -1;

	/** Cambió alguna tecla: el personaje rearma su mapa. */
	FSimpleMulticastDelegate AlCambiarTeclas;

private:
	static FName IdTecla(FName Accion, const FKey& PorDefecto);
	void AplicarCalidad(int32 N) const;
};
