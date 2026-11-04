#ifndef MATCH_H
#define MATCH_H

#include "common/queue.h"
#include "server/application/item/item_registry.h"
#include "server/application/player/player_initializer.h"
#include "server/application/player/player_manager.h"
#include "server/infrastructure/game/game_loop.h"
#include "server/infrastructure/network/clients_monitor.h"
#include "server/domain/world/world.h"
#include "server/domain/config/game_config.h"
#include "server/domain/config/game_data.h"

namespace infrastructure::game
{

class Match {
    private:
	infrastructure::net::ClientsMonitor clients_monitor;
	domain::world::World world;
	application::player::PlayerInitializer initializer;
	application::player::PlayerManager players;
	infrastructure::game::GameLoop loop;
	bool started = false;

	void setup_world();

    public:
	Match(const domain::config::GameConfig &config,
	      const domain::config::GameData &game_data,
	      const application::item::ItemRegistry &items);
	~Match();

	void start();

	infrastructure::net::ClientsMonitor &get_clients_monitor();

	Queue<application::ClientRequest> &get_requests_queue();
};

} // namespace infrastructure::game

#endif // MATCH_H
