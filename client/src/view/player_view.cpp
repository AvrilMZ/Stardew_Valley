#include "player_view.h"

#include <map>
#include <vector>

#include "sprite_layout.h"
#include "common/config.h"

static const SpriteLayout farmer_layout;

static const std::map<Direction, int> DIRECTION_TO_ROW = {
	{ DOWN, 0 },
	{ RIGHT, 1 },
	{ LEFT, 1 },
	{ UP, 2 },
};

static SDL2pp::Rect sheet_frame(int col, Direction dir)
{
	const SpriteLayout &l = farmer_layout;
	int row = DIRECTION_TO_ROW.at(dir);
	return SDL2pp::Rect(l.x_offset + col * l.frame_w,
			    l.y_offset + row * l.frame_h, l.frame_w, l.frame_h);
}

static SDL2pp::Point tile_feet(const Player &player)
{
	return SDL2pp::Point(feet_x_px(player.get_x()),
			     feet_y_px(player.get_y()));
}

static SDL2pp::Rect world_rect(const SDL2pp::Point &feet)
{
	const SpriteLayout &l = farmer_layout;
	int w = l.frame_w * SCALE;
	int h = l.frame_h * SCALE;
	return SDL2pp::Rect(feet.x - w / 2, feet.y - h, w, h);
}

uint64_t PlayerView::now_ms() const
{
	return frames * MS_PER_SECOND / FPS;
}

void PlayerView::update(const PlayerManager &players, uint64_t it)
{
	const SpriteLayout &l = farmer_layout;
	frames += it;

	for (const auto &[id, player] : players.get_all()) {
		update_position(id, player);

		Animation &walk =
			walks.try_emplace(id, l.walk_sequence, l.step_ms, FPS)
				.first->second;

		if (is_walking(id, player))
			walk.update(it);
		else
			walk.reset();
	}
}

void PlayerView::update_position(uint16_t id, const Player &player)
{
	SDL2pp::Point server_tile = tile_feet(player);
	auto [it, inserted] =
		positions.try_emplace(id, server_tile, PX_PER_TILE, now_ms());
	it->second.update(server_tile, player.is_moving(),
			  player.get_direction(), now_ms());
}

// The walk animation plays while the server says the player walks, and also
// while the drawn position is still moving (e.g. arriving after a stop).
bool PlayerView::is_walking(uint16_t id, const Player &player) const
{
	auto position = positions.find(id);
	bool drawn_moving = position != positions.end() &&
			    position->second.is_moving();
	return player.is_moving() || drawn_moving;
}

SDL2pp::Point PlayerView::drawn_feet(uint16_t id, const Player &player) const
{
	auto position = positions.find(id);
	if (position == positions.end())
		return tile_feet(player);
	return position->second.position();
}

void PlayerView::collect(const PlayerManager &players, const Camera &camera,
			 std::vector<RenderItem> &items) const
{
	for (const auto &[id, player] : players.get_all()) {
		SDL2pp::Rect dst = world_rect(drawn_feet(id, player));
		if (!camera.is_visible(dst))
			continue;

		items.push_back(make_item(id, player, dst));
	}
}

int PlayerView::current_column(uint16_t id, const Player &player) const
{
	auto walk = walks.find(id);
	if (!is_walking(id, player) || walk == walks.end())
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
