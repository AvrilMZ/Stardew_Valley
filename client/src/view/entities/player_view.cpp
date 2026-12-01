#include "player_view.h"

#include <algorithm>
#include <iterator>
#include <numeric>
#include <utility>
#include <vector>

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
		update_hurt(anim, player, it);
	}
}

void PlayerView::apply_hurt(const Anim &anim, std::vector<Drawable> &items,
			    std::size_t first) const
{
	bool odd = anim.hurt.value().current_frame() % 2 == 1;
	int shake = Farmer::HURT_SHAKE_PX * Tiles::SCALE;
	for (std::size_t i = first; i < items.size(); ++i) {
		items[i].dst.x += odd ? shake : -shake;
		if (odd) {
			items[i].alpha = Farmer::HURT_ALPHA;
		}
	}
}

void PlayerView::collect(const PlayersState &players,
			 std::vector<Drawable> &items) const
{
	for (const auto &[id, player] : players.get_all()) {
		const Look look = look_of(players, id);
		auto found = anims.find(id);
		if (found == anims.end()) {
			add_player(player, look, 0, items);
			continue;
		}

		const Anim &anim = found->second;
		std::size_t first = items.size();
		if (anim.tool.has_value())
			add_tool_pose(player, look, anim, items);
		else
			add_player(player, look, anim.walk.current_frame(),
				   items);
		if (anim.hurt.has_value())
			apply_hurt(anim, items, first);
	}
}

void PlayerView::collect_others(const PlayersState &players,
				std::vector<PlayerBody> &bodies) const
{
	for (const auto &[id, player] : players.get_all()) {
		if (players.is_local(id)) {
			continue;
		}
		SheetCell cell{ 0, catalog.row_of(player.get_direction()) };
		Sprite body = catalog.body_at(cell);
		bodies.push_back(PlayerBody{
			id, Drawable(body, body_dst(player, body)) });
	}
}

void PlayerView::delete_missing(const PlayersState &players)
{
	const auto &all = players.get_all();

	auto anim = anims.begin();
	while (anim != anims.end()) {
		bool still_connected = all.find(anim->first) != all.end();
		if (still_connected) {
			++anim;

		} else {
			anim = anims.erase(anim);
		}
	}
}

PlayerView::Anim &PlayerView::anim_of(uint16_t id, const Player &player)
{
	auto [entry, created] = anims.try_emplace(id);
	if (created) {
		entry->second.last_seq = player.get_action_seq();
		entry->second.last_hurt_seq = player.get_hurt_seq();
	}
	return entry->second;
}

void PlayerView::update_walk(Anim &anim, const Player &player, uint64_t it)
{
	if (player.is_moving()) {
		anim.walk.update(it);

	} else {
		anim.walk.reset();
	}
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

void PlayerView::update_hurt(Anim &anim, const Player &player,
			     uint64_t it) const
{
	uint8_t seq = player.get_hurt_seq();
	if (seq != anim.last_hurt_seq) {
		anim.last_hurt_seq = seq;
		std::vector<int> steps(Farmer::HURT_STEPS);
		std::iota(steps.begin(), steps.end(), 0);
		anim.hurt.emplace(std::move(steps), Farmer::HURT_STEP_MS, FPS,
				  false);
	}

	if (!anim.hurt.has_value())
		return;

	anim.hurt.value().update(it);
	if (anim.hurt.value().finished())
		anim.hurt.reset();
}

void PlayerView::start_tool(Anim &anim, ToolAction action,
			    common::Direction dir) const
{
	if (!has_steps(action, dir))
		return;

	std::vector<int> indices(steps_of(action, dir).size());
	std::iota(indices.begin(), indices.end(), 0);

	anim.action = action;
	anim.dir = dir;
	anim.tool.emplace(std::move(indices), ToolUse::STEP_MS.at(action), FPS,
			  false);
}

bool PlayerView::has_steps(ToolAction action, common::Direction dir) const
{
	return ToolUse::STEPS.count({ action, catalog.row_of(dir) }) > 0;
}

const std::vector<PlayerView::Step> &
PlayerView::steps_of(ToolAction action, common::Direction dir) const
{
	return ToolUse::STEPS.at({ action, catalog.row_of(dir) });
}

SDL2pp::Rect PlayerView::body_dst(const Player &player, const Sprite &body)
{
	int feet_x = Tiles::feet_x_px(player.get_x());
	int feet_y = Tiles::feet_y_px(player.get_y());
	return Tiles::place_on_feet(body, feet_x, feet_y);
}

PlayerView::Look PlayerView::look_of(const PlayersState &players, uint16_t id)
{
	if (!players.has_character(id))
		return std::nullopt;
	return players.character_of(id).appearance;
}

Drawable PlayerView::place(const FarmerLayer &layer, const Pose &pose)
{
	int w = layer.sprite.src.w;
	int offset_x = pose.flip ? Farmer::FRAME_W - layer.offset.x - w :
				   layer.offset.x;
	SDL2pp::Rect dst(pose.dst.x + offset_x * Tiles::SCALE,
			 pose.dst.y + layer.offset.y * Tiles::SCALE,
			 w * Tiles::SCALE, layer.sprite.src.h * Tiles::SCALE);
	Drawable drawable(layer.sprite, dst, pose.flip);
	drawable.sort_y = pose.dst.y + pose.dst.h;
	drawable.tint = layer.tint;
	return drawable;
}

void PlayerView::add_body(const Pose &pose, const Look &look,
			  std::vector<Drawable> &items) const
{
	const std::vector<FarmerLayer> layers =
		catalog.layers(pose.cell, pose.dir, look);
	std::transform(layers.begin(), layers.end(), std::back_inserter(items),
		       [&pose](const FarmerLayer &layer) {
			       return place(layer, pose);
		       });
}

void PlayerView::add_player(const Player &player, const Look &look, int column,
			    std::vector<Drawable> &items) const
{
	common::Direction dir = player.get_direction();
	SheetCell cell{ column, catalog.row_of(dir) };
	Pose pose{ cell, dir, body_dst(player, catalog.body_at(cell)),
		   dir == common::Direction::LEFT };
	add_body(pose, look, items);
}

void PlayerView::add_tool_pose(const Player &player, const Look &look,
			       const Anim &anim,
			       std::vector<Drawable> &items) const
{
	int index = anim.tool.value().current_frame();
	const Step &step = steps_of(anim.action, anim.dir).at(index);
	Pose pose{ step.farmer, anim.dir,
		   body_dst(player, catalog.body_at(step.farmer)),
		   anim.dir == common::Direction::LEFT };
	Drawable tool = held_tool(anim.action, step, pose.dst, pose.flip);

	if (step.behind)
		items.push_back(tool);
	add_body(pose, look, items);
	if (!step.behind)
		items.push_back(tool);
}

std::optional<SDL2pp::Point> PlayerView::pivot_on_screen(const Step &step,
							 bool flip) const
{
	if (!step.pivot.has_value()) {
		return std::nullopt;
	}
	SheetPoint point = step.pivot.value();
	int pivot_x = flip ? step.tool.w - point.x : point.x;
	return SDL2pp::Point(pivot_x * Tiles::SCALE, point.y * Tiles::SCALE);
}

Drawable PlayerView::held_tool(ToolAction action, const Step &step,
			       const SDL2pp::Rect &body, bool flip) const
{
	Sprite sprite = catalog.held_tool(ToolUse::SHEET.at(action), step.tool);

	int offset_x = flip ? Farmer::FRAME_W - step.offset.x - step.tool.w :
			      step.offset.x;
	SDL2pp::Rect dst(body.x + offset_x * Tiles::SCALE,
			 body.y + step.offset.y * Tiles::SCALE,
			 step.tool.w * Tiles::SCALE,
			 step.tool.h * Tiles::SCALE);

	Drawable tool(sprite, dst, flip);
	tool.sort_y = body.y + body.h;
	tool.angle = flip ? -step.angle : step.angle;
	tool.pivot = pivot_on_screen(step, flip);
	return tool;
}
