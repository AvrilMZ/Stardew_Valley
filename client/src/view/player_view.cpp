#include "player_view.h"

#include <map>
#include <vector>

#include "sprite_layout.h"
#include "common/config.h"

namespace
{
// Layout of farmer/farmer_base.png:
// - every frame is FRAME_W x FRAME_H pixels;
constexpr int FRAME_W = 16;
constexpr int FRAME_H = 32;
constexpr int ARMS_OFFSET_PX = 96;

const std::map<Direction, int> DIRECTION_TO_ROW = {
	{ DOWN, 0 },
	{ RIGHT, 1 },
	{ LEFT, 1 },
	{ UP, 2 },
};

const std::vector<int> WALK_COLUMNS = { 0, 1, 0, 2 };
constexpr uint32_t STEP_MS = 133;
} // namespace

PlayerView::PlayerView(SpriteFactory &sprites)
	: farmer(sprites.from_rect(Sheets::FARMER,
				   SDL2pp::Rect(0, 0, FRAME_W, FRAME_H)))
{
}

void PlayerView::update(const PlayerManager &players, uint64_t it)
{
	const auto &all = players.get_all();

	// Forget the animations of players that left.
	std::erase_if(walks, [&all](const auto &walk) {
		return !all.contains(walk.first);
	});

	for (const auto &[id, player] : all) {
		Animation &walk =
			walks.try_emplace(id, WALK_COLUMNS, STEP_MS, FPS)
				.first->second;

		if (player.is_moving())
			walk.update(it);
		else
			walk.reset(); // back to column 0: standing still
	}
}

void PlayerView::collect(const PlayerManager &players,
			 std::vector<Drawable> &items) const
{
	for (const auto &[id, player] : players.get_all()) {
		Sprite body = farmer;
		body.src =
			frame_src(current_column(id), player.get_direction());

		Sprite arms = body;
		arms.src.x += ARMS_OFFSET_PX;

		SDL2pp::Rect dst = Tiles::place_on_feet(
			body, Tiles::feet_x_px(player.get_x()),
			Tiles::feet_y_px(player.get_y()));
		bool flip = player.get_direction() == LEFT;

		// Same base: the stable sort keeps the arms after the body.
		items.push_back({ body, dst, flip });
		items.push_back({ arms, dst, flip });
	}
}

// Column of the walking animation the player is in (0 if it has none yet).
int PlayerView::current_column(uint16_t id) const
{
	auto walk = walks.find(id);
	if (walk == walks.end())
		return 0;
	return walk->second.current_frame();
}

// Part of the farmer sheet for that column and direction.
SDL2pp::Rect PlayerView::frame_src(int column, Direction dir) const
{
	int row = DIRECTION_TO_ROW.at(dir);
	return SDL2pp::Rect(column * FRAME_W, row * FRAME_H, FRAME_W, FRAME_H);
}
