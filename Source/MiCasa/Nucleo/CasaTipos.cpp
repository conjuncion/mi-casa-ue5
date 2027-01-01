#include "Nucleo/CasaTipos.h"

DEFINE_LOG_CATEGORY(LogMiCasa);

namespace CasaTags
{
	UE_DEFINE_GAMEPLAY_TAG(Metal, "Prop.Metal");
	UE_DEFINE_GAMEPLAY_TAG(Inflamable, "Prop.Inflamable");
	UE_DEFINE_GAMEPLAY_TAG(Presion, "Prop.Presion");
	UE_DEFINE_GAMEPLAY_TAG(Mojado, "Prop.Mojado");
	UE_DEFINE_GAMEPLAY_TAG(Pegajoso, "Prop.Pegajoso");
	UE_DEFINE_GAMEPLAY_TAG(Conductor, "Prop.Conductor");
	UE_DEFINE_GAMEPLAY_TAG(Fusible, "Prop.Fusible");
	UE_DEFINE_GAMEPLAY_TAG(Caliente, "Prop.Caliente");
	UE_DEFINE_GAMEPLAY_TAG(Pesado, "Prop.Pesado");
	UE_DEFINE_GAMEPLAY_TAG(Congelado, "Prop.Congelado");
}

ECuarto Casa::Cuarto(const FVector& P)
{
	struct FZona { ECuarto C; float X0, X1, Y0, Y1; };
	static const FZona Zonas[] = {
		{ECuarto::Pieza, -560, -232, -460, -94},
		{ECuarto::Dormitorio, -232, 240, -510, -172},
		{ECuarto::Dormitorio, -232, 6, -172, -135},
		{ECuarto::Pasillo, -184, 6, -135, 52},
		{ECuarto::Bano, 6, 288, -172, 20},
		{ECuarto::Living, -568, -184, -94, 238},
		{ECuarto::Cocina, -1050, -568, -94, 412},
		{ECuarto::Fondo, -1890, -1050, -325, 425},
		{ECuarto::Patio, -955, -568, -446, -94},
		{ECuarto::Garage, -325, 362, 108, 552},
		{ECuarto::Garage, -930, -325, 420, 552},
	};
	for (const FZona& Z : Zonas)
	{
		if (P.X >= Z.X0 && P.X < Z.X1 && P.Y >= Z.Y0 && P.Y < Z.Y1) return Z.C;
	}
	return ECuarto::Calle;
}

FText Casa::NombreCuarto(ECuarto C)
{
	static const TCHAR* N[] = {TEXT("la calle"), TEXT("tu pieza"), TEXT("el living"), TEXT("el pasillo"), TEXT("el baño"),
		TEXT("la pieza de Ernesto"), TEXT("la cocina"), TEXT("el fondo"), TEXT("el patio"), TEXT("el garage")};
	return FText::FromString(N[static_cast<uint8>(C)]);
}
