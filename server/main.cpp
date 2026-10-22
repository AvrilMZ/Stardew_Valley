#include <iostream>
#include <exception>

#include "server.h"
#include "server/infrastructure/config/config_loader.h"

#define ARGC_SERVER 2
#define SERVNAME_INDEX 1
constexpr const char *CONFIG_PATH = "server/config/game.toml";

int main(const int argc, const char *argv[])
{
	if (argc != ARGC_SERVER) {
		std::cerr
			<< "Invalid call: incorrect number of arguments. Expected: <servicename/port>\n";
		return 1;
	}

	try {
		infrastructure::config::TomlConfigLoader loader;
		const auto config = loader.load(CONFIG_PATH);

		std::cout
			<< "Configuración cargada: " << config.game.max_players
			<< " jugadores máximo, tick rate "
			<< config.game.tick_rate << " Hz\n";
		return 0;
	} catch (const std::exception &error) {
		std::cerr
			<< "Error al cargar la configuración: " << error.what()
			<< '\n';
		return 1;
	}

	try {
		Server server(argv[SERVNAME_INDEX]);
		server.run();
	} catch (const std::exception &e) {
		std::cerr << "MainServer: " << e.what() << std::endl;
		return 1;
	}

	return 0;
}
