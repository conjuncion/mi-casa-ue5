#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "Dormible.generated.h"

UINTERFACE(BlueprintType)
class MICASA_API UDormible : public UInterface
{
	GENERATED_BODY()
};

/** El que puede caer dormido: Ernesto, un vecino. Se llama sólo en el servidor. */
class MICASA_API IDormible
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, Category = "Casa")
	void Dormir(float Segundos);
	virtual void Dormir_Implementation(float Segundos) {}
};
