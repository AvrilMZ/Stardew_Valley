#ifndef EDITOR_WORLD_VALIDATOR_H_
#define EDITOR_WORLD_VALIDATOR_H_

#include <optional>
#include <string>
#include "map.h"
#include "world.h"

/*
 * Verifica que un mundo exportado pueda ser jugable.
 */
class WorldValidator {
    public:
	/*
	 * Devuelve el primer problema encontrado, o vacío si el mundo es válido.
	 */
	static std::optional<std::string> validate(World &world);

    private:
	/*
	 * Verifica la granja: cabañas y borde inferior.
	 */
	static std::optional<std::string> check_farm(const Map &farm);

	/*
	 * Verifica los NPCs y el Centro Comunitario del pueblo.
	 */
	static std::optional<std::string> check_town(const Map &town);

	/*
	 * Verifica los puntos de llegada de los portales automáticos.
	 */
	static std::optional<std::string> check_crossings(const Map &farm,
							  const Map &town);

	/*
	 * Verifica cama, puerta y piso libre en el interior de la cabaña.
	 */
	static std::optional<std::string> check_interior(const Map &interior);

	/*
	 * Verifica cofres, portales, spawn y piso de cada nivel de caverna.
	 */
	static std::optional<std::string> check_caverns(World &world);

	/*
	 * Verifica un nivel de caverna individual.
	 */
	static std::optional<std::string>
	check_cavern_level(const Map &level, int index, int count);
};

#endif // EDITOR_WORLD_VALIDATOR_H_
