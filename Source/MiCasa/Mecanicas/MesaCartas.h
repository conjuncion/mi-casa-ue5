#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Nucleo/DialogoCasa.h"
#include "Nucleo/Interactuable.h"
#include "MesaCartas.generated.h"

class APersonajeCasa;
class UBoxComponent;

/** Cuentas del truco y del Uno, sin mundo: se pueden probar solas. */
struct FNaipe
{
	TCHAR Palo = TEXT('e');
	int32 N = 1;
};
struct FCartaUno
{
	/** 0 a 3: color. 4: comodín. */
	int32 Color = 0;
	/** 0 a 9; 10 salta, 11 da vuelta, 12 roba dos, 13 comodín, 14 roba cuatro. */
	int32 V = 0;
};
namespace ReglasCartas
{
	MICASA_API int32 Fuerza(const FNaipe& C);
	MICASA_API int32 Envido(const TArray<FNaipe>& M);
	/** -1: sigue. 0 o 1: quién ganó la mano. Baza: 0, 1, o 2 si fue parda. */
	MICASA_API int32 GanaMano(const TArray<int32>& Bazas, int32 Mano);
}

/** Mesa del patio: truco a 15 y Uno contra Ernesto, de día. Juega uno por vez; todo lo decide el servidor. */
UCLASS()
class MICASA_API AMesaCartas : public AActor, public IInteractuable
{
	GENERATED_BODY()

public:
	AMesaCartas();
	virtual void Tick(float Dt) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual FText TextoUsar_Implementation(const APersonajeCasa* Quien) const override;
	virtual bool PuedeUsar_Implementation(const APersonajeCasa* Quien) const override { return !bOcupada; }
	virtual void Usar_Implementation(APersonajeCasa* Quien) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Casa") TObjectPtr<UBoxComponent> Caja;
	/** Dónde se para Ernesto, respecto de la mesa. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casa") FVector LugarErnesto = FVector(0.f, -95.f, 0.f);

private:
	enum class EHacer : uint8 { Nada, Viene, Truco, Uno };

	void Cerrar(const FString& Frase = FString());
	void Luego(float Segundos, TFunction<void()> Que);
	void Mostrar(const FString& Que, TArray<FOpcionCasa> Op, TFunction<void(int32)> F);
	void Menu(const FString& Que);

	void EmpezarTruco();
	void Repartir();
	void Turno();
	void JuegaErnesto();
	void Tirar(int32 Quien, int32 i);
	void Cantar(int32 Quien);
	void ResponderTruco(int32 Canto, TCHAR R);
	void CantarEnvido(int32 Quien, TCHAR Cual);
	void ResponderEnvido(TCHAR R);
	void FinMano(int32 Gana, const FString& Frase);
	int32 FuerzaErnesto() const;

	void EmpezarUno();
	void TurnoUno(const FString& Frase);
	bool Va(const FCartaUno& C) const;
	void Robar(int32 Quien, int32 Cuantas);
	void JugarUno(int32 Quien, int32 i, int32 ColorElegido);
	FCartaCasa VerUno(const FCartaUno& C) const;

	UPROPERTY(Replicated) bool bOcupada = false;
	TWeakObjectPtr<APersonajeCasa> Jugador;
	EHacer Juego = EHacer::Nada;
	TFunction<void()> Pendiente;
	float Falta = 0.f, Espera = 0.f;
	FString Titulo;

	// Truco
	TArray<FNaipe> Manos[2], Todo[2];
	struct FTirada { int32 Quien; FNaipe C; int32 Baza; };
	TArray<FTirada> Tiradas;
	TArray<int32> Bazas;
	int32 Puntos[2] = {0, 0};
	int32 Vale = 1, UltimoCanto = -1, EsMano = 0, Toca = 0;
	bool bEnvido = false;
	int32 EnvSuma = 0, EnvPrevio = 0, EnvQuien = 0;
	TCHAR EnvCual = TEXT('e');

	// Uno
	TArray<FCartaUno> Mazo, Descarte, ManoUno[2];
	int32 Color = 0;
	bool bDijoUno = false;
};
