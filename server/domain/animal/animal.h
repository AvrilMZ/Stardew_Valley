//
// Instancia de un animal de granja.
//

#ifndef STARDEW_VALLEY_ANIMAL_H
#define STARDEW_VALLEY_ANIMAL_H

#include <cstdint>
#include <optional>

#include "server/core/types.h"
#include "server/domain/world/map_position.h"
#include "server/domain/world/movement/movable_entity.h"

namespace domain::animal
{
struct AnimalDefinition {
	core::AnimalId species{};
	core::ItemId product_id{};
	bool accumulates_products{ false };

	std::uint32_t max_per_farm{ 0 };
	std::uint32_t production_days{ 1 };

	// Parámetros de divague.
	double move_speed_tiles_per_second{ 0.0 };
	double pause_min_seconds{ 0.0 };
	double pause_max_seconds{ 0.0 };
};

/**
 * @brief Productos obtenidos al recolectar un animal.
 */
struct MilkYield {
	core::ItemId product_id{};
	std::uint32_t quantity{ 0 };
};

/**
 * @brief Estado de producción de un animal que cambia durante el
 * juego: los días desde que produjo y los productos por recolectar.
 *
 * Permite reconstruir un animal al cargar una partida guardada.
 */
struct AnimalState {
	std::uint32_t days_since_production{ 0 };
	std::uint32_t pending_products{ 0 };
};

class Animal : public world::MovableEntity {
    public:
	Animal(AnimalDefinition definition,
	       std::optional<world::MapPosition> position = std::nullopt);

	/**
	 * @brief Crea un animal con un estado de producción ya avanzado, para
	 * restaurarlo desde una partida guardada.
	 *
	 * La posición no se recibe: se asigna después, al ubicarlo en la granja.
	 */
	Animal(AnimalDefinition definition, const AnimalState &state);

	/**
	 * @brief Devuelve la definición completa de la especie del animal.
	 *
	 * @return Referencia constante a la definición interna.
	 */
	[[nodiscard]] const AnimalDefinition &get_definition() const noexcept;

	/**
	 * @brief Devuelve el identificador de especie del animal.
	 *
	 * @return Identificador de especie.
	 */
	[[nodiscard]] core::AnimalId get_species() const noexcept;

	/**
	 * @brief Devuelve el identificador del ítem que produce el animal.
	 *
	 * @return Identificador del producto.
	 */
	[[nodiscard]] core::ItemId get_product_id() const noexcept;

	/**
	 * @brief Indica si el animal acumula productos sin recolectar.
	 *
	 * @return true si sigue produciendo aunque tenga productos pendientes.
	 */
	[[nodiscard]] bool accumulates_products() const noexcept;

	/**
	 * @brief Devuelve la cantidad de días necesarios para generar un producto.
	 *
	 * @return Días de producción configurados en la definición.
	 */
	[[nodiscard]] std::uint32_t get_production_days() const noexcept;

	/**
	 * @brief Devuelve cuántos días lleva acumulados el animal desde el último producto.
	 *
	 * @return Contador de días desde la última producción.
	 */
	[[nodiscard]] std::uint32_t get_days_since_production() const noexcept;

	/**
	 * @brief Calcula cuántos días faltan para que el animal esté listo.
	 *
	 * @return Días restantes hasta la próxima producción (0 si ya está listo).
	 */
	[[nodiscard]] std::uint32_t days_until_ready() const noexcept;

	/**
	 * @brief Indica si el animal tiene productos listos para recolectar.
	 *
	 * @return true si tiene al menos un producto pendiente.
	 */
	[[nodiscard]] bool is_ready_to_milk() const noexcept;

	/**
	 * @brief Devuelve la cantidad de productos pendientes de recolección.
	 *
	 * @return Productos acumulados que aún no fueron retirados.
	 */
	[[nodiscard]] std::uint32_t pending_products() const noexcept;

	/**
	 * @brief Obtiene el acumulador de movimiento en unidades del mundo.
	 *
	 * @return Valor actual del acumulador.
	 */
	[[nodiscard]] double get_move_accumulator() const noexcept;

	/**
	 * @brief Establece el acumulador de movimiento.
	 *
	 * @param value Nuevo valor del acumulador (en unidades del mundo).
	 */
	void set_move_accumulator(double value) noexcept;

	/**
	 * @brief Obtiene el tiempo de pausa restante antes de reanudar el divague.
	 *
	 * @return Segundos restantes de pausa.
	 */
	[[nodiscard]] double get_pause_remaining() const noexcept;

	/**
	 * @brief Establece el tiempo de pausa restante.
	 *
	 * @param value Nuevo valor en segundos.
	 */
	void set_pause_remaining(double value) noexcept;

	/**
	 * @brief Avanza un día en el ciclo productivo del animal.
	 *
	 * Se incrementa `days_since_production_` hasta completar
	 * `production_days` y entonces se genera un producto pendiente.
	 * Los animales que no acumulan (las vacas) se detienen con un único
	 * producto listo; los que sí acumulan (las gallinas) siguen generando
	 * productos día a día.
	 *
	 * @return true si se generó un producto en este día.
	 */
	[[nodiscard]] bool advance_day() noexcept;

	/**
	 * @brief Recolecta hasta `max_quantity` productos del animal.
	 *
	 * @pre El animal debe tener productos pendientes.
	 * @param max_quantity Cantidad máxima de productos a retirar.
	 * @return Producto y cantidad realmente retirada (cero si no había nada).
	 */
	[[nodiscard]] MilkYield milk(std::uint32_t max_quantity) noexcept;

	/**
	 * @brief Retira productos pendientes del animal, hasta la cantidad solicitada.
	 *
	 * @param quantity Cantidad máxima a retirar.
	 * @return Cantidad efectivamente retirada (puede ser menor que `quantity`).
	 */
	[[nodiscard]] std::uint32_t
	take_pending_products(std::uint32_t quantity) noexcept;

    private:
	AnimalDefinition definition_;
	std::uint32_t days_since_production_{ 0 };
	std::uint32_t pending_products_{ 0 };
	double move_accumulator_{ 0.0 };
	double pause_remaining_{ 0.0 };
};
} // namespace domain::animal

#endif // STARDEW_VALLEY_ANIMAL_H
