//
// Created by avril on 25/9/26.
//

#ifndef STARDEW_VALLEY_PLAYER_H
#define STARDEW_VALLEY_PLAYER_H

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

#include "common/customization/character.h"
#include "server/core/types.h"
#include "server/domain/capabilities/health.h"
#include "server/domain/capabilities/i_container.h"
#include "server/domain/capabilities/i_nameable.h"
#include "server/domain/capabilities/i_damageable.h"
#include "server/domain/inventory/inventory.h"
#include "server/domain/world/map_position.h"
#include "server/domain/world/movement/movable_entity.h"

namespace domain::player
{
struct Vitals {
	int health{ 100 };
	int max_health{ 100 };
	int energy{ 100 };
	int max_energy{ 100 };
};

class Player : public world::MovableEntity,
	       public capabilities::INameable,
	       public capabilities::IDamageable,
	       public capabilities::IContainer {
    public:
	Player(core::PlayerId id, const Customization::Character &character,
	       world::MapPosition spawn, Vitals vitals = {});

	/**
	 * @brief Obtiene el identificador del jugador.
	 *
	 * @return Identificador único del jugador.
	 */
	[[nodiscard]] core::PlayerId get_id() const noexcept;

	/**
	 * @brief Obtiene el nombre del jugador.
	 *
	 * @return Vista del nombre almacenado por el jugador.
	 */
	[[nodiscard]] std::string_view get_name() const noexcept override;

	/**
	 * @brief Obtiene la apariencia y nombre del jugador.
	 *
	 * @return Character con name y Appearance del jugador.
	 */
	[[nodiscard]] const Customization::Character &
	get_character() const noexcept;

	/**
	 * @brief Obtiene la vida actual del jugador.
	 *
	 * @return Puntos de vida actuales.
	 */
	[[nodiscard]] std::int32_t get_health() const noexcept;

	/**
	 * @brief Obtiene la vida máxima del jugador.
	 *
	 * @return Puntos de vida máximos.
	 */
	[[nodiscard]] int get_max_health() const noexcept;

	/**
	 * @brief Aplica daño al jugador; si la vida llega a cero, lo hace colapsar.
	 *
	 * @param amount Cantidad de daño. Los valores no positivos se ignoran.
	 * @return Daño efectivamente aplicado.
	 */
	std::int32_t take_damage(std::int32_t amount) override;

	/**
	 * @brief Obtiene la energía actual del jugador.
	 *
	 * @return Puntos de energía actuales.
	 */
	[[nodiscard]] int get_energy() const noexcept;

	/**
	 * @brief Obtiene la energía máxima del jugador.
	 *
	 * @return Puntos de energía máximos.
	 */
	[[nodiscard]] int get_max_energy() const noexcept;

	/**
	 * @brief Indica si el jugador está inconsciente.
	 *
	 * @return `true` si colapsó; de lo contrario, `false`.
	 */
	[[nodiscard]] bool is_unconscious() const noexcept;

	/**
	 * @brief Indica si el jugador está durmiendo.
	 *
	 * @return `true` si está durmiendo; de lo contrario, `false`.
	 */
	[[nodiscard]] bool is_sleeping() const noexcept;

	/**
	 * @brief Comprueba si el jugador puede actuar.
	 *
	 * @return `true` si no está inconsciente ni durmiendo.
	 */
	[[nodiscard]] bool can_act() const noexcept;

	/**
	 * @brief Calcula el multiplicador de velocidad según la energía actual.
	 *
	 * @return `0.5` si la energía es como máximo el 10% de su máximo; `1.0`
	 * en caso contrario.
	 */
	[[nodiscard]] double get_speed_multiplier() const noexcept;

	/**
	 * @brief Calcula el multiplicador de efectividad según la vida actual.
	 *
	 * @return `0.5` si la vida es como máximo el 20% de su máximo; `1.0`
	 * en caso contrario.
	 */
	[[nodiscard]] double get_effectiveness_multiplier() const noexcept;

	/**
	 * @brief Aplica el multiplicador de efectividad a un valor base.
	 *
	 * @param base_value Valor original de la acción.
	 * @return El valor efectivo de la acción.
	 */
	[[nodiscard]] int effective_value(int base_value) const noexcept;

	/**
	 * @brief Reemplaza los valores de vida y energía y actualiza la consciencia.
	 *
	 * @param vitals Nuevos valores; los máximos se limitan a un mínimo de uno
	 * y los valores actuales al rango entre cero y su máximo.
	 */
	void set_vitals(const Vitals &vitals) noexcept;

	/**
	 * @brief Descuenta energía y hace colapsar al jugador si llega a cero.
	 *
	 * @param amount Energía a descontar. Se ignora si no es positiva o si el
	 * jugador ya está inconsciente.
	 */
	void consume_energy(int amount) noexcept;

	/**
	 * @brief Intenta realizar una acción que consume energía.
	 *
	 * @param energy_cost Energía que consume la acción.
	 * @return `false` si no puede actuar; de lo contrario, `true`.
	 */
	[[nodiscard]] bool perform_action(int energy_cost) noexcept;

	/**
	 * @brief Restaura vida y energía al máximo y marca al jugador como dormido.
	 */
	void sleep() noexcept;

	/**
	 * @brief Despierta al inicio de un nuevo día.
	 *
	 * @param rested `true` para restaurar vida y energía al máximo; `false`
	 * para restaurar la mitad de cada máximo.
	 */
	void wake_up(bool rested) noexcept;

	/**
	 * @brief Deja al jugador inconsciente y detiene su movimiento.
	 */
	void collapse() noexcept;

	/**
	 * @brief Obtiene el oro actual del jugador.
	 *
	 * @return Cantidad de oro.
	 */
	[[nodiscard]] std::int32_t get_gold() const noexcept;

	/**
	 * @brief Establece la cantidad de oro del jugador.
	 *
	 * @param gold Nueva cantidad de oro.
	 */
	void set_gold(std::int32_t gold) noexcept;

	/**
	 * @brief Obtiene el inventario modificable del jugador.
	 *
	 * @return Referencia al inventario del jugador.
	 */
	[[nodiscard]] inventory::Inventory &get_inventory() noexcept override;

	/**
	 * @brief Obtiene el inventario sin permitir modificarlo.
	 *
	 * @return Referencia constante al inventario del jugador.
	 */
	[[nodiscard]] const inventory::Inventory &
	get_inventory() const noexcept override;

	/**
	 * @brief Selecciona un slot del inventario.
	 *
	 * @param slot Índice del slot que se quiere seleccionar.
	 * @return `true` si el índice pertenece al inventario; de lo contrario,
	 * `false` y la selección no cambia.
	 */
	[[nodiscard]] bool select_slot(std::size_t slot) noexcept;

	/**
	 * @brief Obtiene el índice del slot seleccionado.
	 *
	 * @return Índice del slot seleccionado.
	 */
	[[nodiscard]] std::size_t get_selected_slot() const noexcept;

	/**
	 * @brief Obtiene el item del slot seleccionado.
	 *
	 * @return Puntero al slot seleccionado, o `nullptr` si está vacío.
	 */
	[[nodiscard]] const inventory::InventorySlot *
	get_selected_item() const noexcept;

	/**
	 * @brief Indica si al menos una estadística del jugador fue modificada
	 * respecto a la versión que tiene el cliente.
	 */
	[[nodiscard]] bool stats_have_changed() const noexcept;

	/**
	 * @brief Actualiza el flag que indica si las stats fueron modificadas.
	 */
	void set_stats_changed(bool new_stats_changed) noexcept;

	/**
	 * @brief Indica si el jugador está viendo el mapa general.
	 */
	[[nodiscard]] bool is_map_open() const noexcept;

	/**
	 * @brief Actualiza el flag que indica si el mapa general está abierto.
	 */
	void set_map_open(bool map_open) noexcept;

	Player(const Player &) = delete;
	Player &operator=(const Player &) = delete;

    private:
	const core::PlayerId id_;
	const Customization::Character character_;
	capabilities::Health health_;
	int energy_;
	int max_energy_;
	bool unconscious_{ false };
	bool sleeping_{ false };
	std::int32_t gold_{ 0 };
	inventory::Inventory inventory_{ inventory::HOTBAR_SLOTS };
	std::size_t selected_slot_{ 0 };
	bool stats_changed_{ true };
	bool map_open_{ false };

	/**
	 * @brief Comprueba si la energía está en el umbral bajo.
	 *
	 * @return `true` si es como máximo el 10% de la energía máxima.
	 */
	[[nodiscard]] bool is_low_energy() const noexcept;

	/**
	 * @brief Comprueba si la vida está en el umbral bajo.
	 *
	 * @return `true` si es como máximo el 20% de la vida máxima.
	 */
	[[nodiscard]] bool is_low_health() const noexcept;
};
} // namespace domain::player

#endif //STARDEW_VALLEY_PLAYER_H
