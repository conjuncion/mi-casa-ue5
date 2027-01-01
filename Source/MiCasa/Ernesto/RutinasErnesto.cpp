#include "Ernesto/RutinasErnesto.h"

TConstArrayView<FTareaErnesto> RutinaErnesto::Tareas()
{
	// Clave, en, mira, segundos, gesto, velocidad, día, noche, tranquila. Puntos de plano_v37.json.
	static const TArray<FTareaErnesto> T = {
		{"platos", {-683, 320, 0}, {-683, 390, 100}, 38.f, "fregar", 75.f, true, true, true},
		{"cocinar", {-665, 190, 0}, {-600, 190, 100}, 42.f, "revolver", 75.f, true, false, false},
		{"heladera", {-845, 290, 0}, {-845, 390, 120}, 9.f, "estirar", 75.f, true, false, false},
		{"comer", {-760, 240, 0}, {-760, 100, 90}, 30.f, "comer", 75.f, true, false, false},
		{"escritorio", {-450, 150, 0}, {-450, 220, 90}, 34.f, "estirar", 75.f, true, false, false},
		{"ventana", {-370, 170, 0}, {-370, 240, 150}, 26.f, "mirar", 75.f, true, false, false},
		{"auto", {20, 160, 0}, {20, 300, 80}, 36.f, "revolver", 75.f, true, false, false},
		{"regar", {200, 160, 0}, {280, 150, 60}, 24.f, "regar", 75.f, true, false, false},
		{"celu", {-390, 50, 0}, {-540, 50, 150}, 30.f, "telefono", 75.f, true, false, false},
		{"diario", {-500, 100, 0}, {-500, 160, 90}, 40.f, "diario", 75.f, true, true, true},
		{"pava", {-665, 290, 0}, {-600, 290, 100}, 15.f, "estirar", 75.f, false, true, true},
		{"cerrar", {-515, 10, 0}, {-570, -40, 100}, 3.f, "estirar", 75.f, false, true, false},
		{"garage", {-190, 250, 0}, {-110, 350, 80}, 15.f, "revolver", 75.f, false, true, true},
		{"fondo", {-985, 9, 0}, {-1060, 9, 130}, 27.f, "", 75.f, false, true, false},
		// Sólo por evento.
		{"parado", {-375, -45, 0}, {-375, -120, 140}, 17.f, "oreja"},
		{"oscuras", {-100, 160, 0}, {-100, 115, 140}, 3.4f, "estirar"},
		{"porton", {290, 200, 0}, {500, 200, 140}, 12.f, ""},
	};
	return T;
}

TConstArrayView<FEventoErnesto> RutinaErnesto::Eventos()
{
	static const TArray<FEventoErnesto> Ev = {
		{1, 22.3f, "pava"}, {1, 23.4f, "pasos1"}, {1, 1.f, "parado"}, {1, 3.f, "porton"}, {1, 3.25f, "baul"}, {1, 4.2f, "arrastre"},
		{2, 21.8f, "cerrar"}, {2, 23.f, "pasos2"}, {2, 0.4f, "pava"}, {2, 2.f, "arrastre"}, {2, 3.f, "porton"}, {2, 3.2f, "baul"}, {2, 3.7f, "pasos3"}, {2, 4.f, "fondo"},
	};
	return Ev;
}

TConstArrayView<FVector> RutinaErnesto::Escondites()
{
	static const TArray<FVector> L = {{-270, 20, 0}, {-390, 160, 0}, {-460, 20, 0}, {-680, 100, 0}, {-690, 290, 0},
		{-940, 20, 0}, {-870, 260, 0}, {-90, 170, 0}, {140, 170, 0}, {-90, 0, 0}};
	return L;
}

const FTareaErnesto* RutinaErnesto::Tarea(FName Clave)
{
	return Tareas().FindByPredicate([Clave](const FTareaErnesto& T) { return T.Clave == Clave; });
}

bool RutinaErnesto::Toca(const FEventoErnesto& Ev, int32 Noche, float Hora)
{
	if (Noche < 1 || Ev.Noche != FMath::Min(2, Noche)) return false;
	// La noche cruza las doce: las horas de la madrugada se cuentan como 24, 25…
	const float H = Hora < 12.f ? Hora + 24.f : Hora, D = Ev.Hora < 12.f ? Ev.Hora + 24.f : Ev.Hora;
	return H >= D && H < D + 0.5f;
}

TArray<FName> RutinaErnesto::Opciones(bool bNoche, int32 Noche, const TSet<ECuarto>& Ocupados, bool bTranquilas)
{
	TArray<FName> Todas, Lejos;
	for (const FTareaErnesto& T : Tareas())
	{
		if (!(bNoche ? T.bNoche : T.bDia)) continue;
		if (bNoche && bTranquilas && !T.bTranquila) continue;
		if (T.Clave == FName(TEXT("fondo")) && Noche < 2) continue;
		Todas.Add(T.Clave);
		if (!Ocupados.Contains(Casa::Cuarto(T.En))) Lejos.Add(T.Clave);
	}
	return Lejos.Num() >= 2 ? Lejos : Todas;
}
