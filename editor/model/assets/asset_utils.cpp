#include "asset_utils.h"

QString AssetUtils::key(const TileOption &option)
{
	return QString("%1|%2|%3|%4|%5|%6")
		.arg(static_cast<int>(option.map_type))
		.arg(static_cast<int>(option.category))
		.arg(option.name)
		.arg(option.tile.asset_path)
		.arg(option.tile.sprite_x)
		.arg(option.tile.sprite_y);
}

QString AssetUtils::category_name(const TileCategory category)
{
	switch (category) {
	case TileCategory::Ground:
		return "Terreno";
	case TileCategory::Object:
		return "Objetos";
	case TileCategory::Structure:
		return "Estructuras";
	case TileCategory::NPC:
		return "NPCs";
	case TileCategory::FloorAndWall:
		return "Pisos y paredes";
	case TileCategory::EntranceAndExit:
		return "Entradas y salidas";
	}
	return "";
}
