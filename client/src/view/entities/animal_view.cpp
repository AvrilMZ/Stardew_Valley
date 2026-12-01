#include "animal_view.h"

#include <algorithm>
#include <vector>

#include "client/src/view/sprite_layout.h"

namespace Animals = SpriteSizes::Animals;

AnimalView::AnimalView(const AnimalCatalog &catalog, const ItemCatalog &items)
	: catalog(catalog)
	, items(items)
	, walk(Animals::WALK_FRAMES, Animals::STEP_MS, FPS)
{
}

void AnimalView::update(uint64_t it)
{
	walk.update(it);
}

// Walking frame while it moves, the first one while it stands.
int AnimalView::column_of(const AnimalState &animal) const
{
	if (animal.is_moving) {
		return walk.current_frame();
	}
	return Animals::STANDING_FRAME;
}

Drawable AnimalView::animal_drawable(const AnimalState &animal) const
{
	Sprite sprite = catalog.frame(animal.species, animal.direction,
				      column_of(animal));
	int feet_x = Tiles::feet_x_px(animal.coordinate.x);
	int feet_y = Tiles::feet_y_px(animal.coordinate.y);
	SDL2pp::Rect dst = Tiles::place_on_feet(sprite, feet_x, feet_y);
	bool flip = catalog.is_flipped(animal.species, animal.direction);
	return Drawable(sprite, dst, flip);
}

bool AnimalView::shows_bubble(const AnimalState &animal) const
{
	if (!animal.ready || !catalog.has_species(animal.species)) {
		return false;
	}
	auto product = Animals::PRODUCT_OF.find(animal.species);
	return product != Animals::PRODUCT_OF.end() &&
	       items.has_icon(product->second);
}

Drawable AnimalView::bubble_of(const AnimalState &animal,
			       const SDL2pp::Rect &body) const
{
	Sprite bubble = catalog.bubble();
	int w = bubble.src.w * Tiles::SCALE;
	int h = bubble.src.h * Tiles::SCALE;
	int head = body.y + Animals::HEAD_TOP.at(animal.species) * Tiles::SCALE;
	SDL2pp::Rect dst(body.x + (body.w - w) / 2, head - h, w, h);
	Drawable drawable(bubble, dst);
	drawable.sort_y = body.y + body.h + 1;
	return drawable;
}

// Fits the icon in its square.
Drawable AnimalView::product_of(const AnimalState &animal,
				const Drawable &bubble) const
{
	using SpriteSizes::Emotes::BUBBLE_ICON_PX;
	using SpriteSizes::Emotes::BUBBLE_ICON_TOP;
	Sprite icon = items.icon(Animals::PRODUCT_OF.at(animal.species));
	int longest = std::max(icon.src.w, icon.src.h);
	int size = BUBBLE_ICON_PX * Tiles::SCALE;
	int w = size * icon.src.w / longest;
	int h = size * icon.src.h / longest;
	const SDL2pp::Rect &area = bubble.dst;
	int top = area.y + BUBBLE_ICON_TOP * Tiles::SCALE;
	SDL2pp::Rect dst(area.x + (area.w - w) / 2, top + (size - h) / 2, w, h);
	Drawable drawable(icon, dst);
	drawable.sort_y = bubble.base_y() + 1;
	return drawable;
}

void AnimalView::collect(const MapState &map, std::vector<Drawable> &out) const
{
	for (const AnimalState &animal : map.get_animals()) {
		if (!catalog.has_species(animal.species)) {
			continue;
		}
		out.push_back(animal_drawable(animal));
	}
}

void AnimalView::collect_ready(const MapState &map,
			       std::vector<Drawable> &out) const
{
	for (const AnimalState &animal : map.get_animals()) {
		if (!animal.ready || !catalog.has_species(animal.species)) {
			continue;
		}
		out.push_back(animal_drawable(animal));
	}
}

void AnimalView::collect_bubbles(const MapState &map,
				 std::vector<Drawable> &out) const
{
	for (const AnimalState &animal : map.get_animals()) {
		if (!shows_bubble(animal)) {
			continue;
		}
		Drawable bubble =
			bubble_of(animal, animal_drawable(animal).dst);
		out.push_back(bubble);
		out.push_back(product_of(animal, bubble));
	}
}
