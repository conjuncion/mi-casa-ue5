#include "Mecanicas/MesaCartas.h"

#include "Algo/RandomShuffle.h"
#include "Components/BoxComponent.h"
#include "Ernesto/CabezaErnesto.h"
#include "Ernesto/Ernesto.h"
#include "Net/UnrealNetwork.h"
#include "Nucleo/EstadoCasa.h"
#include "Nucleo/PersonajeCasa.h"
#include "Tension/SinteCasa.h"

/* ---- cuentas ---- */

int32 ReglasCartas::Fuerza(const FNaipe& C)
{
	if (C.N == 1) return C.Palo == TEXT('e') ? 14 : C.Palo == TEXT('b') ? 13 : 8;
	if (C.N == 7) return C.Palo == TEXT('e') ? 12 : C.Palo == TEXT('o') ? 11 : 4;
	switch (C.N)
	{
	case 3: return 10;
	case 2: return 9;
	case 12: return 7;
	case 11: return 6;
	case 10: return 5;
	case 6: return 3;
	case 5: return 2;
	default: return 1;
	}
}

int32 ReglasCartas::Envido(const TArray<FNaipe>& M)
{
	auto V = [](const FNaipe& C) { return C.N > 7 ? 0 : C.N; };
	int32 B = 0;
	for (int32 i = 0; i < M.Num(); ++i)
	{
		B = FMath::Max(B, V(M[i]));
		for (int32 j = i + 1; j < M.Num(); ++j)
		{
			if (M[i].Palo == M[j].Palo) B = FMath::Max(B, 20 + V(M[i]) + V(M[j]));
		}
	}
	return B;
}

int32 ReglasCartas::GanaMano(const TArray<int32>& Bazas, int32 Mano)
{
	int32 Cuantas[3] = {0, 0, 0}, Primera = -1;
	for (int32 B : Bazas)
	{
		++Cuantas[B];
		if (Primera < 0 && B < 2) Primera = B;
	}
	if (Cuantas[0] == 2) return 0;
	if (Cuantas[1] == 2) return 1;
	// Con una parda en el medio gana quien tenga la primera baza definida.
	if (Bazas.Num() >= 2 && Cuantas[2] > 0 && Primera >= 0) return Primera;
	return Bazas.Num() == 3 ? (Primera >= 0 ? Primera : Mano) : -1;
}

namespace
{
	const TCHAR* const Cantos[] = {TEXT(""), TEXT("Truco"), TEXT("Quiero retruco"), TEXT("Quiero vale cuatro")};
	const TCHAR* const Colores[] = {TEXT("Rojo"), TEXT("Amarillo"), TEXT("Verde"), TEXT("Azul")};

	FString NombrePalo(TCHAR P) { return P == TEXT('e') ? TEXT("espada") : P == TEXT('b') ? TEXT("basto") : P == TEXT('o') ? TEXT("oro") : TEXT("copa"); }
	FString NombreNaipe(const FNaipe& C) { return FString::Printf(TEXT("%d de %s"), C.N, *NombrePalo(C.Palo)); }
	FString NombreEnvido(TCHAR C) { return C == TEXT('r') ? TEXT("Real envido") : C == TEXT('f') ? TEXT("Falta envido") : TEXT("Envido"); }
	FCartaCasa VerNaipe(const FNaipe& C, uint8 Lado = 0)
	{
		FCartaCasa V;
		V.Palo = FString::Chr(C.Palo);
		V.Valor = FString::FromInt(C.N);
		V.Lado = Lado;
		return V;
	}
	FString NombreValor(int32 V)
	{
		static const TCHAR* Especiales[] = {TEXT("Salta"), TEXT("Vuelta"), TEXT("+2"), TEXT("Color"), TEXT("+4")};
		return V < 10 ? FString::FromInt(V) : Especiales[V - 10];
	}
}

/* ---- mesa ---- */

AMesaCartas::AMesaCartas()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	Caja = CreateDefaultSubobject<UBoxComponent>(TEXT("Caja"));
	SetRootComponent(Caja);
	Caja->SetBoxExtent(FVector(42.f, 42.f, 8.f));
	Caja->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Caja->SetCollisionResponseToAllChannels(ECR_Ignore);
	Caja->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	Caja->SetCanEverAffectNavigation(false);
}

void AMesaCartas::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AMesaCartas, bOcupada);
}

FText AMesaCartas::TextoUsar_Implementation(const APersonajeCasa*) const
{
	return bOcupada ? FText::GetEmpty() : INVTEXT("Jugar a las cartas con Ernesto");
}

void AMesaCartas::Usar_Implementation(APersonajeCasa* Quien)
{
	AEstadoCasa* S = AEstadoCasa::De(this);
	ACabezaErnesto* C = ACabezaErnesto::De(this);
	AErnesto* E = AErnesto::De(this);
	if (!S || !C || !E || bOcupada) return;
	if (S->HayToque()) { S->Decir(TEXT(""), TEXT("Después de las diez no se juega."), 3.f); return; }
	if (C->EstaGuiando() || E->bDormido || E->bAdentro || S->NivelErnesto != ENivelErnesto::Calma) { S->Decir(TEXT("Ernesto"), TEXT("—Ahora no puedo."), 2.5f); return; }

	Jugador = Quien;
	bOcupada = true;
	// El reloj espera: si no, se hacía de noche a mitad de la primera mano.
	S->bRelojQuieto = true;
	Juego = EHacer::Viene;
	Espera = 0.f;
	Titulo = TEXT("Mesa de cartas");
	const FVector Donde = GetActorTransform().TransformPosition(LugarErnesto);
	C->IrAJugar(FVector(Donde.X, Donde.Y, 0.f), GetActorLocation());
	S->Decir(TEXT("Ernesto"), TEXT("—Dale, ahí voy."), 2.5f);
	Mostrar(TEXT("Ernesto ya viene."), {}, nullptr);
}

void AMesaCartas::Cerrar(const FString& Frase)
{
	Pendiente = nullptr;
	Juego = EHacer::Nada;
	if (bOcupada)
	{
		if (ACabezaErnesto* C = ACabezaErnesto::De(this)) C->TerminarGuia();
	}
	bOcupada = false;
	if (Jugador.IsValid()) Jugador->CerrarDialogo();
	Jugador.Reset();
	AEstadoCasa* S = AEstadoCasa::De(this);
	if (S) S->bRelojQuieto = false;
	if (S && !Frase.IsEmpty()) S->Decir(TEXT("Ernesto"), Frase, 3.f);
}

void AMesaCartas::Luego(float Segundos, TFunction<void()> Que)
{
	Falta = Segundos;
	Pendiente = MoveTemp(Que);
}

void AMesaCartas::Tick(float Dt)
{
	Super::Tick(Dt);
	if (!HasAuthority() || !bOcupada) return;
	const AEstadoCasa* S = AEstadoCasa::De(this);
	ACabezaErnesto* C = ACabezaErnesto::De(this);
	if (!Jugador.IsValid() || !S || !C || !C->EstaGuiando()) { Cerrar(); return; }
	if (S->HayToque()) { Cerrar(TEXT("—Se hizo tarde. Mañana seguimos.")); return; }

	if (Juego == EHacer::Viene)
	{
		Espera += Dt;
		if (C->LlegoGuia()) { Juego = EHacer::Truco; Menu(TEXT("—Dale, sentate. ¿A qué jugamos?")); }
		// Si algo le corta el paso se juega igual: nunca te deja esperando.
		else if (Espera > 20.f) { Juego = EHacer::Truco; Menu(TEXT("—Repartí vos, que te veo desde acá. ¿A qué jugamos?")); }
		return;
	}
	if (Pendiente && (Falta -= Dt) <= 0.f)
	{
		TFunction<void()> F = MoveTemp(Pendiente);
		Pendiente = nullptr;
		F();
	}
}

void AMesaCartas::Mostrar(const FString& Que, TArray<FOpcionCasa> Op, TFunction<void(int32)> F)
{
	if (!Jugador.IsValid()) return;
	FDialogoCasa D;
	D.Que = Que;
	if (Juego == EHacer::Truco && Todo[0].Num() > 0)
	{
		D.Titulo = FString::Printf(TEXT("Truco a 15   ·   Vos %d   ·   Ernesto %d"), Puntos[0], Puntos[1]);
		for (const FTirada& T : Tiradas) D.Mesa.Add(VerNaipe(T.C, static_cast<uint8>(T.Quien)));
	}
	else if (Juego == EHacer::Uno && Descarte.Num() > 0)
	{
		D.Titulo = FString::Printf(TEXT("Uno   ·   Vos %d   ·   Ernesto %d   ·   Va %s"), ManoUno[0].Num(), ManoUno[1].Num(), *FString(Colores[Color]).ToLower());
		D.Mesa.Add(VerUno(Descarte.Last()));
	}
	else D.Titulo = Titulo;
	const int32 Irse = Op.Num();
	Op.Emplace(TEXT("Irse"));
	D.Opciones = MoveTemp(Op);
	Jugador->Preguntar(MoveTemp(D), this, [this, Irse, F = MoveTemp(F)](int32 i)
	{
		if (i < 0 || i >= Irse) Cerrar(TEXT("—Otra vez será."));
		else if (F) F(i);
	});
}

void AMesaCartas::Menu(const FString& Que)
{
	Todo[0].Reset();
	Descarte.Reset();
	Mostrar(Que, {FOpcionCasa(TEXT("Truco a 15")), FOpcionCasa(TEXT("Uno"))}, [this](int32 i) { if (i == 0) EmpezarTruco(); else EmpezarUno(); });
}

/* ---- truco ---- */

void AMesaCartas::EmpezarTruco()
{
	Juego = EHacer::Truco;
	Puntos[0] = Puntos[1] = 0;
	EsMano = 0;
	Repartir();
}

void AMesaCartas::Repartir()
{
	TArray<FNaipe> M;
	for (const TCHAR P : {TEXT('e'), TEXT('b'), TEXT('o'), TEXT('c')})
	{
		for (const int32 N : {1, 2, 3, 4, 5, 6, 7, 10, 11, 12}) M.Add({P, N});
	}
	Algo::RandomShuffle(M);
	for (int32 j = 0; j < 2; ++j)
	{
		Manos[j] = {M[j * 3], M[j * 3 + 1], M[j * 3 + 2]};
		Todo[j] = Manos[j];
	}
	Tiradas.Reset();
	Bazas.Reset();
	Vale = 1;
	UltimoCanto = -1;
	bEnvido = false;
	Toca = EsMano;
	Turno();
}

int32 AMesaCartas::FuerzaErnesto() const
{
	int32 F = Bazas.Num() > 0 && Bazas[0] == 1 ? 6 : 0;
	for (const FNaipe& C : Manos[1]) F += FMath::Max(0, ReglasCartas::Fuerza(C) - 5);
	return F;
}

void AMesaCartas::Turno()
{
	if (Toca == 1)
	{
		Mostrar(Tiradas.Num() == 0 ? TEXT("Es mano Ernesto.") : TEXT("Piensa."), {}, nullptr);
		Luego(1.3f, [this] { JuegaErnesto(); });
		return;
	}
	TArray<FOpcionCasa> Op;
	TArray<TCHAR> Que;
	for (const FNaipe& C : Manos[0]) { Op.Emplace(NombreNaipe(C), VerNaipe(C)); Que.Add(TEXT('k')); }
	if (!bEnvido && Bazas.Num() == 0 && Manos[0].Num() == 3)
	{
		for (const TCHAR E : {TEXT('e'), TEXT('r'), TEXT('f')}) { Op.Emplace(NombreEnvido(E)); Que.Add(E); }
	}
	if (Vale < 4 && UltimoCanto != 0) { Op.Emplace(Cantos[Vale]); Que.Add(TEXT('t')); }
	Op.Emplace(TEXT("Irse al mazo"));
	Que.Add(TEXT('m'));
	Mostrar(Tiradas.Num() == 0 ? TEXT("Sos mano.") : TEXT("Tu turno."), MoveTemp(Op), [this, Que](int32 i)
	{
		switch (Que[i])
		{
		case TEXT('k'): Tirar(0, i); break;
		case TEXT('t'): Cantar(0); break;
		case TEXT('m'): FinMano(1, TEXT("Te fuiste al mazo.")); break;
		default:
			bEnvido = true;
			EnvSuma = EnvPrevio = 0;
			CantarEnvido(0, Que[i]);
		}
	});
}

void AMesaCartas::JuegaErnesto()
{
	if (!bEnvido && Bazas.Num() == 0 && Manos[1].Num() == 3)
	{
		const int32 E = ReglasCartas::Envido(Todo[1]);
		if (E >= 27 + FMath::FRand() * 3.f || FMath::FRand() < 0.07f)
		{
			bEnvido = true;
			EnvSuma = EnvPrevio = 0;
			CantarEnvido(1, E > 30 ? TEXT('r') : TEXT('e'));
			return;
		}
	}
	if (Vale < 4 && UltimoCanto != 1 && (FuerzaErnesto() > 9 + Vale * 2 + FMath::FRand() * 5.f || FMath::FRand() < 0.04f)) { Cantar(1); return; }

	TArray<FNaipe> Orden = Manos[1];
	Orden.Sort([](const FNaipe& A, const FNaipe& B) { return ReglasCartas::Fuerza(A) < ReglasCartas::Fuerza(B); });
	FNaipe Elegida = Bazas.Num() == 0 ? Orden[FMath::Min(1, Orden.Num() - 1)] : Orden.Last();
	if (const FTirada* T = Tiradas.FindByPredicate([this](const FTirada& Q) { return Q.Baza == Bazas.Num() && Q.Quien == 0; }))
	{
		// Mata con lo más chico que alcance; si no puede, tira la peor.
		const int32 Meta = ReglasCartas::Fuerza(T->C);
		const FNaipe* Mata = Orden.FindByPredicate([Meta](const FNaipe& C) { return ReglasCartas::Fuerza(C) > Meta; });
		if (!Mata && Bazas.Num() > 0) Mata = Orden.FindByPredicate([Meta](const FNaipe& C) { return ReglasCartas::Fuerza(C) == Meta; });
		Elegida = Mata ? *Mata : Orden[0];
	}
	Tirar(1, Manos[1].IndexOfByPredicate([&Elegida](const FNaipe& C) { return C.N == Elegida.N && C.Palo == Elegida.Palo; }));
}

void AMesaCartas::Tirar(int32 Quien, int32 i)
{
	if (!Manos[Quien].IsValidIndex(i)) return;
	const int32 Baza = Bazas.Num();
	Tiradas.Add({Quien, Manos[Quien][i], Baza});
	Manos[Quien].RemoveAt(i);
	SinteCasa::TocarEn(this, GetActorLocation(), {FNotaCasa::Soplo(0.08f, 1800.f, 900.f, 0.4f, 1.f)}, 0.5f);

	const FTirada* A = Tiradas.FindByPredicate([Baza](const FTirada& T) { return T.Baza == Baza && T.Quien == 0; });
	const FTirada* B = Tiradas.FindByPredicate([Baza](const FTirada& T) { return T.Baza == Baza && T.Quien == 1; });
	if (!A || !B)
	{
		Toca = 1 - Quien;
		Turno();
		return;
	}
	const int32 FA = ReglasCartas::Fuerza(A->C), FB = ReglasCartas::Fuerza(B->C);
	const int32 Gana = FA == FB ? 2 : FA > FB ? 0 : 1;
	Bazas.Add(Gana);
	Toca = Gana == 2 ? EsMano : Gana;
	Mostrar(Gana == 2 ? TEXT("Parda.") : Gana == 0 ? TEXT("Esa es tuya.") : TEXT("—Esa me la llevo."), {}, nullptr);
	Luego(1.4f, [this]
	{
		const int32 F = ReglasCartas::GanaMano(Bazas, EsMano);
		if (F < 0) Turno(); else FinMano(F, F ? TEXT("Ernesto se lleva la mano.") : TEXT("Te llevaste la mano."));
	});
}

void AMesaCartas::Cantar(int32 Quien)
{
	const FString Canto = Cantos[Vale];
	if (Quien == 1)
	{
		TArray<FOpcionCasa> Op = {FOpcionCasa(TEXT("Quiero")), FOpcionCasa(TEXT("No quiero"))};
		if (Vale < 3) Op.Emplace(Cantos[Vale + 1]);
		for (const FNaipe& C : Manos[0]) Op.Emplace(NombreNaipe(C), VerNaipe(C));
		const bool bSube = Vale < 3;
		Mostrar(FString::Printf(TEXT("—¡%s!"), *Canto), MoveTemp(Op), [this, bSube](int32 i)
		{
			if (i > (bSube ? 2 : 1)) { Cantar(1); return; } // tocó una carta: primero hay que contestar
			ResponderTruco(1, i == 0 ? TEXT('q') : i == 1 ? TEXT('n') : TEXT('s'));
		});
		return;
	}
	Mostrar(FString::Printf(TEXT("Vos: ¡%s!"), *Canto), {}, nullptr);
	Luego(1.3f, [this]
	{
		const int32 F = FuerzaErnesto();
		ResponderTruco(0, Vale < 3 && F > 15 && FMath::FRand() < 0.5f ? TEXT('s') : F + FMath::FRand() * 7.f > 7.f + (Vale + 1) * 2.4f ? TEXT('q') : TEXT('n'));
	});
}

void AMesaCartas::ResponderTruco(int32 Canto, TCHAR R)
{
	if (R == TEXT('n'))
	{
		FinMano(Canto, Canto ? TEXT("No quisiste.") : TEXT("—No quiero."));
		return;
	}
	++Vale;
	UltimoCanto = Canto;
	if (R == TEXT('s')) { Cantar(1 - Canto); return; }
	Mostrar(Canto ? TEXT("Vos: quiero.") : TEXT("—Quiero."), {}, nullptr);
	Luego(0.9f, [this] { Turno(); });
}

void AMesaCartas::CantarEnvido(int32 Quien, TCHAR Cual)
{
	EnvQuien = Quien;
	EnvCual = Cual;
	if (Quien == 0)
	{
		Mostrar(TEXT("Vos: ") + NombreEnvido(Cual), {}, nullptr);
		Luego(1.2f, [this]
		{
			const int32 E = ReglasCartas::Envido(Todo[1]);
			const float Pide = EnvCual == TEXT('f') ? 30.f : EnvCual == TEXT('r') ? 28.f : 26.f;
			ResponderEnvido(E > 30 && EnvCual != TEXT('f') ? TEXT('f') : E > 28 && EnvCual == TEXT('e') ? TEXT('r') : E + FMath::FRand() * 5.f > Pide ? TEXT('q') : TEXT('n'));
		});
		return;
	}
	TArray<FOpcionCasa> Op = {FOpcionCasa(TEXT("Quiero")), FOpcionCasa(TEXT("No quiero"))};
	TArray<TCHAR> Que = {TEXT('q'), TEXT('n')};
	if (Cual == TEXT('e') && EnvSuma == 0) { Op.Emplace(TEXT("Envido")); Que.Add(TEXT('e')); }
	if (Cual == TEXT('e')) { Op.Emplace(TEXT("Real envido")); Que.Add(TEXT('r')); }
	if (Cual != TEXT('f')) { Op.Emplace(TEXT("Falta envido")); Que.Add(TEXT('f')); }
	Mostrar(FString::Printf(TEXT("—%s.   (tenés %d)"), *NombreEnvido(Cual), ReglasCartas::Envido(Todo[0])), MoveTemp(Op), [this, Que](int32 i) { ResponderEnvido(Que[i]); });
}

void AMesaCartas::ResponderEnvido(TCHAR R)
{
	const int32 Juega = EnvCual == TEXT('f') ? 15 - FMath::Max(Puntos[0], Puntos[1]) : EnvSuma + (EnvCual == TEXT('r') ? 3 : 2);
	FString Frase;
	if (R == TEXT('n'))
	{
		const int32 N = FMath::Max(1, EnvPrevio);
		Puntos[EnvQuien] += N;
		Frase = FString::Printf(TEXT("%s +%d"), EnvQuien ? TEXT("No quisiste.") : TEXT("—No quiero."), N);
	}
	else if (R == TEXT('q'))
	{
		const int32 A = ReglasCartas::Envido(Todo[0]), B = ReglasCartas::Envido(Todo[1]);
		const int32 G = A == B ? EsMano : A > B ? 0 : 1;
		Puntos[G] += Juega;
		Frase = FString::Printf(TEXT("Vos %d, Ernesto %d. %s +%d"), A, B, G ? TEXT("Gana Ernesto.") : TEXT("Ganás vos."), Juega);
	}
	else
	{
		EnvPrevio = EnvSuma = Juega;
		CantarEnvido(1 - EnvQuien, R);
		return;
	}
	Mostrar(Frase, {}, nullptr);
	Luego(2.2f, [this]
	{
		if (FMath::Max(Puntos[0], Puntos[1]) < 15) { Turno(); return; }
		Vale = 0;
		FinMano(Puntos[0] >= 15 ? 0 : 1, TEXT(""));
	});
}

void AMesaCartas::FinMano(int32 Gana, const FString& Frase)
{
	Pendiente = nullptr;
	Puntos[Gana] += Vale;
	if (FMath::Max(Puntos[0], Puntos[1]) >= 15)
	{
		const bool bYo = Puntos[0] >= 15;
		if (bYo && Jugador.IsValid()) Jugador->Curar(0.f, 1.f);
		Menu(bYo ? TEXT("—¡Me ganaste! Tenés un culo bárbaro.   ¿Otra?") : TEXT("—¡Partido! Otra vez será.   ¿Otra?"));
		return;
	}
	Mostrar(FString::Printf(TEXT("%s +%d"), *Frase, Vale), {FOpcionCasa(TEXT("Repartir"))}, [this](int32)
	{
		EsMano = 1 - EsMano;
		Repartir();
	});
}

/* ---- Uno ---- */

FCartaCasa AMesaCartas::VerUno(const FCartaUno& C) const
{
	FCartaCasa V;
	V.Palo = C.Color < 4 ? FString::FromInt(C.Color) : TEXT("n");
	V.Valor = NombreValor(C.V);
	return V;
}

bool AMesaCartas::Va(const FCartaUno& C) const { return C.Color == 4 || C.Color == Color || C.V == Descarte.Last().V; }

void AMesaCartas::EmpezarUno()
{
	Juego = EHacer::Uno;
	Mazo.Reset();
	Descarte.Reset();
	for (int32 K = 0; K < 4; ++K)
	{
		for (int32 V = 0; V <= 12; ++V)
		{
			Mazo.Add({K, V});
			if (V > 0) Mazo.Add({K, V});
		}
		Mazo.Add({4, 13});
		Mazo.Add({4, 14});
	}
	Algo::RandomShuffle(Mazo);
	const int32 i = Mazo.IndexOfByPredicate([](const FCartaUno& C) { return C.V < 10; });
	Descarte.Add(Mazo[i]);
	Mazo.RemoveAt(i);
	Color = Descarte[0].Color;
	for (TArray<FCartaUno>& M : ManoUno) M.Reset();
	Robar(0, 7);
	Robar(1, 7);
	Toca = 0;
	bDijoUno = false;
	TurnoUno(TEXT("Empezás vos."));
}

void AMesaCartas::Robar(int32 Quien, int32 Cuantas)
{
	while (Cuantas-- > 0)
	{
		if (Mazo.Num() == 0 && Descarte.Num() > 1)
		{
			const FCartaUno Arriba = Descarte.Pop();
			Mazo = MoveTemp(Descarte);
			Algo::RandomShuffle(Mazo);
			Descarte = {Arriba};
		}
		if (Mazo.Num() > 0) ManoUno[Quien].Add(Mazo.Pop());
	}
}

void AMesaCartas::TurnoUno(const FString& Frase)
{
	if (ManoUno[0].Num() == 0 || ManoUno[1].Num() == 0)
	{
		const bool bYo = ManoUno[0].Num() == 0;
		if (bYo && Jugador.IsValid()) Jugador->Curar(0.f, 1.f);
		Menu(bYo ? TEXT("Ganaste. —Hiciste trampa, seguro.") : TEXT("—¡Gané! Lavás los platos."));
		return;
	}
	if (Toca == 1)
	{
		Mostrar(Frase, {}, nullptr);
		Luego(1.5f, [this]
		{
			TArray<int32> Sirven;
			for (int32 i = 0; i < ManoUno[1].Num(); ++i)
			{
				if (Va(ManoUno[1][i])) Sirven.Add(i);
			}
			if (Sirven.Num() == 0)
			{
				Robar(1, 1);
				if (!Va(ManoUno[1].Last())) { Toca = 0; TurnoUno(TEXT("—Paso.")); return; }
				Sirven.Add(ManoUno[1].Num() - 1);
			}
			// Guarda los comodines; si te quedan pocas cartas, ataca.
			const bool bAtaca = ManoUno[0].Num() < 3;
			Sirven.Sort([this, bAtaca](int32 A, int32 B)
			{
				auto Nota = [this, bAtaca](int32 i) { const FCartaUno& C = ManoUno[1][i]; return (C.Color == 4 ? 2 : 0) - (bAtaca && C.V >= 10 && C.V != 13 ? 3 : 0); };
				return Nota(A) < Nota(B);
			});
			int32 Cuenta[4] = {0, 0, 0, 0}, Mejor = 0;
			for (const FCartaUno& C : ManoUno[1]) if (C.Color < 4) ++Cuenta[C.Color];
			for (int32 K = 1; K < 4; ++K) if (Cuenta[K] > Cuenta[Mejor]) Mejor = K;
			JugarUno(1, Sirven[0], Mejor);
		});
		return;
	}
	TArray<FOpcionCasa> Op;
	for (const FCartaUno& C : ManoUno[0]) Op.Emplace(NombreValor(C.V) + (Va(C) ? TEXT("") : TEXT("  (no va)")), VerUno(C));
	const int32 N = Op.Num();
	Op.Emplace(TEXT("Levantar carta"));
	if (N == 2 && !bDijoUno) Op.Emplace(TEXT("¡Uno!"));
	Mostrar(Frase, MoveTemp(Op), [this, N](int32 i)
	{
		if (i == N)
		{
			Robar(0, 1);
			bDijoUno = false;
			if (Va(ManoUno[0].Last())) { TurnoUno(TEXT("Esa va. Podés jugarla.")); return; }
			Toca = 1;
			TurnoUno(TEXT("No sirve. Pasás."));
		}
		else if (i > N) { bDijoUno = true; TurnoUno(TEXT("Vos: ¡Uno!")); }
		else if (!Va(ManoUno[0][i])) TurnoUno(TEXT("Esa no va."));
		else if (ManoUno[0][i].Color < 4) JugarUno(0, i, 0);
		else
		{
			TArray<FOpcionCasa> Col;
			for (const TCHAR* K : Colores) Col.Emplace(K);
			Mostrar(TEXT("¿Qué color?"), MoveTemp(Col), [this, i](int32 K) { JugarUno(0, i, K); });
		}
	});
}

void AMesaCartas::JugarUno(int32 Quien, int32 i, int32 ColorElegido)
{
	if (!ManoUno[Quien].IsValidIndex(i)) return;
	const FCartaUno C = ManoUno[Quien][i];
	ManoUno[Quien].RemoveAt(i);
	Descarte.Add(C);
	Color = C.Color < 4 ? C.Color : FMath::Clamp(ColorElegido, 0, 3);
	SinteCasa::TocarEn(this, GetActorLocation(), {FNotaCasa::Soplo(0.08f, 1800.f, 900.f, 0.4f, 1.f)}, 0.5f);
	FString Frase = Quien ? TEXT("—Ahí tenés.") : TEXT("Le toca a Ernesto.");
	if (Quien == 0 && ManoUno[0].Num() == 1 && !bDijoUno) { Robar(0, 2); Frase = TEXT("—¡No dijiste uno! Levantás dos."); }
	if (Quien == 1 && ManoUno[1].Num() == 1) Frase = TEXT("—¡Uno!");
	if (C.V == 12) Robar(1 - Quien, 2);
	if (C.V == 14) Robar(1 - Quien, 4);
	// De a dos, saltar, dar vuelta y hacer robar dejan jugando al mismo.
	Toca = C.V >= 10 && C.V != 13 ? Quien : 1 - Quien;
	bDijoUno = false;
	TurnoUno(Frase);
}
