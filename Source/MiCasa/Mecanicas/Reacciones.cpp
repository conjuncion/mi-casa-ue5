#include "Mecanicas/Reacciones.h"

#include "Casa/LuzCasa.h"
#include "Casa/PiezaMovil.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "Mecanicas/AparatoCasa.h"
#include "Mecanicas/Ataduras.h"
#include "Mecanicas/Dormible.h"
#include "Mecanicas/ReglasPuras.h"
#include "Nucleo/EstadoCasa.h"
#include "Nucleo/PersonajeCasa.h"
#include "Objetos/CatalogoObjetos.h"
#include "Objetos/InventarioCasa.h"
#include "Objetos/ObjetoCasa.h"
#include "Stats/Stats.h"
#include "TimerManager.h"

/** Lo que necesita saber un hecho. En modo pregunta sólo dice si sirve y con qué texto. */
struct FContextoReaccion
{
	UReacciones* R = nullptr;
	APersonajeCasa* Quien = nullptr;
	AObjetoCasa* Mano = nullptr;
	AActor* Con = nullptr;
	USceneComponent* Cuerpo = nullptr;
	AObjetoCasa* Cosa = nullptr;
	AAparatoCasa* Aparato = nullptr;
	APiezaMovil* Pieza = nullptr;
	bool bPregunta = false;
	FString Texto;

	FContextoReaccion(UReacciones* EnR, APersonajeCasa* EnQuien, AObjetoCasa* EnMano, AActor* EnCon)
		: R(EnR), Quien(EnQuien), Mano(EnMano), Con(EnCon), Cosa(Cast<AObjetoCasa>(EnCon)), Aparato(Cast<AAparatoCasa>(EnCon)), Pieza(Cast<APiezaMovil>(EnCon)) {}

	/** Sirve pero todavía no: lo explica y corta. */
	bool Falta(bool b, const TCHAR* Que)
	{
		if (b) Texto = FString::Printf(TEXT("(%s)"), Que);
		return b;
	}
	FVector Punto() const
	{
		if (Pieza) return Pieza->Malla->Bounds.Origin;
		return Con ? Con->GetActorLocation() : Mano ? Mano->GetActorLocation() : FVector::ZeroVector;
	}
	FString NombreCon() const
	{
		if (Cosa) return Cosa->NombreCorto();
		if (Aparato) return Aparato->Nombre.ToString().ToLower();
		return Pieza ? Pieza->Nombre.ToString().ToLower() : FString(TEXT("eso"));
	}
	bool Mira(float Lejos, FHitResult& G) const
	{
		FCollisionQueryParams Q(SCENE_QUERY_STAT(ReaccionMira), false, Quien);
		if (Mano) Q.AddIgnoredActor(Mano);
		const FVector De = Quien->Ojos();
		return Quien->GetWorld()->LineTraceSingleByChannel(G, De, De + Quien->HaciaDonde() * Lejos, ECC_Visibility, Q);
	}
	void Consumir(AObjetoCasa* O) const
	{
		if (Quien) Quien->Inventario->Sacar(O);
		O->Destroy();
	}
	/** Una porción del crisol. */
	void Volcar() const
	{
		Mano->Contenido.Cuanto -= 1.f;
		R->Efecto(EEfectoCasa::Fundir, Punto());
		R->Ruido(Punto(), 0.25f, Quien);
	}
	bool Fundido() const { return Reglas::Fundido(Mano->Contenido.Cuanto, Mano->Temperatura); }
};

namespace
{
	using FHacer = bool (*)(FContextoReaccion&);
	struct FEntradaHecho { EHecho Cual; FHacer Hace; };

	const FName QueAgua(TEXT("Agua")), QueDroga(TEXT("AguaDormilon")), QueMetal(TEXT("Metal")), QueMolde(TEXT("Molde")), QuePila(TEXT("Pila"));
	const TCHAR* const NoFundido = TEXT("el metal tiene que llegar a 327 °C");

	FText MotivoSoldada() { return INVTEXT("está soldada"); }

	const FEntradaHecho TablaDeHechos[] = {

	{EHecho::Perforar, [](FContextoReaccion& C)
	{
		if (!C.Cosa || C.Cosa->Contenido.Cuanto <= 0.03f || C.R->EstaFugando(C.Cosa)) return false;
		if (!C.bPregunta) C.R->Fugar(C.Cosa, TEXT("el agujero"));
		return true;
	}},
	{EHecho::Guardar, [](FContextoReaccion& C)
	{
		if (C.Falta(C.R->Unidos(C.Mano).Num() > 0, TEXT("está unido a otra cosa"))) return true;
		if (C.Aparato)
		{
			if (C.Falta(!C.Aparato->bAbierto, TEXT("abrilo primero")) || C.Falta(C.Aparato->Adentro().Num() >= C.Aparato->Capacidad, TEXT("no entra nada más"))) return true;
			if (C.bPregunta) return true;
			C.Quien->Inventario->Sacar(C.Mano);
			C.Aparato->Meter(C.Mano);
			return true;
		}
		if (!C.Cosa || C.Cosa == C.Mano) return false;
		if (C.Falta(C.Cosa->Adentro().Num() >= C.Cosa->Fila().Capacidad, TEXT("no entra nada más")) || C.bPregunta) return true;
		C.Quien->Inventario->Sacar(C.Mano);
		C.Mano->Guardar(C.Cosa);
		return true;
	}},
	{EHecho::Encintar, [](FContextoReaccion& C)
	{
		AObjetoCasa* Antes = Cast<AObjetoCasa>(C.Mano->Vinculo);
		const bool bVehiculo = C.Con && C.Con->ActorHasTag(TEXT("Vehiculo"));
		if (!IsValid(Antes))
		{
			if (!C.Cosa) return false;
			if (C.bPregunta) return true;
			C.Mano->Vinculo = C.Cosa;
			C.R->Efecto(EEfectoCasa::Cinta, C.Punto());
			return true;
		}
		const bool bCancela = C.Con == Antes || (!C.Cosa && !bVehiculo);
		if (bCancela) C.Texto = TEXT("cancelar la cinta");
		else C.Texto = FString::Printf(TEXT("unir %s con %s"), *Antes->NombreCorto(), bVehiculo ? TEXT("el vehículo") : *C.NombreCon());
		if (C.bPregunta) return true;
		C.Mano->Vinculo = nullptr;
		if (bCancela) return true;
		if (Antes->EstaEnMano()) return true;
		if (bVehiculo)
		{
			Antes->Anclar(C.Con->GetRootComponent());
			Antes->bPegado = true;
		}
		else C.R->Unir(Antes, C.Cosa);
		C.R->Efecto(EEfectoCasa::Cinta, C.Punto());
		C.Mano->Gastar();
		return true;
	}},
	{EHecho::Engomar, [](FContextoReaccion& C)
	{
		if (!C.Cosa || C.bPregunta) return C.Cosa != nullptr;
		C.Cosa->Propiedades.AddTag(CasaTags::Pegajoso);
		C.Mano->Gastar();
		return true;
	}},
	{EHecho::Atar, [](FContextoReaccion& C)
	{
		ASogaCasa* S = C.R->SogaEnManoDe(C.Quien);
		const bool bAtable = C.Cosa || (C.Con && C.Con->ActorHasTag(TEXT("Vehiculo")));
		const bool bGancho = C.Aparato && C.Aparato->Propiedades.HasTag(UsoTags::Gancho);
		if (!S)
		{
			if (!bAtable) return false;
			if (C.bPregunta) return true;
			if (ASogaCasa* Nueva = C.Quien->GetWorld()->SpawnActor<ASogaCasa>()) Nueva->Atar(C.Con, C.Quien);
			C.R->Efecto(EEfectoCasa::Soga, C.Punto());
			return true;
		}
		FHitResult G;
		if (bGancho && !S->bPolea)
		{
			C.Texto = TEXT("pasar la soga por la polea");
			if (!C.bPregunta) S->PasarPorPolea(C.Con->GetActorLocation());
		}
		else if (bAtable && C.Con != S->PuntaA)
		{
			C.Texto = TEXT("atar la otra punta");
			if (!C.bPregunta) { S->Cerrar(C.Con, C.Punto()); C.Mano->Gastar(); }
		}
		else if (!bAtable && C.Mira(230.f, G))
		{
			C.Texto = TEXT("atar la punta acá");
			if (!C.bPregunta) { S->Cerrar(nullptr, G.ImpactPoint); C.Mano->Gastar(); }
		}
		else
		{
			C.Texto = TEXT("soltar la soga");
			if (!C.bPregunta) S->Destroy();
		}
		return true;
	}},
	{EHecho::Desatar, [](FContextoReaccion& C)
	{
		if (!C.Cosa || !C.R->EstaAtado(C.Cosa)) return false;
		if (!C.bPregunta) C.R->Separar(C.Cosa);
		return true;
	}},
	{EHecho::MeterMetal, [](FContextoReaccion& C)
	{
		if (!C.Cosa) return false;
		if (C.Falta(C.Cosa->Contenido.Cuanto >= 4.f, TEXT("el crisol está lleno")) || C.bPregunta) return true;
		C.Cosa->Contenido.Que = QueMetal;
		C.Cosa->Contenido.Cuanto += FMath::Max(1, C.Mano->Fila().Porciones);
		C.R->Efecto(EEfectoCasa::Clic, C.Punto());
		C.Consumir(C.Mano);
		return true;
	}},
	{EHecho::HundirLlave, [](FContextoReaccion& C)
	{
		if (!C.Cosa || C.bPregunta) return C.Cosa != nullptr;
		const bool bEnMano = C.Mano->Es(UsoTags::Masilla);
		AObjetoCasa* Molde = bEnMano ? C.Mano : C.Cosa;
		const AObjetoCasa* Original = bEnMano ? C.Cosa : C.Mano;
		Molde->Copia = Original->LlaveDe();
		Molde->Contenido.Que = QueMolde;
		Molde->Contenido.Cuanto = 1.f;
		C.R->Avisar(TEXT("Molde listo. Volcale metal fundido"));
		return true;
	}},
	{EHecho::VolcarEnMolde, [](FContextoReaccion& C)
	{
		if (!C.Cosa) return false;
		if (C.Falta(!C.Fundido(), NoFundido) || C.Falta(!C.Cosa->Contenido.Hay(QueMolde), TEXT("primero hundí una llave en la masilla")) || C.bPregunta) return true;
		C.Volcar();
		const FName Original = C.Cosa->Copia;
		C.Cosa->Copia = NAME_None;
		C.Cosa->Contenido.Vaciar();
		UReacciones* R = C.R;
		const TWeakObjectPtr<AObjetoCasa> Molde(C.Cosa);
		const FVector Aca = C.Punto();
		R->Avisar(TEXT("Enfriando el molde…"));
		R->Luego(4.2f, [R, Molde, Aca, Original]
		{
			const FVector Donde = (Molde.IsValid() ? Molde->GetActorLocation() : Aca) + FVector(0.f, 0.f, 8.f);
			if (AObjetoCasa* K = AObjetoCasa::Crear(R->GetWorld(), TEXT("CopiaLlave"), Donde)) K->Copia = Original;
			R->Avisar(TEXT("Lista la copia"));
		});
		return true;
	}},
	{EHecho::VolcarEnLata, [](FContextoReaccion& C)
	{
		if (!C.Cosa) return false;
		if (C.Falta(!C.Fundido(), NoFundido) || C.bPregunta) return true;
		C.Volcar();
		C.Cosa->Cambiar(TEXT("Contrapeso"));
		return true;
	}},
	{EHecho::FundirCandado, [](FContextoReaccion& C)
	{
		ATrabaCasa* T = Cast<ATrabaCasa>(C.Con);
		if (!T) return false;
		if (C.Falta(!C.Fundido(), NoFundido) || C.bPregunta) return true;
		C.Volcar();
		T->Quitar(TEXT("El candado se derritió"));
		return true;
	}},
	{EHecho::Soldar, [](FContextoReaccion& C)
	{
		if (!C.Pieza || !C.Fundido() || C.Pieza->EstaTrabada()) return false;
		if (C.Falta(C.Pieza->EstaAbierta(), TEXT("cerrala para poder soldarla")) || C.bPregunta) return true;
		C.Volcar();
		C.R->Soldar(C.Pieza);
		return true;
	}},
	{EHecho::Llenar, [](FContextoReaccion& C)
	{
		if (C.Mano->Contenido.HayAgua() || C.bPregunta) return !C.Mano->Contenido.HayAgua();
		C.Mano->Contenido.Que = QueAgua;
		C.Mano->Contenido.Cuanto = 1.f;
		C.Mano->Temperatura = 20.f;
		C.R->Efecto(EEfectoCasa::Agua, C.Punto());
		return true;
	}},
	{EHecho::Trasvasar, [](FContextoReaccion& C)
	{
		if (!C.Cosa || !C.Mano->Contenido.HayAgua() || C.Cosa->Contenido.HayAgua()) return false;
		if (C.bPregunta) return true;
		C.Cosa->Contenido = C.Mano->Contenido;
		C.Cosa->Temperatura = C.Mano->Temperatura;
		C.Mano->Contenido.Vaciar();
		C.R->Efecto(EEfectoCasa::Vertir, C.Punto());
		return true;
	}},
	{EHecho::Somnifero, [](FContextoReaccion& C)
	{
		if (!C.Cosa) return false;
		if (C.Falta(!C.Cosa->Contenido.HayAgua(), TEXT("necesita agua")) || C.Falta(C.Cosa->Contenido.Hay(QueDroga), TEXT("ya tiene somnífero")) || C.bPregunta) return true;
		C.Cosa->Contenido.Que = QueDroga;
		C.Mano->Gastar();
		return true;
	}},
	{EHecho::ApagarConAgua, [](FContextoReaccion& C)
	{
		const FVector De = C.Quien->Ojos(), D = C.Quien->HaciaDonde();
		if (!C.Mano->Contenido.HayAgua() || !C.R->HayLlama(De + D * 130.f, 110.f)) return false;
		if (C.bPregunta) return true;
		C.Mano->Contenido.Vaciar();
		C.R->Efecto(EEfectoCasa::Agua, De + D * 60.f, D);
		C.R->Apagar(De, D, 260.f, 0.6f);
		return true;
	}},
	{EHecho::Beber, [](FContextoReaccion& C)
	{
		if (!C.Mano->Contenido.HayAgua()) return false;
		if (!C.bPregunta) C.R->Beber(C.Mano, C.Quien);
		return true;
	}},
	{EHecho::Mojar, [](FContextoReaccion& C)
	{
		FGameplayTagContainer* P = C.Cosa ? &C.Cosa->Propiedades : C.Aparato ? &C.Aparato->Propiedades : nullptr;
		if (!P || !C.Mano->Contenido.HayAgua()) return false;
		if (C.bPregunta) return true;
		P->AddTag(CasaTags::Mojado);
		P->RemoveTag(UsoTags::Encendido);
		C.Mano->Contenido.Vaciar();
		C.R->Efecto(EEfectoCasa::Agua, C.Punto());
		return true;
	}},
	{EHecho::Congelar, [](FContextoReaccion& C)
	{
		if (!C.Aparato) return false;
		FGameplayTagContainer& P = C.Aparato->Propiedades;
		if (C.Falta(P.HasTag(UsoTags::Congelando), TEXT("esperá que tome frío")) || C.Falta(!P.HasTag(CasaTags::Mojado), TEXT("primero mojalo")) || C.bPregunta) return true;
		P.AddTag(UsoTags::Congelando);
		C.Mano->Gastar();
		UReacciones* R = C.R;
		R->Efecto(EEfectoCasa::Escarcha, C.Punto());
		R->Avisar(TEXT("La escarcha avanza sola. Hay que esperar"));
		const TWeakObjectPtr<AAparatoCasa> A(C.Aparato);
		R->Luego(13.f, [R, A]
		{
			if (!A.IsValid()) return;
			A->Propiedades.RemoveTag(UsoTags::Congelando);
			A->Propiedades.RemoveTag(CasaTags::Mojado);
			A->Propiedades.AddTag(CasaTags::Congelado);
			R->Avisar(TEXT("Cruje solo. Un golpe seco y cede"));
		});
		return true;
	}},
	{EHecho::Quebrar, [](FContextoReaccion& C)
	{
		ATrabaCasa* T = Cast<ATrabaCasa>(C.Con);
		if (!T || C.bPregunta) return T != nullptr;
		UReacciones* R = C.R;
		const FVector Aca = C.Punto();
		R->Efecto(EEfectoCasa::Quebrar, Aca);
		T->Quitar(TEXT("Se quebró como vidrio"));
		// Un silencio, y recién después alguien reacciona.
		R->Luego(3.4f, [R, Aca] { R->Ruido(Aca, 0.9f); });
		return true;
	}},
	{EHecho::SacarTabla, [](FContextoReaccion& C)
	{
		ATrabaCasa* T = Cast<ATrabaCasa>(C.Con);
		if (!T || C.bPregunta) return T != nullptr;
		C.R->Efecto(EEfectoCasa::Tabla, C.Punto());
		C.R->Ruido(C.Punto(), 0.6f, C.Quien);
		T->Quitar(TEXT("Una tabla afuera"));
		return true;
	}},
	{EHecho::AbrirCandado, [](FContextoReaccion& C)
	{
		ATrabaCasa* T = Cast<ATrabaCasa>(C.Con);
		if (!T) return false;
		if (C.Falta(C.Mano->LlaveDe() != T->Llave, TEXT("esa llave no es")) || C.bPregunta) return true;
		C.R->Efecto(EEfectoCasa::Candado, C.Punto());
		T->Quitar(TEXT("Candado abierto"));
		C.Consumir(C.Mano);
		return true;
	}},
	{EHecho::Enchufar, [](FContextoReaccion& C)
	{
		const bool bConduce = C.Mano->Es(CasaTags::Metal) || C.Mano->Es(CasaTags::Conductor) || C.Mano->Contenido.HayAgua();
		if (!C.Aparato || !bConduce) return false;
		if (C.Falta(!C.Aparato->HayCorriente(), TEXT("no hay corriente")) || C.bPregunta) return true;
		if (C.R->Corto(C.Aparato->Circuito, C.Punto()) && !C.Mano->Es(UsoTags::Pinza)) C.Quien->Lastimar(0.18f, TEXT("patada"));
		return true;
	}},
	{EHecho::ArreglarBoca, [](FContextoReaccion& C)
	{
		ABocaLuz* B = Cast<ABocaLuz>(C.Con);
		if (!B || B->Paso >= 3) return false;
		static const TCHAR* Ahora[] = {TEXT("pelar los cables"), TEXT("empalmar"), TEXT("poner la lámpara")};
		static const TCHAR* Despues[] = {TEXT("ahora hay que pelar los cables"), TEXT("ahora hay que empalmar con cable o cinta"), TEXT("ahora hay que poner una lámpara")};
		const AObjetoCasa* M = C.Mano;
		const bool bSirve = B->Paso == 0 ? M->Es(UsoTags::Filo) : B->Paso == 1 ? M->Es(UsoTags::Cable) || M->Es(UsoTags::Cinta) : M->Es(UsoTags::Lampara);
		if (C.Falta(!bSirve, Despues[B->Paso])) return true;
		const bool bViva = B->HayCorriente();
		C.Texto = FString(Ahora[B->Paso]) + (bViva ? TEXT(" (¡hay corriente!)") : TEXT(""));
		if (C.bPregunta) return true;
		if (bViva)
		{
			C.R->Corto(B->Circuito, C.Punto());
			C.Quien->Lastimar(0.22f, TEXT("patada"));
			return true;
		}
		// A oscuras sale una de cada dos, salvo que alguien ilumine.
		bool bLuz = false;
		for (TActorIterator<APersonajeCasa> It(B->GetWorld()); It; ++It) bLuz |= It->LinternaPrendida() && FVector::Dist(It->GetActorLocation(), C.Punto()) < 500.f;
		const AEstadoCasa* S = AEstadoCasa::De(B);
		if (S && S->EsNoche() && !bLuz && FMath::RandBool())
		{
			C.R->Avisar(TEXT("A oscuras no le acertás. Haría falta que alguien ilumine"));
			return true;
		}
		C.R->Efecto(EEfectoCasa::Clic, C.Punto());
		B->PonerPaso(B->Paso + 1);
		if (B->Paso >= 3)
		{
			C.Consumir(C.Mano);
			C.R->Avisar(TEXT("Listo. Subí la térmica"));
		}
		else C.Mano->Gastar();
		return true;
	}},
	{EHecho::PonerPilas, [](FContextoReaccion& C)
	{
		const float Carga = C.Mano->Contenido.Cuanto;
		AObjetoCasa* Cual = C.Cosa && C.Cosa->Es(UsoTags::APilas) ? C.Cosa : nullptr;
		for (int32 i = 0; !Cual && i < UInventarioCasa::Lugares; ++i)
		{
			AObjetoCasa* O = C.Quien->Inventario->EnLugar(i);
			if (O && O->Es(UsoTags::APilas) && O->Contenido.Cuanto < Carga - 0.05f) Cual = O;
		}
		if (Cual)
		{
			C.Texto = TEXT("ponerle pilas a ") + Cual->NombreCorto();
			if (C.bPregunta) return true;
			const float Vieja = Cual->Contenido.Cuanto;
			Cual->Contenido.Que = QuePila;
			Cual->Contenido.Cuanto = Carga;
			if (Vieja > 0.02f) C.Mano->Contenido.Cuanto = Vieja;
			else C.Consumir(C.Mano);
		}
		else
		{
			// La carga de la linterna vive en el que la lleva.
			if (!C.Quien->Inventario->Tiene(TEXT("Linterna")) || C.Quien->Pilas >= Carga - 0.05f) return false;
			C.Texto = TEXT("ponerle pilas a la linterna");
			if (C.bPregunta) return true;
			C.Quien->Pilas = Carga;
			C.Consumir(C.Mano);
		}
		C.R->Efecto(EEfectoCasa::Clic, C.Quien->GetActorLocation());
		return true;
	}},
	{EHecho::Rociar, [](FContextoReaccion& C)
	{
		AObjetoCasa* O = C.Mano;
		if (C.R->EstaFugando(O)) return false;
		if (C.Falta(O->Contenido.Cuanto <= 0.f, TEXT("está vacío")) || C.bPregunta) return true;
		O->Contenido.Cuanto = FMath::Max(0.f, O->Contenido.Cuanto - O->Fila().Gasto);
		const FVector D = C.Quien->HaciaDonde(), De = C.Quien->Ojos() + D * 45.f - FVector(0.f, 0.f, 10.f);
		const bool bFuego = O->Es(CasaTags::Inflamable) && C.R->HayLlama(De + D * 30.f, 75.f);
		const bool bApaga = O->Es(UsoTags::Apaga);
		C.R->Efecto(bFuego ? EEfectoCasa::Lanzallamas : bApaga ? EEfectoCasa::Polvo : EEfectoCasa::Rociar, De, D);
		C.R->Ruido(De, bFuego ? 0.4f : 0.18f, C.Quien);
		if (bApaga) C.R->Apagar(C.Quien->Ojos(), D, 350.f, 0.75f);
		FHitResult G;
		if (!C.Mira(265.f, G)) return true;
		if (bFuego) C.R->Prender(G.ImpactPoint);
		else if (O->Es(UsoTags::Pinta)) C.R->Efecto(EEfectoCasa::Pintura, G.ImpactPoint, G.ImpactNormal);
		return true;
	}},
	{EHecho::Grabar, [](FContextoReaccion& C)
	{
		AObjetoCasa* G = C.Cosa && C.Cosa->Es(UsoTags::Grabadora) ? C.Cosa : C.Mano;
		if (!G) return false;
		if (C.Falta(G->Contenido.Cuanto <= 0.f, TEXT("sin pilas"))) return true;
		const bool bGraba = G->Es(UsoTags::Encendido), bHay = G->Es(UsoTags::Grabado);
		if (bGraba) C.Texto = TEXT("parar la grabación");
		else if (bHay) C.Texto = TEXT("escuchar la cinta");
		if (C.bPregunta) return true;
		C.R->Efecto(EEfectoCasa::Clic, G->GetActorLocation());
		if (bGraba)
		{
			G->Propiedades.RemoveTag(UsoTags::Encendido);
			if (G->CintaGrabada.Num() > 0) G->Propiedades.AddTag(UsoTags::Grabado);
			return true;
		}
		if (!bHay)
		{
			G->CintaGrabada.Reset();
			G->Espera = 0.f;
			G->Propiedades.AddTag(UsoTags::Encendido);
			C.R->Avisar(TEXT("Grabando. Dejala donde creas que va a pasar"));
			return true;
		}
		G->Propiedades.RemoveTag(UsoTags::Grabado);
		UReacciones* R = C.R;
		const TWeakObjectPtr<AObjetoCasa> Caja(G);
		const int32 Desde = FMath::Max(0, G->CintaGrabada.Num() - 6);
		for (int32 i = Desde; i < G->CintaGrabada.Num(); ++i)
		{
			const FString Linea = G->CintaGrabada[i];
			const bool bArrastre = Linea.Contains(TEXT("roza"));
			R->Luego(0.05f + (i - Desde) * 3.8f, [R, Caja, Linea, bArrastre]
			{
				R->Avisar(TEXT("Cinta · ") + Linea, 3.4f);
				if (Caja.IsValid()) R->Efecto(bArrastre ? EEfectoCasa::Cinta_Arrastre : EEfectoCasa::Cinta_Pasos, Caja->GetActorLocation());
			});
			AEstadoCasa* S = bArrastre ? AEstadoCasa::De(R) : nullptr;
			if (S) S->AnotarPrueba(TEXT("cinta"), TEXT("La cinta grabó un arrastre y una respiración que no es la mía."));
		}
		G->CintaGrabada.Reset();
		return true;
	}},
	{EHecho::Comer, [](FContextoReaccion& C)
	{
		if (C.bPregunta) return true;
		C.Quien->Curar(0.12f, 0.1f);
		C.R->Efecto(EEfectoCasa::Tragar, C.Quien->GetActorLocation());
		C.Consumir(C.Mano);
		return true;
	}},
	{EHecho::PrenderVela, [](FContextoReaccion& C)
	{
		const bool bEsta = C.Mano->Es(UsoTags::Encendido);
		if (C.Falta(C.Mano->Es(CasaTags::Mojado), TEXT("está mojada"))) return true;
		if (bEsta) C.Texto = TEXT("apagar la vela");
		if (C.bPregunta) return true;
		if (bEsta) C.Mano->Propiedades.RemoveTag(UsoTags::Encendido);
		else C.Mano->Propiedades.AddTag(UsoTags::Encendido);
		return true;
	}},
	{EHecho::DarFuego, [](FContextoReaccion& C)
	{
		if (!C.Cosa || C.Cosa->Es(CasaTags::Presion)) return false;
		if (C.Falta(C.Cosa->Es(CasaTags::Mojado), TEXT("está mojado")) || C.bPregunta) return true;
		if (C.Cosa->Es(UsoTags::Cera)) C.Cosa->Propiedades.AddTag(UsoTags::Encendido);
		else C.R->Prender(C.Punto(), 1.f, FMath::Max(9.f, C.Cosa->Fila().Quema), C.Cosa);
		return true;
	}},
	{EHecho::Apoyar, [](FContextoReaccion& C)
	{
		if (!C.Aparato || C.bPregunta) return C.Aparato != nullptr;
		C.Quien->Inventario->Sacar(C.Mano);
		C.Mano->SetActorRotation(C.Aparato->GetActorRotation(), ETeleportType::TeleportPhysics);
		C.Mano->Liberar(C.Aparato->GetActorLocation() + FVector(0.f, 0.f, C.Aparato->Tamano.Z * 0.5f + C.Mano->Malla->Bounds.BoxExtent.Z + 0.5f), FVector::ZeroVector);
		C.R->ActualizarUnidos(C.Mano);
		return true;
	}},
	{EHecho::LavarCara, [](FContextoReaccion& C)
	{
		if (!C.Aparato || !C.Aparato->bPrendido) return false;
		if (C.bPregunta) return true;
		C.Quien->Curar(0.f, 0.35f);
		C.R->Efecto(EEfectoCasa::Agua, C.Quien->Ojos());
		return true;
	}},
	{EHecho::YerbaNueva, [](FContextoReaccion& C)
	{
		AMateCasa* M = Cast<AMateCasa>(C.Con);
		if (M && !C.bPregunta) M->YerbaNueva();
		return M != nullptr;
	}},

	/* ---- golpes y exposición: nadie lo pide, pasa ---- */
	{EHecho::Pegar, [](FContextoReaccion& C)
	{
		if (!C.Cuerpo || Cast<APawn>(C.Con)) return false;
		C.Mano->Propiedades.RemoveTag(CasaTags::Pegajoso);
		if (C.Cosa) C.R->Unir(C.Mano, C.Cosa);
		else
		{
			C.Mano->Anclar(C.Cuerpo);
			C.Mano->bPegado = true;
		}
		return true;
	}},
	{EHecho::SalirDelMicroondas, [](FContextoReaccion& C)
	{
		if (!C.Aparato) return false;
		bool bMetal = false;
		for (const AObjetoCasa* O : C.Aparato->Adentro()) bMetal |= O != C.Mano && O->Es(CasaTags::Metal);
		const FVector Ad = C.Aparato->GetActorForwardVector();
		C.Aparato->Averiar(8.f);
		C.Aparato->Abrir(true);
		const FVector Sale = C.Aparato->GetActorLocation() + Ad * (C.Aparato->Frente + 25.f);
		C.Mano->Liberar(Sale, Ad * 400.f + FVector(0.f, 0.f, 150.f));
		if (bMetal && C.Mano->Es(CasaTags::Inflamable))
		{
			C.Mano->Contenido.Vaciar();
			C.R->Explotar(Sale, 1.f, C.Mano);
		}
		else C.R->Fugar(C.Mano, TEXT("el calor del microondas"), 1.4f);
		return true;
	}},
	{EHecho::HacerCorto, [](FContextoReaccion& C)
	{
		if (!C.Aparato) return false;
		const FVector Aca = C.Punto();
		C.Aparato->Averiar(14.f);
		C.R->Corto(C.Aparato->Circuito, Aca);
		return true;
	}},
	{EHecho::Secar, [](FContextoReaccion& C)
	{
		C.Mano->Propiedades.RemoveTag(CasaTags::Mojado);
		C.R->Efecto(EEfectoCasa::Vapor, C.Mano->GetActorLocation());
		return true;
	}},
	{EHecho::Ablandar, [](FContextoReaccion& C)
	{
		C.Mano->Cambiar(TEXT("Masilla"));
		C.R->Avisar(TEXT("La vela se hizo cera blanda: sirve como masilla"));
		return true;
	}},
	{EHecho::RendirMas, [](FContextoReaccion& C)
	{
		if (C.Mano->Usos > C.Mano->Fila().Usos) return false;
		C.Mano->Usos += 2;
		return true;
	}},
	{EHecho::ExplotarEnHorno, [](FContextoReaccion& C)
	{
		if (!C.Aparato || C.Mano->Contenido.Cuanto <= 0.f) return false;
		C.Mano->Contenido.Vaciar();
		C.Aparato->Prender(false);
		C.Aparato->Abrir(true);
		const FVector Sale = C.Aparato->GetActorLocation() + C.Aparato->GetActorForwardVector() * (C.Aparato->Frente + 15.f);
		C.R->Explotar(Sale, 1.2f, C.Mano);
		C.R->Prender(Sale, 1.2f);
		return true;
	}},
	{EHecho::Derretir, [](FContextoReaccion& C)
	{
		const int32 Porciones = FMath::Max(1, C.Mano->Fila().Porciones);
		const TArray<AObjetoCasa*> Junto = C.Aparato ? C.Aparato->Adentro() : TArray<AObjetoCasa*>();
		for (AObjetoCasa* O : Junto)
		{
			if (!O->Es(UsoTags::Crisol) || O->Contenido.Cuanto >= 4.f) continue;
			O->Contenido.Que = QueMetal;
			O->Contenido.Cuanto += Porciones;
			O->Temperatura = FMath::Max(O->Temperatura, 420.f);
			C.Mano->Destroy();
			return true;
		}
		if (C.Mano->Tipo == TEXT("MetalDerretido")) return false;
		C.Mano->Cambiar(TEXT("MetalDerretido"));
		return true;
	}},
	{EHecho::Recalentar, [](FContextoReaccion& C)
	{
		if (C.Mano->Contenido.Cuanto <= 0.03f || C.R->EstaFugando(C.Mano)) return false;
		if (C.Mano->Es(CasaTags::Inflamable) && FMath::FRand() < 0.4f)
		{
			C.Mano->Contenido.Vaciar();
			C.R->Explotar(C.Mano->GetActorLocation(), 0.75f, C.Mano);
		}
		else C.R->Fugar(C.Mano, TEXT("el calor"), 1.25f);
		return true;
	}},
	{EHecho::Incendiar, [](FContextoReaccion& C)
	{
		if (C.Mano->Es(CasaTags::Mojado) || C.Mano->Es(CasaTags::Presion) || C.Mano->Fila().Quema <= 0.f) return false;
		C.R->Prender(C.Mano->GetActorLocation(), 1.f, C.Mano->Fila().Quema, C.Mano);
		return true;
	}},
	};

	FHacer HacerDe(EHecho Cual)
	{
		for (const FEntradaHecho& E : TablaDeHechos)
		{
			if (E.Cual == Cual) return E.Hace;
		}
		return nullptr;
	}
}

/* ---- motor de reglas ---- */

UReacciones* UReacciones::De(const UObject* Contexto)
{
	const UWorld* W = Contexto ? Contexto->GetWorld() : nullptr;
	return W ? W->GetSubsystem<UReacciones>() : nullptr;
}

bool UReacciones::DoesSupportWorldType(const EWorldType::Type Clase) const { return Clase == EWorldType::Game || Clase == EWorldType::PIE; }

TStatId UReacciones::GetStatId() const { RETURN_QUICK_DECLARE_CYCLE_STAT(UReacciones, STATGROUP_Tickables); }

void UReacciones::CargarReglas()
{
	if (const UDataTable* T = GetDefault<UAjustesMecanicas>()->TablaReglas.LoadSynchronous())
	{
		TArray<FReglaReaccion*> Filas;
		T->GetAllRows<FReglaReaccion>(TEXT("Reacciones"), Filas);
		for (const FReglaReaccion* F : Filas) Lista.Add(*F);
	}
	Lista.Append(ReglasDeFabrica());
}

void UReacciones::OnWorldBeginPlay(UWorld& Mundo)
{
	Super::OnWorldBeginPlay(Mundo);
	if (Lista.Num() == 0) CargarReglas();
	if (Mundo.GetNetMode() == NM_Client) return;
	for (TActorIterator<AEfectosCasa> It(&Mundo); It; ++It) Efectos = *It;
	if (!Efectos)
	{
		UClass* Clase = GetDefault<UAjustesMecanicas>()->ClaseEfectos.LoadSynchronous();
		if (!Clase || !Clase->IsChildOf<AEfectosCasa>()) Clase = AEfectosCasa::StaticClass();
		Efectos = Mundo.SpawnActor<AEfectosCasa>(Clase);
	}
}

FGameplayTagContainer UReacciones::PropiedadesDe(const AActor* A)
{
	FGameplayTagContainer P;
	if (const AObjetoCasa* O = Cast<AObjetoCasa>(A)) P = O->Propiedades;
	else if (const AAparatoCasa* Ap = Cast<AAparatoCasa>(A))
	{
		P = Ap->Propiedades;
		if (Ap->Ambiente.IsValid()) P.AddTag(Ap->Ambiente);
	}
	else if (const APiezaMovil* Pieza = Cast<APiezaMovil>(A))
	{
		// Puertas de verdad: los cajones y las alacenas no se sueldan.
		if (Pieza->Malla->Bounds.BoxExtent.Z > 75.f) P.AddTag(UsoTags::Puerta);
	}
	if (A && A->ActorHasTag(TEXT("Vehiculo"))) P.AddTag(UsoTags::Vehiculo);
	return P;
}

const FReglaReaccion* UReacciones::Buscar(FContextoReaccion& C, EModoRegla Modo, const FGameplayTagContainer& Miro, float Medida)
{
	if (Lista.Num() == 0) CargarReglas();
	const FGameplayTagContainer Llevo = C.Mano ? C.Mano->Propiedades : FGameplayTagContainer();
	for (const FReglaReaccion& Regla : Lista)
	{
		if (Regla.Modo != Modo) continue;
		if (Regla.Llevo.IsEmpty() ? C.Mano != nullptr : !Llevo.HasAny(Regla.Llevo)) continue;
		if ((!Regla.Miro.IsEmpty() && !Miro.HasAny(Regla.Miro)) || Llevo.HasAny(Regla.LlevoSin) || Miro.HasAny(Regla.MiroSin)) continue;
		if (Medida < Regla.Umbral)
		{
			// Todavía está juntando segundos: no deja pasar a la siguiente.
			if (Modo == EModoRegla::Exponer) return nullptr;
			continue;
		}
		C.Texto.Reset();
		const FHacer Hace = HacerDe(Regla.Hecho);
		if (Hace && Hace(C)) return &Regla;
	}
	return nullptr;
}

bool UReacciones::Combinar(APersonajeCasa* Quien, AObjetoCasa* Mano, AActor* Con)
{
	if (!Quien || !Quien->HasAuthority()) return false;
	FContextoReaccion C(this, Quien, Mano, Con);
	return Buscar(C, EModoRegla::Combinar, PropiedadesDe(Con), 0.f) != nullptr;
}

FText UReacciones::TextoCombinar(APersonajeCasa* Quien, AObjetoCasa* Mano, AActor* Con)
{
	if (!Quien) return FText::GetEmpty();
	FContextoReaccion C(this, Quien, Mano, Con);
	C.bPregunta = true;
	const FReglaReaccion* Regla = Buscar(C, EModoRegla::Combinar, PropiedadesDe(Con), 0.f);
	if (!Regla) return FText::GetEmpty();
	if (!C.Texto.IsEmpty()) return FText::FromString(C.Texto);
	return FText::Format(Regla->Texto, FText::FromString(C.NombreCon()), FText::FromString(Mano ? Mano->NombreCorto() : FString()));
}

void UReacciones::Tocar(AObjetoCasa* O, AActor* Otro, USceneComponent* Cuerpo, float Impulso)
{
	if (!IsValid(O) || !O->HasAuthority()) return;
	FContextoReaccion C(this, nullptr, O, Otro);
	C.Cuerpo = Cuerpo;
	Buscar(C, EModoRegla::Tocar, PropiedadesDe(Otro), Impulso);
}

void UReacciones::Exponer(AObjetoCasa* O, const FGameplayTag& Ambiente, AActor* Donde, float Dt)
{
	if (!IsValid(O)) return;
	if (O->Ambiente != Ambiente)
	{
		O->Ambiente = Ambiente;
		O->Expuesto = 0.f;
	}
	O->Expuesto += Dt;
	O->UltimaExposicion = GetWorld()->GetTimeSeconds();
	FContextoReaccion C(this, nullptr, O, Donde);
	if (Buscar(C, EModoRegla::Exponer, FGameplayTagContainer(Ambiente), O->Expuesto) && IsValid(O)) O->Expuesto = 0.f;
}

/* ---- verbos ---- */

void UReacciones::Efecto(EEfectoCasa Cual, const FVector& Lugar, const FVector& Dir, float Escala)
{
	if (Efectos) Efectos->Tocar(Cual, Lugar, Dir, Escala);
}

void UReacciones::Avisar(const FString& Que, float Segundos) const
{
	if (AEstadoCasa* S = AEstadoCasa::De(this)) S->Decir(FString(), Que, Segundos);
}

void UReacciones::Ruido(const FVector& Lugar, float Fuerza, AActor* Causa) const
{
	if (AEstadoCasa* S = AEstadoCasa::De(this)) S->Ruido(Lugar, Fuerza, Causa);
}

void UReacciones::Luego(float Segundos, TFunction<void()> Que)
{
	FTimerHandle H;
	GetWorld()->GetTimerManager().SetTimer(H, FTimerDelegate::CreateWeakLambda(this, [Hace = MoveTemp(Que)] { Hace(); }), FMath::Max(Segundos, 0.01f), false);
}

AFuegoCasa* UReacciones::Prender(const FVector& Lugar, float Medida, float Vida, AObjetoCasa* Quemando)
{
	int32 Van = 0;
	for (TActorIterator<AFuegoCasa> It(GetWorld()); It; ++It)
	{
		if (!IsValid(*It)) continue;
		if (++Van > 14 || FVector::DistSquared(It->GetActorLocation(), Lugar) < FMath::Square(22.f) || (Quemando && It->Quemando == Quemando)) return nullptr;
	}
	UClass* Clase = GetDefault<UAjustesMecanicas>()->ClaseFuego.LoadSynchronous();
	if (!Clase || !Clase->IsChildOf<AFuegoCasa>()) Clase = AFuegoCasa::StaticClass();
	const FTransform T(Lugar);
	AFuegoCasa* F = GetWorld()->SpawnActorDeferred<AFuegoCasa>(Clase, T, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!F) return nullptr;
	F->Medida = Medida;
	F->Resta = Vida;
	F->Quemando = Quemando;
	F->FinishSpawning(T);
	Ruido(Lugar, 0.3f);
	return F;
}

void UReacciones::Apagar(const FVector& Desde, const FVector& Dir, float Largo, float Coseno)
{
	for (TActorIterator<AFuegoCasa> It(GetWorld()); It; ++It)
	{
		const FVector D = It->GetActorLocation() - Desde;
		if (D.Size() > Largo || FVector::DotProduct(D.GetSafeNormal(), Dir) < Coseno) continue;
		// Lo que se apaga a tiempo se salva.
		It->Resta = FMath::Min(It->Resta, 0.4f);
		It->Quemando.Reset();
	}
	for (TActorIterator<AObjetoCasa> It(GetWorld()); It; ++It)
	{
		const FVector D = It->GetActorLocation() - Desde;
		if (It->Es(UsoTags::Cera) && It->Es(UsoTags::Encendido) && D.Size() < Largo && FVector::DotProduct(D.GetSafeNormal(), Dir) > Coseno) It->Propiedades.RemoveTag(UsoTags::Encendido);
	}
}

bool UReacciones::HayLlama(const FVector& Lugar, float Cerca) const
{
	for (TActorIterator<AFuegoCasa> It(GetWorld()); It; ++It)
	{
		if (FVector::Dist(It->GetActorLocation(), Lugar) < Cerca + 10.f * It->Medida) return true;
	}
	for (TActorIterator<AHornalla> It(GetWorld()); It; ++It)
	{
		if (It->bPrendido && FVector::Dist(It->GetActorLocation(), Lugar) < Cerca) return true;
	}
	for (TActorIterator<AObjetoCasa> It(GetWorld()); It; ++It)
	{
		if (It->Es(UsoTags::Cera) && It->Es(UsoTags::Encendido) && It->GetEstado() != EEstadoObjeto::Guardado && FVector::Dist(It->GetActorLocation(), Lugar) < Cerca + 10.f) return true;
	}
	return false;
}

void UReacciones::Explotar(const FVector& Lugar, float K, AActor* Causa)
{
	Efecto(EEfectoCasa::Explosion, Lugar, FVector::UpVector, K);
	Ruido(Lugar, 1.f, Causa);
	auto Tapa = [this, &Lugar, Causa](const AActor* A, const FVector& P)
	{
		FCollisionQueryParams Q(SCENE_QUERY_STAT(OndaCasa), false, A);
		if (Causa) Q.AddIgnoredActor(Causa);
		return GetWorld()->LineTraceTestByChannel(Lugar + FVector(0.f, 0.f, 15.f), P, ECC_WorldStatic, Q);
	};
	for (TActorIterator<APersonajeCasa> It(GetWorld()); It; ++It)
	{
		const float D = FVector::Dist2D(It->GetActorLocation(), Lugar);
		if (D < 260.f * K && !Tapa(*It, It->Ojos())) It->Lastimar(0.48f * K * (1.f - D / (270.f * K)), TEXT("explosión"));
	}
	for (TActorIterator<AObjetoCasa> It(GetWorld()); It; ++It)
	{
		const FVector D = It->GetActorLocation() - Lugar;
		if (*It == Causa || It->GetEstado() != EEstadoObjeto::Suelto || D.Size() > 300.f * K) continue;
		const FVector V = D.GetSafeNormal() * 700.f * K * (1.f - D.Size() / (320.f * K)) / FMath::Sqrt(FMath::Max(It->Fila().Masa, 0.3f)) + FVector(0.f, 0.f, 240.f);
		It->Malla->SetPhysicsLinearVelocity(V, true);
	}
}

bool UReacciones::EstaFugando(const AObjetoCasa* O) const
{
	return Fugas.ContainsByPredicate([O](const FFuga& F) { return F.Que.Get() == O; });
}

void UReacciones::Fugar(AObjetoCasa* O, const FString& Causa, float Fuerza)
{
	if (!O || O->Contenido.Cuanto <= 0.03f || EstaFugando(O)) return;
	FFuga& F = Fugas.AddDefaulted_GetRef();
	F.Que = O;
	F.Rumbo = O->GetVelocity().SizeSquared2D() > 2500.f ? FMath::RadiansToDegrees(FMath::Atan2(O->GetVelocity().Y, O->GetVelocity().X)) : FMath::FRandRange(0.f, 360.f);
	F.Giro = FMath::FRandRange(-200.f, 200.f);
	F.Fuerza = Fuerza;
	F.Escapa = 0.26f;
	Efecto(EEfectoCasa::Fuga, O->GetActorLocation());
	Ruido(O->GetActorLocation(), 0.7f, O);
	Avisar(FString::Printf(TEXT("%s perdió por %s. ¡Sale disparado!"), *O->NombreVisible().ToString(), *Causa), 2.5f);
}

bool UReacciones::MoverFuga(FFuga& F, float Dt)
{
	AObjetoCasa* O = F.Que.Get();
	if (!IsValid(O)) return false;
	O->Contenido.Cuanto -= Dt * 0.17f * F.Fuerza;
	if (O->Contenido.Cuanto <= 0.f)
	{
		O->Contenido.Cuanto = 0.f;
		return false;
	}
	if (O->EstaEnMano())
	{
		// En la mano se escapa; en un bolso espera a que lo saquen.
		if ((F.Escapa -= Dt) > 0.f) return true;
		for (TActorIterator<APersonajeCasa> It(GetWorld()); It; ++It)
		{
			if (!It->Inventario->Sacar(O)) continue;
			F.Rumbo = It->HaciaDonde().Rotation().Yaw;
			O->Liberar(It->Ojos() + It->HaciaDonde() * 40.f, It->HaciaDonde() * 300.f);
			ActualizarUnidos(O);
		}
		return true;
	}

	const float M = MasaTotal(O), Ahora = GetWorld()->GetTimeSeconds();
	const bool bAriete = M >= 3.f;
	UPrimitiveComponent* Empuja = O->Malla;
	if (O->GetEstado() == EEstadoObjeto::Fijo)
	{
		O->Desanclar();
		const AActor* Sosten = O->GetAttachParentActor();
		Empuja = Sosten ? Cast<UPrimitiveComponent>(Sosten->GetRootComponent()) : O->Malla.Get();
	}
	const bool bMontado = Empuja != O->Malla.Get();
	F.Rumbo += F.Giro * Dt * (bAriete || bMontado ? 0.05f : 1.f);
	if (FMath::FRand() < Dt * 2.f) F.Giro = FMath::FRandRange(-260.f, 260.f);
	const FVector D = bMontado ? O->GetAttachParentActor()->GetActorForwardVector() : FRotator(0.f, F.Rumbo, 0.f).Vector();
	const float Acel = 2400.f * F.Fuerza / (0.35f + 0.42f * M);
	const FVector Aca = O->GetActorLocation();
	if (Empuja && Empuja->IsSimulatingPhysics())
	{
		FVector V = Empuja->GetPhysicsLinearVelocity();
		const float Venia = V.Size2D();
		if (bMontado) Empuja->AddForce(D * Acel * 2.6f, NAME_None, true);
		else
		{
			if (F.Antes > 300.f && Venia < F.Antes * 0.45f)
			{
				// Chocó: rebota para otro lado. Con tres kilos pegados revienta la puerta.
				F.Rumbo += 180.f + FMath::FRandRange(-60.f, 60.f);
				Efecto(EEfectoCasa::Golpe, Aca);
				Ruido(Aca, 0.8f, O);
				for (TActorIterator<APiezaMovil> It(GetWorld()); bAriete && It; ++It)
				{
					if (!It->EstaAbierta() && It->Malla->Bounds.BoxExtent.Z > 75.f && It->Malla->Bounds.GetBox().ComputeSquaredDistanceToPoint(Aca) < FMath::Square(55.f)) Derribar(*It);
				}
			}
			FVector Plano = FVector(V.X, V.Y, 0.f) + D * Acel * Dt;
			Plano = Plano.GetClampedToMaxSize(bAriete ? 650.f : 900.f);
			V = FVector(Plano.X, Plano.Y, V.Z + (M < 2.f && Aca.Z < 120.f ? Dt * (800.f + 700.f * FMath::Sin(Ahora * 6.f)) : 0.f));
			Empuja->SetPhysicsLinearVelocity(V);
			if (M < 2.f) O->SetActorRotation(FRotationMatrix::MakeFromZ(-D).Rotator(), ETeleportType::TeleportPhysics);
			F.Antes = Plano.Size();
		}
	}

	// El chorro sale para atrás: prende, apaga, silba.
	const FVector Boca = Aca - D * 9.f;
	if (!F.bPrendida && O->Es(CasaTags::Inflamable) && HayLlama(Boca, 42.f)) F.bPrendida = true;
	if (O->Es(UsoTags::Apaga)) Apagar(Boca, -D, 160.f, -1.f);
	if (F.bPrendida && (F.Chorro += Dt) > 0.12f)
	{
		F.Chorro = 0.f;
		FHitResult G;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(ChorroCasa), false, O);
		if (GetWorld()->LineTraceSingleByChannel(G, Boca, Boca - D * 130.f, ECC_Visibility, Q)) Prender(G.ImpactPoint, 0.9f, 6.f);
		for (TActorIterator<APersonajeCasa> It(GetWorld()); It; ++It)
		{
			if (FVector::Dist(It->Ojos(), Boca) < 90.f) It->Lastimar(0.05f, TEXT("chorro"));
		}
	}
	if ((F.Silbido += Dt) > 0.16f)
	{
		F.Silbido = 0.f;
		Efecto(F.bPrendida ? EEfectoCasa::FugaPrendida : EEfectoCasa::Fuga, Boca, -D, 0.5f);
	}
	if ((F.Grito += Dt) > 2.5f)
	{
		F.Grito = 0.f;
		Ruido(Aca, 0.8f, O);
	}
	return true;
}

bool UReacciones::Corto(ECircuito C, const FVector& Lugar)
{
	AEstadoCasa* S = AEstadoCasa::De(this);
	if (!S || C == ECircuito::Ninguno || !S->HayCorriente(C)) return false;
	S->PonerTermica(C, false);
	if (S->EsNoche()) S->NocheHumo = S->GetNoche();
	S->SubirBarrio(0.3f);
	Efecto(EEfectoCasa::Corto, Lugar);
	Ruido(Lugar, 0.9f);
	for (TActorIterator<ALuzCasa> It(GetWorld()); It; ++It)
	{
		if (It->EstaDando()) It->Titilar(0.7f);
	}
	static const TCHAR* Nombres[] = {TEXT("general"), TEXT("de luces"), TEXT("de tomas"), TEXT("de la cocina"), TEXT("del baño")};
	Avisar(FString(TEXT("¡Cortocircuito! Saltó la térmica ")) + Nombres[static_cast<uint8>(C)]);
	return true;
}

void UReacciones::Soldar(APiezaMovil* Cual, float Segundos)
{
	if (!Cual || Cual->EstaTrabada()) return;
	Cual->Trabar(MotivoSoldada());
	const TWeakObjectPtr<APiezaMovil> P(Cual);
	Luego(Segundos, [this, P]
	{
		if (!P.IsValid() || !P->MotivoTraba.EqualTo(MotivoSoldada())) return;
		ATrabaCasa::Revisar(P.Get());
		Avisar(TEXT("Una soldadura cedió"));
	});
}

void UReacciones::Derribar(APiezaMovil* Cual)
{
	if (!Cual) return;
	// De a una traba por golpe.
	if (ATrabaCasa* T = ATrabaCasa::Revisar(Cual))
	{
		T->Quitar(TEXT("El ariete reventó una traba"));
		return;
	}
	Cual->Abrir(true);
	Avisar(TEXT("¡El ariete abrió la puerta!"));
}

void UReacciones::Dormir(AActor* Quien, float Segundos)
{
	if (!IsValid(Quien)) return;
	if (Quien->Implements<UDormible>()) IDormible::Execute_Dormir(Quien, Segundos);
	AlDormir.Broadcast(Quien, Segundos);
}

void UReacciones::Beber(AObjetoCasa* Vaso, AActor* Quien)
{
	if (!Vaso || !Quien || !Vaso->Contenido.HayAgua()) return;
	const bool bDroga = Vaso->Contenido.Hay(QueDroga);
	Vaso->Contenido.Vaciar();
	Efecto(EEfectoCasa::Tragar, Quien->GetActorLocation());
	APersonajeCasa* P = Cast<APersonajeCasa>(Quien);
	if (P && bDroga)
	{
		Avisar(TEXT("Te sentís raro…"));
		Dormir(P, 16.f);
	}
	else if (P) P->Curar(0.04f, 0.f);
	else if (bDroga)
	{
		const TWeakObjectPtr<AActor> Q(Quien);
		Luego(2.5f, [this, Q] { Dormir(Q.Get(), 28.f); });
	}
}

/* ---- cinta y sogas ---- */

TArray<AObjetoCasa*> UReacciones::Unidos(const AObjetoCasa* O) const
{
	TArray<AObjetoCasa*> R;
	TArray<const AObjetoCasa*> Falta = {O};
	while (Falta.Num() > 0)
	{
		const AObjetoCasa* Este = Falta.Pop();
		for (TActorIterator<AUnionCasa> It(GetWorld()); It; ++It)
		{
			if (!IsValid(*It) || !It->Une(Este)) continue;
			AObjetoCasa* P = It->Pareja(Este);
			if (!IsValid(P) || P == O || R.Contains(P)) continue;
			R.Add(P);
			Falta.Add(P);
		}
	}
	return R;
}

float UReacciones::MasaTotal(const AObjetoCasa* O) const
{
	float M = O ? O->Fila().Masa : 0.f;
	if (O)
	{
		for (const AObjetoCasa* P : Unidos(O)) M += P->Fila().Masa;
		for (const AObjetoCasa* P : O->Adentro()) M += P->Fila().Masa;
	}
	return M;
}

void UReacciones::Unir(AObjetoCasa* A, AObjetoCasa* B)
{
	if (!IsValid(A) || !IsValid(B) || A == B || Unidos(A).Contains(B)) return;
	A->Desanclar();
	B->Desanclar();
	// Si estaban lejos, el más liviano se arrima.
	AObjetoCasa* Base = A->Fila().Masa >= B->Fila().Masa ? A : B;
	AObjetoCasa* Chico = Base == A ? B : A;
	const FVector D = Chico->GetActorLocation() - Base->GetActorLocation();
	const float Junto = (A->Radio() + B->Radio()) * 0.9f;
	if (D.Size() > Junto) Chico->SetActorLocation(Base->GetActorLocation() + D.GetSafeNormal() * Junto, false, nullptr, ETeleportType::TeleportPhysics);
	if (AUnionCasa* U = GetWorld()->SpawnActor<AUnionCasa>())
	{
		U->Uno = Base;
		U->Otro = Chico;
		U->Montar();
	}
}

void UReacciones::Separar(AObjetoCasa* O)
{
	if (!O) return;
	const TArray<AObjetoCasa*> Sueltos = Unidos(O);
	for (TActorIterator<AUnionCasa> It(GetWorld()); It; ++It)
	{
		if (It->Une(O)) It->Destroy();
	}
	for (TActorIterator<ASogaCasa> It(GetWorld()); It; ++It)
	{
		if (It->Toca(O)) It->Destroy();
	}
	O->bPegado = false;
	O->Desanclar();
	for (AObjetoCasa* P : Sueltos)
	{
		if (P->GetEstado() == EEstadoObjeto::Fijo) P->Desanclar();
		P->Malla->WakeRigidBody();
	}
	Efecto(EEfectoCasa::Cinta, O->GetActorLocation());
}

void UReacciones::ActualizarUnidos(AObjetoCasa* O)
{
	const TArray<AObjetoCasa*> Pegados = Unidos(O);
	if (Pegados.Num() == 0) return;
	for (AObjetoCasa* P : Pegados)
	{
		if (O->EstaEnMano())
		{
			P->Anclar(O->Malla);
			P->SetActorHiddenInGame(O->IsHidden());
		}
		else P->Desanclar();
	}
	for (TActorIterator<AUnionCasa> It(GetWorld()); It; ++It)
	{
		if (It->Une(O) || Pegados.Contains(It->Uno.Get())) It->Montar();
	}
}

ASogaCasa* UReacciones::SogaEnManoDe(const AActor* Quien) const
{
	for (TActorIterator<ASogaCasa> It(GetWorld()); It; ++It)
	{
		if (IsValid(*It) && Quien && It->PuntaB == Quien) return *It;
	}
	return nullptr;
}

bool UReacciones::EstaAtado(const AObjetoCasa* O) const
{
	if (!O) return false;
	if (O->bPegado || Unidos(O).Num() > 0) return true;
	for (TActorIterator<ASogaCasa> It(GetWorld()); It; ++It)
	{
		if (It->Toca(O)) return true;
	}
	return false;
}

/* ---- el mundo sigue solo ---- */

void UReacciones::Tick(float Dt)
{
	Super::Tick(Dt);
	const UWorld* W = GetWorld();
	if (!W || !W->HasBegunPlay() || W->GetNetMode() == NM_Client) return;
	for (int32 i = Fugas.Num() - 1; i >= 0; --i)
	{
		if (!MoverFuga(Fugas[i], Dt)) Fugas.RemoveAt(i);
	}
	if ((Acumulado += Dt) < 0.25f) return;
	Paso(Acumulado);
	Acumulado = 0.f;
}

void UReacciones::Paso(float Dt)
{
	TArray<AAparatoCasa*> Activos;
	TArray<AFuegoCasa*> Llamas;
	TArray<AObjetoCasa*> Cosas;
	for (TActorIterator<AAparatoCasa> It(GetWorld()); It; ++It)
	{
		if (It->bPrendido) Activos.Add(*It);
	}
	for (TActorIterator<AFuegoCasa> It(GetWorld()); It; ++It) Llamas.Add(*It);
	for (TActorIterator<AObjetoCasa> It(GetWorld()); It; ++It) Cosas.Add(*It);

	for (const AAparatoCasa* A : Activos)
	{
		if (!A->IsA<ADucha>()) continue;
		for (AFuegoCasa* F : Llamas)
		{
			if (A->Alcanza(F->GetActorLocation())) F->Resta -= Dt * 5.f;
		}
	}

	for (AObjetoCasa* O : Cosas)
	{
		if (!IsValid(O)) continue;
		bool bCalor = false;
		const FVector Aca = O->GetActorLocation();
		const AAparatoCasa* Dentro = Cast<AAparatoCasa>(O->GetAttachParentActor());
		for (int32 i = 0; i < Activos.Num() && IsValid(O) && !O->EstaEnMano(); ++i)
		{
			AAparatoCasa* A = Activos[i];
			if (!A->bPrendido || (Dentro ? A != Dentro : !A->Alcanza(Aca))) continue;
			if (!A->Ambiente.IsValid())
			{
				O->Propiedades.AddTag(CasaTags::Mojado);
				if (O->Es(UsoTags::Cera)) O->Propiedades.RemoveTag(UsoTags::Encendido);
				continue;
			}
			bCalor = true;
			if (A->Ambiente == UsoTags::Microondas && O->Es(CasaTags::Metal)) Efecto(EEfectoCasa::Chispas, Aca);
			Exponer(O, A->Ambiente, A, Dt);
		}
		for (int32 i = 0; i < Llamas.Num() && IsValid(O) && !O->EstaEnMano() && !Dentro; ++i)
		{
			AFuegoCasa* F = Llamas[i];
			if (!IsValid(F) || F->Quemando == O || FVector::Dist(F->GetActorLocation(), Aca) > 35.f + 10.f * F->Medida + O->Radio()) continue;
			bCalor = true;
			Exponer(O, UsoTags::Fuego, F, Dt);
		}
		if (!IsValid(O)) continue;

		// Al enfriarse pierde el calor juntado a la mitad de velocidad.
		if (O->Expuesto > 0.f && GetWorld()->GetTimeSeconds() - O->UltimaExposicion > 0.5) O->Expuesto = FMath::Max(0.f, O->Expuesto - Dt * 0.5f);

		const FFilaObjeto& Fila = O->Fila();
		const bool bSeco = O->Es(UsoTags::Recipiente) && !O->Contenido.HayAgua();
		const float Nueva = Reglas::Templar(O->Temperatura, bCalor && !bSeco, Fila.Calienta, Fila.Enfria, Fila.Tope, Dt);
		if (!FMath::IsNearlyEqual(Nueva, O->Temperatura, 0.01f))
		{
			if (O->Es(UsoTags::Crisol) && !Reglas::Fundido(O->Contenido.Cuanto, O->Temperatura) && Reglas::Fundido(O->Contenido.Cuanto, Nueva))
			{
				Avisar(TEXT("El metal se derritió. Agarrá el crisol y volcalo con G"));
			}
			O->Temperatura = Nueva;
			const bool bQuema = Nueva > 60.f;
			if (bQuema && !O->Es(CasaTags::Caliente)) O->Propiedades.AddTag(CasaTags::Caliente);
			else if (!bQuema && O->Es(CasaTags::Caliente)) O->Propiedades.RemoveTag(CasaTags::Caliente);
		}
		if (O->Es(UsoTags::APilas)) PasoAparatosAPilas(O, Dt);
		if (O->Contenido.Hay(QueDroga))
		{
			if (O->Temperatura >= 96.f) PasoVapor(O, Dt);
			else if (O->Es(UsoTags::Vaso) && !O->EstaEnMano()) PasoVaso(O, Dt);
		}
	}
}

void UReacciones::PasoAparatosAPilas(AObjetoCasa* O, float Dt)
{
	float& Pila = O->Contenido.Cuanto;
	const bool bGraba = O->Es(UsoTags::Grabadora) && O->Es(UsoTags::Encendido);
	const bool bSensor = O->Es(UsoTags::Sensor) && !O->EstaEnMano();
	const bool bHandy = O->Es(UsoTags::Handy);
	if (Pila <= 0.f || !(bGraba || bSensor || bHandy)) return;
	Pila = FMath::Max(0.f, Pila - Dt * O->Fila().Gasto * (bHandy && !O->EstaEnMano() ? 0.35f : 1.f));
	if (Pila <= 0.f)
	{
		O->Propiedades.RemoveTag(UsoTags::Encendido);
		if (bGraba && O->CintaGrabada.Num() > 0) O->Propiedades.AddTag(UsoTags::Grabado);
	}
	if ((O->Espera -= Dt) > 0.f || (bHandy && O->EstaEnMano())) return;

	// Sólo cuentan Ernesto y los vecinos: nadie usa esto para vigilar a los otros jugadores.
	const FVector Aca = O->GetActorLocation();
	const APawn* Cerca = nullptr;
	const float Oye = bGraba ? 450.f : bSensor ? 190.f : 400.f;
	for (TActorIterator<APawn> It(GetWorld()); It && !Cerca; ++It)
	{
		if (!It->IsA<APersonajeCasa>() && !It->IsHidden() && FVector::Dist2D(It->GetActorLocation(), Aca) < Oye) Cerca = *It;
	}
	if (!Cerca) return;

	/** El que lleva un handy con pila: lo usan el sensor y el otro handy. */
	auto EnManoDeAlguien = [this, O]() -> AObjetoCasa*
	{
		for (TActorIterator<AObjetoCasa> It(GetWorld()); It; ++It)
		{
			if (*It != O && It->Es(UsoTags::Handy) && It->EstaEnMano() && !It->GetAttachParentActor() && It->Contenido.Cuanto > 0.02f) return *It;
		}
		return nullptr;
	};
	if (bGraba)
	{
		O->Espera = 5.f;
		const AEstadoCasa* S = AEstadoCasa::De(this);
		const float H = S ? S->Hora() : 0.f;
		const bool bFondo = Casa::Cuarto(Cerca->GetActorLocation()) == ECuarto::Fondo;
		const TCHAR* Que = bFondo ? TEXT("Algo pesado que roza el cemento. Alguien respira con esfuerzo.")
			: Cerca->GetVelocity().SizeSquared2D() < 100.f ? TEXT("Pasos. Se frenan justo al lado del micrófono.") : TEXT("Pasos lentos, de alguien que no tiene apuro.");
		if (O->CintaGrabada.Num() > 0 && O->CintaGrabada.Last().EndsWith(Que)) return;
		O->CintaGrabada.Add(FString::Printf(TEXT("%02d:%02d · %s"), FMath::FloorToInt(H), FMath::FloorToInt(FMath::Frac(H) * 60.f), Que));
	}
	else if (bSensor)
	{
		O->Espera = 2.2f;
		Efecto(EEfectoCasa::Pitido, Aca);
		Ruido(Aca, 0.3f, O);
		if (const AObjetoCasa* H = EnManoDeAlguien())
		{
			Efecto(EEfectoCasa::Handy, H->GetActorLocation());
			Avisar(TEXT("El handy repite dos pitidos: algo pasó por el sensor."), 2.6f);
		}
	}
	else if (const AObjetoCasa* H = EnManoDeAlguien())
	{
		// El handy que dejaste es una oreja.
		O->Espera = 0.6f;
		Efecto(EEfectoCasa::Handy, H->GetActorLocation(), FVector::UpVector, 1.f - FVector::Dist2D(Cerca->GetActorLocation(), Aca) / 500.f);
	}
}

void UReacciones::PasoVaso(AObjetoCasa* O, float Dt)
{
	// El vaso olvidado en la cocina: Ernesto se lo toma si anda un rato por ahí.
	const FVector Aca = O->GetActorLocation();
	if (Casa::Cuarto(Aca) != ECuarto::Cocina) return;
	for (TActorIterator<APawn> It(GetWorld()); It; ++It)
	{
		if (It->IsA<APersonajeCasa>() || !It->Implements<UDormible>() || It->IsHidden()) continue;
		if (FVector::Dist2D(It->GetActorLocation(), Aca) > 170.f || It->GetVelocity().SizeSquared2D() > 400.f) continue;
		if ((O->Espera += Dt) < 6.f) return;
		O->Espera = 0.f;
		Beber(O, *It);
		return;
	}
}

void UReacciones::PasoVapor(AObjetoCasa* O, float Dt)
{
	const FVector Aca = O->GetActorLocation();
	Efecto(EEfectoCasa::VaporSomnifero, Aca);
	// Dura unos 45 segundos.
	O->Contenido.Cuanto -= Dt / 45.f;
	if (O->Contenido.Cuanto <= 0.f) O->Contenido.Vaciar();
	bool bAlguien = false;
	for (TActorIterator<APawn> It(GetWorld()); It; ++It)
	{
		const float D = FVector::Dist(It->GetActorLocation(), Aca);
		if (It->IsA<APersonajeCasa>())
		{
			if (D < 230.f) Dormir(*It, 2.4f * Dt);
		}
		else if (D < 260.f && It->Implements<UDormible>())
		{
			bAlguien = true;
			if (O->Espera + Dt > 4.f) Dormir(*It, 30.f);
		}
	}
	O->Espera = bAlguien && O->Espera + Dt <= 4.f ? O->Espera + Dt : 0.f;
}
