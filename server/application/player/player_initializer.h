//
// Created by avril on 28/10/26.
//

#ifndef STARDEW_VALLEY_PLAYER_INITIALIZER_H
#define STARDEW_VALLEY_PLAYER_INITIALIZER_H

#include <cstdint>
#include <random>
#include <vector>

#include "server/application/item/item_registry.h"
#include "server/core/types.h"
#include "server/domain/player/player.h"

namespace application::player
{
/**
 * @brief Aplica el estado inicial de una partida a un jugador nuevo.
 */
class PlayerInitializer final {
    public:
	/**
	 * @throws std::invalid_argument si el rango de oro es inválido o si
	 * algún item inicial no existe en el registro.
	 */
	PlayerInitializer(const item::ItemRegistry &items,
			  std::vector<core::ItemId> starting_items,
			  std::int32_t gold_min, std::int32_t gold_max,
			  domain::player::Vitals vitals = {});

	/**
	 * @brief Agrega los items iniciales y asigna el oro inicial.
	 */
	void initialize(domain::player::Player &player);

	PlayerInitializer(const PlayerInitializer &) = delete;
	PlayerInitializer &operator=(const PlayerInitializer &) = delete;

    private:
	const item::ItemRegistry &items_;
	std::vector<core::ItemId> starting_items_;
	std::int32_t gold_min_;
	std::int32_t gold_max_;
	domain::player::Vitals vitals_;
	std::mt19937 rng_;
};
} // namespace application::player

#endif //STARDEW_VALLEY_PLAYER_INITIALIZER_H
