#include "animal_view.h"

#include "client/src/view/sprite_layout.h"

namespace Animals = SpriteSizes::Animals;

AnimalView::AnimalView(const AnimalCatalog &catalog)
	: catalog(catalog)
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
