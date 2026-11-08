#include "player_view.h"

#include <map>
#include <vector>

#include "sprite_layout.h"
#include "common/config.h"

const SpriteLayout farmer_layout;

const std::map<Direction, int> DIRECTION_TO_ROW = {
	{ DOWN, 0 },
	{ RIGHT, 1 },
	{ LEFT, 1 },
	{ UP, 2 },
};

SDL2pp::Rect PlayerView::sheet_frame(int col, Direction dir) const
{
	const SpriteLayout &l = farmer_layout;
	int row = DIRECTION_TO_ROW.at(dir);
	return SDL2pp::Rect(l.x_offset + col * l.frame_w,
			    l.y_offset + row * l.frame_h, l.frame_w, l.frame_h);
}

SDL2pp::Rect PlayerView::world_rect(const Player &player) const
{
	const SpriteLayout &l = farmer_layout;
	int w = l.frame_w * SCALE;
	int h = l.frame_h * SCALE;
	int feet_x = feet_x_px(player.get_x());
	int feet_y = feet_y_px(player.get_y());
	return SDL2pp::Rect(feet_x - w / 2, feet_y - h, w, h);
}

void PlayerView::update(const PlayerManager &players, uint64_t it)
{
	const SpriteLayout &l = farmer_layout;

	for (const auto &[id, player] : players.get_all()) {
		Animation &walk =
			walks.try_emplace(id, l.walk_sequence, l.step_ms, FPS)
				.first->second;

		if (player.is_moving())
			walk.update(it);
		else
			walk.reset();
	}
}

void PlayerView::collect(const PlayerManager &players, const Camera &camera,
			 std::vector<RenderItem> &items) const
{
	for (const auto &[id, player] : players.get_all()) {
		SDL2pp::Rect dst = world_rect(player);
		if (!camera.is_visible(dst))
			continue;

		items.push_back(make_item(id, player, dst));
	}
}

int PlayerView::current_column(uint16_t id, const Player &player) const
{
	auto walk = walks.find(id);
	if (!player.is_moving() || walk == walks.end())
		return 0;
	return walk->second.current_frame();
}

RenderItem PlayerView::make_item(uint16_t id, const Player &player,
				 const SDL2pp::Rect &dst) const
{
	SDL2pp::Rect body =
		sheet_frame(current_column(id, player), player.get_direction());
	SDL2pp::Rect arms = body;
	arms.x += farmer_layout.arms_offset;

	bool flip = player.get_direction() == LEFT;
	int feet_y = dst.y + dst.h;

	RenderItem item{ feet_y, {} };
	item.commands.push_back({ FARMER_SHEET, body, dst, flip });
	item.commands.push_back({ FARMER_SHEET, arms, dst, flip });
	return item;
}
