#ifndef __SLEEP_VIEW_H__
#define __SLEEP_VIEW_H__

#include <cstdint>
#include <functional>
#include <map>

#include <SDL2pp/SDL2pp.hh>

#include "client/src/model/sleep_state.h"
#include "client/src/model/world_state.h"
#include "client/src/view/HUD/widgets/text_label.h"
#include "client/src/view/SDL/canvas.h"

// The screens between two days, over everything: dark while waiting for the
// other players to sleep, and a quick fade to black when the day changes.
class SleepView {
    private:
	using Drawer = std::function<void()>;

	Canvas &canvas;
	TextLabel waiting;
	SleepPhase phase;
	double progress;
	SDL2pp::Point screen;
	// How each phase is drawn. AWAKE has none: nothing is drawn.
	const std::map<SleepPhase, Drawer> DRAWERS;

	// Darker from the waiting screen to black, then back to the world.
	uint8_t fade_alpha() const;
	void cover(uint8_t alpha);
	void draw_centered(TextLabel &label);
	void draw_waiting();
	void draw_new_day();

	SleepView(const SleepView &) = delete;
	SleepView &operator=(const SleepView &) = delete;

    public:
	SleepView(Canvas &canvas, SDL2pp::Font &font);

	void update(const WorldState &state, const SDL2pp::Point &screen_size);
	void draw();

	~SleepView() = default;
};

#endif // __SLEEP_VIEW_H__
