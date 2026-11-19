//
// Orquestación de los elementos de una mazmorra.
//

#ifndef STARDEW_VALLEY_DUNGEON_SERVICE_H
#define STARDEW_VALLEY_DUNGEON_SERVICE_H

#include "server/application/dungeon/dungeon_chest_service.h"
#include "server/application/enemy/enemy_service.h"
#include "server/application/mining/mining_service.h"

namespace application::dungeon
{
/**
 * @brief Unifica el ciclo de vida de los elementos de las mazmorras.
 *
 * Coordina el orden de aparición: primero los minerales, después los
 * enemigos y por último los cofres, para que ningún elemento quede sobre
 * la posición de otro. Cada servicio conserva la lógica de su propio
 * elemento y de su interacción.
 */
class DungeonService final {
    public:
	DungeonService(mining::MiningService &mining,
		       enemy::EnemyService &enemies,
		       DungeonChestService &chests) noexcept;

	/**
	 * @brief Genera los minerales, enemigos y cofres iniciales.
	 */
	void spawn_initial();

	/**
	 * @brief Reinicia la mazmorra al comenzar un nuevo día.
	 */
	void advance_day();

	DungeonService(const DungeonService &) = delete;
	DungeonService &operator=(const DungeonService &) = delete;

    private:
	mining::MiningService &mining_;
	enemy::EnemyService &enemies_;
	DungeonChestService &chests_;
};
} // namespace application::dungeon

#endif // STARDEW_VALLEY_DUNGEON_SERVICE_H
