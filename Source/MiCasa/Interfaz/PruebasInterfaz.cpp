#include "Interfaz/AjustesCasa.h"
#include "Interfaz/GuardadoCasa.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include "Tension/SinteCasa.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPruebaAjustesCasa, "MiCasa.Interfaz.Ajustes", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FPruebaAjustesCasa::RunTest(const FString&)
{
	FOpcionesCasa O;
	O.CampoVision = 170.f;
	O.Brillo = 50.f;
	O.Grano = -3.f;
	O.Escala = 10.f;
	O.VolumenGeneral = 9.f;
	O.PercepcionVision = -1.f;
	O.Sensibilidad = 0.f;
	O.Calidad = static_cast<ECalidadCasa>(77);
	O.Acotar();
	TestEqual(TEXT("campo de visión"), O.CampoVision, 100.f);
	TestEqual(TEXT("brillo"), O.Brillo, 1.f);
	TestEqual(TEXT("grano"), O.Grano, 0.f);
	TestEqual(TEXT("escala"), O.Escala, 50.f);
	TestEqual(TEXT("volumen"), O.VolumenGeneral, 1.f);
	TestEqual(TEXT("percepción"), O.PercepcionVision, 0.f);
	TestTrue(TEXT("sensibilidad"), O.Sensibilidad >= 0.1f);
	TestTrue(TEXT("calidad"), O.Calidad == ECalidadCasa::Automatica);

	FOpcionesCasa Cero;
	Cero.Escala = 0.f;
	Cero.Acotar();
	TestEqual(TEXT("escala según la calidad"), Cero.Escala, 0.f);

	UAjustesCasa* A = NewObject<UAjustesCasa>();
	A->Teclas.Reset();
	A->PonerTecla(TEXT("IA_Usar"), EKeys::E, EKeys::Q);
	TestTrue(TEXT("usar pasa a Q"), A->Teclas.FindRef(TEXT("IA_Usar_E")) == EKeys::Q);
	TestTrue(TEXT("soltar recibe E"), A->Teclas.FindRef(TEXT("IA_Soltar_Q")) == EKeys::E);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPruebaGuardadoCasa, "MiCasa.Interfaz.Guardado", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FPruebaGuardadoCasa::RunTest(const FString&)
{
	UPartidaCasa* G = NewObject<UPartidaCasa>();
	G->Version = UPartidaCasa::VersionActual;
	G->Noche = 3;
	G->Termicas = 0x15;
	G->Pruebas = {TEXT("silla"), TEXT("cinta")};
	G->Vidas.Add(TEXT("Ana"), 0.4f);
	G->Piezas.AddDefaulted_GetRef().Clave = TEXT("pieza");

	TArray<uint8> Datos;
	TestTrue(TEXT("escribe"), UGameplayStatics::SaveGameToMemory(G, Datos));
	UPartidaCasa* L = Cast<UPartidaCasa>(UGameplayStatics::LoadGameFromMemory(Datos));
	if (!TestNotNull(TEXT("lee"), L)) return false;
	TestEqual(TEXT("versión"), L->Version, UPartidaCasa::VersionActual + 0);
	TestTrue(TEXT("migra"), L->Migrar());
	TestEqual(TEXT("noche"), L->Noche, 3);
	TestEqual(TEXT("térmicas"), static_cast<int32>(L->Termicas), 0x15);
	TestEqual(TEXT("pruebas"), L->Pruebas.Num(), 2);
	TestEqual(TEXT("vida"), L->Vidas.FindRef(TEXT("Ana")), 0.4f);
	TestTrue(TEXT("pieza"), L->Piezas.Num() == 1 && L->Piezas[0].Clave == FName(TEXT("pieza")));

	UPartidaCasa* Vieja = NewObject<UPartidaCasa>();
	Vieja->Hora = 99.f;
	Vieja->Termicas = 0;
	TestTrue(TEXT("archivo sin número"), Vieja->Migrar());
	TestEqual(TEXT("queda en la versión de hoy"), Vieja->Version, UPartidaCasa::VersionActual + 0);
	TestEqual(TEXT("hora imposible"), Vieja->Hora, 6.f);
	TestEqual(TEXT("térmicas arriba"), static_cast<int32>(Vieja->Termicas), 0x1F);

	UPartidaCasa* Futura = NewObject<UPartidaCasa>();
	Futura->Version = UPartidaCasa::VersionActual + 1;
	TestFalse(TEXT("no abre una más nueva"), Futura->Migrar());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPruebaSinteCasa, "MiCasa.Tension.Sinte", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FPruebaSinteCasa::RunTest(const FString&)
{
	TArray<int16> S;
	SinteCasa::Renderizar({FNotaCasa::Silbo(880.f, 0.5f, 0.1f, 0.f), FNotaCasa::Soplo(0.2f, 300.f, 140.f, 0.2f, 2.f, 0.4f)}, S);
	TestTrue(TEXT("largo"), FMath::Abs(S.Num() - FMath::CeilToInt(0.6f * SinteCasa::Muestras)) <= 1);
	int32 Pico = 0;
	for (const int16 X : S) Pico = FMath::Max(Pico, FMath::Abs(static_cast<int32>(X)));
	TestTrue(TEXT("suena"), Pico > 500);
	TestTrue(TEXT("no satura"), Pico < 32000);
	return true;
}

#endif
