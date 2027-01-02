#pragma once

#include "CoreMinimal.h"

/** Adónde va una mano y cómo queda. */
struct FBrazoCasa
{
	/** Muñeca. */
	FVector Meta = FVector::ZeroVector;
	FVector Dedos = FVector::ForwardVector;
	FVector Palma = FVector::DownVector;
	/** Para dónde cae el codo. */
	FVector Codo = FVector::DownVector;
	float Peso = 0.f;
	/** Cuánto cierra cada falange, en radianes. */
	float Cierra = 0.f;
};
