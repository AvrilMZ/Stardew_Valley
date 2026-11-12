#include "vitals_view.h"

#include <algorithm>

#include "client/src/view/view_constants.h"

namespace Hud = SpriteSizes::Hud;

using Layout::SCREEN_MARGIN_PX;
using Layout::Vitals::BAR_GAP_PX;
using Layout::Vitals::BAR_H;
using Layout::Vitals::BAR_W;

VitalsView::VitalsView(SDL2pp::Renderer &sdl_renderer, const HudCatalog &hud,
		       int screen_w, int screen_h)
	: renderer(sdl_renderer)
	, hud(hud)
	, screen_width(screen_w)
	, screen_height(screen_h)
{
}

void VitalsView::set_screen_size(int screen_w, int screen_h)
{
	screen_width = screen_w;
	screen_height = screen_h;
}

// Energy is the rightmost bar, like in the original game.
SDL2pp::Rect VitalsView::bar_rect(int index) const
{
	int bars_to_the_right = 1 - index;
	int x = screen_width - SCREEN_MARGIN_PX - BAR_W -
		bars_to_the_right * (BAR_W + BAR_GAP_PX);
	int y = screen_height - SCREEN_MARGIN_PX - BAR_H;
	return SDL2pp::Rect(x, y, BAR_W, BAR_H);
}

// Empty channel of the bar, below its letter.
SDL2pp::Rect VitalsView::fill_rect(const SDL2pp::Rect &bar) const
{
	return SDL2pp::Rect(bar.x + Hud::BAR_FILL.x * Tiles::SCALE,
			    bar.y + Hud::BAR_FILL.y * Tiles::SCALE,
			    Hud::BAR_FILL.w * Tiles::SCALE,
			    Hud::BAR_FILL.h * Tiles::SCALE);
}

// Amount of health/energy left, in pixels of the channel.
int VitalsView::filled_px(uint32_t value, uint32_t max, int full_px) const
{
	if (max == 0)
		return 0;
	uint64_t shown = std::min(value, max);
	return static_cast<int>(shown * full_px / max);
}

// The channel fills from the bottom up.
void VitalsView::draw_bar(const Sprite &bar_sprite, const SDL2pp::Rect &bar,
			  uint32_t value, uint32_t max,
			  const SDL2pp::Color &fill)
{
	renderer.Copy(bar_sprite.texture.get(), bar_sprite.src, bar);

	SDL2pp::Rect channel = fill_rect(bar);
	int filled = filled_px(value, max, channel.h);
	if (filled == 0)
		return;
	renderer.SetDrawColor(fill);
	renderer.FillRect(SDL2pp::Rect(
		channel.x, channel.y + channel.h - filled, channel.w, filled));
}

void VitalsView::draw(const PlayerStats &stats)
{
	draw_bar(hud.health_bar(), bar_rect(0), stats.health, stats.max_health,
		 HudStyle::HEALTH);
	draw_bar(hud.energy_bar(), bar_rect(1), stats.energy, stats.max_energy,
		 HudStyle::ENERGY);
}
