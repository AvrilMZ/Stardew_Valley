#include "status_view.h"

#include <string>

#include "hud_style.h"
#include "client/src/asset_paths.h"

constexpr int MARGIN_PX = 10;
constexpr int BOX_GAP_PX = 6;
constexpr int BORDER_PX = 4;
constexpr int PADDING_PX = 8;
constexpr int LINE_GAP_PX = 8;
constexpr int TEXT_CHARS = 8;

constexpr int BOX_W = TEXT_CHARS * HUD_FONT_PX + 2 * (BORDER_PX + PADDING_PX);
constexpr int CLOCK_BOX_H =
	2 * HUD_FONT_PX + LINE_GAP_PX + 2 * (BORDER_PX + PADDING_PX);
constexpr int GOLD_BOX_H = HUD_FONT_PX + 2 * (BORDER_PX + PADDING_PX);
constexpr int TEXT_OFFSET = BORDER_PX + PADDING_PX;

StatusView::StatusView(SDL2pp::Renderer &sdl_renderer, int screen_w)
	: renderer(sdl_renderer)
	, font(AssetPaths::getAssetsPath(HUD_FONT), HUD_FONT_PX)
	, day_label(renderer, font, HUD_TEXT)
	, time_label(renderer, font, HUD_TEXT)
	, gold_label(renderer, font, HUD_TEXT)
	, screen_width(screen_w)
{
}

void StatusView::set_screen_width(int screen_w)
{
	screen_width = screen_w;
}

SDL2pp::Rect StatusView::clock_box() const
{
	return SDL2pp::Rect(screen_width - BOX_W - MARGIN_PX, MARGIN_PX, BOX_W,
			    CLOCK_BOX_H);
}

SDL2pp::Rect StatusView::gold_box() const
{
	SDL2pp::Rect clock = clock_box();
	return SDL2pp::Rect(clock.x, clock.y + clock.h + BOX_GAP_PX, BOX_W,
			    GOLD_BOX_H);
}

void StatusView::draw_box(const SDL2pp::Rect &box)
{
	renderer.SetDrawColor(HUD_FRAME);
	renderer.FillRect(box);
	renderer.SetDrawColor(HUD_FRAME_EDGE);
	renderer.DrawRect(box);
	renderer.SetDrawColor(HUD_FILL);
	renderer.FillRect(SDL2pp::Rect(box.x + BORDER_PX, box.y + BORDER_PX,
				       box.w - 2 * BORDER_PX,
				       box.h - 2 * BORDER_PX));
}

void StatusView::draw(const GameTime &game_time, const PlayerStats &stats)
{
	// The time is shown as the server sends it (hour 0-23). The minutes
	// always use two digits, so 6:05 does not look like 6:5.
	std::string minutes = std::to_string(game_time.minute);
	if (minutes.size() < 2)
		minutes = "0" + minutes;

	day_label.set_text("Day " + std::to_string(game_time.day));
	time_label.set_text(std::to_string(game_time.hour) + ":" + minutes);
	gold_label.set_text(std::to_string(stats.gold) + " g");

	SDL2pp::Rect clock = clock_box();
	draw_box(clock);
	day_label.draw(clock.x + TEXT_OFFSET, clock.y + TEXT_OFFSET);
	time_label.draw(clock.x + TEXT_OFFSET,
			clock.y + TEXT_OFFSET + HUD_FONT_PX + LINE_GAP_PX);

	SDL2pp::Rect money = gold_box();
	draw_box(money);
	gold_label.draw(money.x + TEXT_OFFSET, money.y + TEXT_OFFSET);
}
