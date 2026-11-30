//
// Lógica de colocación de muebles y objetos decorativos.
//

#ifndef STARDEW_VALLEY_DECORATION_SERVICE_H
#define STARDEW_VALLEY_DECORATION_SERVICE_H

#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

#include "common/math/coordinate.h"
#include "server/application/item/item_registry.h"
#include "server/application/player/player_manager.h"
#include "server/core/types.h"
#include "server/domain/world/map_position.h"
#include "server/domain/world/world.h"

namespace domain::decoration
{
class Chest;
class Placeable;
} // namespace domain::decoration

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
 * @brief Estado de una solicitud de recogida.
 */
enum class PickupStatus : std::uint8_t {
	Ok,
	PlayerNotFound,
	NoPlaceable,
	InvalidMap,
	OutOfBounds,
	NotEmptySlot,
	NoSpace,
	RegistrationFailed,
};

/**
 * @brief Resultado de recoger un objeto decorativo colocado.
 *
 * Al recoger un cofre, los items que guardaba pasan al inventario del
 * jugador. Si no caben, la operación falla completa y el cofre sigue en su
 * lugar, de modo que no se pierde nada.
 */
struct PickupResult {
	PickupStatus status{ PickupStatus::Ok };
	bool picked_up{ false };
	core::PlaceableId placeable_id{};
	core::ItemId item_id{};
	domain::world::MapPosition position{};

	/**
	 * @brief Indica si la recogida terminó correctamente.
	 */
	[[nodiscard]] bool ok() const noexcept
	{
		return picked_up;
	}

	/**
	 * @brief Permite usar el resultado como condición booleana.
	 */
	explicit operator bool() const noexcept
	{
		return picked_up;
	}
};

/**
 * @brief Coloca y recoge decoraciones compradas por el jugador.
 */
class DecorationService final {
    public:
	DecorationService(player::PlayerManager &players,
			  const item::ItemRegistry &items,
			  domain::world::World &world);

	/**
	 * @brief Vuelve a colocar una decoración guardada al cargar la partida.
	 *
	 * Hace lo mismo que colocarla desde el inventario, pero sin consumir
	 * ningún item: crea el objeto, lo registra en el mapa y marca su tile
	 * como no caminable.
	 *
	 * @return El inventario de la decoración si es un cofre, para que se
	 * restaure su contenido; nullptr si no es un cofre o si el mapa no existe.
	 */
	domain::inventory::Inventory *restore(core::MapId map_id,
					      const math::Coordinate &position,
					      const core::ItemId &type);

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
	 * cliente usan siempre el slot seleccionado. Se rechaza el tile si
	 * algún jugador lo está ocupando con su área en unidades: bloquearlo
	 * dejaría al jugador atrapado.
	 */
	[[nodiscard]] PlacementResult place(core::PlayerId player_id,
					    std::size_t slot,
					    const math::Coordinate &target);

	/**
	 * @brief Recoge el objeto decorativo situado en el tile indicado.
	 *
	 * Requiere el slot seleccionado vacío. El objeto vuelve al inventario
	 * y la celda deja de estar bloqueada.
	 *
	 * @param player_id Jugador que recoge el objeto.
	 * @param target Coordenada del objeto colocado.
	 * @return Resultado con el objeto recogido o el motivo del fallo.
	 */
	[[nodiscard]] PickupResult pick_up(core::PlayerId player_id,
					   const math::Coordinate &target);

	DecorationService(const DecorationService &) = delete;
	DecorationService &operator=(const DecorationService &) = delete;

    private:
	player::PlayerManager &players_;
	const item::ItemRegistry &items_;
	domain::world::World &world_;

	/** @brief Indica si el tipo de mapa permite colocar decoraciones. */
	[[nodiscard]] static bool
	is_decoration_map(domain::world::MapType type) noexcept;

	/**
	 * @brief ¿Algún jugador del mapa toca el tile indicado con su área?
	 *
	 * La comparación usa unidades, no sólo el tile de la posición, porque
	 * un jugador detenido entre dos tiles toca ambos.
	 */
	[[nodiscard]] bool
	is_tile_occupied_by_player(core::MapId map_id,
				   const math::Coordinate &target) const;

	/** @brief Máximo de apilado de un item, con fallback del catálogo. */
	[[nodiscard]] static std::uint16_t
	stack_limit(const domain::item::Item *definition) noexcept;

	/**
	 * @brief Crea el objeto concreto que corresponde al item decorativo.
	 *
	 * El cofre se crea como `Chest` (Placeable + IContainer); el resto sigue
	 * siendo un `Placeable` sin comportamiento.
	 */
	[[nodiscard]] static std::unique_ptr<domain::decoration::Placeable>
	make_placeable(core::PlaceableId id, const core::ItemId &item_id,
		       const domain::world::MapPosition &position);

	/** @brief Celda de colisión que aporta una decoración al colocarla. */
	[[nodiscard]] static domain::world::MapCell
	decoration_cell(const math::Coordinate &position) noexcept;

	/** @brief Copia los slots del inventario para poder revertir cambios. */
	[[nodiscard]] static std::vector<domain::inventory::InventorySlot>
	take_snapshot(const domain::inventory::Inventory &inventory);

	/** @brief Restaura un inventario desde una copia previa. */
	static void restore_snapshot(
		domain::inventory::Inventory &inventory,
		const std::vector<domain::inventory::InventorySlot> &snapshot,
		bool was_changed) noexcept;

	/** @brief Vuelca los stacks del cofre al inventario del jugador. */
	[[nodiscard]] static bool
	add_chest_contents(domain::inventory::Inventory &inventory,
			   const domain::decoration::Chest &chest);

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
	PlacementResult
	commit_placement(domain::player::Player &player,
			 domain::world::Map &map, std::size_t slot,
			 core::ItemId item_id,
			 const domain::world::MapPosition &position) const;

	/** @brief Arma un resultado de fallo de recogida. */
	[[nodiscard]] static PickupResult
	pickup_failure(PickupStatus status) noexcept;

	/**
	 * @brief Valida la recogida y resuelve el mapa y el objeto a recoger.
	 *
	 * @param map Mapa resuelto (sólo si devuelve `Ok`).
	 * @param placed Objeto resuelto (sólo si devuelve `Ok`).
	 */
	[[nodiscard]] PickupStatus validate_pickup(
		const domain::player::Player &player,
		const math::Coordinate &target, domain::world::Map *&map,
		const domain::decoration::Placeable *&placed) const noexcept;

	/**
	 * @brief Prepara el inventario del jugador para la recogida.
	 *
	 * Mueve el contenido del cofre y el propio objeto al inventario. Si
	 * algo no cabe, restaura el estado anterior y devuelve `false`.
	 */
	[[nodiscard]] bool
	stage_pickup_items(domain::inventory::Inventory &inventory,
			   const core::ItemId &item_id,
			   const domain::decoration::Placeable &placed) const;

	/**
	 * @brief Quita el objeto del mapa, libera su celda y completa el resultado.
	 */
	[[nodiscard]] bool
	commit_pickup(domain::world::Map &map,
		      const domain::decoration::Placeable &placed,
		      const math::Coordinate &target,
		      PickupResult &result) const noexcept;
};
} // namespace application::decoration

#endif // STARDEW_VALLEY_DECORATION_SERVICE_H
