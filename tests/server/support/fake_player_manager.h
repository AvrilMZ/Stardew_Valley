#ifndef STARDEW_VALLEY_FAKE_PLAYER_MANAGER_H
#define STARDEW_VALLEY_FAKE_PLAYER_MANAGER_H

#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "common/customization/character.h"
#include "server/application/item/item_registry.h"
#include "server/application/player/player_initializer.h"
#include "server/application/player/player_manager.h"
#include "server/core/types.h"
#include "server/domain/player/player.h"
#include "server/domain/world/map/map.h"
#include "server/domain/world/world.h"
#include "tests/server/support/test_character.h"

namespace tests
{
class FakePlayerManager {
    public:
	FakePlayerManager()
	{
		auto map = std::make_unique<domain::world::Map>(
			core::MapId{ 0 }, "Test", 5, 5,
			domain::world::MapType::Town);

		for (int y = 0; y < map->get_height(); ++y) {
			for (int x = 0; x < map->get_width(); ++x) {
				domain::world::Tile tile{};
				tile.properties.walkable = true;
				map->set_tile(math::Coordinate{ x, y }, tile);
			}
		}

		world_.add_map(std::move(map));

		initializer_ = std::make_unique<
			application::player::PlayerInitializer>(
			items_, std::vector<core::ItemId>{}, 0, 0);
		manager_ = std::make_unique<
			application::player::PlayerManager>(world_,
							    *initializer_);
	}

	operator application::player::PlayerManager &()
	{
		return *manager_;
	}

	operator const application::player::PlayerManager &() const
	{
		return *manager_;
	}

	domain::player::Player &add(const core::PlayerId id,
				    const Customization::Character &character)
	{
		return manager_->add(id, character);
	}

	/** Agrega un jugador a partir de su nombre, sin exponer Customization. */
	domain::player::Player &add(const core::PlayerId id,
				    const std::string &name)
	{
		return add(id, tests::make_character(name));
	}

	void remove(const core::PlayerId id)
	{
		manager_->remove(id);
	}

	domain::player::Player *find(const core::PlayerId id)
	{
		return manager_->find(id);
	}

	std::vector<domain::player::Player *> all()
	{
		return manager_->all();
	}

    private:
	domain::world::World world_{ 4.0 };
	application::item::ItemRegistry items_;
	std::unique_ptr<application::player::PlayerInitializer> initializer_;
	std::unique_ptr<application::player::PlayerManager> manager_;
};
} // namespace tests

#endif //STARDEW_VALLEY_FAKE_PLAYER_MANAGER_H