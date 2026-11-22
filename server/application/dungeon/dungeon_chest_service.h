//
// Cofres abandonados de las cavernas.
//

#ifndef STARDEW_VALLEY_DUNGEON_CHEST_SERVICE_H
#define STARDEW_VALLEY_DUNGEON_CHEST_SERVICE_H

#include <cstdint>
#include <random>
#include <vector>

#include "server/application/enemy/enemy_service.h"
#include "server/application/player/player_manager.h"
#include "server/core/types.h"
#include "server/domain/config/game_config.h"
#include "../../domain/world/map/map.h"
#include "server/domain/world/map_position.h"
#include "server/domain/world/world.h"
#include "server/domain/decoration/chest.h"

namespace application::dungeon
{
/**
 * @brief Genera y abre los cofres abandonados de las cavernas.
 *
 * Los cofres se renuevan al comenzar cada día.
 */
class DungeonChestService final {
    public:
	DungeonChestService(player::PlayerManager &players,
			    domain::world::World &world,
			    enemy::EnemyService &enemies,
			    const domain::config::GameConfig *config = nullptr);

	/**
	 * @brief Elimina los cofres actuales y genera los del nuevo día.
	 */
	void advance_day();

	/**
	 * @brief Genera cofres abandonados en las cavernas del mundo.
	 */
	void spawn_chests();

	/**
	 * @brief Intenta abrir el cofre situado en una coordenada.
	 *
	 * @param player_id Jugador que interactúa.
	 * @param coordinate Coordenada cliqueada.
	 * @return Resultado de la interacción.
	 */
	[[nodiscard]] domain::decoration::DungeonChestOpenResult
	open_at(core::PlayerId player_id, const math::Coordinate &coordinate);

	/**
	 * @brief Abre un cofre concreto y entrega su oro al jugador.
	 */
	[[nodiscard]] domain::decoration::DungeonChestOpenResult
	open(core::PlayerId player_id, core::PlaceableId chest_id);

	[[nodiscard]] const std::vector<domain::decoration::DungeonChest> &
	chests() const noexcept;

	[[nodiscard]] const domain::decoration::DungeonChest *
	find_at(core::MapId map_id,
		const math::Coordinate &coordinate) const noexcept;

	DungeonChestService(const DungeonChestService &) = delete;
	DungeonChestService &operator=(const DungeonChestService &) = delete;

    private:
	player::PlayerManager &players_;
	domain::world::World &world_;
	enemy::EnemyService &enemies_;
	domain::config::GameConfig::Dungeon::Chests config_;
	std::vector<domain::decoration::DungeonChest> chests_;
	double interaction_radius_{ 2.5 };
	std::uint32_t next_chest_id_{ 1 };
	mutable std::mt19937 rng_;

	[[nodiscard]] domain::decoration::DungeonChest *
	find_chest(core::PlaceableId chest_id) noexcept;

	[[nodiscard]] bool
	is_occupied(const domain::world::Map &map,
		    const math::Coordinate &coordinate) const;
};
} // namespace application::dungeon

#endif // STARDEW_VALLEY_DUNGEON_CHEST_SERVICE_H
