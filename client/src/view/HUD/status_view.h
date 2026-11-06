#ifndef __STATUS_VIEW_H__
#define __STATUS_VIEW_H__

#include <SDL2pp/SDL2pp.hh>

#include "text_label.h"
#include "common/protocol/server/message/dto/game_time_dto.h"
#include "common/protocol/server/message/dto/player_stats_dto.h"

// Top-right corner of the HUD: one box with the day and the time, and one
// below it with the gold. Uses screen coordinates.
class StatusView {
    private:
	using GameTime = Protocol::Server::Message::DTO::GameTime;
	using PlayerStats = Protocol::Server::Message::DTO::Stats;

	SDL2pp::Renderer &renderer;
	SDL2pp::Font font; // before the labels: they use it
	TextLabel day_label;
	TextLabel time_label;
	TextLabel gold_label;
	int screen_width;

	SDL2pp::Rect clock_box() const;
	SDL2pp::Rect gold_box() const;
	void draw_box(const SDL2pp::Rect &box);

	StatusView(const StatusView &) = delete;
	StatusView &operator=(const StatusView &) = delete;

    public:
	StatusView(SDL2pp::Renderer &sdl_renderer, int screen_w);

	void set_screen_width(int screen_w);
	void draw(const GameTime &game_time, const PlayerStats &stats);
};

#endif // __STATUS_VIEW_H__
