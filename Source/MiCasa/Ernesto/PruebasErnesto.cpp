#include "CoreMinimal.h"
#include "Ernesto/CabezaErnesto.h"
#include "Ernesto/CapturaCasa.h"
#include "Ernesto/RutinasErnesto.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPruebaErnestoVista, "MiCasa.Ernesto.Vista", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FPruebaErnestoVista::RunTest(const FString&)
{
	FOjeada O;
	O.Distancia = 360.f;
	const float Base = ACabezaErnesto::Visibilidad(O);
	TestEqual(TEXT("De frente a 3,6 m"), Base, 1.1f, 0.001f);

	FOjeada A = O;
	A.bAgachado = true;
	TestEqual(TEXT("Agachado"), ACabezaErnesto::Visibilidad(A), Base * 0.55f, 0.001f);
	A = O;
	A.bNoche = true;
	TestEqual(TEXT("De noche sin linterna"), ACabezaErnesto::Visibilidad(A), Base * 0.6f, 0.001f);
	A = O;
	A.bCorre = true;
	TestEqual(TEXT("Corriendo"), ACabezaErnesto::Visibilidad(A), Base * 1.35f, 0.001f);
	A = O;
	A.bEscondido = true;
	TestEqual(TEXT("Escondido"), ACabezaErnesto::Visibilidad(A), 0.f);
	A = O;
	A.Angulo = 58.f;
	TestEqual(TEXT("Fuera del ángulo"), ACabezaErnesto::Visibilidad(A), 0.f);
	A.Distancia = 100.f;
	A.Angulo = 180.f;
	TestTrue(TEXT("Pegado a la espalda lo nota"), ACabezaErnesto::Visibilidad(A) > 0.f);

	A = O;
	A.Distancia = 800.f;
	A.bNoche = true;
	TestEqual(TEXT("A 8 m sin linterna"), ACabezaErnesto::Visibilidad(A), 0.f);
	A.bLinterna = true;
	TestTrue(TEXT("A 8 m con linterna de noche"), ACabezaErnesto::Visibilidad(A) > 0.f);
	A.bNoche = false;
	TestEqual(TEXT("A 8 m con linterna de día"), ACabezaErnesto::Visibilidad(A), 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPruebaErnestoAlerta, "MiCasa.Ernesto.Alerta", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FPruebaErnestoAlerta::RunTest(const FString&)
{
	TestEqual(TEXT("Lejos"), ACabezaErnesto::AlertaNueva(0.f, 1.f, 400.f, ENivelErnesto::Calma, 1.f), 0.42f, 0.001f);
	TestEqual(TEXT("Buscando"), ACabezaErnesto::AlertaNueva(0.f, 1.f, 400.f, ENivelErnesto::Busca, 1.f), 0.62f, 0.001f);
	TestEqual(TEXT("Cerca"), ACabezaErnesto::AlertaNueva(0.f, 1.f, 150.f, ENivelErnesto::Calma, 1.f), 0.95f, 0.001f);
	TestEqual(TEXT("Baja sola"), ACabezaErnesto::AlertaNueva(0.5f, 0.f, 0.f, ENivelErnesto::Calma, 1.f), 0.4f, 0.001f);
	TestEqual(TEXT("No pasa de uno"), ACabezaErnesto::AlertaNueva(0.9f, 1.5f, 100.f, ENivelErnesto::Calma, 1.f), 1.f, 0.001f);

	TestFalse(TEXT("La pieza nunca molesta"), ACabezaErnesto::Molesta(ECuarto::Pieza, true, true));
	TestFalse(TEXT("La cocina de día"), ACabezaErnesto::Molesta(ECuarto::Cocina, false, false));
	TestTrue(TEXT("La cocina después de las diez"), ACabezaErnesto::Molesta(ECuarto::Cocina, true, false));
	TestTrue(TEXT("El fondo siempre"), ACabezaErnesto::Molesta(ECuarto::Fondo, false, false));
	TestEqual(TEXT("Nunca corre"), ACabezaErnesto::VelocidadPersigue(20), 148.f, 0.001f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPruebaErnestoOido, "MiCasa.Ernesto.Oido", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FPruebaErnestoOido::RunTest(const FString&)
{
	TestTrue(TEXT("Un golpe a 5 m"), ACabezaErnesto::Oye(0.6f, 500.f, 0));
	TestFalse(TEXT("El mismo golpe con una pared"), ACabezaErnesto::Oye(0.6f, 500.f, 1));
	TestFalse(TEXT("Paso agachado a un metro"), ACabezaErnesto::Oye(0.03f, 100.f, 0));
	TestTrue(TEXT("Cada pared resta"), ACabezaErnesto::LlegaRuido(1.f, 2) < ACabezaErnesto::LlegaRuido(1.f, 1));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPruebaErnestoNudo, "MiCasa.Ernesto.Nudo", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FPruebaErnestoNudo::RunTest(const FString&)
{
	float Nudo = 0.f, Ruido = 0.f;
	ACapturaCasa::Tironear(Nudo, Ruido, 0.5);
	TestEqual(TEXT("Suave afloja"), Nudo, 0.032f, 0.0001f);
	TestEqual(TEXT("Suave casi no suena"), Ruido, 0.02f, 0.0001f);
	ACapturaCasa::Tironear(Nudo, Ruido, 0.2);
	TestEqual(TEXT("Apurado afloja menos"), Nudo, 0.052f, 0.0001f);
	TestEqual(TEXT("Apurado suena"), Ruido, 0.15f, 0.0001f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPruebaErnestoRutina, "MiCasa.Ernesto.Rutina", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FPruebaErnestoRutina::RunTest(const FString&)
{
	const FEventoErnesto Arrastre{1, 4.2f, FName(TEXT("arrastre"))};
	TestTrue(TEXT("4:12 de la primera noche"), RutinaErnesto::Toca(Arrastre, 1, 4.21f));
	TestFalse(TEXT("Antes de la hora"), RutinaErnesto::Toca(Arrastre, 1, 23.f));
	TestFalse(TEXT("Pasada media hora"), RutinaErnesto::Toca(Arrastre, 1, 4.8f));
	TestFalse(TEXT("Otra noche"), RutinaErnesto::Toca(Arrastre, 2, 4.21f));
	TestTrue(TEXT("La lista de la segunda sirve para la quinta"), RutinaErnesto::Toca({2, 21.8f, FName(TEXT("cerrar"))}, 5, 21.9f));

	for (const FTareaErnesto& T : RutinaErnesto::Tareas())
	{
		TestTrue(FString::Printf(TEXT("%s no es en la pieza"), *T.Clave.ToString()), Casa::Cuarto(T.En) != ECuarto::Pieza);
	}
	TestFalse(TEXT("La primera noche no va al fondo"), RutinaErnesto::Opciones(true, 1, {}, false).Contains(FName(TEXT("fondo"))));
	TestTrue(TEXT("La segunda sí"), RutinaErnesto::Opciones(true, 2, {}, false).Contains(FName(TEXT("fondo"))));
	const TArray<FName> SinCocina = RutinaErnesto::Opciones(false, 0, {ECuarto::Cocina}, false);
	TestFalse(TEXT("Con alguien en la cocina no lava platos"), SinCocina.Contains(FName(TEXT("platos"))));
	TestTrue(TEXT("Hace otra cosa"), SinCocina.Num() >= 2);
	return true;
}

#endif
