#ifndef __FARMER_DRAWER_H__
#define __FARMER_DRAWER_H__

#include <cstddef>
#include <optional>
#include <vector>

#include <SDL2pp/SDL2pp.hh>

#include "farmer_pose.h"
#include "client/src/model/actions/tool_action.h"
#include "client/src/model/entities/player.h"
#include "client/src/view/animation/player_anim.h"
#include "client/src/view/catalogs/farmer_catalog.h"
#include "client/src/view/constants/sprite_sizes.h"
#include "client/src/view/render/drawable.h"
#include "common/customization/appearance.h"

// Draws one farmer: body, clothes and the tool in its hand.
class FarmerDrawer {
    private:
	using SheetPoint = SpriteSizes::SheetPoint;
	using Step = SpriteSizes::ToolUse::Step;
	// Empty until the server sends the player's character.
	using Look = std::optional<Customization::Appearance>;

	const FarmerCatalog &catalog;

	SDL2pp::Rect body_dst(const Player &player, const Sprite &body) const;
	SDL2pp::Rect over_body(const SDL2pp::Rect &body,
			       const SheetPoint &offset, int w, int h,
			       bool flip) const;
	// Places a layer on screen
	Drawable place(const FarmerLayer &layer, const FarmerPose &pose) const;
	void add_body(const FarmerPose &pose, const Look &look,
		      std::vector<Drawable> &items) const;

	// Where the tool rotates, if its step says; empty for its center.
	std::optional<SDL2pp::Point> pivot_on_screen(const Step &step,
						     bool flip) const;
	Drawable held_tool(ToolAction action, const Step &step,
			   const SDL2pp::Rect &body, bool flip) const;

	// Standing still (column 0) or in `column` of the walk.
	void draw_walking(const Player &player, const Look &look, int column,
			  std::vector<Drawable> &items) const;
	void draw_with_tool(const Player &player, const Look &look,
			    const PlayerAnim &anim,
			    std::vector<Drawable> &items) const;
	// Shakes the layers from `first` on and changes their alpha.
	void apply_hurt(const PlayerAnim &anim, std::vector<Drawable> &items,
			std::size_t first) const;

	FarmerDrawer(const FarmerDrawer &) = delete;
	FarmerDrawer &operator=(const FarmerDrawer &) = delete;

    public:
	explicit FarmerDrawer(const FarmerCatalog &catalog);

	// A player with no animation yet.
	void draw_standing(const Player &player, const Look &look,
			   std::vector<Drawable> &items) const;
	// Walking or using a tool, as `anim` says, shaken if it was just hit.
	void draw(const Player &player, const Look &look,
		  const PlayerAnim &anim, std::vector<Drawable> &items) const;

	Drawable hitbox(const Player &player) const;

	~FarmerDrawer() = default;
};

#endif // __FARMER_DRAWER_H__
