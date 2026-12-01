#ifndef __PLAYER_ANIM_H__
#define __PLAYER_ANIM_H__

#include <cstdint>
#include <optional>
#include <vector>

#include "client/src/model/actions/tool_action.h"
#include "client/src/model/entities/player.h"
#include "client/src/view/animation/animation.h"
#include "client/src/view/catalogs/farmer_catalog.h"
#include "client/src/view/constants/sprite_sizes.h"
#include "common/direction.h"

// Animation state of one player: walking, using a tool and getting hit.
// Follows the player's sequence numbers to know when a new swing or hit starts.
class PlayerAnim {
    private:
	using Step = SpriteSizes::ToolUse::Step;

	const FarmerCatalog &catalog;
	Animation walk;
	// Only has a value while the player is using a tool.
	std::optional<Animation> tool;
	ToolAction action;
	// Direction when the swing started, so it doesn't turn mid-swing.
	common::Direction dir;
	// Last action_seq seen. A different one means a new swing.
	uint8_t last_seq;
	// Only has a value while the hit effect plays.
	std::optional<Animation> hurt;
	// Last hurt_seq seen. A different one means a new hit.
	uint8_t last_hurt_seq;

	// Frames 0, 1, ..., count - 1.
	std::vector<int> frame_sequence(int count) const;
	// Moves a one-shot animation forward and empties it once it ends.
	void advance(std::optional<Animation> &anim, uint64_t it) const;

	bool has_steps(ToolAction tool_action,
		       common::Direction tool_dir) const;
	const std::vector<Step> &steps_of(ToolAction tool_action,
					  common::Direction tool_dir) const;

	void update_walk(const Player &player, uint64_t it);
	void start_tool(ToolAction new_action, common::Direction new_dir);
	void update_tool(const Player &player, uint64_t it);
	void update_hurt(const Player &player, uint64_t it);

	PlayerAnim(const PlayerAnim &) = delete;
	PlayerAnim &operator=(const PlayerAnim &) = delete;

    public:
	// Starts from the player's current sequence numbers, so a swing or a
	// hit that happened before this player was seen is not played.
	PlayerAnim(const FarmerCatalog &catalog, const Player &player);

	void update(const Player &player, uint64_t it);

	int walk_frame() const;

	bool is_using_tool() const;
	// Only valid if is_using_tool().
	ToolAction tool_action() const;
	common::Direction tool_dir() const;
	const Step &tool_step() const;

	bool is_hurt() const;
	// Only valid if is_hurt().
	int hurt_frame() const;

	~PlayerAnim() = default;
};

#endif // __PLAYER_ANIM_H__
