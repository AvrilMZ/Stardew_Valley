#include "game_handlers.h"

#include "server/infrastructure/game/command_handlers/chat_handlers.h"
#include "server/infrastructure/game/command_handlers/cheats_handlers.h"
#include "server/infrastructure/game/command_handlers/community_center_handlers.h"
#include "server/infrastructure/game/command_handlers/day_handlers.h"
#include "server/infrastructure/game/command_handlers/inventory_handlers.h"
#include "server/infrastructure/game/command_handlers/map_handlers.h"
#include "server/infrastructure/game/command_handlers/market_handlers.h"
#include "server/infrastructure/game/command_handlers/match_handlers.h"
#include "server/infrastructure/game/command_handlers/movement_handlers.h"

namespace infrastructure::game
{
GameHandlers::GameHandlers(GameServices &services, net::ClientsMonitor &monitor,
			   application::player::PlayerManager &players,
			   domain::world::World &world,
			   const core::MatchId &match_id,
			   const domain::config::GameConfig &config)
{
	MatchHandlers::register_handlers(command_handler_, match_id.value(),
					 monitor);
	MovementHandlers::register_handlers(command_handler_, players);
	InventoryHandlers::register_handlers(command_handler_, monitor,
					     services.inventory, &services.farm,
					     &services.mining, &services.combat,
					     &services.decorations, &players);
	DayHandlers::register_handlers(command_handler_, services.day);
	interaction_handlers_.register_handlers(
		command_handler_,
		InteractionServices{
			.day_service = services.day,
			.world = world,
			.market = services.market,
			.monitor = monitor,
			.farm = &services.farm,
			.animals = &services.animals,
			.chests = &services.dungeon_chests,
			.common_chests = &services.common_chests,
			.community = &services.community,
			.inventory = &services.inventory,
			.config = config,
		});
	container_handlers_.register_handlers(command_handler_,
					      services.common_chests, monitor);
	MarketHandlers::register_handlers(command_handler_, services.market,
					  monitor);
	CheatsHandlers::register_handlers(command_handler_, players,
					  services.day, world,
					  services.community, services.animals,
					  monitor);
	ChatHandlers::register_handlers(command_handler_, players, monitor);
	CommunityCenterHandlers::register_handlers(command_handler_, monitor,
						   players, services.community);
	MapHandlers::register_handlers(command_handler_, players, world,
				       monitor, services.dungeon_chests);
}

void GameHandlers::handle(const application::ClientRequest &request)
{
	command_handler_.handle(request);
}

void GameHandlers::cancel_offers_by(core::PlayerId player_id,
				    net::ClientsMonitor &monitor)
{
	interaction_handlers_.cancel_offers_by(player_id, monitor);
}
} // namespace infrastructure::game
