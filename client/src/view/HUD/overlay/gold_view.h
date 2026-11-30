#ifndef __GOLD_VIEW_H__
#define __GOLD_VIEW_H__

#include <cstdint>

#include <SDL2pp/SDL2pp.hh>

#include "client/src/model/world_state.h"
#include "client/src/view/HUD/overlay/clock_view.h"
#include "client/src/view/SDL/canvas.h"
#include "client/src/view/catalogs/hud_catalog.h"

// Gold counter hanging below the clock. Uses screen coordinates.
class GoldView {
    private:
	Canvas &canvas;
	const HudCatalog &hud;
	const ClockView &clock;
	uint32_t current_gold = 0;

	SDL2pp::Rect money_rect() const;

	void draw_digit(int digit, int cell, const SDL2pp::Rect &money);
	void draw_digits(const SDL2pp::Rect &money);

	GoldView(const GoldView &) = delete;
	GoldView &operator=(const GoldView &) = delete;

    public:
	// Is placed below `clock`, so the clock must be updated first.
	GoldView(Canvas &canvas, const HudCatalog &hud, const ClockView &clock);

	void update(const WorldState &state, const SDL2pp::Point &screen);
	void draw();
};

#endif // __GOLD_VIEW_H__
