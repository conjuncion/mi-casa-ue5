#include "Objetos/CatalogoObjetos.h"

#include "Engine/StaticMesh.h"
#include "Nucleo/CasaTipos.h"

namespace UsoTags
{
	UE_DEFINE_GAMEPLAY_TAG(Filo, "Uso.Filo");
	UE_DEFINE_GAMEPLAY_TAG(Golpe, "Uso.Golpe");
	UE_DEFINE_GAMEPLAY_TAG(Barreta, "Uso.Barreta");
	UE_DEFINE_GAMEPLAY_TAG(Cinta, "Uso.Cinta");
	UE_DEFINE_GAMEPLAY_TAG(Pegamento, "Uso.Pegamento");
	UE_DEFINE_GAMEPLAY_TAG(Soga, "Uso.Soga");
	UE_DEFINE_GAMEPLAY_TAG(Llave, "Uso.Llave");
	UE_DEFINE_GAMEPLAY_TAG(Masilla, "Uso.Masilla");
	UE_DEFINE_GAMEPLAY_TAG(Crisol, "Uso.Crisol");
	UE_DEFINE_GAMEPLAY_TAG(Lata, "Uso.Lata");
	UE_DEFINE_GAMEPLAY_TAG(Recipiente, "Uso.Recipiente");
	UE_DEFINE_GAMEPLAY_TAG(Olla, "Uso.Olla");
	UE_DEFINE_GAMEPLAY_TAG(Vaso, "Uso.Vaso");
	UE_DEFINE_GAMEPLAY_TAG(Termo, "Uso.Termo");
	UE_DEFINE_GAMEPLAY_TAG(Somnifero, "Uso.Somnifero");
	UE_DEFINE_GAMEPLAY_TAG(AireFrio, "Uso.AireFrio");
	UE_DEFINE_GAMEPLAY_TAG(Congelando, "Uso.Congelando");
	UE_DEFINE_GAMEPLAY_TAG(Pinza, "Uso.Pinza");
	UE_DEFINE_GAMEPLAY_TAG(Pila, "Uso.Pila");
	UE_DEFINE_GAMEPLAY_TAG(APilas, "Uso.APilas");
	UE_DEFINE_GAMEPLAY_TAG(Linterna, "Uso.Linterna");
	UE_DEFINE_GAMEPLAY_TAG(Grabadora, "Uso.Grabadora");
	UE_DEFINE_GAMEPLAY_TAG(Sensor, "Uso.Sensor");
	UE_DEFINE_GAMEPLAY_TAG(Handy, "Uso.Handy");
	UE_DEFINE_GAMEPLAY_TAG(Cable, "Uso.Cable");
	UE_DEFINE_GAMEPLAY_TAG(Lampara, "Uso.Lampara");
	UE_DEFINE_GAMEPLAY_TAG(Comida, "Uso.Comida");
	UE_DEFINE_GAMEPLAY_TAG(Yerba, "Uso.Yerba");
	UE_DEFINE_GAMEPLAY_TAG(Contenedor, "Uso.Contenedor");
	UE_DEFINE_GAMEPLAY_TAG(Apaga, "Uso.Apaga");
	UE_DEFINE_GAMEPLAY_TAG(Pinta, "Uso.Pinta");
	UE_DEFINE_GAMEPLAY_TAG(Cera, "Uso.Cera");
	UE_DEFINE_GAMEPLAY_TAG(Encendido, "Uso.Encendido");
	UE_DEFINE_GAMEPLAY_TAG(Grabado, "Uso.Grabado");
	UE_DEFINE_GAMEPLAY_TAG(Objeto, "Uso.Objeto");
	UE_DEFINE_GAMEPLAY_TAG(Vehiculo, "Uso.Vehiculo");
	UE_DEFINE_GAMEPLAY_TAG(Puerta, "Uso.Puerta");
	UE_DEFINE_GAMEPLAY_TAG(Tabla, "Uso.Tabla");
	UE_DEFINE_GAMEPLAY_TAG(Candado, "Uso.Candado");
	UE_DEFINE_GAMEPLAY_TAG(Enchufe, "Uso.Enchufe");
	UE_DEFINE_GAMEPLAY_TAG(Boca, "Uso.Boca");
	UE_DEFINE_GAMEPLAY_TAG(Gancho, "Uso.Gancho");
	UE_DEFINE_GAMEPLAY_TAG(FuenteAgua, "Uso.FuenteAgua");
	UE_DEFINE_GAMEPLAY_TAG(Mate, "Uso.Mate");
	UE_DEFINE_GAMEPLAY_TAG(Hornalla, "Uso.Hornalla");
	UE_DEFINE_GAMEPLAY_TAG(Horno, "Uso.Horno");
	UE_DEFINE_GAMEPLAY_TAG(Microondas, "Uso.Microondas");
	UE_DEFINE_GAMEPLAY_TAG(Fuego, "Uso.Fuego");
}

namespace
{
	TMap<FName, FFilaObjeto> ArmarCatalogo()
	{
		using namespace UsoTags;
		using namespace CasaTags;
		TMap<FName, FFilaObjeto> M;
		// La referencia vale hasta el próximo agregado: se completa en la misma línea.
		auto A = [&M](const TCHAR* Id, const TCHAR* Nombre, float Masa, FVector Tamano, std::initializer_list<FGameplayTag> Ps) -> FFilaObjeto&
		{
			FFilaObjeto& F = M.Add(FName(Id));
			F.Nombre = FText::FromString(Nombre);
			F.Masa = Masa;
			F.Tamano = Tamano;
			for (const FGameplayTag& P : Ps) F.Propiedades.AddTag(P);
			if (Masa > 12.f) F.Propiedades.AddTag(Pesado);
			return F;
		};
		auto Lleva = [](FFilaObjeto& F, const TCHAR* Que, float Cuanto, float Gasto)
		{
			F.Contenido = Que;
			F.Cuanto = Cuanto;
			F.Gasto = Gasto;
		};
		auto Hierve = [](FFilaObjeto& F) { F.Calienta = 7.f; F.Enfria = 1.2f; F.Tope = 100.f; };

		// A presión
		Lleva(A(TEXT("Desodorante"), TEXT("Desodorante"), 0.5f, {4.8f, 4.8f, 18.7f}, {Presion, Inflamable, Metal}), TEXT("Gas"), 1.f, 0.06f);
		Lleva(A(TEXT("AerosolDePintura"), TEXT("Aerosol de pintura"), 0.5f, {6.6f, 6.6f, 21.7f}, {Presion, Inflamable, Metal, Pinta}), TEXT("Gas"), 1.f, 0.06f);
		Lleva(A(TEXT("Insecticida"), TEXT("Insecticida"), 0.5f, {6.f, 6.f, 22.f}, {Presion, Inflamable, Metal}), TEXT("Gas"), 1.f, 0.06f);
		Lleva(A(TEXT("Matafuegos"), TEXT("Matafuegos"), 3.f, {14.f, 17.f, 44.5f}, {Presion, Metal, Apaga, Golpe}), TEXT("Gas"), 1.f, 0.05f);
		A(TEXT("AireComprimido"), TEXT("Aire comprimido"), 0.4f, {6.2f, 6.2f, 20.f}, {Metal, AireFrio}).Usos = 4;

		// Herramientas
		A(TEXT("Clavo"), TEXT("Clavo"), 0.1f, {1.f, 1.f, 10.2f}, {Metal, Filo});
		A(TEXT("Cuchillo"), TEXT("Cuchillo"), 0.3f, {30.f, 2.4f, 1.6f}, {Metal, Filo});
		A(TEXT("Destornillador"), TEXT("Destornillador"), 0.3f, {21.4f, 2.6f, 2.6f}, {Metal, Filo, Golpe});
		A(TEXT("Barreta"), TEXT("Barreta"), 6.f, {60.f, 3.f, 5.f}, {Metal, Filo, Golpe, UsoTags::Barreta});
		A(TEXT("Pinza"), TEXT("Pinza"), 0.3f, {18.f, 5.f, 2.f}, {Metal, UsoTags::Pinza});
		A(TEXT("Ladrillo"), TEXT("Ladrillo"), 5.f, {24.f, 11.5f, 6.5f}, {Golpe});
		A(TEXT("CintaAdhesiva"), TEXT("Cinta adhesiva"), 0.2f, {10.4f, 10.4f, 4.8f}, {Cinta}).Usos = 6;
		A(TEXT("Pegamento"), TEXT("Pegamento"), 0.2f, {4.f, 4.f, 11.5f}, {UsoTags::Pegamento}).Usos = 5;
		A(TEXT("Soga"), TEXT("Soga"), 0.8f, {20.8f, 20.8f, 7.f}, {UsoTags::Soga}).Usos = 4;
		A(TEXT("Cable"), TEXT("Cable"), 0.4f, {12.6f, 12.6f, 3.6f}, {UsoTags::Cable, Conductor}).Usos = 2;
		A(TEXT("LamparaNueva"), TEXT("Lámpara nueva"), 0.1f, {6.2f, 6.2f, 11.4f}, {Lampara});
		A(TEXT("Iman"), TEXT("Imán"), 0.4f, {19.f, 10.f, 5.f}, {Metal});

		// Metal fundido
		auto Funde = [&A](const TCHAR* Id, const TCHAR* Nombre, float Masa, FVector Tamano, int32 Porciones, std::initializer_list<FGameplayTag> Ps)
		{
			FFilaObjeto& F = A(Id, Nombre, Masa, Tamano, Ps);
			F.Fusion = 327.f;
			F.Porciones = Porciones;
		};
		Funde(TEXT("Cuchara"), TEXT("Cuchara"), 0.1f, {20.f, 4.f, 1.6f}, 1, {Metal, Fusible});
		Funde(TEXT("Plomada"), TEXT("Plomada"), 1.2f, {4.2f, 4.2f, 9.5f}, 2, {Metal, Fusible, Golpe});
		Funde(TEXT("MetalDerretido"), TEXT("Metal derretido"), 1.5f, {14.f, 10.f, 2.8f}, 1, {Metal, Fusible});
		{
			FFilaObjeto& F = A(TEXT("Crisol"), TEXT("Crisol"), 1.f, {29.f, 10.4f, 10.7f}, {UsoTags::Crisol});
			F.Calienta = 46.f;
			F.Enfria = 9.f;
			F.Tope = 620.f;
		}
		A(TEXT("Masilla"), TEXT("Masilla"), 0.6f, {13.2f, 11.f, 4.3f}, {UsoTags::Masilla});
		A(TEXT("LataVacia"), TEXT("Lata vacía"), 0.2f, {7.6f, 7.6f, 10.3f}, {Metal, Lata});
		A(TEXT("Contrapeso"), TEXT("Contrapeso"), 13.f, {7.6f, 7.6f, 10.3f}, {Metal, Golpe});

		// Llaves
		A(TEXT("LlaveAzul"), TEXT("Llave azul"), 0.2f, {13.f, 5.f, 1.f}, {Metal, Llave});
		A(TEXT("LlaveRoja"), TEXT("Llave roja"), 0.2f, {13.f, 5.f, 1.f}, {Metal, Llave});
		A(TEXT("LlaveDelBaul"), TEXT("Llave del baúl"), 0.2f, {13.f, 5.f, 1.f}, {Metal, Llave});
		A(TEXT("CopiaLlave"), TEXT("Copia de llave"), 0.2f, {13.f, 5.f, 1.f}, {Metal, Llave});

		// Agua y cocina
		Hierve(A(TEXT("Olla"), TEXT("Olla"), 0.4f, {19.f, 19.f, 15.7f}, {Metal, Recipiente, UsoTags::Olla}));
		Hierve(A(TEXT("Cacerola"), TEXT("Cacerola"), 0.4f, {19.f, 19.f, 10.7f}, {Metal, Recipiente, UsoTags::Olla}));
		Hierve(A(TEXT("Pava"), TEXT("Pava"), 0.4f, {19.f, 19.f, 17.f}, {Metal, Recipiente, UsoTags::Olla}));
		Hierve(A(TEXT("Vaso"), TEXT("Vaso"), 0.2f, {6.8f, 6.8f, 10.f}, {Recipiente, UsoTags::Vaso}));
		{
			// El termo no pierde calor.
			FFilaObjeto& F = A(TEXT("Termo"), TEXT("Termo"), 0.6f, {10.f, 12.f, 28.f}, {Recipiente, UsoTags::Termo});
			F.Calienta = F.Enfria = 0.f;
			F.Tope = 100.f;
		}
		A(TEXT("Dormilon"), TEXT("Dormilón (gotas)"), 0.1f, {4.f, 4.f, 10.9f}, {Somnifero}).Usos = 3;
		A(TEXT("Yerba"), TEXT("Yerba La Cuadra"), 0.5f, {10.5f, 6.2f, 19.f}, {Yerba, Inflamable}).Quema = 14.f;
		A(TEXT("Vela"), TEXT("Vela"), 0.2f, {4.6f, 4.6f, 10.3f}, {Cera});
		for (const TCHAR* C : {TEXT("Leche"), TEXT("Gaseosa"), TEXT("Yogur"), TEXT("Queso"), TEXT("Manzana"), TEXT("Huevos"), TEXT("Verduras"), TEXT("Helado")})
		{
			A(C, C, 0.4f, {9.f, 9.f, 11.f}, {Comida});
		}

		// A pilas
		Lleva(A(TEXT("Pilas"), TEXT("Pilas"), 0.4f, {5.f, 5.f, 1.5f}, {Pila, Metal}), TEXT("Pila"), 1.f, 0.f);
		A(TEXT("Linterna"), TEXT("Linterna"), 0.2f, {21.8f, 6.f, 6.f}, {Metal, UsoTags::Linterna});
		Lleva(A(TEXT("Grabadora"), TEXT("Grabadora"), 0.3f, {11.f, 6.2f, 2.5f}, {APilas, UsoTags::Grabadora}), TEXT("Pila"), 0.8f, 1.f / 420.f);
		Lleva(A(TEXT("SensorDeMovimiento"), TEXT("Sensor de movimiento"), 0.3f, {4.f, 7.f, 10.f}, {APilas, Sensor}), TEXT("Pila"), 0.9f, 1.f / 900.f);
		Lleva(A(TEXT("Handy"), TEXT("Handy"), 0.4f, {3.f, 5.6f, 24.f}, {APilas, UsoTags::Handy}), TEXT("Pila"), 0.7f, 1.f / 500.f);

		// Bolsos y muebles sueltos
		auto Arde = [&A](const TCHAR* Id, const TCHAR* Nombre, float Masa, FVector Tamano, float Quema, int32 Capacidad = 0) -> FFilaObjeto&
		{
			FFilaObjeto& F = A(Id, Nombre, Masa, Tamano, {Inflamable});
			F.Quema = Quema;
			F.Capacidad = Capacidad;
			if (Capacidad > 0) F.Propiedades.AddTag(Contenedor);
			return F;
		};
		Arde(TEXT("Bolso"), TEXT("Bolso"), 1.06f, {40.f, 24.f, 24.f}, 26.f, 8);
		Arde(TEXT("Mochila"), TEXT("Mochila"), 1.5f, {18.f, 30.f, 46.2f}, 26.f, 10);
		Arde(TEXT("Almohada"), TEXT("Almohada"), 0.5f, {42.f, 64.f, 14.f}, 18.f);
		Arde(TEXT("Almohadon"), TEXT("Almohadón"), 0.5f, {17.f, 43.f, 37.f}, 18.f);
		Arde(TEXT("Silla"), TEXT("Silla"), 5.f, {42.f, 42.f, 89.f}, 40.f);
		Arde(TEXT("SillaAlta"), TEXT("Silla alta"), 5.f, {36.f, 36.f, 104.f}, 40.f);
		Arde(TEXT("Caja"), TEXT("Caja"), 6.f, {34.f, 34.f, 28.f}, 20.f);
		Arde(TEXT("CajaChica"), TEXT("Caja chica"), 0.47f, {28.f, 28.f, 22.f}, 14.f);
		Arde(TEXT("CajonDeMadera"), TEXT("Cajón de madera"), 2.04f, {42.f, 42.f, 42.f}, 34.f);
		A(TEXT("Maceta"), TEXT("Maceta"), 6.f, {44.f, 44.f, 100.f}, {});
		A(TEXT("Pelota"), TEXT("Pelota"), 0.5f, {28.f, 28.f, 28.f}, {});

		A(TEXT("Conserva"), TEXT("Conserva"), 0.45f, {9.f, 9.f, 12.f}, {});
		Arde(TEXT("CucharaDeMadera"), TEXT("Cuchara de madera"), 0.1f, {30.f, 6.f, 2.f}, 12.f);
		// Lo que antes era decoración y ahora también se agarra
		A(TEXT("Notebook"), TEXT("Notebook"), 2.f, {33.f, 24.f, 22.f}, {});
		A(TEXT("Utiles"), TEXT("Útiles"), 0.3f, {12.f, 12.f, 14.f}, {});
		A(TEXT("Despertador"), TEXT("Despertador"), 0.4f, {12.f, 6.f, 14.f}, {});
		A(TEXT("Radiograbador"), TEXT("Radiograbador"), 3.f, {45.f, 14.f, 24.f}, {});
		A(TEXT("RadioVieja"), TEXT("Radio vieja"), 3.f, {30.f, 18.f, 20.f}, {});
		A(TEXT("Florero"), TEXT("Florero"), 1.5f, {16.f, 16.f, 30.f}, {});
		A(TEXT("Televisor"), TEXT("Televisor"), 11.f, {60.f, 45.f, 45.f}, {});
		A(TEXT("Botellas"), TEXT("Botellas"), 2.f, {24.f, 10.f, 32.f}, {});
		A(TEXT("Lavandina"), TEXT("Lavandina"), 1.f, {12.f, 8.f, 26.f}, {});
		A(TEXT("Botiquin"), TEXT("Botiquín"), 1.f, {28.f, 20.f, 10.f}, {});
		A(TEXT("Plantita"), TEXT("Plantita"), 2.f, {25.f, 25.f, 40.f}, {});
		A(TEXT("CajonPlastico"), TEXT("Cajón de plástico"), 1.5f, {40.f, 30.f, 25.f}, {});
		A(TEXT("JuegoDeTe"), TEXT("Juego de té"), 1.5f, {35.f, 25.f, 18.f}, {});
		A(TEXT("RelojDePared"), TEXT("Reloj de pared"), 0.8f, {30.f, 5.f, 30.f}, {});
		A(TEXT("Neumatico"), TEXT("Neumático"), 9.f, {60.f, 60.f, 18.f}, {});
		A(TEXT("CajaHerramientas"), TEXT("Caja de herramientas"), 6.f, {45.f, 22.f, 22.f}, {});
		A(TEXT("Sarten"), TEXT("Sartén"), 1.f, {40.f, 26.f, 6.f}, {});
		A(TEXT("Bol"), TEXT("Bol"), 0.5f, {22.f, 22.f, 9.f}, {});
		A(TEXT("Limon"), TEXT("Limón"), 0.12f, {7.f, 6.f, 6.f}, {});
		A(TEXT("Cebolla"), TEXT("Cebolla"), 0.15f, {8.f, 8.f, 8.f}, {});
		A(TEXT("Escobilla"), TEXT("Escobilla"), 0.4f, {12.f, 12.f, 38.f}, {});
		Arde(TEXT("Carpeta"), TEXT("Carpeta"), 0.5f, {30.f, 25.f, 5.f}, 15.f);
		Arde(TEXT("Libros"), TEXT("Libros"), 3.f, {40.f, 20.f, 28.f}, 15.f);
		Arde(TEXT("Cuadro"), TEXT("Cuadro"), 1.f, {50.f, 4.f, 40.f}, 15.f);
		Arde(TEXT("Portarretrato"), TEXT("Portarretrato"), 0.4f, {18.f, 8.f, 22.f}, 15.f);
		Arde(TEXT("BolsaDeBasura"), TEXT("Bolsa de basura"), 2.f, {45.f, 45.f, 50.f}, 15.f);
		Arde(TEXT("Medialuna"), TEXT("Medialuna"), 0.08f, {14.f, 9.f, 5.f}, 15.f);
		Arde(TEXT("Tabla"), TEXT("Tabla de cortar"), 0.8f, {40.f, 24.f, 2.f}, 15.f);
		Arde(TEXT("PapelHigienico"), TEXT("Papel higiénico"), 0.15f, {12.f, 12.f, 11.f}, 15.f);
		return M;
	}
}

const TMap<FName, FFilaObjeto>& Catalogo::Defectos()
{
	static const TMap<FName, FFilaObjeto> M = ArmarCatalogo();
	return M;
}

const FFilaObjeto& Catalogo::Buscar(FName Tipo)
{
	if (const UDataTable* T = GetDefault<UAjustesMecanicas>()->TablaObjetos.LoadSynchronous())
	{
		if (const FFilaObjeto* F = T->FindRow<FFilaObjeto>(Tipo, TEXT("Catalogo"), false)) return *F;
	}
	if (const FFilaObjeto* F = Defectos().Find(Tipo)) return *F;
	static const FFilaObjeto Nada = FFilaObjeto();
	return Nada;
}

FName Catalogo::TipoDe(const FString& Nombre)
{
	static const TCHAR* Con = TEXT("áéíóúüñÁÉÍÓÚÑ");
	static const TCHAR* Sin = TEXT("aeiouunAEIOUN");
	FString R;
	bool bMayuscula = true;
	for (TCHAR C : Nombre)
	{
		if (C == TEXT('(')) break;
		if (const TCHAR* P = FCString::Strchr(Con, C)) C = Sin[P - Con];
		if (!FChar::IsAlnum(C)) { bMayuscula = true; continue; }
		R.AppendChar(bMayuscula ? FChar::ToUpper(C) : C);
		bMayuscula = false;
	}
	return FName(*R);
}
