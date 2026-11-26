#ifndef __ANIMAL_VIEW_H__
#define __ANIMAL_VIEW_H__

#include <cstdint>
#include <vector>

#include "client/src/model/map_state.h"
#include "client/src/view/animation/animation.h"
#include "client/src/view/catalogs/animal_catalog.h"
#include "client/src/view/render/drawable.h"

// Draws the farm animals of the current map.
// All of them share one walking animation.
class AnimalView {
    private:
	using AnimalState = Protocol::Server::Message::DTO::AnimalState;

	const AnimalCatalog &catalog;
	Animation walk;

	int column_of(const AnimalState &animal) const;
	Drawable animal_drawable(const AnimalState &animal) const;

	AnimalView(const AnimalView &) = delete;
	AnimalView &operator=(const AnimalView &) = delete;

    public:
	explicit AnimalView(const AnimalCatalog &catalog);

	void update(uint64_t it);
	// Animals: sorted by depth with the rest of the world.
	void collect(const MapState &map, std::vector<Drawable> &out) const;
	// Only the animals with milk or eggs to pick up.
	void collect_ready(const MapState &map,
			   std::vector<Drawable> &out) const;

	~AnimalView() = default;
};

#endif // __ANIMAL_VIEW_H__
