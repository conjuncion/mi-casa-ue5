#include "Mecanicas/ReglasPuras.h"
#include "Misc/AutomationTest.h"
#include "Objetos/CatalogoObjetos.h"

#if WITH_DEV_AUTOMATION_TESTS

#define PRUEBA_CASA(Clase, Nombre) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Clase, "MiCasa.Mecanicas." Nombre, EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

PRUEBA_CASA(FPruebaFusion, "Fusion")
bool FPruebaFusion::RunTest(const FString&)
{
	const FFilaObjeto& Crisol = Catalogo::Buscar(TEXT("Crisol"));
	float T = 20.f, Seg = 0.f;
	while (T < Reglas::Plomo && Seg < 60.f)
	{
		T = Reglas::Templar(T, true, Crisol.Calienta, Crisol.Enfria, Crisol.Tope, 0.25f);
		Seg += 0.25f;
	}
	TestTrue(TEXT("Funde en unos siete segundos"), Seg > 6.f && Seg < 7.5f);
	TestTrue(TEXT("Con una porción a 327 está fundido"), Reglas::Fundido(1.f, 327.f));
	TestFalse(TEXT("Vacío no está fundido"), Reglas::Fundido(0.f, 500.f));
	TestFalse(TEXT("A 326 sigue duro"), Reglas::Fundido(2.f, 326.f));
	TestEqual(TEXT("No pasa del tope"), Reglas::Templar(619.f, true, 46.f, 9.f, 620.f, 5.f), 620.f);
	TestEqual(TEXT("No baja del ambiente"), Reglas::Templar(21.f, false, 46.f, 9.f, 620.f, 5.f), 20.f);
	TestEqual(TEXT("La plomada rinde dos"), Catalogo::Buscar(TEXT("Plomada")).Porciones, 2);
	TestTrue(TEXT("Nombre del plano"), Catalogo::TipoDe(TEXT("Dormilón (gotas)")) == FName(TEXT("Dormilon")));
	TestTrue(TEXT("Nombre con espacios"), Catalogo::Defectos().Contains(Catalogo::TipoDe(TEXT("Aerosol de pintura"))));
	return true;
}

PRUEBA_CASA(FPruebaMate, "Mate")
bool FPruebaMate::RunTest(const FString&)
{
	FEstadoMate M;
	TestTrue(TEXT("Yerba"), Reglas::AvanzarMate(M, -1.f).bAvanzo);
	TestTrue(TEXT("Sacudir"), Reglas::AvanzarMate(M, -1.f).bAvanzo);
	TestFalse(TEXT("Sin agua no sigue"), Reglas::AvanzarMate(M, -1.f).bAvanzo);
	TestFalse(TEXT("Agua fría no moja"), Reglas::AvanzarMate(M, 20.f).bAvanzo);
	TestTrue(TEXT("Agua tibia"), Reglas::AvanzarMate(M, 40.f).bAvanzo);
	TestTrue(TEXT("Bombilla"), Reglas::AvanzarMate(M, -1.f).bAvanzo);
	TestFalse(TEXT("A 50 no se ceba"), Reglas::AvanzarMate(M, 50.f).bAvanzo);
	TestTrue(TEXT("A 78 se ceba"), Reglas::AvanzarMate(M, 78.f).bAvanzo && M.bLleno);
	const Reglas::FPasoMate Bueno = Reglas::AvanzarMate(M, -1.f);
	TestTrue(TEXT("Cura y calma sin quemar"), Bueno.Vida > 0.f && Bueno.Calma >= 0.3f && Bueno.Dano == 0.f);
	Reglas::AvanzarMate(M, 98.f);
	TestTrue(TEXT("Hervida quema"), Reglas::AvanzarMate(M, -1.f).Dano > 0.f);
	for (int32 i = 0; i < 6; ++i)
	{
		Reglas::AvanzarMate(M, 78.f);
		Reglas::AvanzarMate(M, -1.f);
	}
	TestEqual(TEXT("A la octava cebada hay que cambiar la yerba"), static_cast<int32>(M.Paso), 0);
	return true;
}

PRUEBA_CASA(FPruebaCodigo, "Codigo729")
bool FPruebaCodigo::RunTest(const FString&)
{
	const FString Codigo(TEXT("729"));
	FString Puesto;
	TestTrue(TEXT("7"), Reglas::Teclear(Codigo, Puesto, TEXT('7')) == Reglas::ETeclado::Sigue);
	TestTrue(TEXT("2"), Reglas::Teclear(Codigo, Puesto, TEXT('2')) == Reglas::ETeclado::Sigue);
	TestTrue(TEXT("9 abre"), Reglas::Teclear(Codigo, Puesto, TEXT('9')) == Reglas::ETeclado::Bien);
	Puesto.Reset();
	for (const TCHAR C : {TEXT('9'), TEXT('2')}) Reglas::Teclear(Codigo, Puesto, C);
	TestTrue(TEXT("927 no abre"), Reglas::Teclear(Codigo, Puesto, TEXT('7')) == Reglas::ETeclado::Mal);
	TestTrue(TEXT("Y se borra"), Puesto.IsEmpty());
	TestTrue(TEXT("Arriba a la izquierda está el 1"), Reglas::TeclaEn(-0.7f, 0.8f) == TEXT('1'));
	TestTrue(TEXT("El 7"), Reglas::TeclaEn(-0.7f, -0.2f) == TEXT('7'));
	TestTrue(TEXT("El 0"), Reglas::TeclaEn(0.f, -0.8f) == TEXT('0'));
	TestTrue(TEXT("Afuera no hay tecla"), Reglas::TeclaEn(1.2f, 0.f) == 0);
	return true;
}

PRUEBA_CASA(FPruebaContrapeso, "Contrapeso")
bool FPruebaContrapeso::RunTest(const FString&)
{
	const float Peso = Catalogo::Buscar(TEXT("Contrapeso")).Masa;
	TestTrue(TEXT("Levanta dos sillas"), Reglas::AceleracionPolea(Peso, 2.f * Catalogo::Buscar(TEXT("Silla")).Masa) > 0.f);
	TestTrue(TEXT("No levanta tres"), Reglas::AceleracionPolea(Peso, 3.f * Catalogo::Buscar(TEXT("Silla")).Masa) < 0.f);
	TestEqual(TEXT("Iguales: quieto"), Reglas::AceleracionPolea(5.f, 5.f), 0.f);
	TestTrue(TEXT("Iguales: la soga aguanta un peso"), FMath::IsNearlyEqual(Reglas::TensionPolea(5.f, 5.f), 5.f * Reglas::Gravedad, 1.f));
	return true;
}

#undef PRUEBA_CASA

#endif
