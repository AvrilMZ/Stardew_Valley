#include "player_view.h"

#include <numeric>
#include <utility>

#include "client/src/view/sprite_layout.h"
#include "common/config.h"

namespace Farmer = SpriteSizes::Farmer;
namespace ToolUse = SpriteSizes::ToolUse;

PlayerView::Anim::Anim()
	: walk(Farmer::WALK_COLUMNS, Farmer::STEP_MS, FPS)
{
}

PlayerView::PlayerView(const FarmerCatalog &catalog)
	: catalog(catalog)
{
}

void PlayerView::update(const PlayersState &players, uint64_t it)
{
	delete_missing(players);

	for (const auto &[id, player] : players.get_all()) {
		Anim &anim = anim_of(id, player);
		update_walk(anim, player, it);
		update_tool(anim, player, it);
	}
}

void PlayerView::collect(const PlayersState &players,
			 std::vector<Drawable> &items) const
{
	for (const auto &[id, player] : players.get_all()) {
		auto found = anims.find(id);
		if (found == anims.end()) {
			add_player(player, 0, items);
			continue;
		}

		const Anim &anim = found->second;
		if (anim.tool.has_value())
			add_tool_pose(player, anim, items);
		else
			add_player(player, anim.walk.current_frame(), items);
	}
}

void PlayerView::delete_missing(const PlayersState &players)
{
	const auto &all = players.get_all();

	auto anim = anims.begin();
	while (anim != anims.end()) {
		bool still_connected = all.find(anim->first) != all.end();
		if (still_connected)
			++anim;
		else
			anim = anims.erase(anim);
	}
}

PlayerView::Anim &PlayerView::anim_of(uint16_t id, const Player &player)
{
	auto [entry, created] = anims.try_emplace(id);
	// A player seen for the first time hasn't swung yet.
	if (created)
		entry->second.last_seq = player.get_action_seq();
	return entry->second;
}

void PlayerView::update_walk(Anim &anim, const Player &player, uint64_t it)
{
	if (player.is_moving())
		anim.walk.update(it);
	else
		anim.walk.reset();
}

void PlayerView::update_tool(Anim &anim, const Player &player,
			     uint64_t it) const
{
	uint8_t seq = player.get_action_seq();
	if (seq != anim.last_seq) {
		anim.last_seq = seq;
		start_tool(anim, player.get_action(), player.get_direction());
	}

	if (!anim.tool.has_value())
		return;

	anim.tool.value().update(it);
	if (anim.tool.value().finished())
		anim.tool.reset();
}

void PlayerView::start_tool(Anim &anim, ToolAction action, Direction dir) const
{
	if (!has_steps(action, dir))
		return;

	// The animation plays step indices: 0, 1, ..., n - 1.
	std::vector<int> indices(steps_of(action, dir).size());
	std::iota(indices.begin(), indices.end(), 0);

	anim.action = action;
	anim.dir = dir;
	anim.tool.emplace(std::move(indices), ToolUse::STEP_MS, FPS, false);
}

bool PlayerView::has_steps(ToolAction action, Direction dir) const
{
	return ToolUse::STEPS.count({ action, catalog.row_of(dir) }) > 0;
}

const std::vector<PlayerView::Step> &PlayerView::steps_of(ToolAction action,
							  Direction dir) const
{
	return ToolUse::STEPS.at({ action, catalog.row_of(dir) });
}

SDL2pp::Rect PlayerView::body_dst(const Player &player, const Sprite &body)
{
	int feet_x = Tiles::feet_x_px(player.get_x());
	int feet_y = Tiles::feet_y_px(player.get_y());
	return Tiles::place_on_feet(body, feet_x, feet_y);
}

void PlayerView::add_body(SheetCell cell, const SDL2pp::Rect &dst, bool flip,
			  std::vector<Drawable> &items) const
{
	items.push_back({ catalog.body_at(cell), dst, flip });
	items.push_back({ catalog.arms_at(cell), dst, flip });
}

void PlayerView::add_player(const Player &player, int column,
			    std::vector<Drawable> &items) const
{
	Direction dir = player.get_direction();
	SheetCell cell{ column, catalog.row_of(dir) };
	SDL2pp::Rect dst = body_dst(player, catalog.body_at(cell));
	add_body(cell, dst, dir == LEFT, items);
}

void PlayerView::add_tool_pose(const Player &player, const Anim &anim,
			       std::vector<Drawable> &items) const
{
	int index = anim.tool.value().current_frame();
	const Step &step = steps_of(anim.action, anim.dir).at(index);
	bool flip = anim.dir == LEFT;

	SDL2pp::Rect dst = body_dst(player, catalog.body_at(step.farmer));
	Drawable tool = held_tool(anim.action, step, dst, flip);

	// Same sort_y for all of them: push order decides what goes in front.
	if (step.behind)
		items.push_back(tool);
	add_body(step.farmer, dst, flip, items);
	if (!step.behind)
		items.push_back(tool);
}

Drawable PlayerView::held_tool(ToolAction action, const Step &step,
			       const SDL2pp::Rect &body, bool flip) const
{
	Sprite sprite = catalog.held_tool(ToolUse::SHEET.at(action), step.tool);

	// Mirrored inside the body's width when facing left.
	int offset_x = flip ? Farmer::FRAME_W - step.offset.x - step.tool.w :
			      step.offset.x;
	SDL2pp::Rect dst(body.x + offset_x * Tiles::SCALE,
			 body.y + step.offset.y * Tiles::SCALE,
			 step.tool.w * Tiles::SCALE,
			 step.tool.h * Tiles::SCALE);

	Drawable tool(sprite, dst, flip);
	tool.sort_y = body.y + body.h;
	tool.angle = flip ? -step.angle : step.angle;
	return tool;
}
