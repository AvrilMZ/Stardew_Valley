//
// Elementos grandes del mapa cargados desde el editor.
//

#ifndef STARDEW_VALLEY_MAP_ELEMENT_H
#define STARDEW_VALLEY_MAP_ELEMENT_H
#include "../map_position.h"
#include "tile.h"

#include <algorithm>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace domain::world
{
enum class MapElementType : std::uint8_t {
	Wall,
	Generic,
	Cabin,
	Bed,
	Npc,
	CommunityCenter,
	Portal,
	DungeonChest,
};

/**
 * @brief Entidad lógica del mapa.
 *
 * Conserva identidad, posición y datos de dominio (camas, portales, NPC).
 * El tile asociado sólo aporta información visual para el cliente: la
 * ocupación física del objeto llega por separado en las celdas del editor.
 */
struct MapElement {
	MapElementType type{ MapElementType::Generic };
	math::Coordinate position{};
	Tile tile{};

	/**
	 * @brief Destino de un portal.
	 *
	 * Sólo tiene valor cuando `type` es `Portal`. El origen es el mapa que
	 * contiene el elemento y su posición.
	 */
	std::optional<MapPosition> target{};

	/**
	 * @brief Identificador lógico del NPC.
	 */
	std::optional<std::string> npc_id{};

	[[nodiscard]] static constexpr std::string_view
	to_string(const MapElementType type) noexcept
	{
		switch (type) {
		case MapElementType::Wall:
			return "Wall";
		case MapElementType::Generic:
			return "Generic";
		case MapElementType::Cabin:
			return "Cabin";
		case MapElementType::Bed:
			return "Bed";
		case MapElementType::Npc:
			return "Npc";
		case MapElementType::CommunityCenter:
			return "CommunityCenter";
		case MapElementType::Portal:
			return "Portal";
		case MapElementType::DungeonChest:
			return "DungeonChest";
		}
		return "Generic";
	}
};

/**
 * @brief Celda física exportada por el editor.
 *
 * El editor subdivide los objetos grandes en celdas. Cada celda trae su
 * propia coordenada y las mismas propiedades lógicas que un tile. El
 * servidor no reconstruye el objeto ni recalcula su footprint: aplica esas
 * propiedades sobre la celda correspondiente del mapa.
 */
struct MapCell {
	math::Coordinate position{};
	TileProperties properties{};
};
} // namespace domain::world

#endif // STARDEW_VALLEY_MAP_ELEMENT_H
