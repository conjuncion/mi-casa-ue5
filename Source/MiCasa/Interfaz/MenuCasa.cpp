#include "Interfaz/MenuCasa.h"

#include "Casa/CuadraCasa.h"
#include "EngineUtils.h"
#include "Brushes/SlateColorBrush.h"
#include "Engine/Console.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/IInputProcessor.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Interfaz/AjustesCasa.h"
#include "Interfaz/GuardadoCasa.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Nucleo/EstadoCasa.h"
#include "Nucleo/ModoCasa.h"
#include "Sound/SoundClass.h"
#include "Sound/SoundMix.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SViewport.h"
#include "Widgets/Text/STextBlock.h"

static TAutoConsoleVariable<int32> CVarMenuEnEditor(TEXT("casa.MenuEnEditor"), 0,
	TEXT("1: el menú de inicio también aparece al probar dentro del editor."));

namespace MenuCasaPriv
{
	static const TCHAR* const Mapa = TEXT("/Game/MiCasa/Mapas/L_Casa");
	static const FLinearColor Crema(0.84f, 0.78f, 0.66f, 1.f);
	static const FLinearColor Apagado(0.84f, 0.78f, 0.66f, 0.55f);
	constexpr float AnchoValor = 300.f;

	static const FSlateBrush* Liso()
	{
		static const FSlateColorBrush B(FLinearColor::White);
		return &B;
	}

	static FSlateFontInfo Letra(const ANSICHAR* Peso, int32 Cuerpo)
	{
		return FCoreStyle::GetDefaultFontStyle(Peso, Cuerpo);
	}

	static FText T(const TCHAR* S) { return FText::FromString(S); }
}

/* ---- una fila: texto, valor y qué hace. Sirve con ratón, teclado y joystick ---- */

class SFilaCasa : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SFilaCasa) : _Cuerpo(15) {}
		SLATE_ARGUMENT(FText, Texto)
		SLATE_ARGUMENT(int32, Cuerpo)
		SLATE_ATTRIBUTE(FText, Valor)
		SLATE_ARGUMENT(TFunction<void(int32)>, Cambiar)
		SLATE_ARGUMENT(TFunction<void()>, Aceptar)
	SLATE_END_ARGS()

	void Construct(const FArguments& A)
	{
		using namespace MenuCasaPriv;
		Cambiar = A._Cambiar;
		Aceptar = A._Aceptar;
		const TSharedRef<SHorizontalBox> Caja = SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
			[
				SNew(STextBlock).Text(A._Texto).Font(Letra("Regular", A._Cuerpo)).AutoWrapText(true).ColorAndOpacity(this, &SFilaCasa::ColorTexto)
			];
		if (A._Valor.IsSet())
		{
			const TAttribute<FText> Valor = A._Valor;
			const bool bFlechas = static_cast<bool>(Cambiar);
			Caja->AddSlot().AutoWidth().VAlign(VAlign_Center)
			[
				SNew(SBox).WidthOverride(AnchoValor)
				[
					SNew(STextBlock).Justification(ETextJustify::Center).Font(Letra("Regular", A._Cuerpo)).ColorAndOpacity(this, &SFilaCasa::ColorTexto)
					.Text_Lambda([Valor, bFlechas] { return bFlechas ? FText::Format(INVTEXT("<   {0}   >"), Valor.Get()) : Valor.Get(); })
				]
			];
		}
		ChildSlot
		[
			SNew(SBorder).BorderImage(Liso()).BorderBackgroundColor(this, &SFilaCasa::ColorFondo).Padding(FMargin(14.f, 6.f))[Caja]
		];
	}

	virtual bool SupportsKeyboardFocus() const override { return true; }

	virtual FReply OnKeyDown(const FGeometry& G, const FKeyEvent& E) override
	{
		if (FSlateApplication::Get().GetNavigationActionFromKey(E) != EUINavigationAction::Accept) return SCompoundWidget::OnKeyDown(G, E);
		if (!E.IsRepeat()) Hacer(1);
		return FReply::Handled();
	}

	virtual FNavigationReply OnNavigation(const FGeometry& G, const FNavigationEvent& E) override
	{
		const EUINavigation N = E.GetNavigationType();
		if (Cambiar && (N == EUINavigation::Left || N == EUINavigation::Right))
		{
			Hacer(N == EUINavigation::Left ? -1 : 1);
			return FNavigationReply::Stop();
		}
		return SCompoundWidget::OnNavigation(G, E);
	}

	virtual FReply OnMouseButtonDown(const FGeometry& G, const FPointerEvent& E) override
	{
		if (E.GetEffectingButton() != EKeys::LeftMouseButton) return FReply::Unhandled();
		const float X = static_cast<float>(G.AbsoluteToLocal(E.GetScreenSpacePosition()).X);
		const float Izq = static_cast<float>(G.GetLocalSize().X) - 14.f - MenuCasaPriv::AnchoValor;
		// El foco va antes: la acción puede cambiar de página y soltar esta fila.
		FSlateApplication::Get().SetAllUserFocus(AsShared(), EFocusCause::Mouse);
		if (Aceptar || X >= Izq) Hacer(X < Izq + MenuCasaPriv::AnchoValor * 0.5f ? -1 : 1);
		return FReply::Handled();
	}

	virtual FReply OnMouseButtonDoubleClick(const FGeometry& G, const FPointerEvent& E) override { return OnMouseButtonDown(G, E); }

private:
	void Hacer(int32 Hacia)
	{
		const TSharedRef<SWidget> Yo = AsShared();
		const TFunction<void()> FAceptar = Aceptar;
		const TFunction<void(int32)> FCambiar = Cambiar;
		if (FAceptar) FAceptar();
		else if (FCambiar) FCambiar(Hacia);
	}

	bool Elegida() const { return HasKeyboardFocus() || HasAnyUserFocus().IsSet() || IsHovered(); }
	FSlateColor ColorTexto() const { return Elegida() || (!Aceptar && !Cambiar) ? MenuCasaPriv::Crema : MenuCasaPriv::Apagado; }
	FSlateColor ColorFondo() const { return FLinearColor(0.84f, 0.78f, 0.66f, Elegida() ? 0.08f : 0.f); }

	TFunction<void(int32)> Cambiar;
	TFunction<void()> Aceptar;
};

/* ---- el menú ---- */

class SMenuCasa : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SMenuCasa) {}
		SLATE_ARGUMENT(TWeakObjectPtr<UMenuCasa>, Dueno)
	SLATE_END_ARGS()

	void Construct(const FArguments& A)
	{
		Dueno = A._Dueno;
		const UGameUserSettings& G = UAjustesCasa::Mis();
		Medida = G.GetScreenResolution();
		Modo = G.GetFullscreenMode();
		ChildSlot[SNullWidget::NullWidget];
	}

	virtual bool SupportsKeyboardFocus() const override { return true; }
	/** Los clics en el fondo no llegan al juego. */
	virtual FReply OnMouseButtonDown(const FGeometry&, const FPointerEvent&) override { return FReply::Handled(); }

	void Enfocar()
	{
		if (const TSharedPtr<SWidget> W = Primera.Pin()) FSlateApplication::Get().SetAllUserFocus(W, EFocusCause::Navigation);
	}

	void Ir(EPaginaCasa Pagina)
	{
		using namespace MenuCasaPriv;
		UMenuCasa* D = Dueno.Get();
		if (!D) return;
		const TWeakObjectPtr<UMenuCasa> M = Dueno;
		// Mientras se rearma la página el foco queda en el menú, que no se destruye.
		if (HasFocusedDescendants()) FSlateApplication::Get().SetAllUserFocus(AsShared(), EFocusCause::SetDirectly);
		Primera.Reset();
		Lista = SNew(SScrollBox).ScrollWhenFocusChanges(EScrollWhenFocusChanges::AnimatedScroll);
		auto Pasar = [M](EPaginaCasa P) { return TFunction<void()>([M, P] { if (M.IsValid()) M->Mostrar(P); }); };
		auto Volver = [this, M] { Boton(TEXT("Volver"), [M] { if (M.IsValid()) M->Atras(); }); };
		FText Titulo;
		float Ancho = 760.f;

		switch (Pagina)
		{
		case EPaginaCasa::Principal:
			Titulo = T(TEXT("Mi casa"));
			Ancho = 460.f;
			if (UGuardadoCasa::Hay())
			{
				Boton(TEXT("Seguir"), [M] { if (M.IsValid()) M->Seguir(); });
				Boton(TEXT("Seguir con amigos"), [M] { if (M.IsValid()) M->Crear(true); });
			}
			Boton(TEXT("Jugar solo"), [M] { if (M.IsValid()) M->JugarSolo(); });
			Boton(TEXT("Crear partida"), [M] { if (M.IsValid()) M->Crear(false); });
			Boton(TEXT("Entrar a una partida"), Pasar(EPaginaCasa::Entrar));
			Boton(TEXT("Ajustes"), Pasar(EPaginaCasa::Ajustes));
			Boton(TEXT("Salir"), [M] { if (M.IsValid()) M->Salir(); });
			if (UGuardadoCasa::Hay()) Nota(T(TEXT("Una partida nueva reemplaza a la guardada recién en el primer amanecer.")));
			break;

		case EPaginaCasa::Pausa:
			Titulo = T(TEXT("Pausa"));
			Ancho = 460.f;
			Boton(TEXT("Seguir"), [M] { if (M.IsValid()) M->Cerrar(); });
			Boton(TEXT("Ajustes"), Pasar(EPaginaCasa::Ajustes));
			Boton(TEXT("Volver al inicio"), [M] { if (M.IsValid()) M->VolverAlInicio(); });
			Boton(TEXT("Salir del juego"), [M] { if (M.IsValid()) M->Salir(); });
			Nota(T(TEXT("Se guarda solo, al amanecer.")));
			break;

		case EPaginaCasa::Entrar:
			Titulo = T(TEXT("Entrar a una partida"));
			PaginaEntrar();
			Volver();
			break;

		case EPaginaCasa::Ajustes:
			Titulo = T(TEXT("Ajustes"));
			Ancho = 460.f;
			Boton(TEXT("Pantalla y calidad"), Pasar(EPaginaCasa::AjPantalla));
			Boton(TEXT("Imagen y percepción"), Pasar(EPaginaCasa::AjImagen));
			Boton(TEXT("Sonido y subtítulos"), Pasar(EPaginaCasa::AjSonido));
			Boton(TEXT("Lluvia"), Pasar(EPaginaCasa::AjLluvia));
			Boton(TEXT("Ratón y joystick"), Pasar(EPaginaCasa::AjControles));
			Boton(TEXT("Teclas"), Pasar(EPaginaCasa::AjTeclas));
			Volver();
			break;

		case EPaginaCasa::AjPantalla:
			Titulo = T(TEXT("Pantalla y calidad"));
			PaginaPantalla();
			Volver();
			break;

		case EPaginaCasa::AjImagen:
			Titulo = T(TEXT("Imagen y percepción"));
			Numero(TEXT("Campo de visión"), &FOpcionesCasa::CampoVision, 70.f, 100.f, 1.f, 1.f, TEXT("°"));
			Numero(TEXT("Brillo"), &FOpcionesCasa::Brillo, -1.f, 1.f, 0.1f, 100.f, TEXT(" %"), true);
			Numero(TEXT("Grano"), &FOpcionesCasa::Grano, 0.f, 2.f, 0.1f, 100.f, TEXT(" %"));
			SiNo(TEXT("Ojo de peligro"), &FOpcionesCasa::bOjo);
			Nota(T(TEXT("Cómo cambia lo que ves y oís con el miedo, el cansancio y otras cosas. A veces se equivoca.")));
			Numero(TEXT("Visión alterada"), &FOpcionesCasa::PercepcionVision, 0.f, 1.f, 0.1f, 100.f, TEXT(" %"));
			Numero(TEXT("Oído alterado"), &FOpcionesCasa::PercepcionOido, 0.f, 1.f, 0.1f, 100.f, TEXT(" %"));
			Numero(TEXT("Ruidos que quizá no fueron"), &FOpcionesCasa::RuidosFalsos, 0.f, 1.f, 0.1f, 100.f, TEXT(" %"));
			Volver();
			break;

		case EPaginaCasa::AjLluvia:
			Titulo = T(TEXT("Lluvia"));
			Opcion(TEXT("Cuándo llueve"), []
				{
					static const TCHAR* N[] = {TEXT("según la noche"), TEXT("nunca"), TEXT("garúa"), TEXT("lluvia"), TEXT("tormenta")};
					return T(N[FMath::Clamp(FMath::RoundToInt(UAjustesCasa::Mis().Op.LluviaModo), 0, 4)]);
				},
				[this](int32 D)
				{
					float& V = UAjustesCasa::Mis().Op.LluviaModo;
					V = static_cast<float>((FMath::RoundToInt(V) + D + 5) % 5);
					Aplicar(false);
				});
			Opcion(TEXT("Ahora"), [M]
				{
					const UWorld* W = M.IsValid() ? M->GetWorld() : nullptr;
					if (!W) return T(TEXT("—"));
					for (TActorIterator<ACuadraCasa> It(W); It; ++It)
					{
						return FText::FromString(FString::Printf(TEXT("llueve %d %%   ·   charcos %d %%"), FMath::RoundToInt(It->Lluvia * 100.f), FMath::RoundToInt(It->Mojado * 100.f)));
					}
					return T(TEXT("—"));
				}, [](int32) {});
			Numero(TEXT("Cantidad de gotas"), &FOpcionesCasa::LluviaGotas, 0.2f, 1.5f, 0.1f, 100.f, TEXT(" %"));
			Numero(TEXT("Tamaño de los charcos"), &FOpcionesCasa::LluviaCharcos, 0.f, 1.5f, 0.1f, 100.f, TEXT(" %"));
			Numero(TEXT("Ondas en el agua"), &FOpcionesCasa::LluviaOndas, 0.f, 1.5f, 0.1f, 100.f, TEXT(" %"));
			Numero(TEXT("Volumen de la lluvia"), &FOpcionesCasa::LluviaVolumen, 0.f, 1.f, 0.1f, 100.f, TEXT(" %"));
			Nota(T(TEXT("Cuándo llueve lo decide quien creó la partida. Lo demás es sólo tuyo.")));
			Volver();
			break;

		case EPaginaCasa::AjSonido:
			Titulo = T(TEXT("Sonido y subtítulos"));
			Numero(TEXT("Volumen general"), &FOpcionesCasa::VolumenGeneral, 0.f, 1.f, 0.05f, 100.f, TEXT(" %"));
			Numero(TEXT("Música"), &FOpcionesCasa::VolumenMusica, 0.f, 1.f, 0.05f, 100.f, TEXT(" %"));
			Numero(TEXT("Efectos"), &FOpcionesCasa::VolumenEfectos, 0.f, 1.f, 0.05f, 100.f, TEXT(" %"));
			Numero(TEXT("Voces"), &FOpcionesCasa::VolumenVoces, 0.f, 1.f, 0.05f, 100.f, TEXT(" %"));
			SiNo(TEXT("Subtítulos"), &FOpcionesCasa::bSubtitulos);
			Volver();
			break;

		case EPaginaCasa::AjControles:
			Titulo = T(TEXT("Ratón y joystick"));
			Numero(TEXT("Sensibilidad"), &FOpcionesCasa::Sensibilidad, 0.1f, 4.f, 0.1f, 100.f, TEXT(" %"));
			SiNo(TEXT("Invertir arriba y abajo"), &FOpcionesCasa::bInvertirY);
			Volver();
			break;

		case EPaginaCasa::AjTeclas:
			Titulo = T(TEXT("Teclas"));
			PaginaTeclas();
			Volver();
			break;

		case EPaginaCasa::Cuaderno:
			Titulo = T(TEXT("Cuaderno"));
			PaginaCuaderno();
			break;

		default:
			break;
		}

		ChildSlot
		[
			SNew(SBorder).BorderImage(Liso()).BorderBackgroundColor(FLinearColor(0.008f, 0.007f, 0.006f, 0.82f)).Padding(FMargin(110.f, 90.f, 60.f, 60.f)).HAlign(HAlign_Left)
			[
				SNew(SBox).WidthOverride(Ancho)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(14.f, 0.f, 0.f, 26.f)
					[
						SNew(STextBlock).Text(Titulo).Font(Letra("Light", 34)).ColorAndOpacity(Crema)
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(14.f, 0.f, 0.f, 12.f)
					[
						SNew(STextBlock).Font(Letra("Regular", 13)).AutoWrapText(true).ColorAndOpacity(Crema)
						.Text_Lambda([M] { return M.IsValid() ? M->GetAviso() : FText::GetEmpty(); })
						.Visibility_Lambda([M] { return M.IsValid() && !M->GetAviso().IsEmpty() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
					]
					+ SVerticalBox::Slot().FillHeight(1.f)[Lista.ToSharedRef()]
				]
			]
		];
	}

private:
	void Agregar(const TSharedRef<SWidget>& W)
	{
		Lista->AddSlot().Padding(FMargin(0.f, 1.f))[W];
		if (!Primera.IsValid()) Primera = W;
	}

	void Boton(const TCHAR* Texto, TFunction<void()> F)
	{
		Agregar(SNew(SFilaCasa).Texto(MenuCasaPriv::T(Texto)).Cuerpo(18).Aceptar(MoveTemp(F)));
	}

	/** Fila sin acción: se puede recorrer, y así el joystick también desplaza el texto. */
	void Nota(const FText& Texto)
	{
		Lista->AddSlot().Padding(FMargin(0.f, 6.f))[SNew(SFilaCasa).Texto(Texto).Cuerpo(13)];
	}

	void Opcion(const TCHAR* Texto, TFunction<FText()> Lee, TFunction<void(int32)> Pone)
	{
		Agregar(SNew(SFilaCasa).Texto(MenuCasaPriv::T(Texto)).Cambiar(MoveTemp(Pone))
			.Valor(TAttribute<FText>::Create(TAttribute<FText>::FGetter::CreateLambda([Lee = MoveTemp(Lee)] { return Lee(); }))));
	}

	void Aplicar(bool bImagen) const
	{
		if (UMenuCasa* D = Dueno.Get()) D->Aplicar(bImagen);
	}

	void Numero(const TCHAR* Texto, float FOpcionesCasa::*Campo, float Min, float Max, float Paso, float Por, const TCHAR* Unidad, bool bImagen = false)
	{
		const FString U = Unidad;
		Opcion(Texto,
			[Campo, Por, U] { return FText::FromString(FString::Printf(TEXT("%d%s"), FMath::RoundToInt(UAjustesCasa::Mis().Op.*Campo * Por), *U)); },
			[this, Campo, Min, Max, Paso, bImagen](int32 D)
			{
				float& V = UAjustesCasa::Mis().Op.*Campo;
				V = FMath::Clamp(FMath::RoundToFloat(V / Paso + static_cast<float>(D)) * Paso, Min, Max);
				Aplicar(bImagen);
			});
	}

	void SiNo(const TCHAR* Texto, bool FOpcionesCasa::*Campo, bool bImagen = false)
	{
		Opcion(Texto,
			[Campo] { return MenuCasaPriv::T(UAjustesCasa::Mis().Op.*Campo ? TEXT("sí") : TEXT("no")); },
			[this, Campo, bImagen](int32)
			{
				bool& b = UAjustesCasa::Mis().Op.*Campo;
				b = !b;
				Aplicar(bImagen);
			});
	}

	void PaginaPantalla()
	{
		using MenuCasaPriv::T;
		Medidas.Reset();
		UKismetSystemLibrary::GetSupportedFullscreenResolutions(Medidas);
		Medidas.AddUnique(UAjustesCasa::Mis().GetDesktopResolution());
		Medidas.AddUnique(Medida);
		Medidas.RemoveAll([](const FIntPoint& R) { return R.X < 640 || R.Y < 480; });
		Medidas.Sort([](const FIntPoint& A, const FIntPoint& B) { return A.X != B.X ? A.X < B.X : A.Y < B.Y; });

		Opcion(TEXT("Resolución"),
			[this] { return FText::FromString(FString::Printf(TEXT("%d × %d"), Medida.X, Medida.Y)); },
			[this](int32 D)
			{
				if (Medidas.Num() == 0) return;
				const int32 i = FMath::Max(0, Medidas.IndexOfByKey(Medida));
				Medida = Medidas[(i + D + Medidas.Num()) % Medidas.Num()];
			});
		Opcion(TEXT("Modo"),
			[this] { return T(Modo == EWindowMode::Fullscreen ? TEXT("pantalla completa") : Modo == EWindowMode::WindowedFullscreen ? TEXT("sin bordes") : TEXT("ventana")); },
			[this](int32 D) { Modo = EWindowMode::ConvertIntToWindowMode((static_cast<int32>(Modo) + D + 3) % 3); });
		Boton(TEXT("Aplicar resolución y modo"), [this]
		{
			UAjustesCasa& A = UAjustesCasa::Mis();
			A.SetScreenResolution(Medida);
			A.SetFullscreenMode(Modo);
			A.ApplyResolutionSettings(false);
			A.ConfirmVideoMode();
			A.SaveSettings();
		});

		Opcion(TEXT("Calidad"), []
			{
				static const TCHAR* N[] = {TEXT("baja"), TEXT("media"), TEXT("alta"), TEXT("ultra")};
				const UAjustesCasa& A = UAjustesCasa::Mis();
				const TCHAR* Nombre = N[FMath::Clamp(A.Nivel(), 0, 3)];
				return A.Op.Calidad == ECalidadCasa::Automatica ? FText::Format(INVTEXT("automática ({0})"), T(Nombre)) : T(Nombre);
			},
			[this](int32 D)
			{
				UAjustesCasa& A = UAjustesCasa::Mis();
				A.Op.Calidad = static_cast<ECalidadCasa>((static_cast<int32>(A.Op.Calidad) + D + 5) % 5);
				A.Medir();
				Aplicar(true);
			});
		Opcion(TEXT("Resolución interna"),
			[] { const float E = UAjustesCasa::Mis().Op.Escala; return E <= 0.f ? T(TEXT("según la calidad")) : FText::FromString(FString::Printf(TEXT("%d %%"), FMath::RoundToInt(E))); },
			[this](int32 D)
			{
				// 0 (según la calidad), 50, 55 … 100, en ronda.
				float& E = UAjustesCasa::Mis().Op.Escala;
				const int32 i = E <= 0.f ? 0 : FMath::RoundToInt((E - 50.f) / 5.f) + 1;
				const int32 j = (i + D + 12) % 12;
				E = j == 0 ? 0.f : 45.f + 5.f * j;
				Aplicar(true);
			});
		Opcion(TEXT("Tope de cuadros"),
			[] { const int32 F = FMath::RoundToInt(UAjustesCasa::Mis().GetFrameRateLimit()); return F <= 0 ? T(TEXT("sin tope")) : FText::AsNumber(F); },
			[this](int32 D)
			{
				static const int32 Topes[] = {0, 30, 45, 60, 75, 90, 120, 144, 165, 240};
				UAjustesCasa& A = UAjustesCasa::Mis();
				const int32 F = FMath::RoundToInt(A.GetFrameRateLimit());
				constexpr int32 Cuantos = UE_ARRAY_COUNT(Topes);
				int32 i = 0;
				for (int32 k = 0; k < Cuantos; ++k) if (Topes[k] <= F) i = k;
				A.SetFrameRateLimit(static_cast<float>(Topes[(i + D + Cuantos) % Cuantos]));
				Aplicar(true);
			});
		Opcion(TEXT("Sincronía vertical"),
			[] { return T(UAjustesCasa::Mis().IsVSyncEnabled() ? TEXT("sí") : TEXT("no")); },
			[this](int32) { UAjustesCasa& A = UAjustesCasa::Mis(); A.SetVSyncEnabled(!A.IsVSyncEnabled()); Aplicar(true); });
		Opcion(TEXT("Trazado por hardware"),
			[] { const UAjustesCasa& A = UAjustesCasa::Mis(); return T(!A.PuedeTrazado() ? TEXT("sólo en ultra") : A.Op.bTrazado ? TEXT("sí") : TEXT("no")); },
			[this](int32) { UAjustesCasa& A = UAjustesCasa::Mis(); if (A.PuedeTrazado()) { A.Op.bTrazado = !A.Op.bTrazado; Aplicar(true); } });
		Boton(TEXT("Medir la placa de nuevo"), [this]
		{
			UAjustesCasa& A = UAjustesCasa::Mis();
			A.Op.Calidad = ECalidadCasa::Automatica;
			A.Medir(true);
			Aplicar(true);
		});
		Nota(T(TEXT("La calidad cambia la nitidez y el costo. La oscuridad, la niebla y los escondites son iguales para todos.")));
	}

	void PaginaTeclas()
	{
		const TWeakObjectPtr<UMenuCasa> M = Dueno;
		Nota(MenuCasaPriv::T(TEXT("Elegí una fila y apretá la tecla nueva. Escape cancela. Si ya estaba en uso, se intercambian.")));
		const TArray<FTeclaCasa>& L = UAjustesCasa::Catalogo();
		for (int32 i = 0; i < L.Num(); ++i)
		{
			Agregar(SNew(SFilaCasa).Texto(MenuCasaPriv::T(L[i].Nombre))
				.Aceptar([M, i] { if (M.IsValid()) M->EsperarTecla(i); })
				.Valor(TAttribute<FText>::Create(TAttribute<FText>::FGetter::CreateLambda([M, i]
				{
					if (M.IsValid() && M->Esperando() == i) return MenuCasaPriv::T(TEXT("…"));
					const FTeclaCasa& K = UAjustesCasa::Catalogo()[i];
					return UAjustesCasa::Tecla(K.Accion, K.PorDefecto).GetDisplayName();
				}))));
		}
		Boton(TEXT("Volver a las de fábrica"), [] { UAjustesCasa::Mis().TeclasDeFabrica(); });
	}

	void PaginaEntrar()
	{
		using namespace MenuCasaPriv;
		const TWeakObjectPtr<UMenuCasa> M = Dueno;
		Nota(T(TEXT("Dirección IP de quien creó la partida. Fuera de la misma red tiene que abrir el puerto 7777 (UDP).")));
		const TSharedRef<SEditableTextBox> Caja = SNew(SEditableTextBox).Font(Letra("Regular", 18)).HintText(T(TEXT("192.168.0.10"))).Padding(FMargin(12.f, 8.f))
			.ForegroundColor(FLinearColor::Black).SelectAllTextWhenFocused(true)
			.OnTextCommitted_Lambda([M](const FText& X, ETextCommit::Type C) { if (C == ETextCommit::OnEnter && M.IsValid()) M->Entrar(X.ToString()); });
		Agregar(Caja);
		Boton(TEXT("Entrar"), [M, Caja] { if (M.IsValid()) M->Entrar(Caja->GetText().ToString()); });
	}

	void PaginaCuaderno()
	{
		using namespace MenuCasaPriv;
		const TWeakObjectPtr<UMenuCasa> M = Dueno;
		Boton(TEXT("Cerrar"), [M] { if (M.IsValid()) M->Cerrar(); });
		const AEstadoCasa* S = AEstadoCasa::De(Dueno.Get());
		if (S)
		{
			const int32 Min = FMath::FloorToInt(S->Hora() * 12.f) * 5;
			const FString Cuando = S->GetNoche() > 0 ? FString::Printf(TEXT("Noche %d"), S->GetNoche()) : FString(TEXT("Primer día"));
			Nota(FText::FromString(FString::Printf(TEXT("%s · %02d:%02d"), *Cuando, (Min / 60) % 24, Min % 60)));
			if (S->Cuaderno.Num() == 0) Nota(T(TEXT("Todavía nada. Sólo una sensación.")));
			for (int32 i = S->Cuaderno.Num() - 1; i >= 0; --i) Nota(FText::FromString(S->Cuaderno[i]));
			if (S->Pruebas.Num() >= 4) Nota(T(TEXT("Alcanza. El teléfono del kiosco, antes de que oscurezca.")));
		}
		Nota(T(TEXT("Reglas de la casa\n")
			TEXT("1. A las diez se cierra. Después, cada uno en su pieza.\n")
			TEXT("2. Adentro no se corre. Se escucha todo.\n")
			TEXT("3. La llave de la luz no se toca.\n")
			TEXT("4. Si se corta la luz, se espera en la pieza.\n")
			TEXT("5. La puerta del fondo de la cocina no se abre. Es la humedad.")));
		Nota(T(TEXT("Con otra letra: Mientras silba, está tranquilo. Si deja de silbar, escondete.")));
	}

	TWeakObjectPtr<UMenuCasa> Dueno;
	TSharedPtr<SScrollBox> Lista;
	TWeakPtr<SWidget> Primera;
	TArray<FIntPoint> Medidas;
	FIntPoint Medida = FIntPoint(1920, 1080);
	EWindowMode::Type Modo = EWindowMode::WindowedFullscreen;
};

/* ---- entrada: se mira antes que el juego y que Slate ---- */

class FEntradaMenuCasa : public IInputProcessor
{
public:
	explicit FEntradaMenuCasa(UMenuCasa* InDueno) : Dueno(InDueno) {}
	virtual void Tick(const float, FSlateApplication&, TSharedRef<ICursor>) override {}
	virtual bool HandleKeyDownEvent(FSlateApplication&, const FKeyEvent& E) override { return Pasar(E.GetKey(), E.IsRepeat()); }
	virtual bool HandleMouseButtonDownEvent(FSlateApplication&, const FPointerEvent& E) override { return Pasar(E.GetEffectingButton(), false); }

private:
	bool Pasar(const FKey& K, bool bRepetida) const
	{
		UMenuCasa* D = Dueno.Get();
		return D && D->AlPulsar(K, bRepetida);
	}
	TWeakObjectPtr<UMenuCasa> Dueno;
};

/* ---- subsistema ---- */

bool UMenuCasa::ShouldCreateSubsystem(UObject* Afuera) const
{
	return !IsRunningDedicatedServer() && !IsRunningCommandlet() && Super::ShouldCreateSubsystem(Afuera);
}

UMenuCasa* UMenuCasa::De(const UObject* Contexto)
{
	const UWorld* W = Contexto ? Contexto->GetWorld() : nullptr;
	const UGameInstance* G = W ? W->GetGameInstance() : nullptr;
	return G ? G->GetSubsystem<UMenuCasa>() : nullptr;
}

void UMenuCasa::Initialize(FSubsystemCollectionBase& Coleccion)
{
	Super::Initialize(Coleccion);
	Reloj = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &UMenuCasa::Latido));
	if (FSlateApplication::IsInitialized())
	{
		Entrada = MakeShared<FEntradaMenuCasa>(this);
		FSlateApplication::Get().RegisterInputPreProcessor(Entrada);
	}
	if (GEngine)
	{
		OyeRed = GEngine->OnNetworkFailure().AddUObject(this, &UMenuCasa::FallaRed);
		OyeViaje = GEngine->OnTravelFailure().AddUObject(this, &UMenuCasa::FallaViaje);
	}
}

void UMenuCasa::Deinitialize()
{
	FTSTicker::GetCoreTicker().RemoveTicker(Reloj);
	if (Entrada.IsValid() && FSlateApplication::IsInitialized()) FSlateApplication::Get().UnregisterInputPreProcessor(Entrada);
	Entrada.Reset();
	if (GEngine)
	{
		GEngine->OnNetworkFailure().Remove(OyeRed);
		GEngine->OnTravelFailure().Remove(OyeViaje);
	}
	UGameViewportClient* V = GetGameInstance()->GetGameViewportClient();
	if (Menu.IsValid() && V) V->RemoveViewportWidgetContent(Menu.ToSharedRef());
	Menu.Reset();
	Super::Deinitialize();
}

bool UMenuCasa::Latido(float)
{
	// Se mira el mundo en lugar de escuchar la carga: así funciona igual en el editor, en una partida y al entrar a otra.
	UWorld* W = GetGameInstance()->GetWorld();
	if (W && W != MundoVisto.Get() && W->HasBegunPlay() && AEstadoCasa::De(W) && GetGameInstance()->GetFirstLocalPlayerController(W))
	{
		MundoVisto = W;
		AlMundo(W);
	}
	if (Menu.IsValid() && TengoElFoco() && FSlateApplication::Get().IsActive() && !Menu->HasFocusedDescendants()) Menu->Enfocar();
	return true;
}

void UMenuCasa::AlMundo(UWorld* W)
{
	// El menú del mapa anterior, si quedó, ya no sirve.
	UGameViewportClient* V = GetGameInstance()->GetGameViewportClient();
	if (Menu.IsValid() && V) V->RemoveViewportWidgetContent(Menu.ToSharedRef());
	Menu.Reset();
	Pagina = EPaginaCasa::Nada;
	FilaEsperando = INDEX_NONE;

	if (!bPreparado)
	{
		bPreparado = true;
		if (!GIsEditor) UAjustesCasa::Mis().Medir();
	}
	// En el editor no se toca la calidad hasta que se la cambie desde el menú.
	Aplicar(!GIsEditor);
	if (Mezcla) UGameplayStatics::PushSoundMixModifier(W, Mezcla);

	const bool bMio = W->GetNetMode() != NM_Client;
	const bool bMenu = W->GetNetMode() == NM_Standalone && !bArrancar && (!W->IsPlayInEditor() || CVarMenuEnEditor.GetValueOnGameThread() != 0);
	if (bCargar && bMio)
	{
		if (UGuardadoCasa* G = W->GetSubsystem<UGuardadoCasa>()) G->Cargar();
	}
	bArrancar = bCargar = false;
	bInicio = bMenu;
	if (bMenu) Mostrar(EPaginaCasa::Principal);
	else if (APlayerController* PC = GetGameInstance()->GetFirstLocalPlayerController(W))
	{
		Aviso = FText::GetEmpty();
		PC->SetInputMode(FInputModeGameOnly());
		PC->SetShowMouseCursor(false);
	}
}

void UMenuCasa::Aplicar(bool bImagen)
{
	UAjustesCasa& A = UAjustesCasa::Mis();
	A.Op.Acotar();
	if (bImagen) A.ApplyNonResolutionSettings();

	UWorld* W = GetGameInstance()->GetWorld();
	if (!W) return;
	// Volumen general: sobre la clase maestra del motor, de la que cuelga todo lo que no elija otra.
	if (!Mezcla) Mezcla = NewObject<USoundMix>(this);
	if (USoundClass* Maestra = LoadObject<USoundClass>(nullptr, TEXT("/Engine/EngineSounds/Master.Master")))
	{
		UGameplayStatics::SetSoundMixClassOverride(W, Mezcla, Maestra, FMath::Max(A.Op.VolumenGeneral, 0.0001f), 1.f, 0.1f, true);
	}
}

bool UMenuCasa::TengoElFoco() const
{
	const UGameViewportClient* V = GetGameInstance()->GetGameViewportClient();
	const TSharedPtr<SViewport> S = V ? V->GetGameViewportWidget() : nullptr;
	return S.IsValid() && (S->HasAnyUserFocus().IsSet() || S->HasFocusedDescendants());
}

bool UMenuCasa::AlPulsar(const FKey& Tecla, bool bRepetida)
{
	const UWorld* W = GetGameInstance()->GetWorld();
	if (!W || W != MundoVisto.Get() || !TengoElFoco()) return false;
	const UGameViewportClient* V = GetGameInstance()->GetGameViewportClient();
	if (V->ViewportConsole && V->ViewportConsole->ConsoleActive()) return false;

	const bool bEscape = Tecla == EKeys::Escape || Tecla == EKeys::Gamepad_Special_Right;
	const TArray<FTeclaCasa>& L = UAjustesCasa::Catalogo();
	if (L.IsValidIndex(FilaEsperando))
	{
		if (bRepetida) return true;
		const FTeclaCasa& F = L[FilaEsperando];
		if (bEscape) FilaEsperando = INDEX_NONE;
		else if (Tecla.IsGamepadKey() == F.PorDefecto.IsGamepadKey() && !Tecla.IsAxis1D() && !Tecla.IsAxis2D())
		{
			UAjustesCasa::Mis().PonerTecla(F.Accion, F.PorDefecto, Tecla);
			FilaEsperando = INDEX_NONE;
		}
		return true;
	}
	if (bRepetida) return false;
	if (bEscape || (EstaAbierto() && Tecla == EKeys::Gamepad_FaceButton_Right))
	{
		if (EstaAbierto()) Atras();
		else Mostrar(EPaginaCasa::Pausa);
		return true;
	}
	if (Tecla == UAjustesCasa::Tecla(TEXT("IA_Cuaderno"), EKeys::J) || Tecla == UAjustesCasa::Tecla(TEXT("IA_Cuaderno"), EKeys::Gamepad_Special_Left))
	{
		if (Pagina == EPaginaCasa::Cuaderno) Cerrar();
		else if (!EstaAbierto()) Mostrar(EPaginaCasa::Cuaderno);
		else return false;
		return true;
	}
	return false;
}

void UMenuCasa::Mostrar(EPaginaCasa Nueva)
{
	UWorld* W = GetGameInstance()->GetWorld();
	UGameViewportClient* V = GetGameInstance()->GetGameViewportClient();
	APlayerController* PC = W ? GetGameInstance()->GetFirstLocalPlayerController(W) : nullptr;
	if (!V || !PC || Nueva == EPaginaCasa::Nada) return;

	const bool bNuevo = !Menu.IsValid();
	if (bNuevo)
	{
		Menu = SNew(SMenuCasa).Dueno(TWeakObjectPtr<UMenuCasa>(this));
		V->AddViewportWidgetContent(Menu.ToSharedRef(), 50);
	}
	Pagina = Nueva;
	Menu->Ir(Nueva);
	if (bNuevo)
	{
		PC->FlushPressedKeys();
		FInputModeUIOnly Entra;
		Entra.SetWidgetToFocus(Menu);
		Entra.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		PC->SetInputMode(Entra);
		PC->SetShowMouseCursor(true);
		// Solo, el menú detiene todo. El cuaderno no: se lee con la casa andando. Con amigos, tampoco.
		if (Nueva != EPaginaCasa::Cuaderno && W->GetNetMode() == NM_Standalone) UGameplayStatics::SetGamePaused(W, true);
	}
	Menu->Enfocar();
}

void UMenuCasa::Cerrar()
{
	if (!Menu.IsValid()) return;
	if (UGameViewportClient* V = GetGameInstance()->GetGameViewportClient()) V->RemoveViewportWidgetContent(Menu.ToSharedRef());
	Menu.Reset();
	Pagina = EPaginaCasa::Nada;
	FilaEsperando = INDEX_NONE;
	bInicio = false;
	Aviso = FText::GetEmpty();
	UAjustesCasa::Mis().SaveSettings();

	UWorld* W = GetGameInstance()->GetWorld();
	if (APlayerController* PC = W ? GetGameInstance()->GetFirstLocalPlayerController(W) : nullptr)
	{
		PC->SetInputMode(FInputModeGameOnly());
		PC->SetShowMouseCursor(false);
		if (W->GetNetMode() == NM_Standalone) UGameplayStatics::SetGamePaused(W, false);
	}
}

void UMenuCasa::Atras()
{
	const EPaginaCasa Raiz = bInicio ? EPaginaCasa::Principal : EPaginaCasa::Pausa;
	switch (Pagina)
	{
	case EPaginaCasa::Pausa:
	case EPaginaCasa::Cuaderno:
		Cerrar();
		break;
	case EPaginaCasa::Entrar:
		Mostrar(Raiz);
		break;
	case EPaginaCasa::Ajustes:
		UAjustesCasa::Mis().SaveSettings();
		Mostrar(Raiz);
		break;
	case EPaginaCasa::Nada:
	case EPaginaCasa::Principal:
		break;
	default:
		Mostrar(EPaginaCasa::Ajustes);
		break;
	}
}

void UMenuCasa::Seguir()
{
	// El mundo del menú de inicio está recién empezado: se carga encima, sin volver a abrir el mapa.
	UWorld* W = GetGameInstance()->GetWorld();
	UGuardadoCasa* G = W ? W->GetSubsystem<UGuardadoCasa>() : nullptr;
	if (G && G->Cargar()) Cerrar();
	else Aviso = MenuCasaPriv::T(TEXT("La partida guardada no se puede leer: está dañada o es de una versión más nueva."));
}

void UMenuCasa::JugarSolo()
{
	Cerrar();
}

void UMenuCasa::Crear(bool bDesdeGuardado)
{
	UWorld* W = GetGameInstance()->GetWorld();
	if (!W) return;
	Cerrar();
	bArrancar = true;
	bCargar = bDesdeGuardado;
	UGameplayStatics::OpenLevel(W, FName(MenuCasaPriv::Mapa), true, TEXT("listen"));
}

void UMenuCasa::Entrar(const FString& Direccion)
{
	const FString D = Direccion.TrimStartAndEnd();
	bool bBien = !D.IsEmpty() && D.Len() < 128;
	// Sólo nombre o IP y puerto: nada de opciones escondidas en la dirección.
	for (const TCHAR C : D) bBien &= FChar::IsAlnum(C) || C == TEXT('.') || C == TEXT(':') || C == TEXT('-') || C == TEXT('[') || C == TEXT(']');
	if (!bBien)
	{
		Aviso = MenuCasaPriv::T(TEXT("Esa dirección no parece válida. Ejemplo: 192.168.0.10"));
		return;
	}
	UWorld* W = GetGameInstance()->GetWorld();
	if (APlayerController* PC = W ? GetGameInstance()->GetFirstLocalPlayerController(W) : nullptr)
	{
		Aviso = FText::Format(INVTEXT("Entrando a {0}…"), FText::FromString(D));
		PC->ClientTravel(D, TRAVEL_Absolute);
	}
}

void UMenuCasa::VolverAlInicio()
{
	UWorld* W = GetGameInstance()->GetWorld();
	if (!W) return;
	Cerrar();
	bArrancar = bCargar = false;
	UGameplayStatics::OpenLevel(W, FName(MenuCasaPriv::Mapa), true);
}

void UMenuCasa::Salir()
{
	UAjustesCasa::Mis().SaveSettings();
	UWorld* W = GetGameInstance()->GetWorld();
	UKismetSystemLibrary::QuitGame(W, W ? GetGameInstance()->GetFirstLocalPlayerController(W) : nullptr, EQuitPreference::Quit, false);
}

void UMenuCasa::FallaRed(UWorld* Mundo, UNetDriver*, ENetworkFailure::Type, const FString& Error)
{
	if (Mundo && Mundo->GetGameInstance() != GetGameInstance()) return;
	// Al anfitrión no lo echa la caída de un invitado.
	if (Mundo && Mundo->GetNetMode() == NM_ListenServer) return;
	Aviso = FText::Format(INVTEXT("Se cortó la conexión. {0}"), FText::FromString(Error));
}

void UMenuCasa::FallaViaje(UWorld* Mundo, ETravelFailure::Type, const FString& Error)
{
	if (Mundo && Mundo->GetGameInstance() != GetGameInstance()) return;
	bArrancar = bCargar = false;
	Aviso = FText::Format(INVTEXT("No se pudo entrar. {0}"), FText::FromString(Error));
}
