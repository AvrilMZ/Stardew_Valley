//
// Elementos grandes del mapa cargados desde el editor.
//

#ifndef STARDEW_VALLEY_MAP_ELEMENT_H
#define STARDEW_VALLEY_MAP_ELEMENT_H
#include "map_position.h"
#include "tile.h"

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
	Market,
	CommunityCenter,
	Portal,
};

/**
 * @brief Estructura visual y de colisión de una entidad o pared del mapa.
 *
 * Las paredes y entidades ocupan un rectángulo medido en tiles. Además de
 * conservar los datos visuales del editor, el servidor las registra en la
 * lista de colisionables del mapa.
 */
struct MapElement {
	MapElementType type{ MapElementType::Generic };
	math::Coordinate position{};
	Tile tile{};
	bool collidable{ true };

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
		case MapElementType::Market:
			return "Market";
		case MapElementType::CommunityCenter:
			return "CommunityCenter";
		case MapElementType::Portal:
			return "Portal";
		}
		return "Generic";
	}

	[[nodiscard]] int width_in_tiles() const noexcept
	{
		return std::max(1, (tile.sprite_width + 15) / 16);
	}

	[[nodiscard]] int height_in_tiles() const noexcept
	{
		return std::max(1, (tile.sprite_height + 15) / 16);
	}

	[[nodiscard]] bool
	occupies(const math::Coordinate coordinate) const noexcept
	{
		return coordinate.x >= position.x &&
		       coordinate.x < position.x + width_in_tiles() &&
		       coordinate.y >= position.y &&
		       coordinate.y < position.y + height_in_tiles();
	}
};
} // namespace domain::world

#endif // STARDEW_VALLEY_MAP_ELEMENT_H
