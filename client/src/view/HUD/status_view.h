#ifndef __STATUS_VIEW_H__
#define __STATUS_VIEW_H__

#include <cstdint>

#include <SDL2pp/SDL2pp.hh>

#include "text_label.h"
#include "client/src/view/catalogs/hud_catalog.h"
#include "client/src/view/view_constants.h"
#include "common/protocol/server/message/dto/game_time_dto.h"
#include "common/protocol/server/message/dto/player_stats_dto.h"

// Top-right corner of the HUD: the clock of the original game, with the day
// in its top band, the time in its bottom band and a hand that moves along
// the day, and the gold box hanging below it. Uses screen coordinates.
class StatusView {
    private:
	using GameTime = Protocol::Server::Message::DTO::GameTime;
	using PlayerStats = Protocol::Server::Message::DTO::Stats;

	SDL2pp::Renderer &renderer;
	const HudCatalog &hud;
	SDL2pp::Font font; // before the labels: they use it
	TextLabel day_label;
	TextLabel time_label;
	int screen_width;

	SDL2pp::Rect clock_rect() const;
	SDL2pp::Rect money_rect() const;
	// Part of a sprite placed on screen at `outer`.
	SDL2pp::Rect inside(const SDL2pp::Rect &outer,
			    const SpriteSizes::SheetRect &part) const;
	double hand_angle(const GameTime &game_time) const;

	void draw_centered(TextLabel &label, const SDL2pp::Rect &area);
	void draw_hand(const GameTime &game_time, const SDL2pp::Rect &clock);
	void draw_gold(uint32_t gold, const SDL2pp::Rect &money);
	void draw_money_digit(int digit, int cell, const SDL2pp::Rect &money);

	StatusView(const StatusView &) = delete;
	StatusView &operator=(const StatusView &) = delete;

    public:
	StatusView(SDL2pp::Renderer &sdl_renderer, const HudCatalog &hud,
		   int screen_w);

	void set_screen_width(int screen_w);
	void draw(const GameTime &game_time, const PlayerStats &stats);
};

#endif // __STATUS_VIEW_H__
