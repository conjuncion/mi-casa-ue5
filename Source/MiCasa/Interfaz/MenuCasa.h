#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "Engine/EngineBaseTypes.h"
#include "InputCoreTypes.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "MenuCasa.generated.h"

class IInputProcessor;
class SMenuCasa;
class UNetDriver;
class USoundMix;
class UWorld;

enum class EPaginaCasa : uint8 { Nada, Principal, Pausa, Cuaderno, Entrar, Ajustes, AjPantalla, AjImagen, AjSonido, AjLluvia, AjControles, AjTeclas };

/**
 * Menú principal, pausa, ajustes y cuaderno. Se crea solo con la partida.
 * Escape (o Start) abre y cierra; J (o Select) abre el cuaderno. Sin assets: todo Slate.
 */
UCLASS()
class MICASA_API UMenuCasa : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Afuera) const override;
	virtual void Initialize(FSubsystemCollectionBase& Coleccion) override;
	virtual void Deinitialize() override;
	static UMenuCasa* De(const UObject* Contexto);

	bool EstaAbierto() const { return Pagina != EPaginaCasa::Nada; }
	EPaginaCasa PaginaActual() const { return Pagina; }
	void Mostrar(EPaginaCasa Nueva);
	void Cerrar();
	void Atras();

	void Seguir();
	void JugarSolo();
	/** Servidor con lugar para amigos. */
	void Crear(bool bDesdeGuardado);
	void Entrar(const FString& Direccion);
	void VolverAlInicio();
	void Salir();

	/** Lleva los ajustes al sonido y a la pantalla. bImagen: también calidad y gamma. */
	void Aplicar(bool bImagen);

	/** Espera la próxima tecla para esa fila de UAjustesCasa::Catalogo. */
	void EsperarTecla(int32 Fila) { FilaEsperando = Fila; }
	int32 Esperando() const { return FilaEsperando; }
	/** Lo llama el preprocesador de entrada. true: la tecla no sigue de largo. */
	bool AlPulsar(const FKey& Tecla, bool bRepetida);

	FText GetAviso() const { return Aviso; }

private:
	bool Latido(float Dt);
	void AlMundo(UWorld* Mundo);
	bool TengoElFoco() const;
	void FallaRed(UWorld* Mundo, UNetDriver* Red, ENetworkFailure::Type Tipo, const FString& Error);
	void FallaViaje(UWorld* Mundo, ETravelFailure::Type Tipo, const FString& Error);

	TSharedPtr<SMenuCasa> Menu;
	TSharedPtr<IInputProcessor> Entrada;
	FTSTicker::FDelegateHandle Reloj;
	FDelegateHandle OyeRed, OyeViaje;
	TWeakObjectPtr<UWorld> MundoVisto;
	UPROPERTY(Transient) TObjectPtr<USoundMix> Mezcla;

	EPaginaCasa Pagina = EPaginaCasa::Nada;
	/** true: el menú es el de inicio. false: pausa. */
	bool bInicio = false;
	/** El próximo mapa arranca jugando, sin menú, y con o sin la partida guardada. */
	bool bArrancar = false;
	bool bCargar = false;
	bool bPreparado = false;
	int32 FilaEsperando = INDEX_NONE;
	FText Aviso;
};
