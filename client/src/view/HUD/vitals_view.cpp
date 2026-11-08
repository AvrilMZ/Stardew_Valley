#include "vitals_view.h"

#include <algorithm>
#include <string>

#include "hud_style.h"
#include "client/src/asset_paths.h"

constexpr int MARGIN_PX = 10;
constexpr int BAR_GAP_PX = 6;
constexpr int BORDER_PX = 4;
constexpr int LABEL_PAD_PX = 4;
constexpr int BAR_H = 160;

constexpr int BAR_W = HUD_FONT_PX + 2 * (BORDER_PX + LABEL_PAD_PX);
constexpr int INNER_W = BAR_W - 2 * BORDER_PX;
constexpr int LABEL_H = HUD_FONT_PX + 2 * LABEL_PAD_PX;
constexpr int METER_H = BAR_H - 3 * BORDER_PX - LABEL_H;

constexpr char HEALTH_LETTER[] = "H";
constexpr char ENERGY_LETTER[] = "E";

VitalsView::VitalsView(SDL2pp::Renderer &sdl_renderer, int screen_w,
		       int screen_h)
	: renderer(sdl_renderer)
	, font(AssetPaths::getAssetsPath(HUD_FONT), HUD_FONT_PX)
	, health_label(renderer, font, HUD_TEXT)
	, energy_label(renderer, font, HUD_TEXT)
	, screen_width(screen_w)
	, screen_height(screen_h)
{
	health_label.set_text(HEALTH_LETTER);
	energy_label.set_text(ENERGY_LETTER);
}

void VitalsView::set_screen_size(int screen_w, int screen_h)
{
	screen_width = screen_w;
	screen_height = screen_h;
}

SDL2pp::Rect VitalsView::bar_rect(int index) const
{
	int bars_to_the_right = 1 - index;
	int x = screen_width - MARGIN_PX - BAR_W -
		bars_to_the_right * (BAR_W + BAR_GAP_PX);
	int y = screen_height - MARGIN_PX - BAR_H;
	return SDL2pp::Rect(x, y, BAR_W, BAR_H);
}

// Top part of the bar
SDL2pp::Rect VitalsView::label_rect(const SDL2pp::Rect &bar) const
{
	return SDL2pp::Rect(bar.x + BORDER_PX, bar.y + BORDER_PX, INNER_W,
			    LABEL_H);
}

// Whole meter: Area below the letter where both the max and the current
// values are drawn.
SDL2pp::Rect VitalsView::meter_rect(const SDL2pp::Rect &bar) const
{
	return SDL2pp::Rect(bar.x + BORDER_PX, bar.y + 2 * BORDER_PX + LABEL_H,
			    INNER_W, METER_H);
}

// Amount of health/energy left.
int VitalsView::filled_px(uint32_t value, uint32_t max) const
{
	if (max == 0)
		return 0;
	uint64_t shown = std::min(value, max);
	return static_cast<int>(shown * METER_H / max);
}

void VitalsView::draw_frame(const SDL2pp::Rect &bar)
{
	renderer.SetDrawColor(HUD_FRAME);
	renderer.FillRect(bar);
	renderer.SetDrawColor(HUD_FRAME_EDGE);
	renderer.DrawRect(bar);
}

void VitalsView::draw_label(const SDL2pp::Rect &bar, TextLabel &label)
{
	SDL2pp::Rect area = label_rect(bar);
	renderer.SetDrawColor(HUD_FILL);
	renderer.FillRect(area);
	label.draw(area.x + (area.w - HUD_FONT_PX) / 2, area.y + LABEL_PAD_PX);
}

void VitalsView::draw_meter(const SDL2pp::Rect &bar, uint32_t value,
			    uint32_t max, const SDL2pp::Color &fill)
{
	SDL2pp::Rect meter = meter_rect(bar);
	renderer.SetDrawColor(HUD_BAR_EMPTY);
	renderer.FillRect(meter);

	int filled = filled_px(value, max);
	if (filled == 0)
		return;
	renderer.SetDrawColor(fill);
	renderer.FillRect(SDL2pp::Rect(meter.x, meter.y + meter.h - filled,
				       meter.w, filled));
}

void VitalsView::draw_bar(const SDL2pp::Rect &bar, TextLabel &label,
			  uint32_t value, uint32_t max,
			  const SDL2pp::Color &fill)
{
	draw_frame(bar);
	draw_label(bar, label);
	draw_meter(bar, value, max, fill);
}

void VitalsView::draw(const PlayerStats &stats)
{
	draw_bar(bar_rect(0), health_label, stats.health, stats.max_health,
		 HUD_HEALTH);
	draw_bar(bar_rect(1), energy_label, stats.energy, stats.max_energy,
		 HUD_ENERGY);
}
