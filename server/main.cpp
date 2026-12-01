#include <exception>
#include <iostream>
#include <utility>

#include "server/server.h"
#include "server/infrastructure/config/config_loader.h"
#include "server/infrastructure/config/game_data_loader.h"

#ifndef SV_SERVER_CONFIG_PATH
#define SV_SERVER_CONFIG_PATH "server/config/game.toml"
#endif

#ifndef SV_SERVER_DATA_PATH
#define SV_SERVER_DATA_PATH "server/data/game_data.toml"
#endif

constexpr int ARGC_SERVER = 2;
constexpr int SERVNAME_INDEX = 1;
constexpr const char *CONFIG_PATH = SV_SERVER_CONFIG_PATH;
constexpr const char *GAME_DATA_PATH = SV_SERVER_DATA_PATH;

int main(int argc, char *argv[])
{
	if (argc != ARGC_SERVER) {
		std::cerr
			<< "Invalid call: incorrect number of arguments. Expected: <servicename/port>\n";
		return 1;
	}

	try {
		infrastructure::config::TomlConfigLoader loader;
		const domain::config::GameConfig config =
			loader.load(CONFIG_PATH);

		infrastructure::config::TomlGameDataLoader game_data_loader;
		domain::config::GameData game_data =
			game_data_loader.load(GAME_DATA_PATH);

		Server server(argv[SERVNAME_INDEX], config,
			      std::move(game_data));
		server.run();
	} catch (const std::exception &e) {
		std::cerr << "MainServer: " << e.what() << std::endl;
		return 1;
	}

	return 0;
}
