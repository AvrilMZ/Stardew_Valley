#include "vitals_view.h"

#include <algorithm>

#include "client/src/view/constants/layout.h"
#include "client/src/view/constants/sprite_sizes.h"
#include "client/src/view/constants/style.h"
#include "client/src/view/constants/tiles.h"

namespace Hud = SpriteSizes::Hud;

using Layout::SCREEN_MARGIN_PX;
using Layout::Vitals::BAR_GAP_PX;
using Layout::Vitals::BAR_H;
using Layout::Vitals::BAR_W;

VitalsView::VitalsView(Canvas &canvas, const HudCatalog &hud)
	: canvas(canvas)
	, hud(hud)
	, screen_width(0)
	, screen_height(0)
{
}

SDL2pp::Rect VitalsView::bar_rect(int index) const
{
	int bars_to_the_right = 1 - index;
	int x = screen_width - SCREEN_MARGIN_PX - BAR_W -
		bars_to_the_right * (BAR_W + BAR_GAP_PX);
	int y = screen_height - SCREEN_MARGIN_PX - BAR_H;
	return SDL2pp::Rect(x, y, BAR_W, BAR_H);
}

SDL2pp::Rect VitalsView::inner_rect(const SDL2pp::Rect &bar) const
{
	return SDL2pp::Rect(bar.x + Hud::BAR_FILL.x * Tiles::SCALE,
			    bar.y + Hud::BAR_FILL.y * Tiles::SCALE,
			    Hud::BAR_FILL.w * Tiles::SCALE,
			    Hud::BAR_FILL.h * Tiles::SCALE);
}

// Amount of health/energy left, in pixels of the inside of the bar.
int VitalsView::filled_px(uint32_t value, uint32_t max, int full_px) const
{
	if (max == 0)
		return 0;
	uint64_t shown = std::min(value, max);
	return static_cast<int>(shown * full_px / max);
}

// Part of the inside of the bar that is filled.
SDL2pp::Rect VitalsView::level_rect(const SDL2pp::Rect &bar, uint32_t value,
				    uint32_t max) const
{
	SDL2pp::Rect inner = inner_rect(bar);
	int filled = filled_px(value, max, inner.h);
	return SDL2pp::Rect(inner.x, inner.y + inner.h - filled, inner.w,
			    filled);
}

void VitalsView::draw_bar(const Sprite &bar_sprite, const SDL2pp::Rect &bar,
			  uint32_t value, uint32_t max,
			  const SDL2pp::Color &color)
{
	canvas.draw(Drawable(bar_sprite, bar));

	SDL2pp::Rect level = level_rect(bar, value, max);
	if (level.h > 0) {
		canvas.fill(level, color);
	}
}

void VitalsView::update(const WorldState &state, const SDL2pp::Point &screen)
{
	screen_width = screen.x;
	screen_height = screen.y;
	stats = state.get_stats();
}

void VitalsView::draw()
{
	draw_bar(hud.health_bar(), bar_rect(0), stats.health, stats.max_health,
		 HudStyle::HEALTH);
	draw_bar(hud.energy_bar(), bar_rect(1), stats.energy, stats.max_energy,
		 HudStyle::ENERGY);
}
