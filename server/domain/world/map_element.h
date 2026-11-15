//
// Elementos grandes del mapa cargados desde el editor.
//

#ifndef STARDEW_VALLEY_MAP_ELEMENT_H
#define STARDEW_VALLEY_MAP_ELEMENT_H
#include "map_position.h"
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
	Market,
	CommunityCenter,
	Portal,
};

/**
 * @brief Estructura visual y de colisión de una entidad o pared del mapa.
 *
 * Las paredes y entidades ocupan un rectángulo medido en tiles. Además de
 * conservar los datos visuales del editor, el servidor registra sus
 * colisiones por celda.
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
		return std::max(1, tile.collision.footprint_w);
	}

	[[nodiscard]] int height_in_tiles() const noexcept
	{
		return std::max(1, tile.collision.footprint_h);
	}

	/**
	 * @brief Indica si el área de colisión del elemento cubre una coordenada.
	 *
	 * Utiliza el rectángulo declarado por el editor (`collision`) en lugar del
	 * tamaño visual del sprite. El flag `collidable` es el que decide si el
	 * elemento participa de las colisiones.
	 */
	[[nodiscard]] bool
	occupies(const math::Coordinate coordinate) const noexcept
	{
		return collidable &&
		       tile.collision.covers(position, coordinate);
	}
};
} // namespace domain::world

#endif // STARDEW_VALLEY_MAP_ELEMENT_H
