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

	/**
	 * @brief Devuelve la cantidad de slots del inventario.
	 *
	 * @return Capacidad actual (tamaño del vector de slots).
	 */
	[[nodiscard]] std::size_t capacity() const noexcept;

	/**
	 * @brief Accede a un slot en modo lectura.
	 *
	 * @pre `slot < capacity()`.
	 * @throws std::out_of_range Si el índice está fuera de rango.
	 * @param slot Índice del slot a consultar.
	 * @return Referencia constante al slot solicitado.
	 */
	[[nodiscard]] const InventorySlot &at(std::size_t slot) const;

	/**
	 * @brief Accede a un slot en modo lectura.
	 *
	 * @pre `slot < capacity()`.
	 * @throws std::out_of_range Si el índice está fuera de rango.
	 * @param slot Índice del slot a consultar.
	 * @return Referencia mutable al slot solicitado.
	 */
	[[nodiscard]] InventorySlot &at(std::size_t slot);

	/**
	 * @brief Indica si todos los slots están ocupados.
	 *
	 * @return true si ningún slot está vacío.
	 */
	[[nodiscard]] bool is_full() const noexcept;

	/**
	 * @brief Cuenta cuántas unidades de un ítem hay en total.
	 *
	 * Suma `quantity` de todos los slots con `id` coincidente,
	 * saturado al máximo representable en `std::uint16_t`.
	 *
	 * @param id Identificador del ítem a contar.
	 * @return Cantidad total del ítem en el inventario.
	 */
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

	/**
	 * @brief Vacía todos los slots y marca el inventario como modificado.
	 */
	void clear() noexcept;

	Inventory(const Inventory &) = delete;
	Inventory &operator=(const Inventory &) = delete;

    private:
	std::vector<InventorySlot> slots_;
	bool changed_{ true };

	/**
	 * @brief Verifica que un índice esté dentro del rango de slots.
	 *
	 * @param slot Índice a comprobar.
	 * @return true si `slot < capacity()`.
	 */
	[[nodiscard]] bool valid_slot(std::size_t slot) const noexcept;

	/**
	 * @brief Ejecuta el movimiento/swap entre dos slots ya validados.
	 *
	 * Reglas:
	 *  - Origen vacío: no-op, devuelve false.
	 *  - Destino vacío: traslada el stack completo.
	 *  - Mismo id y calidad: fusiona hasta el límite del destino.
	 *  - Distinto id o calidad: intercambia.
	 *
	 * @param source Slot origen.
	 * @param destination Slot destino.
	 * @return true si hubo modificación real.
	 */
	[[nodiscard]] bool move_slot(InventorySlot &source,
				     InventorySlot &destination);
};
} // namespace domain::inventory

#endif //STARDEW_VALLEY_INVENTORY_H
