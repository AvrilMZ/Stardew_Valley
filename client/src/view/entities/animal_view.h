#ifndef __ANIMAL_VIEW_H__
#define __ANIMAL_VIEW_H__

#include <cstdint>
#include <vector>

#include "client/src/model/map_state.h"
#include "client/src/view/animation/animation.h"
#include "client/src/view/catalogs/animal_catalog.h"
#include "client/src/view/catalogs/item_catalog.h"
#include "client/src/view/render/drawable.h"

// Draws the farm animals of the current map.
// All of them share one walking animation.
class AnimalView {
    private:
	using AnimalState = Protocol::Server::Message::DTO::AnimalState;

	const AnimalCatalog &catalog;
	const ItemCatalog &items;
	Animation walk;

	int column_of(const AnimalState &animal) const;
	Drawable animal_drawable(const AnimalState &animal) const;
	// Whether it has something to pick up that has an icon.
	bool shows_bubble(const AnimalState &animal) const;
	// Over the head of the animal, sorted just in front of it.
	Drawable bubble_of(const AnimalState &animal,
			   const SDL2pp::Rect &body) const;
	// Centered inside the bubble, sorted just in front of the bubble.
	Drawable product_of(const AnimalState &animal,
			    const Drawable &bubble) const;

	AnimalView(const AnimalView &) = delete;
	AnimalView &operator=(const AnimalView &) = delete;

    public:
	AnimalView(const AnimalCatalog &catalog, const ItemCatalog &items);

	void update(uint64_t it);
	// Animals: sorted by depth with the rest of the world.
	void collect(const MapState &map, std::vector<Drawable> &out) const;
	// Only the animals with milk or eggs to pick up.
	void collect_ready(const MapState &map,
			   std::vector<Drawable> &out) const;
	// A bubble with what they made over the animals ready to be picked up.
	void collect_bubbles(const MapState &map,
			     std::vector<Drawable> &out) const;

	~AnimalView() = default;
};

#endif // __ANIMAL_VIEW_H__
