#include "player_view.h"

#include "client/src/view/sprite_layout.h"
#include "client/src/view/view_constants.h"
#include "common/config.h"

namespace Farmer = SpriteSizes::Farmer;

PlayerView::PlayerView(const FarmerCatalog &catalog)
	: catalog(catalog)
{
}

void PlayerView::update(const PlayersState &players, uint64_t it)
{
	delete_missing(players);

	for (const auto &[id, player] : players.get_all()) {
		Animation &walk = walk_of(id);
		if (player.is_moving())
			walk.update(it);
		else
			walk.reset();
	}
}

void PlayerView::collect(const PlayersState &players,
			 std::vector<Drawable> &items) const
{
	for (const auto &[id, player] : players.get_all()) {
		auto walk_it = walks.find(id);
		int column = (walk_it != walks.end()) ?
				     walk_it->second.current_frame() :
				     0;

		add_player(player, column, items);
	}
}

void PlayerView::delete_missing(const PlayersState &players)
{
	const auto &all = players.get_all();

	auto walk = walks.begin();
	while (walk != walks.end()) {
		bool still_connected = all.find(walk->first) != all.end();
		if (still_connected)
			++walk;
		else
			walk = walks.erase(walk);
	}
}

Animation &PlayerView::walk_of(uint16_t id)
{
	auto entry = walks.try_emplace(id, Farmer::WALK_COLUMNS,
				       Farmer::STEP_MS, FPS);
	return entry.first->second;
}

void PlayerView::add_player(const Player &player, int column,
			    std::vector<Drawable> &items) const
{
	Direction dir = player.get_direction();
	int feet_x = Tiles::feet_x_px(player.get_x());
	int feet_y = Tiles::feet_y_px(player.get_y());

	Sprite body = catalog.body(column, dir);
	SDL2pp::Rect dst = Tiles::place_on_feet(body, feet_x, feet_y);
	bool flip = dir == LEFT;

	items.push_back({ body, dst, flip });
	items.push_back({ catalog.arms(column, dir), dst, flip });
}
