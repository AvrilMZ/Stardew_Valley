#include "sleep_view.h"

#include "client/src/view/view_constants.h"

using SleepStyle::BLACK_ALPHA;
using SleepStyle::FADE_IN_END;
using SleepStyle::FADE_OUT_START;
using SleepStyle::WAITING_ALPHA;

SleepView::SleepView(Canvas &canvas, SDL2pp::Font &font)
	: canvas(canvas)
	, waiting(canvas, font, HudStyle::QUANTITY_TEXT)
	, phase(SleepPhase::AWAKE)
	, progress(0.0)
	, screen(0, 0)
	, DRAWERS({
		  { SleepPhase::WAITING, [this]() { draw_waiting(); } },
		  { SleepPhase::NEW_DAY, [this]() { draw_new_day(); } },
	  })
{
	waiting.set_text(SleepText::WAITING);
}

uint8_t SleepView::fade_alpha() const
{
	if (progress < FADE_IN_END) {
		double step = progress / FADE_IN_END;
		return static_cast<uint8_t>(
			WAITING_ALPHA + (BLACK_ALPHA - WAITING_ALPHA) * step);
	}
	if (progress < FADE_OUT_START) {
		return BLACK_ALPHA;
	}
	double left = (1.0 - progress) / (1.0 - FADE_OUT_START);
	return static_cast<uint8_t>(BLACK_ALPHA * left);
}

void SleepView::cover(uint8_t alpha)
{
	SDL2pp::Color color = SleepStyle::BACKGROUND;
	color.SetAlpha(alpha);
	canvas.fill(SDL2pp::Rect(0, 0, screen.x, screen.y), color);
}

void SleepView::draw_centered(TextLabel &label)
{
	label.draw((screen.x - label.width()) / 2,
		   (screen.y - label.height()) / 2);
}

void SleepView::draw_waiting()
{
	cover(WAITING_ALPHA);
	draw_centered(waiting);
}

void SleepView::draw_new_day()
{
	cover(fade_alpha());
}

void SleepView::update(const WorldState &state,
		       const SDL2pp::Point &screen_size)
{
	const SleepState &sleep = state.sleep();
	phase = sleep.get_phase();
	screen = screen_size;
	if (phase == SleepPhase::NEW_DAY) {
		progress = sleep.new_day_progress();
	}
}

void SleepView::draw()
{
	auto drawer = DRAWERS.find(phase);
	if (drawer != DRAWERS.end()) {
		drawer->second();
	}
}
