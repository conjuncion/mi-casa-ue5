#include "Interfaz/AjustesCasa.h"

#include "Engine/Engine.h"
#include "HAL/IConsoleManager.h"
#include "Nucleo/CasaTipos.h"

namespace AjustesCasaPriv
{
	static void Poner(const TCHAR* Nombre, float Valor)
	{
		// Prioridad por encima de la escalabilidad: lo que fijamos acá no lo pisa ningún sg.*
		if (IConsoleVariable* C = IConsoleManager::Get().FindConsoleVariable(Nombre)) C->Set(Valor, ECVF_SetByGameSetting);
	}

	static void Rango(float& V, float Min, float Max, float Fabrica)
	{
		V = FMath::IsFinite(V) ? FMath::Clamp(V, Min, Max) : Fabrica;
	}
}

void FOpcionesCasa::Acotar()
{
	using AjustesCasaPriv::Rango;
	const FOpcionesCasa F;
	if (Calidad > ECalidadCasa::Automatica) Calidad = F.Calidad;
	Rango(Escala, 0.f, 100.f, F.Escala);
	if (Escala > 0.f) Escala = FMath::Max(Escala, 50.f);
	Rango(CampoVision, 70.f, 100.f, F.CampoVision);
	Rango(Brillo, -1.f, 1.f, F.Brillo);
	Rango(Grano, 0.f, 2.f, F.Grano);
	Rango(PercepcionVision, 0.f, 1.f, F.PercepcionVision);
	Rango(PercepcionOido, 0.f, 1.f, F.PercepcionOido);
	Rango(RuidosFalsos, 0.f, 1.f, F.RuidosFalsos);
	Rango(LluviaModo, 0.f, 4.f, F.LluviaModo);
	Rango(LluviaGotas, 0.2f, 1.5f, F.LluviaGotas);
	Rango(LluviaCharcos, 0.f, 1.5f, F.LluviaCharcos);
	Rango(LluviaOndas, 0.f, 1.5f, F.LluviaOndas);
	Rango(LluviaVolumen, 0.f, 1.f, F.LluviaVolumen);
	Rango(VolumenGeneral, 0.f, 1.f, F.VolumenGeneral);
	Rango(VolumenMusica, 0.f, 1.f, F.VolumenMusica);
	Rango(VolumenEfectos, 0.f, 1.f, F.VolumenEfectos);
	Rango(VolumenVoces, 0.f, 1.f, F.VolumenVoces);
	Rango(Sensibilidad, 0.1f, 4.f, F.Sensibilidad);
}

UAjustesCasa& UAjustesCasa::Mis()
{
	UAjustesCasa* A = GEngine ? Cast<UAjustesCasa>(GEngine->GetGameUserSettings()) : nullptr;
	return A ? *A : *GetMutableDefault<UAjustesCasa>();
}

void UAjustesCasa::SetToDefaults()
{
	Super::SetToDefaults();
	Op = FOpcionesCasa();
	Teclas.Reset();
	NivelMedido = -1;
}

void UAjustesCasa::LoadSettings(bool bForzar)
{
	Super::LoadSettings(bForzar);
	Op.Acotar();
}

int32 UAjustesCasa::Nivel() const
{
	if (Op.Calidad != ECalidadCasa::Automatica) return static_cast<int32>(Op.Calidad);
	return NivelMedido < 0 ? 1 : FMath::Min(NivelMedido, 3);
}

void UAjustesCasa::Medir(bool bDeNuevo)
{
	if (Op.Calidad != ECalidadCasa::Automatica || (NivelMedido >= 0 && !bDeNuevo)) return;
	RunHardwareBenchmark();
	const float Placa = GetLastGPUBenchmarkResult();
	if (Placa <= 0.f) return;
	// El índice se corrige por los píxeles a dibujar. Cortes estimados: hay que calibrarlos en placas reales.
	const FIntPoint R = GetScreenResolution();
	const float Pixeles = FMath::Max(1.f, static_cast<float>(R.X) * static_cast<float>(R.Y) / (1920.f * 1080.f));
	const float I = Placa / Pixeles;
	NivelMedido = I < 130.f ? 0 : I < 260.f ? 1 : I < 520.f ? 2 : 3;
	UE_LOG(LogMiCasa, Log, TEXT("Calidad automática: placa %.0f, procesador %.0f, nivel %d"), Placa, GetLastCPUBenchmarkResult(), NivelMedido);
}

bool UAjustesCasa::PuedeTrazado() const
{
	const IConsoleVariable* C = IConsoleManager::Get().FindConsoleVariable(TEXT("r.RayTracing"));
	return Nivel() == 3 && C && C->GetInt() > 0;
}

void UAjustesCasa::ApplyNonResolutionSettings()
{
	Op.Acotar();
	const int32 N = Nivel();
	static const float EscalaPorNivel[] = {58.f, 67.f, 77.f, 100.f};

	// Igual para todos: define qué se ve y qué no.
	SetViewDistanceQuality(3);
	SetGlobalIlluminationQuality(FMath::Max(2, N));
	SetReflectionQuality(FMath::Max(2, N));
	SetShadowQuality(FMath::Max(2, N));
	// Sólo aspecto y costo.
	SetAntiAliasingQuality(FMath::Max(1, N));
	SetTextureQuality(N);
	SetVisualEffectQuality(N);
	SetPostProcessingQuality(N);
	SetFoliageQuality(N);
	SetShadingQuality(N);
	SetResolutionScaleValueEx(Op.Escala > 0.f ? Op.Escala : EscalaPorNivel[N]);
	Super::ApplyNonResolutionSettings();

	AplicarCalidad(N);
	if (GEngine) GEngine->DisplayGamma = 2.2f + 0.15f * Op.Brillo;
}

void UAjustesCasa::AplicarCalidad(int32 N) const
{
	using AjustesCasaPriv::Poner;
	// Candados contra la ventaja: los niveles bajos del motor apagan cada una de estas cosas.
	Poner(TEXT("r.VolumetricFog"), 1.f);
	Poner(TEXT("r.SkyLight.RealTimeReflectionCapture"), 1.f);
	Poner(TEXT("r.EyeAdaptationQuality"), 2.f); // sin esto se pierde la exposición manual de ACieloCasa
	Poner(TEXT("r.Tonemapper.Quality"), 5.f); // viñeta y grano
	Poner(TEXT("r.SceneColorFringeQuality"), 1.f);
	Poner(TEXT("foliage.DensityScale"), 1.f); // las plantas tapan; el pasto corto no
	static const float Pasto[] = {0.4f, 0.6f, 0.85f, 1.f};
	Poner(TEXT("grass.DensityScale"), Pasto[N]);

	// Las sombras están siempre; cambia su nitidez.
	static const float Sol[] = {0.5f, 0.f, -0.5f, -1.5f};
	static const float Lampara[] = {1.5f, 1.f, 0.5f, 0.f};
	Poner(TEXT("r.Shadow.Virtual.ResolutionLodBiasDirectional"), Sol[N]);
	Poner(TEXT("r.Shadow.Virtual.ResolutionLodBiasLocal"), Lampara[N]);

	Poner(TEXT("r.Lumen.HardwareRayTracing"), Op.bTrazado && PuedeTrazado() ? 1.f : 0.f);
}

/* ---- teclas ---- */

FName UAjustesCasa::IdTecla(FName Accion, const FKey& PorDefecto)
{
	return FName(*FString::Printf(TEXT("%s_%s"), *Accion.ToString(), *PorDefecto.GetFName().ToString()));
}

FKey UAjustesCasa::Tecla(FName Accion, FKey PorDefecto)
{
	const FKey* K = Mis().Teclas.Find(IdTecla(Accion, PorDefecto));
	return K && K->IsValid() ? *K : PorDefecto;
}

void UAjustesCasa::PonerTecla(FName Accion, FKey PorDefecto, FKey Nueva)
{
	if (!Nueva.IsValid()) return;
	const FName Id = IdTecla(Accion, PorDefecto);
	auto Actual = [this](FName I, const FKey& Fabrica) { const FKey* K = Teclas.Find(I); return K && K->IsValid() ? *K : Fabrica; };
	const FKey Vieja = Actual(Id, PorDefecto);
	if (Vieja == Nueva) return;
	for (const FTeclaCasa& T : Catalogo())
	{
		const FName Otra = IdTecla(T.Accion, T.PorDefecto);
		if (Otra != Id && Actual(Otra, T.PorDefecto) == Nueva) Teclas.Add(Otra, Vieja);
	}
	Teclas.Add(Id, Nueva);
	AlCambiarTeclas.Broadcast();
}

void UAjustesCasa::TeclasDeFabrica()
{
	Teclas.Reset();
	AlCambiarTeclas.Broadcast();
}

const TArray<FTeclaCasa>& UAjustesCasa::Catalogo()
{
	// Una fila por cada tecla de fábrica de PersonajeCasa.cpp. Acción nueva, fila nueva.
	static const TArray<FTeclaCasa> L = {
		{TEXT("Adelante"), TEXT("IA_Mover"), EKeys::W},
		{TEXT("Atrás"), TEXT("IA_Mover"), EKeys::S},
		{TEXT("Izquierda"), TEXT("IA_Mover"), EKeys::A},
		{TEXT("Derecha"), TEXT("IA_Mover"), EKeys::D},
		{TEXT("Correr"), TEXT("IA_Correr"), EKeys::LeftShift},
		{TEXT("Agacharse"), TEXT("IA_Agacharse"), EKeys::C},
		{TEXT("Agacharse (otra)"), TEXT("IA_Agacharse"), EKeys::LeftControl},
		{TEXT("Saltar"), TEXT("IA_Saltar"), EKeys::SpaceBar},
		{TEXT("Usar"), TEXT("IA_Usar"), EKeys::E},
		{TEXT("Agarrar"), TEXT("IA_Agarrar"), EKeys::LeftMouseButton},
		{TEXT("Lanzar"), TEXT("IA_Lanzar"), EKeys::RightMouseButton},
		{TEXT("Soltar"), TEXT("IA_Soltar"), EKeys::Q},
		{TEXT("Combinar"), TEXT("IA_Combinar"), EKeys::G},
		{TEXT("Linterna"), TEXT("IA_Linterna"), EKeys::L},
		{TEXT("Cámara del vehículo"), TEXT("IA_Camara"), EKeys::V},
		{TEXT("Cambiar el clima"), TEXT("IA_Clima"), EKeys::Y},
		{TEXT("Cuaderno"), TEXT("IA_Cuaderno"), EKeys::J},
		{TEXT("Lugar 1"), TEXT("IA_Lugar1"), EKeys::One},
		{TEXT("Lugar 2"), TEXT("IA_Lugar2"), EKeys::Two},
		{TEXT("Lugar 3"), TEXT("IA_Lugar3"), EKeys::Three},
		{TEXT("Lugar 4"), TEXT("IA_Lugar4"), EKeys::Four},
		{TEXT("Joystick: correr"), TEXT("IA_Correr"), EKeys::Gamepad_LeftThumbstick},
		{TEXT("Joystick: agacharse"), TEXT("IA_Agacharse"), EKeys::Gamepad_FaceButton_Right},
		{TEXT("Joystick: saltar"), TEXT("IA_Saltar"), EKeys::Gamepad_FaceButton_Bottom},
		{TEXT("Joystick: usar"), TEXT("IA_Usar"), EKeys::Gamepad_FaceButton_Left},
		{TEXT("Joystick: agarrar"), TEXT("IA_Agarrar"), EKeys::Gamepad_RightTrigger},
		{TEXT("Joystick: lanzar"), TEXT("IA_Lanzar"), EKeys::Gamepad_LeftTrigger},
		{TEXT("Joystick: soltar"), TEXT("IA_Soltar"), EKeys::Gamepad_DPad_Down},
		{TEXT("Joystick: combinar"), TEXT("IA_Combinar"), EKeys::Gamepad_FaceButton_Top},
		{TEXT("Joystick: linterna"), TEXT("IA_Linterna"), EKeys::Gamepad_DPad_Up},
		{TEXT("Joystick: cuaderno"), TEXT("IA_Cuaderno"), EKeys::Gamepad_Special_Left},
	};
	return L;
}

FVector2D UAjustesCasa::Mirada(const FVector2D& Cruda)
{
	const FOpcionesCasa& O = Mis().Op;
	return FVector2D(Cruda.X * O.Sensibilidad, Cruda.Y * O.Sensibilidad * (O.bInvertirY ? -1.0 : 1.0));
}

float UAjustesCasa::Volumen(ECanalCasa Canal)
{
	const FOpcionesCasa& O = Mis().Op;
	switch (Canal)
	{
	case ECanalCasa::Musica: return O.VolumenMusica;
	case ECanalCasa::Voces: return O.VolumenVoces;
	default: return O.VolumenEfectos;
	}
}
