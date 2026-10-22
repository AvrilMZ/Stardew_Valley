#include "server/infrastructure/config/config_loader.h"

#include <exception>
#include <iostream>

constexpr const char *CONFIG_PATH = "server/config/game.toml";

int main()
{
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
}
