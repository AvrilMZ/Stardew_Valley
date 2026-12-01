#include "player_anim.h"

#include <numeric>

#include "common/config.h"

namespace Farmer = SpriteSizes::Farmer;
namespace ToolUse = SpriteSizes::ToolUse;

PlayerAnim::PlayerAnim(const FarmerCatalog &catalog, const Player &player)
	: catalog(catalog)
	, walk(Farmer::WALK_COLUMNS, Farmer::STEP_MS, FPS)
	, action(ToolAction::NONE)
	, dir(common::Direction::DOWN)
	, last_seq(player.get_action_seq())
	, last_hurt_seq(player.get_hurt_seq())
{
}

std::vector<int> PlayerAnim::frame_sequence(int count) const
{
	std::vector<int> frames(count);
	std::iota(frames.begin(), frames.end(), 0);
	return frames;
}

void PlayerAnim::advance(std::optional<Animation> &anim, uint64_t it) const
{
	if (!anim.has_value()) {
		return;
	}
	anim.value().update(it);
	if (anim.value().finished()) {
		anim.reset();
	}
}

bool PlayerAnim::has_steps(ToolAction tool_action,
			   common::Direction tool_dir) const
{
	return ToolUse::STEPS.count({ tool_action, catalog.row_of(tool_dir) }) >
	       0;
}

const std::vector<PlayerAnim::Step> &
PlayerAnim::steps_of(ToolAction tool_action, common::Direction tool_dir) const
{
	return ToolUse::STEPS.at({ tool_action, catalog.row_of(tool_dir) });
}

void PlayerAnim::update_walk(const Player &player, uint64_t it)
{
	if (player.is_moving()) {
		walk.update(it);
	} else {
		walk.reset();
	}
}

void PlayerAnim::start_tool(ToolAction new_action, common::Direction new_dir)
{
	if (!has_steps(new_action, new_dir)) {
		return;
	}

	int steps = static_cast<int>(steps_of(new_action, new_dir).size());

	action = new_action;
	dir = new_dir;
	tool.emplace(frame_sequence(steps), ToolUse::STEP_MS.at(new_action),
		     FPS, false);
}

void PlayerAnim::update_tool(const Player &player, uint64_t it)
{
	uint8_t seq = player.get_action_seq();
	if (seq != last_seq) {
		last_seq = seq;
		start_tool(player.get_action(), player.get_direction());
	}
	advance(tool, it);
}

void PlayerAnim::update_hurt(const Player &player, uint64_t it)
{
	uint8_t seq = player.get_hurt_seq();
	if (seq != last_hurt_seq) {
		last_hurt_seq = seq;
		hurt.emplace(frame_sequence(Farmer::HURT_STEPS),
			     Farmer::HURT_STEP_MS, FPS, false);
	}
	advance(hurt, it);
}

void PlayerAnim::update(const Player &player, uint64_t it)
{
	update_walk(player, it);
	update_tool(player, it);
	update_hurt(player, it);
}

int PlayerAnim::walk_frame() const
{
	return walk.current_frame();
}

bool PlayerAnim::is_using_tool() const
{
	return tool.has_value();
}

ToolAction PlayerAnim::tool_action() const
{
	return action;
}

common::Direction PlayerAnim::tool_dir() const
{
	return dir;
}

const PlayerAnim::Step &PlayerAnim::tool_step() const
{
	return steps_of(action, dir).at(tool.value().current_frame());
}

bool PlayerAnim::is_hurt() const
{
	return hurt.has_value();
}

int PlayerAnim::hurt_frame() const
{
	return hurt.value().current_frame();
}
