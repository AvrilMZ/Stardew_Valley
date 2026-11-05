#ifndef __VITALS_VIEW_H__
#define __VITALS_VIEW_H__

#include <cstdint>

#include <SDL2pp/SDL2pp.hh>

#include "text_label.h"
#include "common/protocol/server/message/dto/player_stats_dto.h"

// Draws health bar and energy bar.
class VitalsView {
    private:
	using PlayerStats = Protocol::Server::Message::DTO::Stats;

	SDL2pp::Renderer &renderer;
	SDL2pp::Font font;
	TextLabel health_label;
	TextLabel energy_label;
	int screen_width;
	int screen_height;

	// health bar (0), energy bar (1).
	SDL2pp::Rect bar_rect(int index) const;
	SDL2pp::Rect label_rect(const SDL2pp::Rect &bar) const;
	SDL2pp::Rect meter_rect(const SDL2pp::Rect &bar) const;
	int filled_px(uint32_t value, uint32_t max) const;

	void draw_frame(const SDL2pp::Rect &bar);
	void draw_label(const SDL2pp::Rect &bar, TextLabel &label);
	void draw_meter(const SDL2pp::Rect &bar, uint32_t value, uint32_t max,
			const SDL2pp::Color &fill);
	void draw_bar(const SDL2pp::Rect &bar, TextLabel &label, uint32_t value,
		      uint32_t max, const SDL2pp::Color &fill);

	VitalsView(const VitalsView &) = delete;
	VitalsView &operator=(const VitalsView &) = delete;

    public:
	VitalsView(SDL2pp::Renderer &sdl_renderer, int screen_w, int screen_h);

	void set_screen_size(int screen_w, int screen_h);
	void draw(const PlayerStats &stats);
};

#endif // __VITALS_VIEW_H__
