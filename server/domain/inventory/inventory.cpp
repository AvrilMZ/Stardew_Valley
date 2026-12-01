#include "inventory.h"

#include <algorithm>
#include <limits>
#include <stdexcept>
#include <utility>

namespace domain::inventory
{
Inventory::Inventory(const std::size_t capacity)
	: slots_(capacity)
{
	if (capacity == 0) {
		throw std::invalid_argument(
			"El inventario debe tener al menos un slot");
	}
}

std::size_t Inventory::capacity() const noexcept
{
	return slots_.size();
}

const InventorySlot &Inventory::at(const std::size_t slot) const
{
	if (!valid_slot(slot)) {
		throw std::out_of_range("Slot de inventario fuera de rango");
	}
	return slots_[slot];
}

InventorySlot &Inventory::at(const std::size_t slot)
{
	if (!valid_slot(slot)) {
		throw std::out_of_range("Slot de inventario fuera de rango");
	}
	return slots_[slot];
}

bool Inventory::is_full() const noexcept
{
	// cppcheck-suppress useStlAlgorithm
	for (const InventorySlot &slot : slots_) {
		if (slot.empty()) {
			return false;
		}
	}
	return true;
}

std::uint16_t Inventory::count(const core::ItemId &id) const noexcept
{
	std::uint32_t total = 0;
	for (const InventorySlot &slot : slots_) {
		if (!slot.empty() && slot.id == id) {
			// cppcheck-suppress useStlAlgorithm
			total += slot.quantity;
		}
	}

	constexpr std::uint32_t max_value =
		std::numeric_limits<std::uint16_t>::max();
	return static_cast<std::uint16_t>(std::min(total, max_value));
}

bool Inventory::has_changed() const noexcept
{
	return changed_;
}

void Inventory::set_changed(const bool inventory_changed) noexcept
{
	changed_ = inventory_changed;
}

std::uint16_t Inventory::add(const item::ItemStack stack,
			     const std::uint16_t max_stack)
{
	if (stack.empty() || max_stack == 0 || stack.id.value().empty()) {
		return stack.quantity;
	}

	const std::uint16_t stack_limit =
		std::min(max_stack, item::MAX_STACK_SIZE);
	std::uint32_t remaining = stack.quantity;

	// Primero completa las pilas existentes del mismo objeto y calidad.
	for (InventorySlot &slot : slots_) {
		if (remaining == 0) {
			break;
		}

		if (slot.empty() || slot.id != stack.id ||
		    slot.quality != stack.quality) {
			continue;
		}

		const std::uint16_t slot_limit =
			std::min(slot.max_stack, item::MAX_STACK_SIZE);
		if (slot.quantity >= slot_limit) {
			continue;
		}

		// Transfiere la cantidad que permita la capacidad restante de la pila.
		const std::uint32_t free_space =
			static_cast<std::uint32_t>(slot_limit) - slot.quantity;
		const std::uint16_t amount = static_cast<std::uint16_t>(
			std::min(free_space, remaining));
		slot.quantity =
			static_cast<std::uint16_t>(slot.quantity + amount);
		remaining -= amount;
	}

	// Distribuye el excedente en los espacios vacíos del inventario.
	for (InventorySlot &slot : slots_) {
		if (remaining == 0) {
			break;
		}

		if (!slot.empty()) {
			continue;
		}

		const std::uint16_t amount = static_cast<std::uint16_t>(
			std::min(static_cast<std::uint32_t>(stack_limit),
				 remaining));
		slot.id = stack.id;
		slot.quantity = amount;
		slot.max_stack = stack_limit;
		slot.quality = stack.quality;
		remaining -= amount;
	}

	// Notifica cambios únicamente si se logró agregar algún objeto.
	if (remaining != stack.quantity) {
		set_changed(true);
	}

	// Devuelve la cantidad que no pudo almacenarse.
	return static_cast<std::uint16_t>(remaining);
}

std::uint16_t
Inventory::free_space_for(const item::ItemStack &stack,
			  const std::uint16_t max_stack) const noexcept
{
	if (stack.empty() || max_stack == 0 || stack.id.value().empty()) {
		return 0;
	}

	const std::uint16_t stack_limit =
		std::min(max_stack, item::MAX_STACK_SIZE);
	std::uint32_t free_space = 0;

	for (const InventorySlot &slot : slots_) {
		// Los espacios vacíos pueden almacenar una pila nueva.
		if (slot.empty()) {
			free_space += stack_limit;
		} else if (slot.id == stack.id &&
			   slot.quality == stack.quality) {
			// Los espacios compatibles descuentan la capacidad restante.
			const std::uint16_t slot_limit =
				std::min(slot.max_stack, item::MAX_STACK_SIZE);
			if (slot.quantity < slot_limit) {
				free_space +=
					static_cast<std::uint32_t>(slot_limit) -
					slot.quantity;
			}
		}

		// No sigo recorriendo si ya hay espacio suficiente.
		if (free_space >= stack.quantity) {
			return stack.quantity;
		}
	}

	// Devuelve el espacio disponible, limitado a la cantidad solicitada.
	return static_cast<std::uint16_t>(std::min(
		free_space, static_cast<std::uint32_t>(stack.quantity)));
}

std::uint16_t Inventory::remove(const std::size_t slot,
				const std::uint16_t quantity)
{
	if (!valid_slot(slot) || quantity == 0) {
		return 0;
	}

	InventorySlot &target = slots_[slot];
	if (target.empty()) {
		return 0;
	}

	const std::uint16_t removed = std::min(quantity, target.quantity);
	target.quantity = static_cast<std::uint16_t>(target.quantity - removed);
	if (target.empty()) {
		target.id = core::ItemId{};
		target.max_stack = 1;
		target.quality = Quality::BASE;
	}
	set_changed(true);
	return removed;
}

bool Inventory::move(const std::size_t from, const std::size_t to)
{
	if (!valid_slot(from) || !valid_slot(to)) {
		return false;
	}
	if (from == to) {
		return true;
	}

	const bool slot_moved = move_slot(slots_[from], slots_[to]);
	if (slot_moved) {
		set_changed(true);
	}

	return slot_moved;
}

bool Inventory::move_to(Inventory &destination, const std::size_t from,
			const std::size_t to)
{
	if (this == &destination) {
		return move(from, to);
	}
	if (!valid_slot(from) || !destination.valid_slot(to)) {
		return false;
	}

	const bool slot_moved = move_slot(slots_[from], destination.slots_[to]);
	if (slot_moved) {
		set_changed(true);
		destination.set_changed(true);
	}
	return slot_moved;
}

std::optional<std::size_t> Inventory::find_slot(const core::ItemId &id,
						const Quality quality) const
{
	for (std::size_t i = 0; i < slots_.size(); i++) {
		const InventorySlot &slot = slots_[i];
		if (!slot.empty() && slot.id == id && slot.quality == quality) {
			return i;
		}
	}
	return std::nullopt;
}

void Inventory::clear() noexcept
{
	set_changed(true);
	std::ranges::fill(slots_, InventorySlot{});
}

bool Inventory::valid_slot(const std::size_t slot) const noexcept
{
	return slot < slots_.size();
}

bool Inventory::move_slot(InventorySlot &source, InventorySlot &destination)
{
	if (source.empty()) {
		return false;
	}

	// Si el destino está vacío, transfiere el contenido completo.
	if (destination.empty()) {
		destination = source;
		source = InventorySlot{};
		return true;
	}

	// Si ambos espacios contienen el mismo objeto y calidad, intenta apilar.
	if (source.id == destination.id &&
	    source.quality == destination.quality) {
		const std::uint16_t destination_limit =
			std::min(destination.max_stack, item::MAX_STACK_SIZE);
		if (destination.quantity >= destination_limit) {
			return false;
		}

		// Calcula cuánto espacio queda disponible en el destino.
		const std::uint32_t free_space =
			static_cast<std::uint32_t>(destination_limit) -
			destination.quantity;

		const std::uint16_t amount = static_cast<std::uint16_t>(
			std::min(free_space,
				 static_cast<std::uint32_t>(source.quantity)));

		destination.quantity = static_cast<std::uint16_t>(
			destination.quantity + amount);
		source.quantity =
			static_cast<std::uint16_t>(source.quantity - amount);

		// Restablece el espacio de origen si se transfirió su contenido.
		if (source.empty()) {
			source = InventorySlot{};
		}
		return true;
	}

	// Si los objetos son diferentes, intercambia sus contenidos.
	std::swap(source, destination);
	return true;
}
} // namespace domain::inventory
