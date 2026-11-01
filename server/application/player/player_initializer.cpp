//
// Created by avril on 28/10/26.
//

#include "player_initializer.h"

#include <stdexcept>
#include <utility>

namespace application::player
{
PlayerInitializer::PlayerInitializer(const item::ItemRegistry &items,
				     std::vector<core::ItemId> starting_items,
				     const std::int32_t gold_min,
				     const std::int32_t gold_max)
	: items_(items)
	, starting_items_(std::move(starting_items))
	, gold_min_(gold_min)
	, gold_max_(gold_max)
	, rng_(std::random_device{}())
{
	if (gold_min_ < 0 || gold_max_ < gold_min_) {
		throw std::invalid_argument(
			"El oro inicial debe cumplir 0 <= min <= max");
	}

	for (const core::ItemId &item_id : starting_items_) {
		if (items_.find(item_id) == nullptr) {
			throw std::invalid_argument(
				"El item inicial '" + item_id.value() +
				"' no existe en el registro");
		}
	}
}

void PlayerInitializer::initialize(domain::player::Player &player)
{
	for (const core::ItemId &item_id : starting_items_) {
		const domain::item::Item *definition = items_.find(item_id);
		if (definition == nullptr) {
			throw std::logic_error("El item inicial '" +
					       item_id.value() +
					       "' no existe en el registro");
		}

		(void)player.get_inventory().add(
			domain::item::ItemStack{ item_id, 1 },
			definition->max_stack);
	}

	std::uniform_int_distribution<std::int32_t> distribution{ gold_min_,
								  gold_max_ };
	player.set_gold(distribution(rng_));
}
} // namespace application::player
