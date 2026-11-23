//
// Created by avril on 28/10/26.
//

#ifndef STARDEW_VALLEY_CHEST_H
#define STARDEW_VALLEY_CHEST_H
#include <cstddef>
#include <cstdint>

#include "placeable.h"
#include "server/domain/capabilities/i_container.h"
#include "server/domain/inventory/inventory.h"

namespace domain::decoration
{
/**
 * @brief Cofre abandonado generado en una caverna.
 *
 * El oro se guarda junto al cofre para no mezclar el botín de la mazmorra
 * con el inventario normal de un cofre colocado por el jugador.
 */
struct DungeonChest {
	core::PlaceableId id{};
	world::MapPosition position{};
	std::int32_t gold{ 0 };
	bool opened{ false };
};

/**
 * @brief Resultado de intentar abrir un cofre de mazmorra.
 *
 * `handled` indica que la coordenada correspondía a un cofre, aunque no
 * se haya podido abrir por distancia o porque ya estaba abierto.
 */
struct DungeonChestOpenResult {
	bool handled{ false };
	bool opened{ false };
	std::int32_t gold{ 0 };
};

class Chest : public Placeable, public capabilities::IContainer {
    public:
	static constexpr std::size_t CHEST_SLOTS = 30;

	Chest(core::PlaceableId id, world::MapPosition position,
	      std::size_t capacity = CHEST_SLOTS);

	[[nodiscard]] inventory::Inventory &get_inventory() noexcept override;

	[[nodiscard]] const inventory::Inventory &
	get_inventory() const noexcept override;

	Chest(const Chest &) = delete;
	Chest &operator=(const Chest &) = delete;

    private:
	inventory::Inventory inventory_;
};
} // namespace domain::decoration

#endif //STARDEW_VALLEY_CHEST_H
