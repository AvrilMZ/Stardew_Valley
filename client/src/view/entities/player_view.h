#ifndef __PLAYER_VIEW_H__
#define __PLAYER_VIEW_H__

#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <vector>

#include "client/src/view/animation/animation.h"
#include "client/src/view/render/drawable.h"
#include "client/src/view/catalogs/farmer_catalog.h"
#include "client/src/view/constants/sprite_sizes.h"
#include "client/src/model/players_state.h"
#include "common/customization/appearance.h"

// The body of a player and whose it is, to know which one the mouse is over.
struct PlayerBody {
	uint16_t id;
	Drawable body;
};

// Draws the players in the world, with their clothes: walking, or using a
// tool.
class PlayerView {
    private:
	using SheetCell = SpriteSizes::SheetCell;
	using SheetPoint = SpriteSizes::SheetPoint;
	using Step = SpriteSizes::ToolUse::Step;
	// Empty until the server sends the player's character.
	using Look = std::optional<Customization::Appearance>;

	// How the body is drawn this frame.
	struct Pose {
		// Cell of the farmer sheet.
		SheetCell cell;
		// Where the player looks; picks the clothes' frames.
		common::Direction dir;
		SDL2pp::Rect dst;
		bool flip;
	};

	// Animation state of one player.
	struct Anim {
		Animation walk;
		// Only has a value while the player is using a tool.
		std::optional<Animation> tool;
		ToolAction action = ToolAction::NONE;
		// Direction when the swing started, so it doesn't turn mid-swing.
		common::Direction dir = common::Direction::DOWN;
		// Last action_seq seen. A different one means a new swing.
		uint8_t last_seq = 0;
		// Only has a value while the hit effect plays.
		std::optional<Animation> hurt;
		// Last hurt_seq seen. A different one means a new hit.
		uint8_t last_hurt_seq = 0;

		Anim();
	};

	const FarmerCatalog &catalog;
	std::map<uint16_t, Anim> anims;

	void delete_missing(const PlayersState &players);
	Anim &anim_of(uint16_t id, const Player &player);

	static void update_walk(Anim &anim, const Player &player, uint64_t it);
	void update_tool(Anim &anim, const Player &player, uint64_t it) const;
	void update_hurt(Anim &anim, const Player &player, uint64_t it) const;
	void start_tool(Anim &anim, ToolAction action,
			common::Direction dir) const;

	bool has_steps(ToolAction action, common::Direction dir) const;
	const std::vector<Step> &steps_of(ToolAction action,
					  common::Direction dir) const;

	static SDL2pp::Rect body_dst(const Player &player, const Sprite &body);
	static Look look_of(const PlayersState &players, uint16_t id);
	// Places a layer on screen, mirrored inside the body when flipped.
	// Every layer sorts at the feet: push order decides what's in front.
	static Drawable place(const FarmerLayer &layer, const Pose &pose);

	void add_body(const Pose &pose, const Look &look,
		      std::vector<Drawable> &items) const;
	void add_player(const Player &player, const Look &look, int column,
			std::vector<Drawable> &items) const;
	void add_tool_pose(const Player &player, const Look &look,
			   const Anim &anim,
			   std::vector<Drawable> &items) const;
	// Where the tool rotates, if its step says; empty for its center.
	std::optional<SDL2pp::Point> pivot_on_screen(const Step &step,
						     bool flip) const;
	Drawable held_tool(ToolAction action, const Step &step,
			   const SDL2pp::Rect &body, bool flip) const;
	// Shakes the layers of a hit player and changes alpha.
	void apply_hurt(const Anim &anim, std::vector<Drawable> &items,
			std::size_t first) const;

	PlayerView(const PlayerView &) = delete;
	PlayerView &operator=(const PlayerView &) = delete;

    public:
	explicit PlayerView(const FarmerCatalog &catalog);

	void update(const PlayersState &players, uint64_t it);
	void collect(const PlayersState &players,
		     std::vector<Drawable> &items) const;
	// The body of every player but the local one, to know what the mouse
	// is over.
	void collect_others(const PlayersState &players,
			    std::vector<PlayerBody> &bodies) const;

	~PlayerView() = default;
};

#endif // __PLAYER_VIEW_H__
