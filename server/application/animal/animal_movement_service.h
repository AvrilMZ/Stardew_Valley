#ifndef STARDEW_VALLEY_ANIMAL_MOVEMENT_SERVICE_H
#define STARDEW_VALLEY_ANIMAL_MOVEMENT_SERVICE_H

#include <chrono>
#include <random>
#include <vector>

#include "server/core/types.h"
#include "server/domain/animal/animal.h"
#include "server/domain/world/world.h"

namespace application::animal
{
/**
 * @brief Simula el divague de los animales de granja.
 */
class AnimalMovementService final {
    public:
	explicit AnimalMovementService(std::mt19937 &rng) noexcept;

	/**
	 * @brief Avanza todos los animales durante el tiempo transcurrido.
	 *
	 * @param animals Animales cuyas posiciones se actualizarán.
	 * @param world Mundo que contiene el mapa de granja.
	 * @param dt Tiempo transcurrido desde la actualización anterior.
	 */
	void update(std::vector<domain::animal::Animal> &animals,
		    domain::world::World &world,
		    std::chrono::duration<double> dt);

    private:
	std::mt19937 &rng_;

	/**
	 * @brief Avanza un animal según su velocidad y estado de pausa.
	 */
	void advance_animal(domain::animal::Animal &animal,
			    const domain::world::World &world, double seconds);

	/**
	 * @brief Consume el tiempo restante de pausa del animal.
	 *
	 * @return true si el animal todavía está en pausa.
	 */
	[[nodiscard]] bool consume_pause(domain::animal::Animal &animal,
					 double seconds);

	/**
	 * @brief Puede iniciar una pausa aleatoria al comienzo de una casilla.
	 *
	 * @return true si se inició una pausa.
	 */
	[[nodiscard]] bool
	try_pause_at_tile_start(domain::animal::Animal &animal);

	/**
	 * @brief Comprueba si las unidades están al comienzo de un tile.
	 */
	[[nodiscard]] static bool is_at_tile_start(
		const math::Coordinate &units) noexcept;

	/**
	 * @brief Elige la primera dirección transitable desde un orden aleatorio.
	 *
	 * Igual que los enemigos: no fija una dirección que no se pueda recorrer.
	 *
	 * @return true si encontró una dirección válida.
	 */
	[[nodiscard]] bool pick_direction_at_tile_start(
		domain::animal::Animal &animal,
		const domain::world::World &world,
		const math::Coordinate &units);

	/**
	 * @brief Mueve al animal una unidad usando la colisión compartida.
	 *
	 * @return true si se movió.
	 */
	[[nodiscard]] bool try_step(domain::animal::Animal &animal,
				    const domain::world::World &world,
				    const math::Coordinate &units,
				    core::Direction direction);

	/**
	 * @brief Retrocede al inicio del tile si un obstáculo bloquea a mitad
	 * del recorrido, para reelegir dirección en el próximo tick.
	 */
	[[nodiscard]] bool try_reverse_to_tile_start(
		domain::animal::Animal &animal,
		const domain::world::World &world,
		const math::Coordinate &units);
};
} // namespace application::animal

#endif // STARDEW_VALLEY_ANIMAL_MOVEMENT_SERVICE_H
