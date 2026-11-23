//
// Created by avril on 25/9/26.
//

#ifndef STARDEW_VALLEY_INVENTORY_SERVICE_H
#define STARDEW_VALLEY_INVENTORY_SERVICE_H

#include <cstddef>
#include <cstdint>
#include <optional>

#include "common/quality.h"
#include "server/application/item/item_registry.h"
#include "server/application/player/player_manager.h"
#include "server/core/types.h"
#include "server/domain/capabilities/i_container.h"
#include "server/domain/inventory/inventory.h"
#include "server/domain/item/item.h"
#include "server/domain/player/player.h"

namespace application::inventory
{
struct UseItemResult {
	bool used{ false };
	bool consumed{ false };
	core::ItemId item_id{};
	std::uint16_t remaining{ 0 };
};

class InventoryService {
    public:
	InventoryService(player::PlayerManager &players,
			 const item::ItemRegistry &items,
			 int action_energy_cost = 0);

	/**
	 * @brief Agrega un item con una calidad determinada.
	 *
	 * Sólo se apila con otros stacks del mismo item y la misma calidad.
	 *
	 * @return La cantidad que no pudo agregarse (0 si entró todo).
	 */
	[[nodiscard]] std::uint16_t add_item(core::PlayerId player_id,
					     const core::ItemId &item_id,
					     std::uint16_t quantity,
					     Quality quality = Quality::BASE);

	/**
	 * @brief Quita unidades de un slot.
	 *
	 * @return La cantidad realmente quitada.
	 */
	[[nodiscard]] std::uint16_t remove_item(core::PlayerId player_id,
						std::size_t slot,
						std::uint16_t quantity);

	/**
	 * @brief Mueve/intercambia el contenido de dos slots.
	 */
	[[nodiscard]] bool move_item(core::PlayerId player_id, std::size_t from,
				     std::size_t to);

	/**
	 * @brief Mueve/intercambia un slot del jugador con un contenedor.
	 */
	[[nodiscard]] bool
	move_to_container(core::PlayerId player_id, std::size_t player_slot,
			  domain::capabilities::IContainer &container,
			  std::size_t container_slot);

	/**
	 * @brief Mueve/intercambia un slot de un contenedor con el jugador.
	 */
	[[nodiscard]] bool
	move_from_container(core::PlayerId player_id,
			    domain::capabilities::IContainer &container,
			    std::size_t container_slot,
			    std::size_t player_slot);

	/**
	 * @brief Guarda unidades de un stack del jugador en un contenedor.
	 *
	 * @return La cantidad efectivamente guardada.
	 */
	[[nodiscard]] std::uint16_t
	store_item(core::PlayerId player_id, std::size_t player_slot,
		   domain::capabilities::IContainer &container,
		   std::uint16_t quantity);

	/**
	 * @brief Retira unidades de un stack de un contenedor al jugador.
	 *
	 * @return La cantidad efectivamente retirada.
	 */
	[[nodiscard]] std::uint16_t
	take_item(core::PlayerId player_id,
		  domain::capabilities::IContainer &container,
		  std::size_t container_slot, std::uint16_t quantity);

	/**
	 * @brief Cambia el slot seleccionado de la hotbar.
	 */
	[[nodiscard]] bool select_slot(core::PlayerId player_id,
				       std::size_t slot);

	/**
	 * @brief Quita un item del inventario
	 *
	 * @return El stack quitado, o nullopt si no se pudo quitar nada.
	 */
	[[nodiscard]] std::optional<domain::item::ItemStack>
	drop_item(core::PlayerId player_id, std::size_t slot,
		  std::uint16_t quantity);

	/**
	 * @brief Transfiere unidades de un slot a otro jugador.
	 *
	 * Si el destino no tiene espacio, el remanente se devuelve al jugador
	 * de origen para no perder items.
	 *
	 * @return La cantidad efectivamente transferida.
	 */
	[[nodiscard]] std::uint16_t transfer_item(core::PlayerId from,
						  core::PlayerId to,
						  std::size_t slot,
						  std::uint16_t quantity);

	/**
	 * @brief Indica si un item puede ser regalado.
	 */
	[[nodiscard]] bool is_giftable(const core::ItemId &item_id) const;

	/**
	 * @brief Usa el item seleccionado.
	 */
	[[nodiscard]] UseItemResult use_selected(core::PlayerId player_id);

	InventoryService(const InventoryService &) = delete;
	InventoryService &operator=(const InventoryService &) = delete;

    private:
	player::PlayerManager &players_;
	const item::ItemRegistry &items_;
	int action_energy_cost_;

	[[nodiscard]] domain::player::Player *
	find_player(core::PlayerId id) const;

	/**
	 * @brief Transfiere unidades entre dos inventarios cualesquiera.
	 *
	 * Si el destino no tiene espacio, el remanente vuelve al origen.
	 *
	 * @return La cantidad efectivamente transferida.
	 */
	[[nodiscard]] static std::uint16_t
	transfer_between(domain::inventory::Inventory &source, std::size_t from,
			 domain::inventory::Inventory &destination,
			 std::uint16_t quantity);
};
} // namespace application::inventory

#endif //STARDEW_VALLEY_INVENTORY_SERVICE_H
