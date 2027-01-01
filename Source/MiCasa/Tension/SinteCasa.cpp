#include "Tension/SinteCasa.h"

#include "Components/AudioComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWaveProcedural.h"
#include "TimerManager.h"

namespace SinteCasaPriv
{
	static float Onda(EOndaCasa O, float F)
	{
		switch (O)
		{
		case EOndaCasa::Triangulo: return 1.f - 4.f * FMath::Abs(F - 0.5f);
		case EOndaCasa::Sierra: return 2.f * F - 1.f;
		default: return FMath::Sin(2.f * UE_PI * F);
		}
	}

	/** Ruido blanco barato, apto para el hilo de audio. */
	static float Blanco(uint32& Semilla)
	{
		Semilla = Semilla * 1664525u + 1013904223u;
		return static_cast<float>(Semilla >> 8) / 8388607.5f - 1.f;
	}

	static int16 A16(float X)
	{
		return static_cast<int16>(FMath::Tanh(X) * 32000.f);
	}

	static USoundWaveProcedural* NuevaOnda(const UObject* Contexto)
	{
		const UWorld* W = Contexto ? Contexto->GetWorld() : nullptr;
		if (!W || !W->bAllowAudioPlayback || W->GetNetMode() == NM_DedicatedServer) return nullptr;
		USoundWaveProcedural* S = NewObject<USoundWaveProcedural>();
		S->SetSampleRate(SinteCasa::Muestras);
		S->NumChannels = 1;
		S->Duration = INDEFINITELY_LOOPING_DURATION;
		S->SoundGroup = SOUNDGROUP_Default;
		S->bLooping = false;
		return S;
	}

	/** Carga las notas y devuelve los segundos que duran. */
	static float Cargar(USoundWaveProcedural* S, const TArray<FNotaCasa>& Notas)
	{
		TArray<int16> Datos;
		SinteCasa::Renderizar(Notas, Datos);
		if (Datos.Num() == 0) return 0.f;
		S->QueueAudio(reinterpret_cast<const uint8*>(Datos.GetData()), Datos.Num() * sizeof(int16));
		return static_cast<float>(Datos.Num()) / SinteCasa::Muestras;
	}

	/** La onda por código no termina sola: se corta por reloj y el componente se destruye. */
	static UAudioComponent* CortarLuego(UAudioComponent* A, float Seg)
	{
		UWorld* W = A ? A->GetWorld() : nullptr;
		if (!W) return A;
		FTimerHandle T;
		W->GetTimerManager().SetTimer(T, FTimerDelegate::CreateWeakLambda(A, [A] { A->Stop(); }), Seg + 0.3f, false);
		return A;
	}
}

/* ---- notas ---- */

FNotaCasa FNotaCasa::Tono(float InHz, float InDura, float InVol, float InInicio)
{
	FNotaCasa N;
	N.Hz = InHz;
	N.Dura = InDura;
	N.Vol = InVol;
	N.Inicio = InInicio;
	return N;
}

FNotaCasa FNotaCasa::Soplo(float InDura, float InHz, float InHzFin, float InVol, float InQ, float InInicio)
{
	FNotaCasa N = Tono(InHz, InDura, InVol, InInicio);
	N.HzFin = InHzFin;
	N.Q = InQ;
	N.Onda = EOndaCasa::Ruido;
	return N;
}

FNotaCasa FNotaCasa::Silbo(float InHz, float InDura, float InVol, float InInicio)
{
	FNotaCasa N = Tono(InHz, InDura, InVol, InInicio);
	N.bSoplada = true;
	return N;
}

float FFiltroCasa::Pasar(float X, float Hz, float Q, bool bBanda)
{
	const float W = FMath::Tan(UE_PI * FMath::Clamp(Hz / SinteCasa::Muestras, 0.0005f, 0.45f));
	const float K = 1.f / FMath::Max(Q, 0.1f);
	const float A1 = 1.f / (1.f + W * (W + K)), A2 = W * A1, A3 = W * A2;
	const float V3 = X - S2;
	const float V1 = A1 * S1 + A2 * V3;
	const float V2 = S2 + A2 * S1 + A3 * V3;
	S1 = 2.f * V1 - S1;
	S2 = 2.f * V2 - S2;
	return bBanda ? K * V1 : V2;
}

void SinteCasa::Renderizar(const TArray<FNotaCasa>& Notas, TArray<int16>& Salida)
{
	float Fin = 0.f;
	for (const FNotaCasa& N : Notas) Fin = FMath::Max(Fin, N.Inicio + N.Dura);
	TArray<float> Mezcla;
	Mezcla.SetNumZeroed(FMath::CeilToInt(FMath::Clamp(Fin, 0.f, 12.f) * Muestras));
	uint32 Semilla = static_cast<uint32>(FMath::Rand()) + 1u;

	for (const FNotaCasa& N : Notas)
	{
		const int32 De = FMath::Max(0, FMath::RoundToInt(N.Inicio * Muestras));
		const int32 Largo = FMath::RoundToInt(N.Dura * Muestras);
		const int32 Cuantas = FMath::Min(Largo, Mezcla.Num() - De);
		FFiltroCasa Filtro;
		float Fase = 0.f;
		for (int32 i = 0; i < Cuantas; ++i)
		{
			const float T = static_cast<float>(i) / static_cast<float>(Largo), Seg = static_cast<float>(i) / Muestras;
			float Hz = N.HzFin > 0.f ? N.Hz * FMath::Pow(N.HzFin / N.Hz, T) : N.Hz;
			float Env;
			if (N.bSoplada)
			{
				Env = FMath::SmoothStep(0.f, 0.16f, T) * (1.f - FMath::SmoothStep(0.72f, 1.f, T));
				Hz *= 1.f + 0.006f * FMath::Sin(2.f * UE_PI * 5.2f * Seg) - 0.02f * (1.f - FMath::SmoothStep(0.f, 0.12f, T));
			}
			else
			{
				// Ataque de 3 ms para que no chasquee y caída exponencial hasta 0,001.
				Env = FMath::Min(1.f, Seg / 0.003f) * FMath::Pow(0.001f / FMath::Max(N.Vol, 0.0011f), T);
			}
			float X;
			if (N.Onda == EOndaCasa::Ruido) X = Filtro.Pasar(SinteCasaPriv::Blanco(Semilla), Hz, N.Q, true);
			else
			{
				Fase = FMath::Frac(Fase + Hz / Muestras);
				X = SinteCasaPriv::Onda(N.Onda, Fase);
			}
			Mezcla[De + i] += X * Env * N.Vol;
		}
	}
	Salida.SetNumUninitialized(Mezcla.Num());
	for (int32 i = 0; i < Mezcla.Num(); ++i) Salida[i] = SinteCasaPriv::A16(Mezcla[i]);
}

/* ---- capas ---- */

void FCapaCasa::Sumar(float* Mezcla, int32 N)
{
	if (Fases.Num() != Hz.Num())
	{
		Fases.SetNumZeroed(Hz.Num());
		C = Corte.load();
	}
	const float MetaG = Ganancia.load(), MetaC = Corte.load(), MetaT = Temblor.load();
	if (MetaG <= 0.f && G < 0.00001f) { G = 0.f; return; }
	const float K = 1.f - FMath::Exp(-1.f / (FMath::Max(Tau.load(), 0.01f) * SinteCasa::Muestras));
	for (int32 i = 0; i < N; ++i)
	{
		G += (MetaG - G) * K;
		C += (MetaC - C) * 0.0002f;
		T += (MetaT - T) * 0.0002f;
		FaseT = FMath::Frac(FaseT + HzTemblor / SinteCasa::Muestras);
		float X = 0.f;
		for (int32 j = 0; j < Hz.Num(); ++j)
		{
			Fases[j] = FMath::Frac(Fases[j] + Hz[j] / SinteCasa::Muestras);
			X += SinteCasaPriv::Onda(Onda, Fases[j]);
		}
		Mezcla[i] += Filtro.Pasar(X, C, Q, false) * FMath::Max(0.f, G + T * FMath::Sin(2.f * UE_PI * FaseT));
	}
}

FCapasCasa SinteCasa::NuevasCapas()
{
	return MakeShared<TArray<TUniquePtr<FCapaCasa>>, ESPMode::ThreadSafe>();
}

FCapaCasa* SinteCasa::Agregar(const FCapasCasa& Capas, std::initializer_list<float> Hz, EOndaCasa Onda, float Corte, float Q)
{
	TUniquePtr<FCapaCasa> Capa = MakeUnique<FCapaCasa>();
	Capa->Hz = TArray<float>(Hz);
	Capa->Onda = Onda;
	Capa->Q = Q;
	Capa->Corte = Corte;
	FCapaCasa* P = Capa.Get();
	Capas->Add(MoveTemp(Capa));
	return P;
}

UAudioComponent* SinteCasa::Continuo(const UObject* Contexto, const FCapasCasa& Capas)
{
	USoundWaveProcedural* S = SinteCasaPriv::NuevaOnda(Contexto);
	if (!S) return nullptr;
	S->VirtualizationMode = EVirtualizationMode::PlayWhenSilent;
	// Corre en el hilo de audio. Las capas viven mientras viva la onda.
	S->OnSoundWaveProceduralUnderflow = FOnSoundWaveProceduralUnderflow::CreateLambda([Capas](USoundWaveProcedural* Onda, int32 Pedidas)
	{
		const int32 N = FMath::Max(Pedidas, 512);
		TArray<float> Mezcla;
		Mezcla.SetNumZeroed(N);
		for (const TUniquePtr<FCapaCasa>& Capa : *Capas) Capa->Sumar(Mezcla.GetData(), N);
		TArray<int16> Salida;
		Salida.SetNumUninitialized(N);
		for (int32 i = 0; i < N; ++i) Salida[i] = SinteCasaPriv::A16(Mezcla[i]);
		Onda->QueueAudio(reinterpret_cast<const uint8*>(Salida.GetData()), N * sizeof(int16));
	});
	return UGameplayStatics::SpawnSound2D(Contexto, S, 1.f, 1.f, 0.f, nullptr, false, false);
}

UAudioComponent* SinteCasa::Tocar(const UObject* Contexto, const TArray<FNotaCasa>& Notas, float Vol)
{
	USoundWaveProcedural* S = Vol > 0.f ? SinteCasaPriv::NuevaOnda(Contexto) : nullptr;
	if (!S) return nullptr;
	const float Seg = SinteCasaPriv::Cargar(S, Notas);
	return Seg > 0.f ? SinteCasaPriv::CortarLuego(UGameplayStatics::SpawnSound2D(Contexto, S, Vol), Seg) : nullptr;
}

UAudioComponent* SinteCasa::TocarEn(const UObject* Contexto, const FVector& Lugar, const TArray<FNotaCasa>& Notas, float Vol, float Cerca, USceneComponent* Pegado)
{
	USoundWaveProcedural* S = Vol > 0.f ? SinteCasaPriv::NuevaOnda(Contexto) : nullptr;
	if (!S) return nullptr;
	const float Seg = SinteCasaPriv::Cargar(S, Notas);
	if (Seg <= 0.f) return nullptr;

	USoundAttenuation* At = NewObject<USoundAttenuation>();
	FSoundAttenuationSettings& F = At->Attenuation;
	F.bAttenuate = true;
	F.bSpatialize = true;
	F.DistanceAlgorithm = EAttenuationDistanceModel::NaturalSound;
	F.dBAttenuationAtMax = -36.f;
	F.AttenuationShape = EAttenuationShape::Sphere;
	F.AttenuationShapeExtents = FVector(Cerca, 0.f, 0.f);
	F.FalloffDistance = 1700.f;
	// Del otro lado de una pared se oye apagado, como en la web (620 Hz y 0,72).
	F.bEnableOcclusion = true;
	F.OcclusionTraceChannel = ECC_Visibility;
	F.OcclusionLowPassFilterFrequency = 620.f;
	F.OcclusionVolumeAttenuation = 0.72f;
	F.OcclusionInterpolationTime = 0.2f;

	UAudioComponent* A = Pegado
		? UGameplayStatics::SpawnSoundAttached(S, Pegado, NAME_None, Lugar, FRotator::ZeroRotator, EAttachLocation::KeepWorldPosition, true, Vol, 1.f, 0.f, At)
		: UGameplayStatics::SpawnSoundAtLocation(Contexto, S, Lugar, FRotator::ZeroRotator, Vol, 1.f, 0.f, At);
	return SinteCasaPriv::CortarLuego(A, Seg);
}
