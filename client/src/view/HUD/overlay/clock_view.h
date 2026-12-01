#ifndef __CLOCK_VIEW_H__
#define __CLOCK_VIEW_H__

#include <string>

#include <SDL2pp/SDL2pp.hh>

#include "client/src/model/world_state.h"
#include "client/src/view/HUD/widgets/text_label.h"
#include "client/src/view/SDL/canvas.h"
#include "client/src/view/catalogs/hud_catalog.h"
#include "client/src/view/constants/sprite_sizes.h"
#include "common/protocol/server/message/dto/game_time_dto.h"

// Top-right HUD clock: the day, the time and the moving hand. Uses screen
// coordinates.
class ClockView {
    private:
	using GameTime = Protocol::Server::Message::DTO::GameTime;

	Canvas &canvas;
	const HudCatalog &hud;
	SDL2pp::Font &font;
	TextLabel day_label;
	TextLabel time_label;
	int screen_width;
	GameTime current_time{};

	// Part of a sprite placed on screen at `outer`.
	SDL2pp::Rect inside(const SDL2pp::Rect &outer,
			    const SpriteSizes::SheetRect &part) const;
	double hand_angle(const GameTime &time) const;
	bool fits(const std::string &text, const SDL2pp::Rect &band) const;
	std::string time_text(const GameTime &time,
			      const std::string &gap) const;
	std::string shown_time(const GameTime &time,
			       const SDL2pp::Rect &band) const;
	std::string day_text(const GameTime &time) const;

	void update_labels();

	void draw_centered(TextLabel &label, const SDL2pp::Rect &band);
	void draw_hand(const SDL2pp::Rect &clock);

	ClockView(const ClockView &) = delete;
	ClockView &operator=(const ClockView &) = delete;

    public:
	ClockView(Canvas &canvas, SDL2pp::Font &font, const HudCatalog &hud);

	// Where the clock is on screen.
	SDL2pp::Rect area() const;

	void update(const WorldState &state, const SDL2pp::Point &screen);
	void draw();
};

#endif // __CLOCK_VIEW_H__
