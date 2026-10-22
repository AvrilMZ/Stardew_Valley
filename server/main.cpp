#include <exception>
#include <iostream>

#include "server/server.h"
#include "server/infrastructure/config/config_loader.h"

constexpr int ARGC_SERVER = 2;
constexpr int SERVNAME_INDEX = 1;
constexpr const char *CONFIG_PATH = "server/config/game.toml";

int main(int argc, char *argv[])
{
	if (argc != ARGC_SERVER) {
		std::cerr
			<< "Invalid call: incorrect number of arguments. Expected: <servicename/port>\n";
		return 1;
	}

	try {
		infrastructure::config::TomlConfigLoader loader;
		const auto config = loader.load(CONFIG_PATH);

		Server server(argv[SERVNAME_INDEX], config);
		server.run();
	} catch (const std::exception &e) {
		std::cerr << "MainServer: " << e.what() << std::endl;
		return 1;
	}

	return 0;
}
