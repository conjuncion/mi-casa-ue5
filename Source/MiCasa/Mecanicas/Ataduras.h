#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Ataduras.generated.h"

class AObjetoCasa;
class UInstancedStaticMeshComponent;
class UPhysicsConstraintComponent;
class UPrimitiveComponent;

/** Cinta: une dos objetos con una articulación rígida mientras los dos están sueltos. */
UCLASS()
class MICASA_API AUnionCasa : public AActor
{
	GENERATED_BODY()

public:
	AUnionCasa();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Servidor: rehace la articulación, o la corta si alguno está en la mano. */
	void Montar();
	bool Une(const AObjetoCasa* O) const { return O && (Uno == O || Otro == O); }
	AObjetoCasa* Pareja(const AObjetoCasa* O) const { return Uno == O ? Otro.Get() : Uno.Get(); }

	UPROPERTY(VisibleAnywhere, Category = "Casa") TObjectPtr<UPhysicsConstraintComponent> Junta;
	UPROPERTY(Replicated) TObjectPtr<AObjetoCasa> Uno;
	UPROPERTY(Replicated) TObjectPtr<AObjetoCasa> Otro;
};

/** Soga entre dos puntas, con o sin polea. El servidor tira; cada máquina la dibuja. */
UCLASS()
class MICASA_API ASogaCasa : public AActor
{
	GENERATED_BODY()

public:
	ASogaCasa();
	virtual void BeginPlay() override;
	virtual void Tick(float Dt) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	void Atar(AActor* A, AActor* B);
	void PasarPorPolea(const FVector& Donde);
	/** La otra punta a una cosa, o a un punto fijo si B es nulo. */
	void Cerrar(AActor* B, const FVector& Punto);
	bool Toca(const AActor* A) const { return A && (PuntaA == A || PuntaB == A); }

	UPROPERTY(VisibleAnywhere, Category = "Casa") TObjectPtr<UInstancedStaticMeshComponent> Tramos;
	UPROPERTY(Replicated) TObjectPtr<AActor> PuntaA;
	UPROPERTY(Replicated) TObjectPtr<AActor> PuntaB;
	UPROPERTY(Replicated) FVector PuntoB = FVector::ZeroVector;
	UPROPERTY(Replicated) FVector Polea = FVector::ZeroVector;
	UPROPERTY(Replicated) bool bPolea = false;
	UPROPERTY(Replicated) float Largo = 200.f;

private:
	FVector LugarDe(const AActor* A) const;
	float Distancia() const;
	void Dibujar(const FVector& A, const FVector& B);
	void Tirar(const FVector& A, const FVector& B);
};
