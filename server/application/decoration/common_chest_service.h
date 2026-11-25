//
// Cofres comunes colocados por el jugador.
//
// INTERACT abre/cierra el popup del cofre. Los clics dentro del popup se
// resuelven con `move()`, que mueve items entre el inventario del jugador y
// el del cofre usando `InventoryService` (el cofre es un IContainer).
//

#ifndef STARDEW_VALLEY_COMMON_CHEST_SERVICE_H
#define STARDEW_VALLEY_COMMON_CHEST_SERVICE_H

#include <cstddef>
#include <cstdint>
#include <optional>
#include <unordered_map>
#include <utility>
#include <vector>

#include "common/math/coordinate.h"
#include "server/application/inventory/inventory_service.h"
#include "server/core/types.h"
#include "server/domain/decoration/chest.h"
#include "server/domain/world/world.h"

namespace application::chest
{
/**
 * @brief Lado de un slot dentro del popup.
 */
enum class ChestSide : std::uint8_t {
	Player = 0,
	Container = 1,
};

enum class ChestInteractionStatus : std::uint8_t {
	Ok,
	PlayerNotFound,
	NoChest,
	TooFar,
	NoOpenChest,
	InvalidSlot,
	EmptySlot,
};

/**
 * @brief Resultado de una operación sobre el popup del cofre.
 *
 * `handled` indica que la solicitud correspondió a un cofre (o a un
 * contenedor abierto).
 */
struct ChestInteractionResult {
	ChestInteractionStatus status{ ChestInteractionStatus::Ok };
	bool handled{ false };
	bool opened{ false };
	bool closed{ false };
	std::uint16_t moved{ 0 };
	core::PlaceableId placeable_id{};
	core::ItemId item_id{};
};

/**
 * @brief Administra el popup de inventario de los cofres comunes.
 *
 * Guarda qué cofre tiene abierto cada jugador. El cofre es un `IContainer`,
 * así que todos los movimientos se hacen con `InventoryService`, el mismo
 * servicio que mueve items entre cualquier par de contenedores.
 */
class CommonChestService final {
    public:
	CommonChestService(domain::world::World &world,
			   inventory::InventoryService &inventory,
			   double interaction_radius);

	/**
	 * @brief Abre el popup del cofre clickeado, o lo cierra si ya estaba abierto.
	 *
	 * @param player_id Jugador que interactúa.
	 * @param target Tile del cofre clickeado.
	 * @return `opened` o `closed` según la transición realizada.
	 */
	[[nodiscard]] ChestInteractionResult
	toggle(core::PlayerId player_id, const math::Coordinate &target);

	/**
	 * @brief Cierra el popup del jugador, si coincide con el cofre esperado.
	 *
	 * @param player_id Jugador que tenia el popup abierto.
	 * @param expected Id esperado (0 para cerrar cualquiera).
	 */
	[[nodiscard]] ChestInteractionResult
	close(core::PlayerId player_id,
	      core::PlaceableId expected = core::PlaceableId{});

	/**
	 * @brief Mueve un stack entre los slots del popup.
	 *
	 * `quantity == 0` mueve/intercambia el stack completo; un valor mayor
	 * mueve sólo esa cantidad (clic con modificador).
	 *
	 * @param player_id Jugador realizando el movimiento.
	 * @param from_side Lado de origen.
	 * @param from_slot Slot de origen.
	 * @param to_side Lado de destino.
	 * @param to_slot Slot de destino.
	 * @param quantity Unidades a mover, o 0 para el stack completo.
	 */
	[[nodiscard]] ChestInteractionResult
	move(core::PlayerId player_id, ChestSide from_side,
	     std::size_t from_slot, ChestSide to_side, std::size_t to_slot,
	     std::uint16_t quantity);

	/**
	 * @brief Cofre que tiene abierto el jugador, si hay uno.
	 */
	[[nodiscard]] std::optional<core::PlaceableId>
	open_chest(core::PlayerId player_id) const noexcept;

	/**
	 * @brief Acceso de sólo lectura al cofre abierto, para construir el snapshot.
	 */
	[[nodiscard]] const domain::decoration::Chest *
	chest(core::PlaceableId id) const noexcept;

	/**
	 * @brief Cierra los popups cuyo cofre desapareció o quedó fuera de alcance.
	 *
	 * @return Pares (jugador, cofre) que se cerraron, para notificar al cliente.
	 */
	[[nodiscard]] std::vector<std::pair<core::PlayerId, core::PlaceableId> >
	prune_stale();

	CommonChestService(const CommonChestService &) = delete;
	CommonChestService &operator=(const CommonChestService &) = delete;

    private:
	domain::world::World &world_;
	inventory::InventoryService &inventory_;
	double interaction_radius_;
	std::unordered_map<core::PlayerId, core::PlaceableId> open_by_player_;

	/**
	 * @brief Resuelve el cofre clickeado y valida el alcance.
	 */
	domain::decoration::Chest *resolve(core::PlayerId player_id,
					   const math::Coordinate &target,
					   ChestInteractionStatus &status);

	/**
	 * @brief Busca el cofre abierto y lo da por cerrado si ya no es válido.
	 */
	domain::decoration::Chest *open_chest_for(core::PlayerId player_id);

	/**
	 * @brief Arma un resultado de fallo con el estado indicado.
	 */
	[[nodiscard]] static ChestInteractionResult
	failure(ChestInteractionStatus status, bool handled,
		core::PlaceableId chest_id) noexcept;

	/**
	 * @brief Indica si dos posiciones están en el mismo mapa y al alcance.
	 */
	[[nodiscard]] static bool
	is_near(const domain::world::MapPosition &from,
		const domain::world::MapPosition &to, double radius) noexcept;

	/**
	 * @brief Indica si el jugador existe y está al alcance del cofre.
	 */
	[[nodiscard]] bool is_player_near_chest(
		core::PlayerId player_id,
		const domain::decoration::Chest &chest) const noexcept;

	/**
	 * @brief Busca un cofre por id recorriendo los mapas del mundo.
	 */
	[[nodiscard]] domain::decoration::Chest *
	find_chest(core::PlaceableId id) noexcept;

	/**
	 * @brief Versión de sólo lectura de `find_chest`.
	 */
	[[nodiscard]] const domain::decoration::Chest *
	find_chest(core::PlaceableId id) const noexcept;

	/**
	 * @brief Comprueba que un slot pertenezca al lado indicado del popup.
	 */
	[[nodiscard]] static bool
	is_valid_slot(ChestSide side, std::size_t slot,
		      std::size_t player_capacity,
		      std::size_t chest_capacity) noexcept;

	/**
	 * @brief Copia el item del slot antes de moverlo.
	 */
	[[nodiscard]] static core::ItemId
	item_at(const domain::inventory::Inventory &player_inventory,
		const domain::inventory::Inventory &chest_inventory,
		ChestSide side, std::size_t slot);

	/**
	 * @brief Ejecuta el movimiento entre los dos slots del popup.
	 */
	[[nodiscard]] std::uint16_t
	transfer_between_slots(domain::player::Player &player,
			       domain::decoration::Chest &chest,
			       ChestSide from_side, std::size_t from_slot,
			       ChestSide to_side, std::size_t to_slot,
			       std::uint16_t quantity);
};
} // namespace application::chest

#endif // STARDEW_VALLEY_COMMON_CHEST_SERVICE_H
