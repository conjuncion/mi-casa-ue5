#include "Mecanicas/ReglasPuras.h"

TCHAR Reglas::TeclaEn(float Derecha, float Arriba)
{
	if (FMath::Abs(Derecha) >= 1.f || FMath::Abs(Arriba) >= 1.f) return 0;
	static const TCHAR* Teclas = TEXT("123456789<0<");
	const int32 Columna = FMath::Clamp(FMath::FloorToInt((Derecha + 1.f) * 1.5f), 0, 2);
	const int32 Renglon = FMath::Clamp(FMath::FloorToInt((1.f - Arriba) * 2.f), 0, 3);
	return Teclas[Renglon * 3 + Columna];
}

Reglas::ETeclado Reglas::Teclear(const FString& Codigo, FString& Puesto, TCHAR Tecla)
{
	if (Tecla == TEXT('<')) Puesto.Reset();
	else if (FChar::IsDigit(Tecla)) Puesto.AppendChar(Tecla);
	if (Puesto.Len() < Codigo.Len()) return ETeclado::Sigue;
	const bool bBien = Puesto == Codigo;
	if (!bBien) Puesto.Reset();
	return bBien ? ETeclado::Bien : ETeclado::Mal;
}

Reglas::FPasoMate Reglas::AvanzarMate(FEstadoMate& M, float TempAgua)
{
	FPasoMate R;
	const int32 Grados = FMath::RoundToInt(TempAgua);
	auto Sigue = [&R](const TCHAR* Dice, float Dura)
	{
		R.Dice = Dice;
		R.Dura = Dura;
		R.bAvanzo = true;
	};
	const bool bCeba = M.Paso == 4 || (M.Paso == 5 && !M.bLleno);
	if (TempAgua < 0.f && (M.Paso == 2 || bCeba))
	{
		R.Dice = TEXT("Falta agua caliente: llená la pava y ponela en la hornalla");
		return R;
	}
	switch (M.Paso)
	{
	case 0:
		M = FEstadoMate();
		M.Paso = 1;
		Sigue(TEXT("Tres cuartos de yerba"), 0.9f);
		return R;
	case 1:
		M.Paso = 2;
		Sigue(TEXT("Tapás, sacudís y la dejás inclinada"), 1.5f);
		return R;
	case 2:
		if (TempAgua < 35.f)
		{
			R.Dice = FString::Printf(TEXT("Primero agua tibia. Está a %d °C"), Grados);
			return R;
		}
		M.Paso = 3;
		Sigue(TEXT("Mojaste la parte baja. Dejala hinchar"), 1.f);
		return R;
	case 3:
		M.Paso = 4;
		Sigue(TEXT("Bombilla clavada. No la muevas más"), 0.3f);
		return R;
	default:
		break;
	}
	if (bCeba)
	{
		if (TempAgua < 65.f)
		{
			R.Dice = FString::Printf(TEXT("El agua está a %d °C. Tiene que estar entre 70 y 85"), Grados);
			return R;
		}
		M.Paso = 5;
		M.Agua = TempAgua;
		M.bLleno = true;
		++M.Cebadas;
		Sigue(TempAgua > 90.f ? TEXT("Agua hervida: se quemó la yerba") : M.Cebadas == 1 ? TEXT("Primer mate, el del zonzo")
			: M.Cebadas > 6 ? TEXT("Ya está lavado…") : TEXT("Bien cebado, con espumita"), 2.6f);
		return R;
	}
	// Tomarlo.
	const bool bHervida = M.Agua > 90.f, bLavado = M.Cebadas > 6;
	M.bLleno = false;
	R.Vida = bLavado ? 0.02f : 0.1f;
	R.Calma = bHervida ? 0.05f : 0.3f;
	R.Dano = bHervida ? 0.03f : 0.f;
	Sigue(bHervida ? TEXT("Te quemaste la lengua") : bLavado ? TEXT("Lavadísimo. Cambiá la yerba") : TEXT("Qué rico"), 3.4f);
	if (M.Cebadas > 7) M = FEstadoMate();
	return R;
}
