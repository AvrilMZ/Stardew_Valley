#include "game_services.h"

namespace infrastructure::game
{

GameServices::GameServices(application::player::PlayerManager &players,
			   domain::world::World &world,
			   const GameServicesSetup &setup)
	: inventory(players, setup.items, setup.action_energy_cost)
	, decorations(players, setup.items, world)
	, common_chests(world, inventory,
			setup.config.player.interaction_radius)
	, farm(players, setup.items, world, &setup.crops, setup.config)
	, animals(players, world, setup.items, setup.animals)
	, mining(players, setup.items, world, setup.config)
	, community(players, setup.items, setup.community_sets, setup.config)
	, enemies(players, world, setup.config)
	, combat(players, setup.items, world, enemies, setup.config)
	, dungeon_chests(players, world, enemies, setup.config)
	, dungeon(mining, enemies, dungeon_chests)
	, traps(players, world, setup.config)
	, market(players, setup.items, setup.config, setup.vendors, &world)
	, time_events()
	, time(domain::time::GameClock{ domain::time::GameTime{
						setup.initial_day },
					setup.game_minutes_per_real_second },
	       time_events)
	, day(time, time_events, players, world, setup.config)
{
	// Conexiones entre servicios.
	combat.add_listener(community);
	community.set_market_bonus_receiver(&market);
	community.set_animal_service(&animals);
	market.set_animal_service(&animals);
}

} // namespace infrastructure::game
