#pragma once

#include "CoreMinimal.h"
#include <atomic>

class UAudioComponent;
class USceneComponent;
class USoundAttenuation;

/** Sonido hecho por código. Nada de archivos. */
enum class EOndaCasa : uint8 { Seno, Triangulo, Sierra, Ruido };

/** Una nota o un soplo de ruido filtrado. Equivale a Ko() y Qo() de la versión web. */
struct FNotaCasa
{
	float Inicio = 0.f;
	float Dura = 0.2f;
	float Hz = 440.f;
	/** Frecuencia final; 0: fija. */
	float HzFin = 0.f;
	float Vol = 0.1f;
	float Q = 1.f;
	EOndaCasa Onda = EOndaCasa::Seno;
	/** true: sube y baja suave, como un soplido. false: golpe que se apaga. */
	bool bSoplada = false;

	static FNotaCasa Tono(float Hz, float Dura, float Vol, float Inicio = 0.f);
	static FNotaCasa Soplo(float Dura, float Hz, float HzFin, float Vol, float Q = 1.2f, float Inicio = 0.f);
	static FNotaCasa Silbo(float Hz, float Dura, float Vol, float Inicio);
};

/** Filtro de estado variable: pasabajos y pasabanda. */
struct FFiltroCasa
{
	float S1 = 0.f, S2 = 0.f;
	float Pasar(float X, float Hz, float Q, bool bBanda);
};

/** Capa continua. El juego escribe los atómicos; el hilo de audio los persigue sin saltos. */
struct FCapaCasa
{
	TArray<float> Hz;
	EOndaCasa Onda = EOndaCasa::Seno;
	float Q = 0.7f;
	float HzTemblor = 5.6f;
	std::atomic<float> Ganancia{0.f};
	std::atomic<float> Tau{1.f};
	std::atomic<float> Corte{500.f};
	std::atomic<float> Temblor{0.f};

	/** Suma esta capa a la mezcla. Sólo desde el hilo de audio. */
	void Sumar(float* Mezcla, int32 N);

private:
	TArray<float> Fases;
	FFiltroCasa Filtro;
	float G = 0.f, C = 500.f, T = 0.f, FaseT = 0.f;
};

typedef TSharedRef<TArray<TUniquePtr<FCapaCasa>>, ESPMode::ThreadSafe> FCapasCasa;

namespace SinteCasa
{
	constexpr int32 Muestras = 24000;

	FCapasCasa NuevasCapas();
	FCapaCasa* Agregar(const FCapasCasa& Capas, std::initializer_list<float> Hz, EOndaCasa Onda, float Corte, float Q = 0.7f);
	/** Sonido continuo sin lugar. Devuelve nullptr si no hay audio. */
	UAudioComponent* Continuo(const UObject* Contexto, const FCapasCasa& Capas);

	/** Una sola vez, sin lugar. */
	UAudioComponent* Tocar(const UObject* Contexto, const TArray<FNotaCasa>& Notas, float Vol);
	/** Una sola vez, en un punto o pegado a algo. Con distancia, dirección y paredes. */
	UAudioComponent* TocarEn(const UObject* Contexto, const FVector& Lugar, const TArray<FNotaCasa>& Notas, float Vol, float Cerca = 130.f, USceneComponent* Pegado = nullptr);

	/** Dibuja las notas en muestras de 16 bits. */
	void Renderizar(const TArray<FNotaCasa>& Notas, TArray<int16>& Salida);
}
