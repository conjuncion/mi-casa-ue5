#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "GameFramework/Character.h"
#include "Ernesto/BrazoCasa.h"
#include "Mecanicas/Dormible.h"
#include "Nucleo/Interactuable.h"
#include "Ernesto.generated.h"

class UAnimSequence;
class USoundAttenuation;
class USoundBase;

/** Mezcla dos animaciones y le gira la cabeza. Evita un grafo de animación para algo tan simple. */
USTRUCT()
struct FProxyErnesto : public FAnimInstanceProxy
{
	GENERATED_BODY()

	FProxyErnesto() = default;
	explicit FProxyErnesto(UAnimInstance* I) : FAnimInstanceProxy(I) {}
	virtual void PreUpdate(UAnimInstance* I, float Dt) override;
	virtual bool Evaluate(FPoseContext& Salida) override;

	TObjectPtr<UAnimSequence> A = nullptr, B = nullptr;
	float TiempoA = 0.f, TiempoB = 0.f, PesoB = 1.f, Yaw = 0.f, Pitch = 0.f;
	/** Brazos que van a un punto: 0 derecho, 1 izquierdo. Todo en el espacio de la malla. */
	FBrazoCasa Brazos[2];
};

UCLASS(Transient, NotBlueprintable)
class MICASA_API UAnimErnesto : public UAnimInstance
{
	GENERATED_BODY()

public:
	virtual void NativeUpdateAnimation(float Dt) override;

	UPROPERTY(Transient) TObjectPtr<UAnimSequence> Antes;
	UPROPERTY(Transient) TObjectPtr<UAnimSequence> Ahora;
	float TiempoAntes = 0.f, TiempoAhora = 0.f, Peso = 1.f, Yaw = 0.f, Pitch = 0.f;
	FBrazoCasa Brazos[2];

protected:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override { return new FProxyErnesto(this); }
	virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* P) override { delete static_cast<FProxyErnesto*>(P); }
};

/** El cuerpo de Ernesto. No corre ni grita. Decide ACabezaErnesto; acá queda lo que el cliente necesita para animarlo. */
UCLASS()
class MICASA_API AErnesto : public ACharacter, public IInteractuable, public IDormible
{
	GENERATED_BODY()

public:
	AErnesto();
	static AErnesto* De(const UObject* Contexto);

	virtual void BeginPlay() override;
	virtual void Tick(float Dt) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	virtual FText TextoUsar_Implementation(const APersonajeCasa* Quien) const override;
	virtual bool PuedeUsar_Implementation(const APersonajeCasa* Quien) const override { return !bDormido && !bAdentro; }
	virtual void Usar_Implementation(APersonajeCasa* Quien) override;

	/** Servidor: queda dormido donde está (somnífero, golpe del auto). */
	virtual void Dormir_Implementation(float Segundos) override;
	/** Atajo para C++; desde Blueprint se usa el mensaje de la interfaz Dormible. */
	void Dormir(float Segundos) { Dormir_Implementation(Segundos); }
	/** Servidor: está del otro lado de la puerta del fondo; no se lo ve. */
	void PonerAdentro(bool b);
	/** Altura de los ojos, 155 cm sobre el piso. */
	FVector OjosErnesto() const;

	/** Sonido del lugar para todos. Si la clave no tiene sonido asignado, no pasa nada. */
	UFUNCTION(NetMulticast, Unreliable) void Sonar(FName Cual, FVector Donde, float Volumen);

	/** llave, pava, respira, golpe, arrastre, metal, paso, porton. Se cargan en BP_Ernesto. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casa") TMap<FName, TObjectPtr<USoundBase>> Sonidos;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casa") TObjectPtr<USoundAttenuation> Atenuacion;

	/** caminar, quieto, mirar, oreja, telefono, diario, hablar. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casa") TMap<FName, TObjectPtr<UAnimSequence>> Animaciones;
	/** Velocidad a la que fue grabada la caminata, en cm/s: los pies no patinan. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casa") float VelocidadGrabada = 82.f;
	UAnimSequence* AnimacionDeAhora(float& Ritmo) const;

	/** Qué hace con las manos: fregar, revolver, oreja, diario… */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Casa") FName Gesto;
	/** Punto del mundo que mira. Llega de golpe; los ojos y la cabeza van primero y el cuerpo después. */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Casa") FVector PuntoMira = FVector::ZeroVector;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Casa") bool bSilbando = false;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Casa") bool bDormido = false;
	UPROPERTY(ReplicatedUsing = OnRep_Adentro, BlueprintReadOnly, Category = "Casa") bool bAdentro = false;

	/** Para el AnimBP: giro de cabeza respecto del cuerpo, ya suavizado, en grados. */
	UPROPERTY(BlueprintReadOnly, Category = "Casa") float MiradaYaw = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "Casa") float MiradaPitch = 0.f;

private:
	UFUNCTION() void OnRep_Adentro();
	float RestoSueno = 0.f;
};
