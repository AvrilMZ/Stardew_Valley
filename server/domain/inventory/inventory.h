//
// Created by avril on 28/10/26.
//

#ifndef STARDEW_VALLEY_INVENTORY_H
#define STARDEW_VALLEY_INVENTORY_H

#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

#include "server/domain/item/item.h"
#include "server/domain/inventory/inventory_slot.h"

namespace domain::inventory
{
inline constexpr std::size_t HOTBAR_SLOTS = 9;

class Inventory {
    public:
	explicit Inventory(std::size_t capacity = HOTBAR_SLOTS);

	[[nodiscard]] std::size_t capacity() const noexcept;

	[[nodiscard]] const InventorySlot &at(std::size_t slot) const;
	[[nodiscard]] InventorySlot &at(std::size_t slot);

	[[nodiscard]] bool is_full() const noexcept;
	[[nodiscard]] std::uint16_t
	count(const core::ItemId &id) const noexcept;

	/**
	 * @brief Indica si el inventario fue modificado respecto a la versión
	 * que tiene el cliente.
	 */
	[[nodiscard]] bool has_changed() const noexcept;

	/**
	 * @brief Actualiza el flag que indica si el inventario fue modificado.
	 */
	void set_changed(bool inventory_changed) noexcept;

	/**
	 * @brief Agrega unidades de un item, primero completando stacks
	 * existentes y luego ocupando slots libres.
	 *
	 * @return La cantidad que no pudo agregarse por falta de espacio.
	 */
	[[nodiscard]] std::uint16_t add(item::ItemStack stack,
					std::uint16_t max_stack);

	/**
	 * @brief Calcula cuántas unidades de un stack pueden agregarse al
	 * inventario sin modificarlo.
	 *
	 * Considera los slots vacíos y el espacio disponible en los stacks
	 * que contienen el mismo objeto y tienen la misma calidad.
	 *
	 * @param stack Stack que se desea agregar.
	 * @param max_stack Cantidad máxima de unidades permitidas por slot.
	 * @return Cantidad de unidades que pueden agregarse, limitada por
	 * la cantidad del stack recibido.
	 */
	[[nodiscard]] std::uint16_t
	free_space_for(const item::ItemStack &stack,
		       std::uint16_t max_stack) const noexcept;

	/**
	 * @brief Quita unidades de un slot.
	 *
	 * @return La cantidad realmente quitada.
	 */
	[[nodiscard]] std::uint16_t remove(std::size_t slot,
					   std::uint16_t quantity);

	/**
	 * @brief Mueve o intercambia el contenido de dos slots.
	 *
	 * Si ambos slots tienen el mismo item, intenta fusionarlos respetando
	 * el stack máximo. Si son distintos, los intercambia.
	 *
	 * @return true si el inventario fue modificado (o si era un no-op válido).
	 */
	[[nodiscard]] bool move(std::size_t from, std::size_t to);

	/**
	 * @brief Mueve o intercambia un slot con otro inventario.
	 *
	 * Permite transferir stacks entre el inventario de un jugador y un
	 * contenedor, como un cofre.
	 *
	 * @return true si alguno de los inventarios fue modificado.
	 */
	[[nodiscard]] bool move_to(Inventory &destination, std::size_t from,
				   std::size_t to);

	/**
	 * @brief Busca un slot asociado al item de id y calidad recibidos.
	 * 
	 * @return El primer slot encontrado que cumple con las condiciones o
	 * std::nullopt si no fue posible hallar ningún slot.
	 */
	[[nodiscard]] std::optional<std::size_t>
	find_slot(const core::ItemId &id, Quality quality) const;

	void clear() noexcept;

	Inventory(const Inventory &) = delete;
	Inventory &operator=(const Inventory &) = delete;

    private:
	std::vector<InventorySlot> slots_;
	bool changed_{ true };

	[[nodiscard]] bool valid_slot(std::size_t slot) const noexcept;
	[[nodiscard]] bool move_slot(InventorySlot &source,
				     InventorySlot &destination);
};
} // namespace domain::inventory

#endif //STARDEW_VALLEY_INVENTORY_H
