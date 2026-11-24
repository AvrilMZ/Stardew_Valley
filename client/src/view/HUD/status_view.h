#ifndef __STATUS_VIEW_H__
#define __STATUS_VIEW_H__

#include <cstdint>
#include <string>

#include <SDL2pp/SDL2pp.hh>

#include "text_label.h"
#include "client/src/view/SDL/canvas.h"
#include "client/src/view/catalogs/hud_catalog.h"
#include "client/src/view/view_constants.h"
#include "common/protocol/server/message/dto/game_time_dto.h"
#include "common/protocol/server/message/dto/player_stats_dto.h"

// Top-right HUD panel: the in-game clock (day + time + moving hand) and the
// gold counter hanging below it. Uses screen coordinates.
class StatusView {
    private:
	using GameTime = Protocol::Server::Message::DTO::GameTime;
	using PlayerStats = Protocol::Server::Message::DTO::Stats;

	Canvas &canvas;
	const HudCatalog &hud;
	SDL2pp::Font &font;
	TextLabel day_label;
	TextLabel time_label;
	int screen_width;

	// Point of the sheet, in screen pixels.
	SDL2pp::Point scaled(const SpriteSizes::SheetPoint &point) const;
	SDL2pp::Rect clock_rect() const;
	// Part of a sprite placed on screen at `outer`.
	SDL2pp::Rect inside(const SDL2pp::Rect &outer,
			    const SpriteSizes::SheetRect &part) const;
	SDL2pp::Rect money_rect(const SDL2pp::Rect &clock) const;
	double hand_angle(const GameTime &time) const;
	bool fits(const std::string &text, const SDL2pp::Rect &area) const;
	std::string time_text(const GameTime &time,
			      const std::string &gap) const;
	std::string shown_time(const GameTime &time,
			       const SDL2pp::Rect &band) const;
	std::string day_text(const GameTime &time) const;

	void draw_centered(TextLabel &label, const SDL2pp::Rect &area);
	void draw_hand(const GameTime &time, const SDL2pp::Rect &clock);
	void draw_money_digit(int digit, int cell, const SDL2pp::Rect &money);
	void draw_gold(uint32_t gold, const SDL2pp::Rect &money);
	void draw_clock(const GameTime &time, const SDL2pp::Rect &clock);
	void draw_money(uint32_t gold, const SDL2pp::Rect &clock);

	StatusView(const StatusView &) = delete;
	StatusView &operator=(const StatusView &) = delete;

    public:
	StatusView(Canvas &canvas, SDL2pp::Font &font, const HudCatalog &hud,
		   int screen_w);

	void set_screen_width(int screen_w);
	void draw(const GameTime &time, const PlayerStats &stats);
};

#endif // __STATUS_VIEW_H__
