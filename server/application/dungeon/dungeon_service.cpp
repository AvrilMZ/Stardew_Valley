//
// Orquestación de los elementos de una mazmorra.
//

#include "dungeon_service.h"

namespace application::dungeon
{
DungeonService::DungeonService(mining::MiningService &mining,
			       enemy::EnemyService &enemies,
			       DungeonChestService &chests) noexcept
	: mining_(mining),
	  enemies_(enemies),
	  chests_(chests)
{
}

void DungeonService::spawn_initial()
{
	mining_.spawn_minerals();
	enemies_.spawn_enemies();
	chests_.spawn_chests();
}

void DungeonService::advance_day()
{
	mining_.advance_day();
	enemies_.advance_day();
	chests_.advance_day();
}
} // namespace application::dungeon
