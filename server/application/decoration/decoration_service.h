//
// Lógica de colocación de muebles y objetos decorativos.
//

#ifndef STARDEW_VALLEY_DECORATION_SERVICE_H
#define STARDEW_VALLEY_DECORATION_SERVICE_H

#include <cstddef>
#include <cstdint>

#include "common/math/coordinate.h"
#include "server/application/item/item_registry.h"
#include "server/application/player/player_manager.h"
#include "server/core/types.h"
#include "server/domain/world/map_position.h"
#include "server/domain/world/world.h"

namespace application::decoration
{
/**
 * @brief Resultado de una solicitud de colocación.
 */
enum class PlacementStatus : std::uint8_t {
	Ok,
	PlayerNotFound,
	EmptySlot,
	UnknownItem,
	NotDecoration,
	InvalidMap,
	OutOfBounds,
	Occupied,
	RegistrationFailed,
	InventoryUpdateFailed,
};

/**
 * @brief Resultado de intentar colocar el objeto seleccionado.
 *
 * `placed` es la forma más directa de consultar el éxito. El resto de los
 * campos permite distinguir por qué falló una solicitud sin usar excepciones.
 */
struct PlacementResult {
	PlacementStatus status{ PlacementStatus::Ok };
	bool placed{ false };
	core::PlaceableId placeable_id{};
	core::ItemId item_id{};
	domain::world::MapPosition position{};

	/** @brief Indica si la colocación terminó correctamente. */
	[[nodiscard]] bool ok() const noexcept
	{
		return placed;
	}

	/** @brief Permite usar el resultado como condición booleana. */
	explicit operator bool() const noexcept
	{
		return placed;
	}
};

/**
 * @brief Coloca decoraciones compradas desde el slot seleccionado del jugador.
 */
class DecorationService final {
    public:
	DecorationService(player::PlayerManager &players,
			  const item::ItemRegistry &items,
			  domain::world::World &world);

	/**
	 * @brief Coloca el item del slot seleccionado del jugador.
	 */
	[[nodiscard]] PlacementResult
	place_selected(core::PlayerId player_id,
		       const math::Coordinate &target);

	/**
	 * @brief Alias de place_selected para expresar la intención completa.
	 */
	[[nodiscard]] PlacementResult
	place_selected_item(core::PlayerId player_id,
			    const math::Coordinate &target);

	/**
	 * @brief Coloca el item del slot seleccionado del jugador.
	 */
	[[nodiscard]] PlacementResult place(core::PlayerId player_id,
					    const math::Coordinate &target);

	/**
	 * @brief Coloca el item de un slot concreto.
	 *
	 * Se expone para pruebas y para usos internos; las solicitudes del
	 * cliente usan siempre el slot seleccionado.
	 */
	[[nodiscard]] PlacementResult place(core::PlayerId player_id,
					    std::size_t slot,
					    const math::Coordinate &target);

	DecorationService(const DecorationService &) = delete;
	DecorationService &operator=(const DecorationService &) = delete;

    private:
	player::PlayerManager &players_;
	const item::ItemRegistry &items_;
	domain::world::World &world_;

	/**
	 * @brief Crea un resultado de fallo con el estado indicado.
	 *
	 * @param status Estado de error.
	 * @return Resultado sin objeto colocado.
	 */
	[[nodiscard]] static PlacementResult
	failure(PlacementStatus status) noexcept;

	/**
	 * @brief Resuelve el objeto decorativo del slot elegido.
	 *
	 * @param player Jugador que coloca el objeto.
	 * @param slot Slot seleccionado.
	 * @param status Estado de error si no se puede usar.
	 * @return Definición del objeto o nullptr.
	 */
	[[nodiscard]] const domain::item::Item *
	resolve_source(const domain::player::Player &player, std::size_t slot,
		       PlacementStatus &status) const;

	/**
	 * @brief Registra el mueble, descuenta el objeto y ocupa la celda.
	 *
	 * @param player Jugador que coloca el objeto.
	 * @param map Mapa donde se coloca.
	 * @param slot Slot del inventario que se descuenta.
	 * @param item_id Identificador del objeto.
	 * @param position Posición completa del mueble.
	 * @return Resultado de la colocación.
	 */
	PlacementResult commit_placement(domain::player::Player &player,
					 domain::world::Map &map, std::size_t slot,
					 core::ItemId item_id,
					 const domain::world::MapPosition &position) const;
};
} // namespace application::decoration

#endif // STARDEW_VALLEY_DECORATION_SERVICE_H
