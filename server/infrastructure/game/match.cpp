#include <memory>
#include <utility>

#include "match.h"

#include "server/application/item/item_registry.h"
#include "server/application/player/player_initializer.h"
#include "server/application/player/player_manager.h"
#include "server/infrastructure/game/game_loop.h"
#include "server/infrastructure/network/clients_monitor.h"
#include "server/domain/world/world.h"
#include "server/domain/config/game_config.h"
#include "server/domain/config/game_data.h"

namespace
{
constexpr int DEFAULT_MAP_WIDTH = 32;
constexpr int DEFAULT_MAP_HEIGHT = 32;
} // namespace

namespace infrastructure::game
{

Match::Match(const MatchInfo &info, const domain::config::GameConfig &config,
	     const domain::config::GameData &game_data,
	     const application::item::ItemRegistry &items,
	     const application::farming::CropRegistry &crops)
	: info(info)
	, clients_monitor()
	, world(config.player.move_speed_tiles_per_second)
	, initializer(items, game_data.starting_items,
		      config.player.initial_gold_min,
		      config.player.initial_gold_max,
		      domain::player::Vitals{
			      .health = config.player.initial_health,
			      .max_health = config.player.max_health,
			      .energy = config.player.initial_energy,
			      .max_energy = config.player.max_energy })
	, players(world, initializer)
	, loop(info.id, clients_monitor, world, players, items, crops,
	       config.time.game_minutes_per_real_second(),
	       config.game.tick_rate, config.player.action_energy_cost, &config)
{
	setup_world();
}

// FIXME: mundo hardcodeado para probar
void Match::setup_world()
{
	auto map = std::make_unique<domain::world::Map>(core::MapId{ 0 },
							"Farm",
							DEFAULT_MAP_WIDTH,
							DEFAULT_MAP_HEIGHT);

	for (int y = 0; y < DEFAULT_MAP_HEIGHT; ++y) {
		for (int x = 0; x < DEFAULT_MAP_WIDTH; ++x) {
			domain::world::Tile tile{};
			tile.properties.walkable = true;
			tile.properties.tillable = true;
			tile.properties.plantable = true;
			map->set_tile(math::Coordinate{ x, y }, tile);
		}
	}

	world.add_map(std::move(map));
}

const MatchInfo &Match::get_info() const
{
	return info;
}

Queue<application::ClientRequest> &Match::get_requests_queue()
{
	return loop.get_requests_queue();
}

infrastructure::net::ClientsMonitor &Match::get_clients_monitor()
{
	return clients_monitor;
}

void Match::set_multiplayer_mode()
{
	info.mode = MatchMode::MULTIPLAYER;
}

uint32_t Match::players_count() const
{
	return players_counter;
}

void Match::increment_players_counter()
{
	players_counter++;
}

void Match::start()
{
	loop.start();
	started = true;
}

Match::~Match()
{
	if (started) {
		loop.stop();
		loop.join();
	}
}

} // namespace infrastructure::game
