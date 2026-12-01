#include "map_miniature.h"

#include <algorithm>
#include <vector>

#include "client/src/view/constants/style.h"
#include "client/src/view/constants/tiles.h"

MapMiniature::MapMiniature(Canvas &canvas, const MapCatalog &maps,
			   const DecorationCatalog &decorations)
	: canvas(canvas)
	, map_view(canvas, maps, decorations)
{
}

Drawable MapMiniature::unscaled(const Drawable &item) const
{
	Drawable small = item;
	small.dst = SDL2pp::Rect(item.dst.x / Tiles::SCALE,
				 item.dst.y / Tiles::SCALE,
				 item.dst.w / Tiles::SCALE,
				 item.dst.h / Tiles::SCALE);
	return small;
}

void MapMiniature::draw_all(const std::vector<Drawable> &items)
{
	for (const Drawable &item : items) {
		canvas.draw(unscaled(item));
	}
}

// Same order as the ZRenderer.
std::vector<Drawable> MapMiniature::statics_in_z_order() const
{
	std::vector<Drawable> statics = map_view.get_elements();
	const std::vector<Drawable> &decorations = map_view.get_decorations();
	statics.insert(statics.end(), decorations.begin(), decorations.end());
	std::stable_sort(statics.begin(), statics.end());
	return statics;
}

void MapMiniature::render(const MapState &map)
{
	map_view.set_map(map);
	texture.emplace(
		canvas.create_target(map_view.width_px() / Tiles::SCALE,
				     map_view.height_px() / Tiles::SCALE));
	canvas.draw_on(texture.value());
	canvas.clear(WorldStyle::BACKGROUND);
	draw_all(map_view.get_ground());
	draw_all(statics_in_z_order());
	canvas.draw_on_screen();
}

bool MapMiniature::ready() const
{
	return texture.has_value();
}

void MapMiniature::draw(const SDL2pp::Rect &area)
{
	SDL2pp::Texture &whole = texture.value();
	canvas.draw(Drawable(Sprite{ whole, SDL2pp::Rect(0, 0, whole.GetWidth(),
							 whole.GetHeight()) },
			     area));
}
