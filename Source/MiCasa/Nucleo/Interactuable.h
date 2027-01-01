#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "Interactuable.generated.h"

class APersonajeCasa;

UINTERFACE(BlueprintType)
class MICASA_API UInteractuable : public UInterface
{
	GENERATED_BODY()
};

/** Única forma de interactuar: un texto, una condición y una acción. La acción corre siempre en el servidor. */
class MICASA_API IInteractuable
{
	GENERATED_BODY()

public:
	/** Lo que se lee al mirarlo. Vacío: no se muestra nada. Corre en el cliente. */
	UFUNCTION(BlueprintNativeEvent, Category = "Casa")
	FText TextoUsar(const APersonajeCasa* Quien) const;
	virtual FText TextoUsar_Implementation(const APersonajeCasa* Quien) const { return FText::GetEmpty(); }

	UFUNCTION(BlueprintNativeEvent, Category = "Casa")
	bool PuedeUsar(const APersonajeCasa* Quien) const;
	virtual bool PuedeUsar_Implementation(const APersonajeCasa* Quien) const { return true; }

	/** Sólo en el servidor. */
	UFUNCTION(BlueprintNativeEvent, Category = "Casa")
	void Usar(APersonajeCasa* Quien);
	virtual void Usar_Implementation(APersonajeCasa* Quien) {}
};
