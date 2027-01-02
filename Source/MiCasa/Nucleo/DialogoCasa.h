#pragma once

#include "CoreMinimal.h"
#include "DialogoCasa.generated.h"

/** Una carta para dibujar. Palo: e, b, o, c (españolas); 0 a 3 (Uno, por color); n (negra); x (dada vuelta). */
USTRUCT()
struct MICASA_API FCartaCasa
{
	GENERATED_BODY()

	UPROPERTY() FString Palo;
	UPROPERTY() FString Valor;
	/** 1: la tiró el otro. */
	UPROPERTY() uint8 Lado = 0;
};

USTRUCT()
struct MICASA_API FOpcionCasa
{
	GENERATED_BODY()

	FOpcionCasa() = default;
	explicit FOpcionCasa(const FString& T) : Texto(T) {}
	FOpcionCasa(const FString& T, const FCartaCasa& C) : Texto(T), Carta(C) {}

	UPROPERTY() FString Texto;
	UPROPERTY() FCartaCasa Carta;
};

/** Lo que ve el que está conversando o jugando a las cartas. Lo arma el servidor; el cliente sólo elige un número. */
USTRUCT()
struct MICASA_API FDialogoCasa
{
	GENERATED_BODY()

	/** 0: no hay nada abierto. Cambia con cada pregunta, así una respuesta vieja no vale. */
	UPROPERTY() int32 Serie = 0;
	UPROPERTY() FString Titulo;
	UPROPERTY() FString Que;
	UPROPERTY() TArray<FCartaCasa> Mesa;
	UPROPERTY() TArray<FOpcionCasa> Opciones;
};
