#ifndef STARDEW_VALLEY_ANIMAL_MOVEMENT_SERVICE_H
#define STARDEW_VALLEY_ANIMAL_MOVEMENT_SERVICE_H

#include <chrono>
#include <random>
#include <unordered_map>
#include <vector>

#include "server/core/types.h"
#include "server/domain/animal/animal.h"
#include "server/domain/world/world.h"

namespace application::animal
{
/**
 * @brief Simula el movimiento de los animales de granja.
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
	 * @brief Busca el primer mapa de granja del mundo.
	 *
	 * @param world Mundo donde se realiza la búsqueda.
	 * @return Mapa de granja o nullptr si no existe.
	 */
	[[nodiscard]] domain::world::Map *
	find_farm_map(domain::world::World &world) const;

	/**
	 * @brief Avanza un animal según su velocidad y estado de pausa.
	 *
	 * @param animal Animal que se actualizará.
	 * @param farm Mapa de granja usado para comprobar transitabilidad.
	 * @param world Mundo usado para comprobar colisiones dinámicas.
	 * @param seconds Tiempo transcurrido en segundos.
	 */
	void advance_animal(domain::animal::Animal &animal,
			    const domain::world::Map &farm,
			    const domain::world::World &world, double seconds);

	/**
	 * @brief Consume el tiempo restante de pausa del animal.
	 *
	 * @param animal Animal cuya pausa se actualiza.
	 * @param seconds Tiempo transcurrido en segundos.
	 * @return true si el animal todavía está en pausa.
	 */
	[[nodiscard]] bool consume_pause(domain::animal::Animal &animal,
					 double seconds);

	/**
	 * @brief Puede iniciar una pausa aleatoria al comienzo de una casilla.
	 *
	 * @param animal Animal que puede entrar en pausa.
	 * @return true si se inició una pausa.
	 */
	[[nodiscard]] bool
	try_pause_at_tile_start(domain::animal::Animal &animal);

	/**
	 * @brief Comprueba si el animal está al comienzo de una casilla.
	 *
	 * @param animal Animal que se comprobará.
	 * @return true si ambas coordenadas están alineadas con una casilla.
	 */
	[[nodiscard]] bool
	is_at_tile_start(const domain::animal::Animal &animal) const;

	/**
	 * @brief Mueve al animal una unidad si la siguiente casilla es transitable.
	 *
	 * @param animal Animal que se moverá.
	 * @param farm Mapa usado para comprobar límites y transitabilidad.
	 * @param world Mundo usado para comprobar colisiones dinámicas.
	 * @return true si el animal se movió.
	 */
	[[nodiscard]] bool try_move_one_unit(domain::animal::Animal &animal,
					     const domain::world::Map &farm,
					     const domain::world::World &world);
};
} // namespace application::animal

#endif // STARDEW_VALLEY_ANIMAL_MOVEMENT_SERVICE_H
