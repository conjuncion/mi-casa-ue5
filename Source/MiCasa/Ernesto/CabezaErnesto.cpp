#include "Ernesto/CabezaErnesto.h"

#include "Casa/PiezaMovil.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Ernesto/CapturaCasa.h"
#include "Ernesto/Ernesto.h"
#include "Ernesto/FinalCasa.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "NavigationSystem.h"
#include "Navigation/PathFollowingComponent.h"
#include "Nucleo/EstadoCasa.h"
#include "Nucleo/PersonajeCasa.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AISense_Sight.h"
#include "Perception/AISenseConfig_Hearing.h"
#include "Perception/AISenseConfig_Sight.h"
#include "TimerManager.h"

namespace
{
	const TCHAR* const NombreErnesto = TEXT("Ernesto");
	const FVector FrentePieza(-375.0, -45.0, 0.0);
	const FVector PuertaPieza(-375.0, -120.0, 140.0);

	FString UnaDe(std::initializer_list<const TCHAR*> L)
	{
		return FString(*(L.begin() + FMath::RandHelper(static_cast<int32>(L.size()))));
	}

	/** Durante el final no habla nadie más. */
	bool EsElFinal(const UObject* Contexto)
	{
		const AFinalCasa* F = AFinalCasa::De(Contexto);
		return F && F->EnCurso();
	}

	float Lejania(const FVector& A, const FVector& B)
	{
		return static_cast<float>(FVector::Dist2D(A, B));
	}
}

ACabezaErnesto::ACabezaErnesto()
{
	PrimaryActorTick.bCanEverTick = true;
	Sentidos = CreateDefaultSubobject<UAIPerceptionComponent>(TEXT("Sentidos"));
	SetPerceptionComponent(*Sentidos);

	// Sentidos del motor: quedan para el depurador de IA y para un State Tree. La cuenta fina la hacen Visibilidad() y Oye(),
	// porque el sentido de vista apunta al centro del cuerpo y una mesada taparía a alguien de pie. Va redondo: a menos de 1,1 m no cuenta el ángulo.
	UAISenseConfig_Sight* Vista = CreateDefaultSubobject<UAISenseConfig_Sight>(TEXT("Vista"));
	Vista->SightRadius = 950.f;
	Vista->LoseSightRadius = 1000.f;
	Vista->PeripheralVisionAngleDegrees = 180.f;
	Vista->DetectionByAffiliation.bDetectEnemies = true;
	Vista->DetectionByAffiliation.bDetectNeutrals = true;
	Vista->DetectionByAffiliation.bDetectFriendlies = true;
	Vista->SetMaxAge(4.2f);
	UAISenseConfig_Hearing* Oido = CreateDefaultSubobject<UAISenseConfig_Hearing>(TEXT("Oido"));
	Oido->HearingRange = 900.f;
	Oido->DetectionByAffiliation = Vista->DetectionByAffiliation;
	Oido->SetMaxAge(5.f);
	Sentidos->ConfigureSense(*Vista);
	Sentidos->ConfigureSense(*Oido);
	Sentidos->SetDominantSense(UAISense_Sight::StaticClass());
}

ACabezaErnesto* ACabezaErnesto::De(const UObject* Contexto)
{
	const AErnesto* E = AErnesto::De(Contexto);
	return E ? Cast<ACabezaErnesto>(E->GetController()) : nullptr;
}

AErnesto* ACabezaErnesto::Ernesto() const { return Cast<AErnesto>(GetPawn()); }
double ACabezaErnesto::Ahora() const { return GetWorld()->GetTimeSeconds(); }
FVector ACabezaErnesto::Cuerpo2D() const { const FVector P = GetPawn()->GetActorLocation(); return FVector(P.X, P.Y, 0.0); }

void ACabezaErnesto::Despues(float Segundos, TFunction<void()> Que)
{
	FTimerHandle H;
	GetWorldTimerManager().SetTimer(H, FTimerDelegate::CreateWeakLambda(this, [Fn = MoveTemp(Que)] { Fn(); }), FMath::Max(Segundos, 0.01f), false);
}

void ACabezaErnesto::Sonar(FName Cual, const FVector& Donde, float Volumen)
{
	if (AErnesto* E = Ernesto()) E->Sonar(Cual, Donde, Volumen);
}

/* ---- cuentas puras: los números son los de la web ---- */

float ACabezaErnesto::Visibilidad(const FOjeada& O)
{
	const float D = O.Distancia / 100.f;
	if (O.bEscondido || D > (O.bLinterna && O.bNoche ? 9.5f : 7.f) || (O.bCalle && D > 3.5f)) return 0.f;
	if (D > 1.1f && FMath::Abs(O.Angulo) > FMath::RadiansToDegrees(1.f)) return 0.f;
	float K = 1.5f - D / 9.f;
	if (O.bAgachado) K *= 0.55f;
	if (!O.bLinterna && O.bNoche) K *= 0.6f;
	if (O.bCorre) K *= 1.35f;
	return FMath::Max(0.08f, K);
}

float ACabezaErnesto::AlertaNueva(float Antes, float CuantoVe, float Distancia, ENivelErnesto Estado, float Dt)
{
	const float Ritmo = Distancia < 200.f ? 0.95f : Estado == ENivelErnesto::Busca ? 0.62f : 0.42f;
	return FMath::Clamp(Antes + (CuantoVe > 0.f ? CuantoVe * Dt * Ritmo : -Dt * 0.1f), 0.f, 1.f);
}

float ACabezaErnesto::LlegaRuido(float Fuerza, int32 Muros)
{
	return 900.f * FMath::Clamp(Fuerza, 0.f, 1.f) * FMath::Pow(0.6f, static_cast<float>(FMath::Max(0, Muros)));
}

bool ACabezaErnesto::Molesta(ECuarto C, bool bToque, bool bPorAviso)
{
	return C != ECuarto::Pieza && (C == ECuarto::Fondo || bToque || bPorAviso);
}

/* ---- arranque y momentos del día ---- */

void ACabezaErnesto::Conectar(AEstadoCasa* S)
{
	bConectado = true;
	// Sin silla en el mapa igual hay captura, en el lugar de la web.
	if (!ACapturaCasa::De(this)) GetWorld()->SpawnActor<ACapturaCasa>(FVector(-1133.0, 105.0, 0.0), FRotator(0.f, 180.f, 0.f));
	S->AlRuido.AddUObject(this, &ACabezaErnesto::AlOir);
	S->AlAnochecer.AddUObject(this, &ACabezaErnesto::AlAnochecer);
	S->AlToque.AddUObject(this, &ACabezaErnesto::AlToque);
	S->AlAmanecer.AddUObject(this, &ACabezaErnesto::AlAmanecer);
	for (TActorIterator<APiezaMovil> It(GetWorld()); It; ++It)
	{
		// Sólo hojas altas: cajones y alacenas no le cortan el paso.
		if (It->Malla->Bounds.BoxExtent.Z < 90.f) continue;
		Puertas.Add(*It);
		// Una puerta cerrada no parte el mapa de navegación: él la abre.
		It->Malla->SetCanEverAffectNavigation(false);
	}
}

void ACabezaErnesto::AlAnochecer(int32)
{
	Hechos.Reset();
	if (AEstadoCasa* S = AEstadoCasa::De(this); S && !bGuia && !EsElFinal(this))
	{
		S->Decir(NombreErnesto, UnaDe({TEXT("—Ya es tarde. Yo cierro todo, vos dormí tranquilo."),
			TEXT("—Después de las diez no salgas a la vereda. Es un barrio raro."), TEXT("—Si escuchás algo, soy yo. Siempre soy yo.")}), 5.f);
	}
}

void ACabezaErnesto::AlToque(int32 Noche)
{
	AEstadoCasa* S = AEstadoCasa::De(this);
	if (S && Noche == 1 && !EsElFinal(this)) S->Decir(FString(), TEXT("Las diez. En toda la cuadra se apagan las luces casi al mismo tiempo."), 5.f);
}

void ACabezaErnesto::AlAmanecer(int32)
{
	AEstadoCasa* S = AEstadoCasa::De(this);
	if (!S || !Ernesto()) return;
	for (const TWeakObjectPtr<APiezaMovil>& D : Mias) if (D.IsValid()) D->Trabar(FText::GetEmpty());
	Mias.Reset();
	bAvisado = false;
	if (APiezaMovil* Porton = PuertaDe(TEXT("porton"))) Porton->Abrir(false, Ernesto(), true);
	if (bApagoLuces) { bApagoLuces = false; S->PonerTermica(ECircuito::Luces, true); }
	if (!bGuia)
	{
		bVisita = false;
		Nivel = ENivelErnesto::Calma;
		Alerta = 0.f;
		Cola.Reset();
		Elegir();
	}
	Despues(1.5f, [this]
	{
		if (AEstadoCasa* E = AEstadoCasa::De(this)) E->Decir(FString(), UnaDe({TEXT("Pájaros. Olor a tostadas. Todo está en su lugar."),
			TEXT("Es de día. La casa está limpia, como si nada."), TEXT("Amaneció. Alguien lavó el piso de la cocina.")}), 5.f);
	});
}

/* ---- cada cuadro ---- */

void ACabezaErnesto::Tick(float Dt)
{
	Super::Tick(Dt);
	AErnesto* E = Ernesto();
	AEstadoCasa* S = AEstadoCasa::De(this);
	if (!E || !S) return;
	if (!bConectado) Conectar(S);
	Dt = FMath::Min(Dt, 0.1f);

	if (E->bDormido)
	{
		if (Fase == EFase::Haciendo) AlSalir(Actual.Clave);
		if (Fase == EFase::Yendo) StopMovement();
		Fase = EFase::Quieto;
		Cola.Reset();
		Nivel = ENivelErnesto::Calma;
		Alerta = 0.f;
		bVisita = false;
		Pausa = 1.5f;
	}
	else
	{
		if (bGuia) { Nivel = ENivelErnesto::Calma; Alerta = 0.f; }
		else
		{
			MirarAlrededor(S);
			Pensar(Dt);
			if (S->EsNoche()) TickNoche(S, Dt);
		}
		TickTarea(Dt);
		TickPuertas();
		TickMirada(Dt);
	}

	S->NivelErnesto = Nivel;
	S->AlertaErnesto = FMath::RoundToFloat(Alerta * 50.f) / 50.f;

	// Mientras silba, está tranquilo. Si deja de silbar…
	const bool bTranquilo = Nivel == ENivelErnesto::Calma && !E->bDormido && !E->bAdentro && !bVisita && !bGuia;
	if (!bTranquilo) { E->bSilbando = false; RelojSilbo = FMath::Max(RelojSilbo, 3.5f); }
	else if ((RelojSilbo -= Dt) <= 0.f)
	{
		E->bSilbando = !E->bSilbando;
		RelojSilbo = E->bSilbando ? 2.f : FMath::FRandRange(7.f, 15.f);
	}
}

/* ---- sentidos ---- */

bool ACabezaErnesto::LineaLibre(const APersonajeCasa* P) const
{
	const AErnesto* E = Ernesto();
	const FVector A = P->GetActorLocation();
	if (Lejania(A, E->GetActorLocation()) < 50.f) return true;
	// Agachado apunta a 75 cm del piso; de pie, a 130: detrás de una mesada la altura decide.
	const float Medio = P->GetSimpleCollisionHalfHeight();
	const FVector Blanco(A.X, A.Y, A.Z - Medio + (Medio < 70.f ? 75.f : 130.f));
	FCollisionQueryParams Q(SCENE_QUERY_STAT(ErnestoVe), false, E);
	Q.AddIgnoredActor(P);
	if (ACapturaCasa* C = ACapturaCasa::De(this)) Q.AddIgnoredActor(C);
	return !GetWorld()->LineTraceTestByChannel(E->OjosErnesto(), Blanco, ECC_Visibility, Q);
}

void ACabezaErnesto::MirarAlrededor(const AEstadoCasa* S)
{
	Visto = 0.f;
	const AErnesto* E = Ernesto();
	if (E->bAdentro || Ahora() < GraciaHasta) return;
	const APersonajeCasa* Mejor = nullptr;
	for (TActorIterator<APersonajeCasa> It(GetWorld()); It; ++It)
	{
		const APersonajeCasa* P = *It;
		const FVector A = P->GetActorLocation();
		const ECuarto C = Casa::Cuarto(A);
		if (P->Postura == EPostura::Atado || !Molesta(C, S->HayToque(), bAvisado && S->EsNoche())) continue;
		FOjeada O;
		O.Distancia = Lejania(A, E->GetActorLocation());
		O.Angulo = FMath::FindDeltaAngleDegrees(static_cast<float>(E->GetActorRotation().Yaw), static_cast<float>((A - E->GetActorLocation()).Rotation().Yaw));
		O.bLinterna = P->LinternaPrendida();
		O.bNoche = S->EsNoche();
		O.bAgachado = P->GetSimpleCollisionHalfHeight() < 70.f;
		O.bCorre = P->EstaCorriendo();
		O.bEscondido = P->EstaEscondido();
		O.bCalle = C == ECuarto::Calle;
		const float K = Visibilidad(O);
		if (K <= Visto || !LineaLibre(P)) continue;
		Visto = K;
		DistanciaVisto = O.Distancia;
		Mejor = P;
	}
	if (!Mejor) return;
	// Única línea que anota dónde está un jugador: y sólo si lo está viendo.
	UltimaVista = FVector(Mejor->GetActorLocation().X, Mejor->GetActorLocation().Y, 0.0);
	VistoEn = Ahora();
	if (Ahora() < DescansoHasta) Visto *= 0.55f;
}

int32 ACabezaErnesto::ContarMuros(const FVector& Desde, const FVector& Hacia) const
{
	int32 Muros = 0;
	const FVector Rumbo = (Hacia - Desde).GetSafeNormal();
	FVector A = Desde;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(ErnestoOye), false, GetPawn());
	for (int32 i = 0; i < 8 && FVector::DotProduct(Hacia - A, Rumbo) > 5.0; ++i)
	{
		FHitResult G;
		if (!GetWorld()->LineTraceSingleByObjectType(G, A, Hacia, FCollisionObjectQueryParams(ECC_WorldStatic), Q)) break;
		// Una mesa no es una pared: sólo cuenta lo que llega casi al techo.
		const UPrimitiveComponent* C = G.GetComponent();
		if (C && C->Bounds.BoxExtent.Z > 95.f) ++Muros;
		A = G.ImpactPoint + Rumbo * 30.0;
	}
	return Muros;
}

void ACabezaErnesto::AlOir(FVector Lugar, float Fuerza, AActor* Causa)
{
	AErnesto* E = Ernesto();
	AEstadoCasa* S = AEstadoCasa::De(this);
	if (!E || !S || Causa == E) return;
	APersonajeCasa* P = Cast<APersonajeCasa>(Causa);

	// Alguien prueba una puerta que cerró él: gira la traba despacio.
	if (P && !bGirandoTraba)
	{
		for (const TWeakObjectPtr<APiezaMovil>& D : Mias)
		{
			if (!D.IsValid() || !D->EstaTrabada() || FVector::DistSquared(D->Malla->Bounds.Origin, Lugar) > 100.0) continue;
			bGirandoTraba = true;
			S->Decir(FString(), TEXT("Trancada. Girás la traba despacio…"), 2.f);
			Sonar(TEXT("llave"), Lugar, 0.35f);
			Despues(1.7f, [this, D, Lugar, Quien = TWeakObjectPtr<APersonajeCasa>(P)]
			{
				bGirandoTraba = false;
				AEstadoCasa* Est = AEstadoCasa::De(this);
				if (!Est || !D.IsValid() || !Mias.Contains(D)) return;
				if (!Quien.IsValid() || Lejania(Quien->GetActorLocation(), Lugar) > 180.f) { Est->Decir(FString(), TEXT("Soltaste la traba."), 2.f); return; }
				Mias.Remove(D);
				D->Trabar(FText::GetEmpty());
				Sonar(TEXT("llave"), Lugar, 0.5f);
				D->Abrir(true, Quien.Get(), true);
				Est->Ruido(Lugar, 0.35f, Quien.Get());
				Est->Decir(FString(), TEXT("Cedió."), 1.5f);
			});
			break;
		}
	}

	const double N = Ahora();
	if (E->bDormido || E->bAdentro || bGuia || bVisita || Nivel == ENivelErnesto::TeVio || N < SordoHasta || N < GraciaHasta) return;
	if (P && P->Postura == EPostura::Atado) return;

	const ECuarto C = Casa::Cuarto(Lugar);
	const float D = Lejania(Lugar, E->GetActorLocation());
	float Llega = LlegaRuido(Fuerza, 0);
	// De noche, correr más de un segundo se oye a seis metros y medio.
	if (P && P->EstaCorriendo() && S->HayToque() && (Corrida += 0.28f) > 1.3f) { Corrida = 0.f; Llega = FMath::Max(Llega, 650.f); }
	if (D >= Llega) return;
	const FVector Oreja = E->OjosErnesto();
	Llega *= LlegaRuido(1.f, ContarMuros(Oreja, FVector(Lugar.X, Lugar.Y, FMath::Max(Lugar.Z, 60.0)))) / LlegaRuido(1.f, 0);
	if (D >= Llega) return;

	if (!S->HayToque() && C != ECuarto::Fondo)
	{
		// De día pregunta una vez y se olvida.
		if (Fuerza < 0.25f || D > 500.f) return;
		SordoHasta = N + 50.0;
		if (P) Fijar(P, 2.5f);
		S->Decir(NombreErnesto, UnaDe({TEXT("—¿Todo bien ahí?"), TEXT("—Se cayó algo, ¿no? Pasa."), TEXT("—Dejá, yo lo levanto."),
			TEXT("—Con cuidado, que las cosas son viejas.")}), 3.f);
		return;
	}
	SordoHasta = N + 4.5;
	if (C == ECuarto::Pieza)
	{
		if (Nivel == ENivelErnesto::Calma) EscucharPieza();
		return;
	}
	// Va hacia el ruido, no hacia quien lo hizo: no sabe quién fue.
	Buscar(FVector(Lugar.X + FMath::FRandRange(-130.f, 130.f), Lugar.Y + FMath::FRandRange(-130.f, 130.f), 0.0), TEXT("—¿Quién anda?"), false);
}

/* ---- los cuatro estados: todas las transiciones por vista y por tiempo están acá ---- */

void ACabezaErnesto::Pensar(float Dt)
{
	const double N = Ahora();
	if (Nivel != ENivelErnesto::TeVio) Alerta = AlertaNueva(Alerta, Visto, DistanciaVisto, Nivel, Dt);

	switch (Nivel)
	{
	case ENivelErnesto::Calma:
		if (Alerta > 0.24f && Visto > 0.f) Dudar();
		break;

	case ENivelErnesto::Duda:
		if (Alerta >= 1.f) Verte();
		else if (N > HastaNivel)
		{
			if (bEscuchaPieza) Calmar(FString());
			else if (Alerta > 0.42f) Buscar(UltimaVista, FString(), false);
			else Calmar(UnaDe({TEXT("—Habrá sido la heladera."), TEXT("—Nada. Ruidos de la casa.")}));
		}
		break;

	case ENivelErnesto::Busca:
		if (Alerta >= 0.9f && Visto > 0.f) Verte();
		else if (N > HastaNivel + 9.0) Calmar(FString());
		break;

	case ENivelErnesto::TeVio:
		Acechar(Dt);
		break;
	}
}

void ACabezaErnesto::Dudar()
{
	Nivel = ENivelErnesto::Duda;
	bEscuchaPieza = bVisita = false;
	HastaNivel = Ahora() + 3.4;
	FTareaErnesto T;
	T.Clave = TEXT("sospecha");
	T.En = Cuerpo2D();
	T.Mira = UltimaVista + FVector(0.0, 0.0, 130.0);
	T.Segundos = 3.4f;
	Hacer(T);
	if (AEstadoCasa* S = AEstadoCasa::De(this)) S->Decir(NombreErnesto, UnaDe({TEXT("—¿Hay alguien?"), TEXT("—¿Quién anda ahí?"), TEXT("—¿Sos vos?")}), 3.f);
}

void ACabezaErnesto::EscucharPieza()
{
	Nivel = ENivelErnesto::Duda;
	bEscuchaPieza = true;
	bVisita = false;
	// Holgado para llegar caminando; al llegar se ajusta.
	HastaNivel = Ahora() + 40.0;
	FTareaErnesto T;
	T.Clave = TEXT("pieza");
	T.En = FrentePieza;
	T.Mira = PuertaPieza;
	T.Segundos = 9.f;
	T.Gesto = TEXT("oreja");
	Hacer(T);
}

void ACabezaErnesto::Buscar(const FVector& Donde, const FString& Frase, bool bPerdio)
{
	Nivel = ENivelErnesto::Busca;
	bEscuchaPieza = bVisita = false;
	Alerta = FMath::Min(Alerta, 0.45f);
	AEstadoCasa* S = AEstadoCasa::De(this);
	if (S && !Frase.IsEmpty()) S->Decir(NombreErnesto, Frase, 3.5f);

	// El último lugar donde creyó verte y dos cercanos, adivinando.
	TArray<FVector> Puntos, Cerca;
	for (const FVector& L : RutinaErnesto::Escondites())
	{
		const float D = Lejania(L, Donde);
		if (D > 90.f && D < 420.f) Cerca.Add(L);
	}
	Puntos.Add(Donde);
	for (int32 i = 0; i < 2 && Cerca.Num() > 0; ++i)
	{
		const int32 k = FMath::RandHelper(Cerca.Num());
		Puntos.Add(Cerca[k]);
		Cerca.RemoveAt(k);
	}
	HastaNivel = Ahora() + (bPerdio ? 16.0 : 13.0) + (Puntos.Num() - 1) * 3.0;

	TArray<FTareaErnesto> Nueva;
	for (const FVector& P : Puntos)
	{
		FTareaErnesto T;
		T.Clave = TEXT("busca");
		T.En = P;
		T.Mira = P + FVector(FMath::FRandRange(-200.f, 200.f), FMath::FRandRange(-200.f, 200.f), 130.f);
		T.Segundos = 3.2f;
		T.Gesto = TEXT("mirar");
		T.Vel = bPerdio ? 95.f : 75.f;
		Nueva.Add(T);
	}
	const FTareaErnesto Primera = Nueva[0];
	Nueva.RemoveAt(0);
	Cola = MoveTemp(Nueva);
	Hacer(Primera, true);
}

void ACabezaErnesto::Verte()
{
	Nivel = ENivelErnesto::TeVio;
	bEscuchaPieza = bVisita = false;
	Alerta = 1.f;
	VistoEn = Ahora();
	RePaso = 1.1f;
	FTareaErnesto T;
	T.Clave = TEXT("visto");
	T.En = Cuerpo2D();
	T.Mira = UltimaVista + FVector(0.0, 0.0, 130.0);
	T.Segundos = 1.1f;
	Hacer(T);
	if (AEstadoCasa* S = AEstadoCasa::De(this)) S->Decir(NombreErnesto, UnaDe({TEXT("—No son horas."), TEXT("—Te dije que durmieras."),
		TEXT("—Quedate ahí, ya voy."), TEXT("—Ah. Estabas despierto.")}), 3.5f);
}

void ACabezaErnesto::Acechar(float Dt)
{
	const AEstadoCasa* S = AEstadoCasa::De(this);
	const AErnesto* E = Ernesto();
	const double N = Ahora();
	// De día, si ya saliste del fondo y estás lejos, lo deja pasar.
	if (!S->EsNoche() && Casa::Cuarto(UltimaVista) != ECuarto::Fondo && Lejania(UltimaVista, E->GetActorLocation()) > 600.f) { Calmar(FString()); return; }

	if ((RePaso -= Dt) < 0.f)
	{
		RePaso = 0.5f;
		if (N - VistoEn < 0.7)
		{
			FTareaErnesto T;
			T.Clave = TEXT("acecho");
			T.En = UltimaVista;
			T.Mira = UltimaVista + FVector(0.0, 0.0, 130.0);
			T.Segundos = 1.2f;
			T.Vel = VelocidadPersigue(S->GetNoche());
			Hacer(T);
		}
	}
	for (TActorIterator<APersonajeCasa> It(GetWorld()); It; ++It)
	{
		APersonajeCasa* P = *It;
		if (P->Postura == EPostura::Atado || P->EstaEscondido() || Casa::Cuarto(P->GetActorLocation()) == ECuarto::Pieza) continue;
		if (Lejania(P->GetActorLocation(), E->GetActorLocation()) >= 85.f || !LineaLibre(P)) continue;
		Calmar(FString(), true);
		if (ACapturaCasa* C = ACapturaCasa::De(this)) C->Atrapar(P);
		return;
	}
	if (N - VistoEn > 4.2) Buscar(UltimaVista, UnaDe({TEXT("—Ya sé que estás despierto."), TEXT("—Yo no tengo apuro."), TEXT("—No te escondas. Hablemos.")}), true);
}

void ACabezaErnesto::Calmar(const FString& Frase, bool bCorto)
{
	AEstadoCasa* S = AEstadoCasa::De(this);
	if (!S || !Ernesto() || bGuia) return;
	Nivel = ENivelErnesto::Calma;
	bEscuchaPieza = bVisita = false;
	Alerta = 0.f;
	DescansoHasta = Ahora() + (bCorto ? 15.0 : 55.0);
	if (!Frase.IsEmpty()) S->Decir(NombreErnesto, Frase, 3.f);
	const TArray<FName> L = RutinaErnesto::Opciones(S->EsNoche(), S->GetNoche(), Ocupados(), true);
	HacerPorNombre(L.Num() > 0 ? L[FMath::RandHelper(L.Num())] : FName(TEXT("platos")));
}

/* ---- pedidos de otros sistemas ---- */

void ACabezaErnesto::Gracia(float Segundos) { GraciaHasta = FMath::Max(GraciaHasta, Ahora() + Segundos); }

void ACabezaErnesto::Fijar(APersonajeCasa* Quien, float Segundos)
{
	Fijado = Quien;
	FijoResta = Segundos;
}

void ACabezaErnesto::Avisar()
{
	bAvisado = true;
	Despues(2.5f, [this]
	{
		APiezaMovil* D = PuertaDe(TEXT("porton"));
		if (!D || !bAvisado) return;
		D->Abrir(false, Ernesto());
		if (!D->EstaTrabada()) { D->Trabar(NSLOCTEXT("MiCasa", "ConLlave", "con llave")); Mias.Add(D); }
		Sonar(TEXT("llave"), FVector(360.0, 200.0, 100.0), 0.8f);
	});
}

void ACabezaErnesto::EmpezarGuia(const FVector& Donde, float Yaw)
{
	APawn* E = GetPawn();
	if (!E) return;
	bGuia = true;
	bVisita = bEsperaGuia = bSenalaGuia = false;
	Cola.Reset();
	StopMovement();
	E->TeleportTo(AlPiso(Donde) + FVector(0.0, 0.0, E->GetSimpleCollisionHalfHeight() + 2.f), FRotator(0.f, Yaw, 0.f));
	Guiar(Donde, Donde + FRotator(0.f, Yaw, 0.f).Vector() * 200.0, false);
}

void ACabezaErnesto::Guiar(const FVector& En, const FVector& Mira, bool bSenala)
{
	FTareaErnesto T;
	T.Clave = TEXT("guia");
	T.En = En;
	T.Mira = Mira;
	T.Segundos = 9999.f;
	T.Vel = 95.f;
	if (bSenala) T.Gesto = TEXT("senalar");
	bSenalaGuia = bSenala;
	bEsperaGuia = false;
	Hacer(T);
}

void ACabezaErnesto::IrAJugar(const FVector& En, const FVector& Mira)
{
	if (!GetPawn() || bGuia) return;
	bGuia = true;
	bVisita = false;
	Cola.Reset();
	StopMovement();
	Guiar(En, Mira, false);
}

void ACabezaErnesto::EsperarGuia(bool b)
{
	if (!bGuia || b == bEsperaGuia) return;
	bEsperaGuia = b;
	if (Fase != EFase::Yendo) return;
	if (b) StopMovement(); else Andar();
}

void ACabezaErnesto::TerminarGuia()
{
	if (!bGuia) return;
	bGuia = bSenalaGuia = bEsperaGuia = false;
	Gracia(20.f);
	HacerPorNombre(TEXT("ventana"));
}

bool ACabezaErnesto::Visitar()
{
	const AErnesto* E = Ernesto();
	if (!E || E->bDormido || bGuia || Nivel != ENivelErnesto::Calma) return false;
	FTareaErnesto T;
	T.Clave = TEXT("mirando");
	T.En = FVector(-985.0, 9.0, 0.0);
	T.Mira = FVector(-1160.0, 100.0, 110.0);
	T.Segundos = 9999.f;
	Hacer(T);
	bVisita = true;
	return true;
}

void ACabezaErnesto::TerminarVisita()
{
	if (!bVisita) return;
	bVisita = false;
	if (Nivel == ENivelErnesto::Calma) Elegir();
}

void ACabezaErnesto::Solto()
{
	for (const TWeakObjectPtr<APiezaMovil>& D : Mias) if (D.IsValid()) D->Trabar(FText::GetEmpty());
	Mias.Reset();
	Pasadas.Reset();
	for (const FName K : {FName(TEXT("cocina")), FName(TEXT("hall"))})
	{
		if (APiezaMovil* D = PuertaDe(K)) D->Abrir(true, Ernesto(), true);
	}
	Gracia(25.f);
	if (Nivel == ENivelErnesto::Calma) Calmar(FString());
}

/* ---- tareas ---- */

APiezaMovil* ACabezaErnesto::PuertaDe(FName Clave) const
{
	for (const TWeakObjectPtr<APiezaMovil>& D : Puertas) if (D.IsValid() && D->Clave == Clave) return D.Get();
	return nullptr;
}

TSet<ECuarto> ACabezaErnesto::Ocupados() const
{
	TSet<ECuarto> R;
	for (TActorIterator<APersonajeCasa> It(GetWorld()); It; ++It) R.Add(Casa::Cuarto(It->GetActorLocation()));
	return R;
}

FVector ACabezaErnesto::AlPiso(const FVector& P) const
{
	const UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	FNavLocation L;
	// Nunca deja que un punto corrido caiga del otro lado de la puerta de la pieza.
	if (Nav && Nav->ProjectPointToNavigation(P, L, FVector(90.0, 90.0, 180.0)) && Casa::Cuarto(L.Location) != ECuarto::Pieza) return L.Location;
	return P;
}

void ACabezaErnesto::HacerPorNombre(FName Clave)
{
	if (const FTareaErnesto* T = RutinaErnesto::Tarea(Clave)) Hacer(*T);
}

void ACabezaErnesto::Hacer(FTareaErnesto T, bool bSigueCola)
{
	AErnesto* E = Ernesto();
	if (!E) return;
	if (!bSigueCola) Cola.Reset();
	if (Fase == EFase::Haciendo) AlSalir(Actual.Clave);
	if (Casa::Cuarto(T.En) == ECuarto::Pieza) { T.En = FrentePieza; T.Mira = PuertaPieza; }

	const bool bMisma = Fase == EFase::Yendo && T.Clave == Actual.Clave && T.Clave == FName(TEXT("acecho"));
	Actual = MoveTemp(T);
	Fase = EFase::Yendo;
	E->Gesto = NAME_None;
	E->GetCharacterMovement()->MaxWalkSpeed = Actual.Vel;
	Destino = AlPiso(Actual.En);
	if (!bMisma)
	{
		Referencia = E->GetActorLocation();
		RelojReferencia = 2.5f;
		Intentos = 0;
	}
	Reintento = 0.6f;
	if (Lejania(Destino, E->GetActorLocation()) < 40.f) Llegar();
	else Andar();
}

bool ACabezaErnesto::LoVen() const
{
	for (TActorIterator<APersonajeCasa> It(GetWorld()); It; ++It)
	{
		if (It->Postura != EPostura::Atado && FVector::Dist(It->GetActorLocation(), GetPawn()->GetActorLocation()) < 1500.f && LineaLibre(*It)) return true;
	}
	return false;
}

void ACabezaErnesto::Andar()
{
	MoveToLocation(Destino, 12.f, false, true, true, false, nullptr, true);
}

void ACabezaErnesto::Llegar()
{
	StopMovement();
	Fase = EFase::Haciendo;
	Fallas = 0;
	Resto = Actual.Segundos * (Actual.bDia || Actual.bNoche ? FMath::FRandRange(0.7f, 1.5f) : 1.f);
	if (AErnesto* E = Ernesto()) E->Gesto = Actual.Gesto;
	AlEntrar(Actual.Clave);
}

void ACabezaErnesto::Seguir()
{
	const FName K = Actual.Clave;
	const bool bHecha = Fase == EFase::Haciendo;
	if (bHecha) AlSalir(K);
	else StopMovement();
	Fase = EFase::Quieto;
	Pausa = bHecha ? 0.f : 1.f;
	if (AErnesto* E = Ernesto()) E->Gesto = NAME_None;

	if (Cola.Num() > 0)
	{
		const FTareaErnesto T = Cola[0];
		Cola.RemoveAt(0);
		Hacer(T, true);
	}
	else if (K == FName(TEXT("pieza"))) Calmar(bHecha ? FString(TEXT("—Dormí.")) : FString());
	else if (Nivel == ENivelErnesto::Busca) Calmar(UnaDe({TEXT("—Mañana hablamos."), TEXT("—Está bien. Dormí."), TEXT("—Nada.")}));
}

void ACabezaErnesto::Elegir()
{
	const AEstadoCasa* S = AEstadoCasa::De(this);
	TArray<FName> L = RutinaErnesto::Opciones(S->EsNoche(), S->GetNoche(), Ocupados(), false);
	if (L.Num() > 1) L.Remove(Actual.Clave);
	const ACapturaCasa* C = ACapturaCasa::De(this);
	if (L.Num() > 1 && C && C->HayAtados()) L.Remove(TEXT("fondo"));
	HacerPorNombre(L.Num() > 0 ? L[FMath::RandHelper(L.Num())] : FName(TEXT("platos")));
}

void ACabezaErnesto::Atascado()
{
	APawn* E = GetPawn();
	const float D = Lejania(Destino, E->GetActorLocation());
	if (++Intentos == 1) { Andar(); return; }
	if (D < 130.f) { Llegar(); return; }
	if (bGuia || bVisita)
	{
		// La llegada no puede quedar colgada por un camino cortado.
		if (Intentos >= 4) Llegar();
		else Andar();
		return;
	}
	if (Nivel == ENivelErnesto::TeVio) { StopMovement(); Fase = EFase::Quieto; return; }
	if (++Fallas >= 4)
	{
		// Quedó fuera de la navegación: vuelve al living.
		Fallas = 0;
		UE_LOG(LogMiCasa, Warning, TEXT("Ernesto quedó trabado en %s yendo a %s"), *E->GetActorLocation().ToString(), *Actual.Clave.ToString());
		if (!LoVen()) E->TeleportTo(AlPiso(FVector(-460.0, 20.0, 0.0)) + FVector(0.0, 0.0, E->GetSimpleCollisionHalfHeight() + 2.f), E->GetActorRotation());
	}
	Seguir();
}

void ACabezaErnesto::TickTarea(float Dt)
{
	APawn* E = GetPawn();
	auto Girar = [E, Dt](const FVector& Hacia, float GradosPorSegundo)
	{
		const FVector V = Hacia - E->GetActorLocation();
		if (V.SizeSquared2D() < 100.0) return;
		const float Yaw = static_cast<float>(E->GetActorRotation().Yaw);
		const float Falta = FMath::FindDeltaAngleDegrees(Yaw, static_cast<float>(V.Rotation().Yaw));
		E->SetActorRotation(FRotator(0.f, Yaw + FMath::Clamp(Falta, -GradosPorSegundo * Dt, GradosPorSegundo * Dt), 0.f));
	};

	switch (Fase)
	{
	case EFase::Quieto:
		if ((Pausa -= Dt) <= 0.f && Nivel == ENivelErnesto::Calma && !bGuia && !bVisita) Elegir();
		break;

	case EFase::Yendo:
		if (bEsperaGuia)
		{
			RelojReferencia = 2.5f;
			if (const AErnesto* Yo = Ernesto()) Girar(Yo->PuntoMira, 90.f);
			break;
		}
		if (Lejania(Destino, E->GetActorLocation()) < 40.f) { Llegar(); break; }
		if ((RelojReferencia -= Dt) <= 0.f)
		{
			const bool bClavado = Lejania(Referencia, E->GetActorLocation()) < 15.f;
			RelojReferencia = 2.5f;
			Referencia = E->GetActorLocation();
			if (bClavado) { Atascado(); break; }
		}
		if (GetMoveStatus() == EPathFollowingStatus::Idle && (Reintento -= Dt) <= 0.f)
		{
			Reintento = 0.6f;
			Atascado();
		}
		break;

	case EFase::Haciendo:
		Girar(bGuia && !bSenalaGuia && Ernesto() ? Ernesto()->PuntoMira : Actual.Mira, 110.f);
		if ((Resto -= Dt) <= 0.f)
		{
			// Tampoco aparece de la nada: espera a que nadie mire la puerta.
			if (Ernesto() && Ernesto()->bAdentro && LoVen()) Resto = 1.f;
			else Seguir();
		}
		break;
	}
}

void ACabezaErnesto::AlEntrar(FName Clave)
{
	AErnesto* E = Ernesto();
	AEstadoCasa* S = AEstadoCasa::De(this);
	if (!E || !S) return;
	const FString K = Clave.ToString();
	if (K == TEXT("pava")) Sonar(TEXT("pava"), FVector(-600.0, 290.0, 100.0), 0.7f);
	else if (K == TEXT("parado")) Sonar(TEXT("respira"), FVector(-380.0, -60.0, 155.0), 0.3f);
	else if (K == TEXT("pieza"))
	{
		HastaNivel = Ahora() + 12.0;
		Sonar(TEXT("respira"), FVector(-380.0, -60.0, 155.0), 0.35f);
	}
	else if (K == TEXT("garage"))
	{
		for (const float T : {2.5f, 7.2f}) Despues(T, [this] { Sonar(TEXT("golpe"), FVector(-90.0, 350.0, 60.0), 0.8f); });
	}
	else if (K == TEXT("porton"))
	{
		if (APiezaMovil* D = PuertaDe(TEXT("porton"))) D->Abrir(true, E);
		Sonar(TEXT("porton"), FVector(360.0, 200.0, 120.0), 1.f);
	}
	else if (K == TEXT("cerrar"))
	{
		if (S->GetNoche() < 2) { Sonar(TEXT("llave"), FVector(-257.0, 110.0, 100.0), 0.6f); return; }
		APiezaMovil* D = PuertaDe(TEXT("cocina"));
		if (!D || D->EstaTrabada()) return;
		// Si hay alguien en el paso, no cierra.
		if (D->EstaAbierta())
		{
			for (TActorIterator<APersonajeCasa> It(GetWorld()); It; ++It)
			{
				if (Lejania(It->GetActorLocation(), FVector(-570.0, -40.0, 0.0)) < 80.f) return;
			}
			D->Abrir(false, E);
		}
		D->Trabar(NSLOCTEXT("MiCasa", "ConLlave", "con llave"));
		Mias.Add(D);
		Sonar(TEXT("llave"), FVector(-570.0, -40.0, 100.0), 0.7f);
	}
	else if (K == TEXT("fondo"))
	{
		// Nunca se esfuma delante de alguien: si lo miran, se queda frente a la puerta y se va.
		if (LoVen()) { Resto = 4.f; return; }
		E->PonerAdentro(true);
		Sonar(TEXT("llave"), FVector(-1040.0, 9.0, 100.0), 0.6f);
		float T = 2.2f;
		for (int32 i = 0; i < 7; ++i, T += FMath::FRandRange(2.5f, 3.8f))
		{
			Despues(T, [this]
			{
				const AErnesto* Yo = Ernesto();
				if (Yo && Yo->bAdentro) Sonar(FMath::RandBool() ? TEXT("arrastre") : TEXT("metal"), FVector(-1160.0, 9.0 + FMath::FRandRange(-200.f, 200.f), 30.0), 0.5f);
			});
		}
	}
}

void ACabezaErnesto::AlSalir(FName Clave)
{
	AErnesto* E = Ernesto();
	AEstadoCasa* S = AEstadoCasa::De(this);
	if (!E || !S) return;
	const FString K = Clave.ToString();
	if (K == TEXT("porton"))
	{
		if (APiezaMovil* D = PuertaDe(TEXT("porton"))) D->Abrir(false, E);
		Sonar(TEXT("porton"), FVector(360.0, 200.0, 120.0), 1.f);
	}
	else if (K == TEXT("fondo"))
	{
		E->PonerAdentro(false);
		Sonar(TEXT("llave"), FVector(-1040.0, 9.0, 100.0), 0.6f);
	}
	else if (K == TEXT("oscuras") && S->TermicaArriba(ECircuito::Luces))
	{
		S->PonerTermica(ECircuito::Luces, false);
		Sonar(TEXT("llave"), FVector(-100.0, 118.0, 140.0), 0.4f);
		bApagoLuces = true;
	}
}

/* ---- puertas ---- */

bool ACabezaErnesto::Cruza(const APiezaMovil* D) const
{
	const FVector P = GetPawn()->GetActorLocation();
	const UPathFollowingComponent* Camino = GetPathFollowingComponent();
	FVector Rumbo = Camino && GetMoveStatus() == EPathFollowingStatus::Moving ? Camino->GetCurrentTargetLocation() - P : GetPawn()->GetVelocity();
	Rumbo.Z = 0.0;
	if (!Rumbo.Normalize()) return false;
	const FBox Caja = D->Malla->Bounds.GetBox().ExpandBy(FVector(14.0, 14.0, 60.0));
	const FVector Hasta = P + Rumbo * 130.0;
	return Caja.IsInsideOrOn(P) || FMath::LineBoxIntersection(Caja, P, Hasta, Hasta - P);
}

void ACabezaErnesto::TickPuertas()
{
	if (Ahora() < RelojPuertas) return;
	RelojPuertas = static_cast<float>(Ahora()) + 0.12f;
	AErnesto* E = Ernesto();
	if (E->bAdentro) return;
	const FVector P = E->GetActorLocation();

	for (const TWeakObjectPtr<APiezaMovil>& W : Puertas)
	{
		APiezaMovil* D = W.Get();
		if (!D || Lejania(D->Malla->Bounds.Origin, P) > 220.f) continue;
		// Una hoja abierta no lo frena: la corre con la mano.
		if (D->EstaAbierta()) { E->MoveIgnoreActorAdd(D); continue; }
		E->MoveIgnoreActorRemove(D);
		// La de la pieza no se toca, y el fondo lo maneja la captura.
		if (Fase != EFase::Yendo || D->Clave == FName(TEXT("pieza")) || D->Clave == FName(TEXT("fondo")) || !Cruza(D)) continue;
		if (D->EstaTrabada())
		{
			if (!Mias.Contains(W)) continue;
			D->Trabar(FText::GetEmpty());
			Sonar(TEXT("llave"), D->Malla->Bounds.Origin, 0.5f);
		}
		if (!D->Abrir(true, E)) continue;
		E->MoveIgnoreActorAdd(D);
		Pasadas.Add({W, Ahora()});
	}

	if (Nivel == ENivelErnesto::TeVio) return;
	for (int32 i = Pasadas.Num() - 1; i >= 0; --i)
	{
		APiezaMovil* D = Pasadas[i].Puerta.Get();
		if (D && D->EstaAbierta())
		{
			const FVector Vano = D->GetActorLocation();
			if (Ahora() - Pasadas[i].Cuando < 1.5 || Lejania(Vano, P) < 150.f || Cruza(D)) continue;
			D->Abrir(false, E);
			if (Mias.Contains(D)) D->Trabar(NSLOCTEXT("MiCasa", "ConLlave", "con llave"));
		}
		Pasadas.RemoveAt(i);
	}
}

/* ---- mirada ---- */

void ACabezaErnesto::TickMirada(float Dt)
{
	AErnesto* E = Ernesto();
	FijoResta -= Dt;
	// Cinco veces por segundo alcanza: el cliente la suaviza.
	if ((RelojMirada -= Dt) > 0.f) return;
	RelojMirada = 0.2f;

	const APersonajeCasa* Cerca = nullptr;
	float Menor = bGuia ? 1500.f : 500.f;
	for (TActorIterator<APersonajeCasa> It(GetWorld()); It; ++It)
	{
		const float D = Lejania(It->GetActorLocation(), E->GetActorLocation());
		if (D >= Menor || It->EstaEscondido() || (!bGuia && !LineaLibre(*It))) continue;
		Menor = D;
		Cerca = *It;
	}
	// Cada tanto se queda mirando a alguien sin motivo.
	if (Cerca && FijoResta <= 0.f && FMath::FRand() < RelojMirada * 0.012f) Fijar(const_cast<APersonajeCasa*>(Cerca), FMath::FRandRange(3.f, 4.f));

	const FVector Frente = E->OjosErnesto() + E->GetActorForwardVector() * 200.0;
	FVector M = Frente;
	if (bGuia) M = bSenalaGuia ? Actual.Mira : Cerca ? Cerca->Ojos() : Frente;
	else if (Nivel == ENivelErnesto::TeVio || Actual.Clave == FName(TEXT("sospecha"))) M = UltimaVista + FVector(0.0, 0.0, 150.0);
	else if (FijoResta > 0.f && Fijado.IsValid() && LineaLibre(Fijado.Get())) M = Fijado->Ojos();
	else if (Cerca && Menor < 210.f) M = Cerca->Ojos();
	else if (Fase == EFase::Haciendo) M = Actual.Mira;
	else if (const UPathFollowingComponent* Camino = GetPathFollowingComponent(); Camino && Fase == EFase::Yendo && GetMoveStatus() == EPathFollowingStatus::Moving)
	{
		const FVector Meta = Camino->GetCurrentTargetLocation();
		if (Lejania(Meta, E->GetActorLocation()) > 60.f) M = FVector(Meta.X, Meta.Y, E->OjosErnesto().Z - 15.0);
	}
	E->PuntoMira = M;
}

/* ---- la noche: cada cosa a su hora ---- */

void ACabezaErnesto::TickNoche(AEstadoCasa* S, float Dt)
{
	const int32 Noche = S->GetNoche();
	if (Nivel != ENivelErnesto::Calma || bVisita || Noche < 1) return;
	AErnesto* E = Ernesto();

	const ACapturaCasa* C = ACapturaCasa::De(this);
	if (!C || !C->TodosAtados())
	{
		const TConstArrayView<FEventoErnesto> Lista = RutinaErnesto::Eventos();
		for (int32 i = 0; i < Lista.Num(); ++i)
		{
			if (Hechos.Contains(i) || !RutinaErnesto::Toca(Lista[i], Noche, S->Hora())) continue;
			Hechos.Add(i);
			HacerEvento(Lista[i].Que);
			return;
		}
	}

	// Parado del otro lado de tu puerta: desde la tercera noche, a veces la entreabre. No entra.
	if (Noche >= 3 && NocheRendija != Noche && Fase == EFase::Haciendo && Actual.Clave == FName(TEXT("parado")) && FMath::FRand() < Dt * 0.08f && Ocupados().Contains(ECuarto::Pieza))
	{
		APiezaMovil* D = PuertaDe(TEXT("pieza"));
		if (D && !D->EstaAbierta() && D->Abrir(true, E))
		{
			NocheRendija = Noche;
			Despues(15.f, [this] { if (APiezaMovil* Hoja = PuertaDe(TEXT("pieza"))) Hoja->Abrir(false, Ernesto()); });
		}
	}

	// Al fondo del pasillo, quieto: sólo si alguien mira justo ahí. Después corta la luz.
	if (Noche >= 2 && NochePasillo != Noche && !S->HayToque() && !E->bAdentro && FMath::FRand() < Dt * 0.25f)
	{
		for (TActorIterator<APersonajeCasa> It(GetWorld()); It; ++It)
		{
			const float D = Lejania(It->GetActorLocation(), E->GetActorLocation());
			const FVector Hacia = (E->GetActorLocation() - It->GetActorLocation()).GetSafeNormal2D();
			if (D < 360.f || D > 900.f || FVector::DotProduct(It->HaciaDonde().GetSafeNormal2D(), Hacia) < 0.97 || !LineaLibre(*It)) continue;
			NochePasillo = Noche;
			FTareaErnesto T;
			T.Clave = TEXT("quietud");
			T.En = Cuerpo2D();
			T.Mira = It->Ojos();
			T.Segundos = 3.8f;
			if (const FTareaErnesto* Luz = RutinaErnesto::Tarea(TEXT("oscuras"))) { Cola.Reset(); Cola.Add(*Luz); }
			Hacer(T, true);
			break;
		}
	}
}

void ACabezaErnesto::HacerEvento(FName Que)
{
	const FString K = Que.ToString();
	if (K == TEXT("pasos1")) Pasos(-600.f, 700.f, 520.f);
	else if (K == TEXT("pasos2")) Pasos(800.f, -400.f, 500.f);
	else if (K == TEXT("pasos3")) Pasos(-900.f, 200.f, 510.f);
	else if (K == TEXT("baul"))
	{
		for (const TPair<float, float>& G : {TPair<float, float>(0.f, 0.6f), TPair<float, float>(2.6f, 1.f), TPair<float, float>(6.4f, 0.5f)})
		{
			Despues(G.Key, [this, V = G.Value] { Sonar(TEXT("golpe"), FVector(-100.0, 350.0, 80.0), V); });
		}
	}
	else if (K == TEXT("arrastre"))
	{
		// Del garage a la cocina, despacio.
		const AEstadoCasa* S = AEstadoCasa::De(this);
		const int32 N = S->GetNoche() < 2 ? 12 : 16;
		for (int32 i = 0; i < N; ++i)
		{
			const float F = static_cast<float>(i) / N;
			const FVector P(-100.f - 860.f * F, 200.f - 190.f * F, 5.f);
			Despues(i * 1.15f, [this, P, i] { Sonar(TEXT("arrastre"), P, 0.6f); if (i % 3 == 1) Sonar(TEXT("respira"), P + FVector(0.0, 0.0, 140.0), 0.18f); });
		}
	}
	else
	{
		const ACapturaCasa* C = ACapturaCasa::De(this);
		if (K == TEXT("fondo") && C && C->HayAtados()) return;
		HacerPorNombre(Que);
	}
}

void ACabezaErnesto::Pasos(float Y0, float Y1, float X)
{
	const int32 N = FMath::RoundToInt(FMath::Abs(Y1 - Y0) / 62.f);
	for (int32 i = 0; i < N; ++i)
	{
		const FVector P(X, FMath::Lerp(Y0, Y1, static_cast<float>(i) / N), 5.f);
		Despues(i * 0.72f, [this, P] { Sonar(TEXT("paso"), P, 0.55f); });
	}
}
