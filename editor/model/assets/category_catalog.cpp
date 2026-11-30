#include "category_catalog.h"

QStringList CategoryCatalog::for_zone(const MapType zone)
{
	switch (zone) {
	case MapType::Farm:
		return { "Terreno", "Objetos", "Estructuras" };
	case MapType::HomeInterior:
		return { "Pisos y paredes", "Objetos" };
	case MapType::Town:
		return { "Terreno", "Objetos", "Estructuras", "NPCs" };
	case MapType::Cavern:
		return { "Pisos y paredes", "Objetos", "Entradas y salidas" };
	}
	return {};
}

std::optional<TileCategory> CategoryCatalog::from_name(const QString &name)
{
	if (name == "Terreno") {
		return TileCategory::Ground;
	}
	if (name == "Objetos") {
		return TileCategory::Object;
	}
	if (name == "Estructuras") {
		return TileCategory::Structure;
	}
	if (name == "NPCs") {
		return TileCategory::NPC;
	}
	if (name == "Pisos y paredes") {
		return TileCategory::FloorAndWall;
	}
	if (name == "Entradas y salidas") {
		return TileCategory::EntranceAndExit;
	}
	return std::nullopt;
}
