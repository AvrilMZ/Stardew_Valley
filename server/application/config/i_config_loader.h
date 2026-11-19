//
// Created by avril on 13/10/26.
//

#ifndef STARDEW_VALLEY_I_CONFIG_LOADER_H
#define STARDEW_VALLEY_I_CONFIG_LOADER_H
#include "server/domain/config/game_config.h"

#include <string>

namespace application::ports
{
class IConfigLoader {
    public:
	IConfigLoader() = default;
	virtual ~IConfigLoader() = default;

	/**
	 * @brief Carga la configuración desde la ruta indicada.
	 *
	 * @param path Ruta al archivo de configuración.
	 * @return La configuración cargada.
	 * @throws std::exception Si el archivo no existe o no es válido.
	 */
	[[nodiscard]] virtual domain::config::GameConfig load(const std::string &path) const = 0;

	IConfigLoader(const IConfigLoader &) = delete;
	IConfigLoader &operator=(const IConfigLoader &) = delete;
};
} // namespace application::ports

#endif //STARDEW_VALLEY_I_CONFIG_LOADER_H
