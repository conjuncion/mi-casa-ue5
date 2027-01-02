#include "Casa/CieloCasa.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "Nucleo/CasaTipos.h"
#include "Nucleo/EstadoCasa.h"

namespace
{
	/** Curva por puntos (hora, valor), con vuelta a la medianoche. */
	float Curva(float H, TArrayView<const FVector2f> P)
	{
		for (int32 i = 1; i < P.Num(); ++i)
		{
			if (H <= P[i].X) return FMath::Lerp(P[i - 1].Y, P[i].Y, FMath::SmoothStep(0.f, 1.f, (H - P[i - 1].X) / (P[i].X - P[i - 1].X)));
		}
		return P.Last().Y;
	}
}

ACieloCasa::ACieloCasa()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Raiz")));

	Sol = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Sol"));
	Sol->SetupAttachment(RootComponent);
	Sol->SetMobility(EComponentMobility::Movable);
	Sol->bAtmosphereSunLight = true;
	Sol->AtmosphereSunLightIndex = 0;
	// Sin esto Unreal avisa en pantalla que el sol y la luna compiten.
	Sol->ForwardShadingPriority = 1;
	Sol->LightSourceAngle = 0.55f;

	Luna = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Luna"));
	Luna->SetupAttachment(RootComponent);
	Luna->SetMobility(EComponentMobility::Movable);
	Luna->bAtmosphereSunLight = true;
	Luna->AtmosphereSunLightIndex = 1;
	Luna->SetLightColor(FLinearColor(0.62f, 0.75f, 1.f));
	Luna->LightSourceAngle = 1.2f;

	Atmosfera = CreateDefaultSubobject<USkyAtmosphereComponent>(TEXT("Atmosfera"));
	Atmosfera->SetupAttachment(RootComponent);

	Cielo = CreateDefaultSubobject<USkyLightComponent>(TEXT("Cielo"));
	Cielo->SetupAttachment(RootComponent);
	Cielo->SetMobility(EComponentMobility::Movable);
	Cielo->bRealTimeCapture = true;
	Cielo->bLowerHemisphereIsBlack = false;

	Niebla = CreateDefaultSubobject<UExponentialHeightFogComponent>(TEXT("Niebla"));
	Niebla->SetupAttachment(RootComponent);
	Niebla->SetFogDensity(0.006f);
	Niebla->SetVolumetricFog(true);
	Niebla->SetVolumetricFogExtinctionScale(0.35f);

	Imagen = CreateDefaultSubobject<UPostProcessComponent>(TEXT("Imagen"));
	Imagen->SetupAttachment(RootComponent);
	Imagen->bUnbound = true;
	FPostProcessSettings& S = Imagen->Settings;
	S.bOverride_AutoExposureMethod = true;
	S.AutoExposureMethod = AEM_Manual;
	S.bOverride_AutoExposureApplyPhysicalCameraExposure = true;
	S.AutoExposureApplyPhysicalCameraExposure = false;
	S.bOverride_AutoExposureBias = true;
	S.bOverride_MotionBlurAmount = true;
	S.MotionBlurAmount = 0.f;
	S.bOverride_VignetteIntensity = true;
	S.VignetteIntensity = 0.22f;
	S.bOverride_FilmGrainIntensity = true;
	S.FilmGrainIntensity = 0.06f;
	S.bOverride_BloomIntensity = true;
	S.BloomIntensity = 0.28f;
	S.bOverride_ColorSaturation = true;
	S.ColorSaturation = FVector4(0.94f, 0.94f, 0.94f, 1.f);
}

void ACieloCasa::OnConstruction(const FTransform& T)
{
	Super::OnConstruction(T);
	ExposicionActual = -100.f;
	AplicarHora(HoraPrueba);
}

void ACieloCasa::AplicarHora(float H)
{
	// La Plata, fin de marzo: sale a las 6:30 por el este y se pone a las 19:40 por el oeste, pasando por el norte (+X es norte).
	const float Dia = (H - 6.5f) / 13.2f;
	const float Alto = FMath::Sin(PI * FMath::Clamp(Dia, -0.12f, 1.12f)) * 50.f;
	const float Rumbo = 90.f - 180.f * FMath::Clamp(Dia, -0.12f, 1.12f);
	// El sol está en (rumbo, alto); la luz viaja al revés.
	Sol->SetWorldRotation(FRotator(-Alto, Rumbo + 180.f, 0.f));
	Sol->SetIntensity(// Sol rebajado a propósito: la cámara no tiene el rango del ojo.
		(9000.f * FMath::SmoothStep(-1.f, 22.f, Alto) + 500.f * FMath::SmoothStep(-2.f, 1.f, Alto)) * (1.f - 0.88f * Nublado));
	Sol->SetVisibility(Alto > -3.f);

	// Luna subida a propósito: la noche se intuye, nunca es negro entero.
	const float Noche = 1.f - FMath::SmoothStep(-7.f, 1.f, Alto);
	Luna->SetWorldRotation(FRotator(-38.f, 205.f, 0.f));
	Luna->SetIntensity(9.f * Noche);
	Luna->SetVisibility(Noche > 0.02f);
	Sol->SetCastShadows(Noche < 0.98f);

	// Adentro las lámparas son las mismas de día y de noche: la exposición casi no se mueve, así nada se quema.
	static const FVector2f EV[] = {{0.f, 4.9f}, {5.4f, 4.9f}, {7.2f, 6.4f}, {9.f, 7.2f}, {16.5f, 7.2f}, {18.5f, 6.5f}, {19.6f, 5.8f}, {20.6f, 5.2f}, {22.f, 4.9f}, {24.f, 4.9f}};
	const float Meta = -Curva(H, EV) + PasosAdentro;
	ExposicionActual = ExposicionActual < -50.f ? Meta : FMath::FInterpTo(ExposicionActual, Meta, GetWorld() ? GetWorld()->GetDeltaSeconds() : 0.f, 1.2f);
	Imagen->Settings.AutoExposureBias = ExposicionActual;

	// Naranja afuera y verdoso adentro a la tarde; azul apagado de noche.
	static const FVector2f Calor[] = {{0.f, 5600.f}, {6.f, 5600.f}, {9.f, 6300.f}, {17.f, 6200.f}, {19.f, 5600.f}, {24.f, 5600.f}};
	Imagen->Settings.bOverride_WhiteTemp = true;
	Imagen->Settings.WhiteTemp = Curva(H, Calor);
	Imagen->Settings.bOverride_ColorGainShadows = true;
	Imagen->Settings.ColorGainShadows = FMath::Lerp(FVector4(0.98f, 1.01f, 0.98f, 1.f), FVector4(0.93f, 0.98f, 1.07f, 1.f), Noche);
}

void ACieloCasa::Tick(float Dt)
{
	Super::Tick(Dt);
	const AEstadoCasa* S = AEstadoCasa::De(this);
	if (!S) return;
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	const ECuarto C = PC && PC->PlayerCameraManager ? Casa::Cuarto(PC->PlayerCameraManager->GetCameraLocation()) : ECuarto::Calle;
	// Afuera de día hay mucha más luz: se corrige despacio, como el ojo.
	const bool bAfuera = C == ECuarto::Calle || C == ECuarto::Patio;
	PasosAdentro = bAfuera && !S->EsNoche() ? -2.6f : 0.f;
	AplicarHora(S->Hora());
}
