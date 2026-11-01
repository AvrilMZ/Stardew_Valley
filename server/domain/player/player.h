//
// Created by avril on 25/9/26.
//

#ifndef STARDEW_VALLEY_PLAYER_H
#define STARDEW_VALLEY_PLAYER_H
#include "movement_state.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

#include "server/core/types.h"
#include "server/domain/capabilities/i_container.h"
#include "server/domain/capabilities/i_locatable.h"
#include "server/domain/capabilities/i_nameable.h"
#include "server/domain/capabilities/i_damageable.h"
#include "server/domain/inventory/inventory.h"
#include "server/domain/world/map_position.h"

namespace domain::player
{
class Player : public capabilities::ILocatable,
	       public capabilities::INameable,
	       public capabilities::IDamageable,
	       public capabilities::IContainer {
    public:
	Player(core::PlayerId id, std::string_view name,
	       world::MapPosition spawn);

	/**
	 * @return The ID of the player.
	 */
	[[nodiscard]] core::PlayerId get_id() const noexcept;

	[[nodiscard]] std::string_view get_name() const noexcept override;

	[[nodiscard]] world::MapPosition get_position() const noexcept override;

	/**
	 * @return The current movement state of the player.
	 */
	[[nodiscard]] const MovementState &get_movement() const noexcept;

	[[nodiscard]] int get_health() const noexcept override;

	void take_damage(int amount) override;

	[[nodiscard]] std::int32_t get_gold() const noexcept;
	void set_gold(std::int32_t gold) noexcept;

	void set_position(world::MapPosition p) override;

	/**
	 * @brief
	 *
	 * @param moving
	 */
	void set_moving(bool moving) noexcept;

	/**
	 * @brief
	 *
	 * @param d
	 */
	void set_direction(core::Direction d) noexcept;

	[[nodiscard]] inventory::Inventory &get_inventory() noexcept override;
	[[nodiscard]] const inventory::Inventory &
	get_inventory() const noexcept override;

	/**
	 * @brief Selecciona un slot del inventario.
	 *
	 * @return false si el slot no pertenece al inventario.
	 */
	[[nodiscard]] bool select_slot(std::size_t slot) noexcept;
	[[nodiscard]] std::size_t get_selected_slot() const noexcept;

	/**
	 * @return El item seleccionado, o nullptr si el slot está vacío.
	 */
	[[nodiscard]] const inventory::InventorySlot *
	get_selected_item() const noexcept;

	Player(const Player &) = delete;
	Player &operator=(const Player &) = delete;

    private:
	const core::PlayerId id_;
	const std::string name_;
	world::MapPosition pos_;
	MovementState movement_{};
	int health_;
	std::int32_t gold_{ 0 };
	inventory::Inventory inventory_{ inventory::HOTBAR_SLOTS };
	std::size_t selected_slot_{ 0 };
};
} // namespace domain::player

#endif //STARDEW_VALLEY_PLAYER_H
