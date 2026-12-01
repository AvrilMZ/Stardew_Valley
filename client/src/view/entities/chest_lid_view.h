#ifndef __CHEST_LID_VIEW_H__
#define __CHEST_LID_VIEW_H__

#include <cstdint>
#include <optional>
#include <vector>

#include "client/src/model/chest_state.h"
#include "client/src/view/animation/animation.h"
#include "client/src/view/catalogs/decoration_catalog.h"
#include "client/src/view/render/drawable.h"
#include "common/math/coordinate.h"

// Opens the lid of the chest the player opened, over the closed chest on the
// map, and closes it again when the chest is closed.
class ChestLidView {
    private:
	const DecorationCatalog &catalog;
	// Only has a value while the lid is opening, open or closing.
	std::optional<Animation> lid;
	bool closing;
	bool was_open;
	// Kept after the chest closes, so the lid closes where it opened.
	math::Coordinate tile;

	void start(const std::vector<int> &frames);
	// Notices the chest opening or closing since the last update.
	void follow(const ChestState &chest);

	ChestLidView(const ChestLidView &) = delete;
	ChestLidView &operator=(const ChestLidView &) = delete;

    public:
	explicit ChestLidView(const DecorationCatalog &catalog);

	void update(const ChestState &chest, uint64_t it);
	void collect(std::vector<Drawable> &out) const;

	~ChestLidView() = default;
};

#endif // __CHEST_LID_VIEW_H__
