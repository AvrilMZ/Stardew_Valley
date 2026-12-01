#include "farmer_drawer.h"

#include <algorithm>
#include <iterator>

#include "client/src/view/sprite_layout.h"

namespace Farmer = SpriteSizes::Farmer;
namespace ToolUse = SpriteSizes::ToolUse;

FarmerDrawer::FarmerDrawer(const FarmerCatalog &catalog)
	: catalog(catalog)
{
}

SDL2pp::Rect FarmerDrawer::body_dst(const Player &player,
				    const Sprite &body) const
{
	int feet_x = Tiles::feet_x_px(player.get_x());
	int feet_y = Tiles::feet_y_px(player.get_y());
	return Tiles::place_on_feet(body, feet_x, feet_y);
}

SDL2pp::Rect FarmerDrawer::over_body(const SDL2pp::Rect &body,
				     const SheetPoint &offset, int w, int h,
				     bool flip) const
{
	int offset_x = flip ? Farmer::FRAME_W - offset.x - w : offset.x;
	return SDL2pp::Rect(body.x + offset_x * Tiles::SCALE,
			    body.y + offset.y * Tiles::SCALE, w * Tiles::SCALE,
			    h * Tiles::SCALE);
}

Drawable FarmerDrawer::place(const FarmerLayer &layer,
			     const FarmerPose &pose) const
{
	SDL2pp::Rect dst = over_body(pose.dst, layer.offset, layer.sprite.src.w,
				     layer.sprite.src.h, pose.flip);
	Drawable drawable(layer.sprite, dst, pose.flip);
	drawable.sort_y = pose.dst.y + pose.dst.h;
	drawable.tint = layer.tint;
	return drawable;
}

void FarmerDrawer::add_body(const FarmerPose &pose, const Look &look,
			    std::vector<Drawable> &items) const
{
	const std::vector<FarmerLayer> layers =
		catalog.layers(pose.cell, pose.dir, look);
	std::transform(layers.begin(), layers.end(), std::back_inserter(items),
		       [this, &pose](const FarmerLayer &layer) {
			       return place(layer, pose);
		       });
}

std::optional<SDL2pp::Point> FarmerDrawer::pivot_on_screen(const Step &step,
							   bool flip) const
{
	if (!step.pivot.has_value()) {
		return std::nullopt;
	}
	SheetPoint point = step.pivot.value();
	int pivot_x = flip ? step.tool.w - point.x : point.x;
	return SDL2pp::Point(pivot_x * Tiles::SCALE, point.y * Tiles::SCALE);
}

Drawable FarmerDrawer::held_tool(ToolAction action, const Step &step,
				 const SDL2pp::Rect &body, bool flip) const
{
	Sprite sprite = catalog.held_tool(ToolUse::SHEET.at(action), step.tool);
	SDL2pp::Rect dst =
		over_body(body, step.offset, step.tool.w, step.tool.h, flip);

	Drawable tool(sprite, dst, flip);
	tool.sort_y = body.y + body.h;
	tool.angle = flip ? -step.angle : step.angle;
	tool.pivot = pivot_on_screen(step, flip);
	return tool;
}

void FarmerDrawer::draw_walking(const Player &player, const Look &look,
				int column, std::vector<Drawable> &items) const
{
	common::Direction dir = player.get_direction();
	SpriteSizes::SheetCell cell{ column, catalog.row_of(dir) };
	FarmerPose pose{ cell, dir, body_dst(player, catalog.body_at(cell)),
			 dir == common::Direction::LEFT };
	add_body(pose, look, items);
}

void FarmerDrawer::draw_with_tool(const Player &player, const Look &look,
				  const PlayerAnim &anim,
				  std::vector<Drawable> &items) const
{
	const common::Direction dir = anim.tool_dir();
	const Step &step = anim.tool_step();
	FarmerPose pose{ step.farmer, dir,
			 body_dst(player, catalog.body_at(step.farmer)),
			 dir == common::Direction::LEFT };
	Drawable tool =
		held_tool(anim.tool_action(), step, pose.dst, pose.flip);

	if (step.behind) {
		items.push_back(tool);
	}
	add_body(pose, look, items);
	if (!step.behind) {
		items.push_back(tool);
	}
}

void FarmerDrawer::apply_hurt(const PlayerAnim &anim,
			      std::vector<Drawable> &items,
			      std::size_t first) const
{
	bool odd = anim.hurt_frame() % 2 == 1;
	int shake = Farmer::HURT_SHAKE_PX * Tiles::SCALE;
	for (std::size_t i = first; i < items.size(); ++i) {
		items[i].dst.x += odd ? shake : -shake;
		if (odd) {
			items[i].alpha = Farmer::HURT_ALPHA;
		}
	}
}

void FarmerDrawer::draw_standing(const Player &player, const Look &look,
				 std::vector<Drawable> &items) const
{
	draw_walking(player, look, 0, items);
}

void FarmerDrawer::draw(const Player &player, const Look &look,
			const PlayerAnim &anim,
			std::vector<Drawable> &items) const
{
	std::size_t first = items.size();
	if (anim.is_using_tool()) {
		draw_with_tool(player, look, anim, items);
	} else {
		draw_walking(player, look, anim.walk_frame(), items);
	}
	if (anim.is_hurt()) {
		apply_hurt(anim, items, first);
	}
}

Drawable FarmerDrawer::hitbox(const Player &player) const
{
	SpriteSizes::SheetCell cell{ 0,
				     catalog.row_of(player.get_direction()) };
	Sprite body = catalog.body_at(cell);
	return Drawable(body, body_dst(player, body));
}
