#include "Mecanicas/Reacciones.h"

#include "Objetos/CatalogoObjetos.h"

/** Todas las mecánicas caseras, en orden: gana la primera que sirve. */
const TArray<FReglaReaccion>& UReacciones::ReglasDeFabrica()
{
	using FGrupo = std::initializer_list<FGameplayTag>;
	using namespace CasaTags;
	static const TArray<FReglaReaccion> Todas = []
	{
		namespace U = UsoTags;
		TArray<FReglaReaccion> L;
		auto Pone = [&L](EModoRegla Modo, FGrupo Llevo, FGrupo Miro, EHecho Hecho, const TCHAR* Texto, float Umbral = 0.f, FGrupo LlevoSin = {}, FGrupo MiroSin = {})
		{
			FReglaReaccion& R = L.AddDefaulted_GetRef();
			R.Modo = Modo;
			for (const FGameplayTag& T : Llevo) R.Llevo.AddTag(T);
			for (const FGameplayTag& T : Miro) R.Miro.AddTag(T);
			for (const FGameplayTag& T : LlevoSin) R.LlevoSin.AddTag(T);
			for (const FGameplayTag& T : MiroSin) R.MiroSin.AddTag(T);
			R.Hecho = Hecho;
			R.Texto = FText::FromString(Texto);
			R.Umbral = Umbral;
		};

		/* ---- G: lo que llevo + lo que miro ---- */
		constexpr EModoRegla G = EModoRegla::Combinar;
		Pone(G, {U::Pila}, {U::APilas}, EHecho::PonerPilas, TEXT("ponerle pilas a {0}"));
		// Trabas de las puertas
		Pone(G, {U::AireFrio}, {U::Tabla, U::Candado}, EHecho::Congelar, TEXT("dar vuelta la lata y congelarlo"), 0.f, {}, {Congelado});
		Pone(G, {U::Recipiente}, {U::Tabla, U::Candado}, EHecho::Mojar, TEXT("mojarlo"), 0.f, {}, {Mojado, Congelado});
		Pone(G, {U::Golpe}, {Congelado}, EHecho::Quebrar, TEXT("golpear donde está quebradizo"));
		Pone(G, {U::Barreta}, {U::Tabla}, EHecho::SacarTabla, TEXT("sacar la tabla"));
		Pone(G, {U::Llave}, {U::Candado}, EHecho::AbrirCandado, TEXT("abrir el candado con {1}"));
		// Metal fundido
		Pone(G, {U::Crisol}, {U::Candado}, EHecho::FundirCandado, TEXT("fundir el candado"));
		Pone(G, {U::Crisol}, {U::Puerta}, EHecho::Soldar, TEXT("soldar la puerta"));
		Pone(G, {U::Crisol}, {U::Masilla}, EHecho::VolcarEnMolde, TEXT("volcar el metal en el molde"));
		Pone(G, {U::Crisol}, {U::Lata}, EHecho::VolcarEnLata, TEXT("llenar la lata (contrapeso)"));
		Pone(G, {Fusible}, {U::Crisol}, EHecho::MeterMetal, TEXT("meter {1} en el crisol"));
		Pone(G, {U::Llave}, {U::Masilla}, EHecho::HundirLlave, TEXT("hundir {1} en la masilla"));
		Pone(G, {U::Masilla}, {U::Llave}, EHecho::HundirLlave, TEXT("copiar {0} en la masilla"));
		// Electricidad
		Pone(G, {U::Filo, U::Cable, U::Cinta, U::Lampara}, {U::Boca}, EHecho::ArreglarBoca, TEXT("arreglar la boca de luz"));
		Pone(G, {Metal, Conductor, U::Recipiente}, {U::Enchufe}, EHecho::Enchufar, TEXT("meterlo en el enchufe (corto)"));
		// Cocina
		Pone(G, {U::Recipiente}, {U::FuenteAgua}, EHecho::Llenar, TEXT("llenar {1}"));
		Pone(G, {U::Objeto}, {U::Hornalla}, EHecho::Apoyar, TEXT("apoyar {1} en la hornalla"));
		Pone(G, {U::Yerba}, {U::Mate}, EHecho::YerbaNueva, TEXT("cambiar la yerba"));
		Pone(G, {U::Objeto}, {U::Microondas, U::Horno, U::Contenedor}, EHecho::Guardar, TEXT("guardar {1} en {0}"), 0.f, {U::Contenedor});
		Pone(G, {U::Somnifero}, {U::Recipiente}, EHecho::Somnifero, TEXT("echar somnífero en {0}"));
		Pone(G, {U::Recipiente}, {U::Recipiente}, EHecho::Trasvasar, TEXT("pasar el agua a {0}"));
		// Presión y fuego
		Pone(G, {U::Filo}, {Presion}, EHecho::Perforar, TEXT("perforar {0}"));
		Pone(G, {U::Encendido}, {Inflamable, U::Cera}, EHecho::DarFuego, TEXT("prender {0}"), 0.f, {U::Grabadora}, {U::Encendido});
		// Uniones
		Pone(G, {U::Cinta}, {}, EHecho::Encintar, TEXT("encintar {0} (elegí el primero)"));
		Pone(G, {U::Pegamento}, {U::Objeto}, EHecho::Engomar, TEXT("ponerle pegamento a {0}"), 0.f, {}, {Pegajoso});
		Pone(G, {U::Soga}, {}, EHecho::Atar, TEXT("atar la soga a {0}"));
		// Usar lo que llevo
		Pone(G, {U::Grabadora}, {}, EHecho::Grabar, TEXT("dejarla grabando"));
		Pone(G, {}, {U::Grabadora}, EHecho::Grabar, TEXT("dejarla grabando"));
		Pone(G, {Presion}, {}, EHecho::Rociar, TEXT("rociar"), 0.f, {U::Apaga});
		Pone(G, {U::Apaga}, {}, EHecho::Rociar, TEXT("descargar"));
		Pone(G, {U::Recipiente}, {}, EHecho::ApagarConAgua, TEXT("tirar el agua al fuego"));
		Pone(G, {U::Vaso}, {U::Objeto}, EHecho::Mojar, TEXT("mojar {0}"), 0.f, {}, {U::Recipiente, Presion, Mojado});
		Pone(G, {U::Vaso}, {}, EHecho::Beber, TEXT("tomar"));
		Pone(G, {U::Pila}, {}, EHecho::PonerPilas, TEXT("poner las pilas"));
		Pone(G, {U::Comida}, {}, EHecho::Comer, TEXT("comer {1}"));
		Pone(G, {U::Cera}, {}, EHecho::PrenderVela, TEXT("prender la vela"));
		// Mano vacía
		Pone(G, {}, {U::Objeto}, EHecho::Desatar, TEXT("desatar / despegar {0}"));
		Pone(G, {}, {U::FuenteAgua}, EHecho::LavarCara, TEXT("lavarte la cara"));

		/* ---- golpes ---- */
		constexpr EModoRegla Z = EModoRegla::Tocar;
		Pone(Z, {U::Golpe}, {Congelado}, EHecho::Quebrar, TEXT(""), 300.f);
		Pone(Z, {Pegajoso}, {}, EHecho::Pegar, TEXT(""));

		/* ---- segundos de exposición ---- */
		constexpr EModoRegla E = EModoRegla::Exponer;
		Pone(E, {Presion}, {U::Microondas}, EHecho::SalirDelMicroondas, TEXT(""), 8.f);
		Pone(E, {Metal, Conductor}, {U::Microondas}, EHecho::HacerCorto, TEXT(""), 4.f);
		Pone(E, {Mojado}, {U::Microondas}, EHecho::Secar, TEXT(""), 3.3f);
		Pone(E, {U::Cera}, {U::Microondas, U::Horno}, EHecho::Ablandar, TEXT(""), 4.f);
		Pone(E, {U::Pegamento}, {U::Microondas}, EHecho::RendirMas, TEXT(""), 4.f);
		Pone(E, {Presion}, {U::Horno}, EHecho::ExplotarEnHorno, TEXT(""), 7.f);
		Pone(E, {Fusible}, {U::Horno}, EHecho::Derretir, TEXT(""), 9.f);
		Pone(E, {Presion}, {U::Hornalla, U::Fuego}, EHecho::Recalentar, TEXT(""), 6.f);
		Pone(E, {Mojado}, {U::Horno, U::Hornalla, U::Fuego}, EHecho::Secar, TEXT(""), 5.f);
		Pone(E, {Inflamable}, {U::Hornalla, U::Fuego}, EHecho::Incendiar, TEXT(""), 1.5f);
		return L;
	}();
	return Todas;
}
