//
// Created by avril on 13/10/26.
//

#ifndef STARDEW_VALLEY_CONFIG_LOADER_H
#define STARDEW_VALLEY_CONFIG_LOADER_H
#include "server/application/config/i_config_loader.h"

#include <stdexcept>
#include <string>

namespace infrastructure::config
{
/**
 * @brief Error producido al cargar o validar la configuración.
 */
class ConfigError final : public std::runtime_error {
    public:
	explicit ConfigError(const std::string &message) : std::runtime_error(message)
	{
	}
};

/**
 * @brief Implementación de IConfigLoader basada en toml++.
 */
class TomlConfigLoader final : public application::ports::IConfigLoader {
    public:
	TomlConfigLoader() = default;

	[[nodiscard]] domain::config::GameConfig load(const std::string &path) const override;

	TomlConfigLoader(const TomlConfigLoader &) = delete;
	TomlConfigLoader &operator=(const TomlConfigLoader &) = delete;
};
} // namespace infrastructure::config

#endif //STARDEW_VALLEY_CONFIG_LOADER_H
