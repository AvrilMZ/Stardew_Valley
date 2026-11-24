#ifndef __VITALS_VIEW_H__
#define __VITALS_VIEW_H__

#include <cstdint>
#include <SDL2pp/SDL2pp.hh>

#include "client/src/view/SDL/canvas.h"
#include "client/src/view/SDL/sprite.h"
#include "client/src/view/catalogs/hud_catalog.h"
#include "common/protocol/server/message/dto/player_stats_dto.h"
#include "hud_element.h"

// Draws the health bar and the energy bar of the bottom-right corner, with
// the bars of the original game. Uses screen coordinates.
class VitalsView : public HudElement {
    private:
	using PlayerStats = Protocol::Server::Message::DTO::Stats;

	Canvas &canvas;
	const HudCatalog &hud;
	int screen_width;
	int screen_height;
	PlayerStats stats{};

	// health bar (0), energy bar (1).
	SDL2pp::Rect bar_rect(int index) const;
	SDL2pp::Rect inner_rect(const SDL2pp::Rect &bar) const;
	int filled_px(uint32_t value, uint32_t max, int full_px) const;
	SDL2pp::Rect level_rect(const SDL2pp::Rect &bar, uint32_t value,
				uint32_t max) const;

	void draw_bar(const Sprite &bar_sprite, const SDL2pp::Rect &bar,
		      uint32_t value, uint32_t max, const SDL2pp::Color &color);

	VitalsView(const VitalsView &) = delete;
	VitalsView &operator=(const VitalsView &) = delete;

    public:
	VitalsView(Canvas &canvas, const HudCatalog &hud);

	void update(const WorldState &state,
		    const SDL2pp::Point &screen) override;
	void draw() override;
};

#endif // __VITALS_VIEW_H__
