#include "server.h"

#include <iostream>
#include <memory>
#include <string>
#include <utility>

#include "server/domain/world/map.h"
#include "server/domain/world/tile.h"
#include "server/infrastructure/network/acceptor.h"

#define QUIT "q"

namespace
{
constexpr int DEFAULT_MAP_WIDTH = 32;
constexpr int DEFAULT_MAP_HEIGHT = 32;
} // namespace

Server::Server(const char *servname, const domain::config::GameConfig &config,
	       domain::config::GameData loaded_game_data)
	: monitor()
	, world(config.player.move_speed_tiles_per_second)
	, game_data(std::move(loaded_game_data))
	, items(game_data.items)
	, initializer(items, game_data.starting_items,
		      config.player.initial_gold_min,
		      config.player.initial_gold_max,
		      domain::player::Vitals{
			      .health = config.player.initial_health,
			      .max_health = config.player.max_health,
			      .energy = config.player.initial_energy,
			      .max_energy = config.player.max_energy })
	, players(world, initializer)
	, loop(monitor, world, players, items,
	       config.time.game_minutes_per_real_second(),
	       config.game.tick_rate, config.player.action_energy_cost)
	, acceptor(servname, monitor, loop.get_requests_queue())
{
	setup_world();
}

// FIXME: mundo hardcodeado para probar
void Server::setup_world()
{
	auto map = std::make_unique<domain::world::Map>(core::MapId{ 0 },
							"Farm",
							DEFAULT_MAP_WIDTH,
							DEFAULT_MAP_HEIGHT);

	for (int y = 0; y < DEFAULT_MAP_HEIGHT; ++y) {
		for (int x = 0; x < DEFAULT_MAP_WIDTH; ++x) {
			domain::world::Tile tile{};
			tile.properties.walkable = true;
			map->set_tile(math::Coordinate{ x, y }, tile);
		}
	}

	world.add_map(std::move(map));
}

void Server::run()
{
	loop.start();
	acceptor.start();
	std::string line;
	do {
		getline(std::cin, line);
	} while (line != QUIT);
}

Server::~Server()
{
	acceptor.stop();
	acceptor.join();
	loop.stop();
	loop.join();
}
