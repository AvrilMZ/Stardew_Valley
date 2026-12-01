#ifndef __GOLD_POPUP_VIEW_H__
#define __GOLD_POPUP_VIEW_H__

#include <cstdint>
#include <optional>

#include <SDL2pp/SDL2pp.hh>

#include "client/src/view/HUD/widgets/text_label.h"
#include "client/src/model/world_state.h"
#include "client/src/view/SDL/canvas.h"
#include "client/src/view/animation/animation.h"
#include "client/src/view/catalogs/hud_catalog.h"
#include "common/protocol/server/message/dto/player_stats_dto.h"

// "+N" with a spinning coin that rises over the local player.
class GoldPopupView {
    private:
	using PlayerStats = Protocol::Server::Message::DTO::Stats;

	Canvas &canvas;
	const HudCatalog &hud;
	TextLabel amount_label;
	Animation coin_anim;
	// Empty until the server sends the stats for the first time.
	std::optional<uint32_t> last_gold;
	uint32_t gained;
	// Frames since the last gain. Empty if nothing was won yet.
	std::optional<uint64_t> shown_ticks;
	SDL2pp::Point head;

	uint64_t shown_ms() const;
	bool is_shown() const;
	void show_gain(uint32_t amount);
	void track_gold(const PlayerStats &stats);

	int width() const;
	int rise_px() const;

	GoldPopupView(const GoldPopupView &) = delete;
	GoldPopupView &operator=(const GoldPopupView &) = delete;

    public:
	GoldPopupView(Canvas &canvas, SDL2pp::Font &font,
		      const HudCatalog &hud);

	void update(const WorldState &state, uint64_t it);
	// Top of the head of the local player, on screen.
	void set_head(const SDL2pp::Point &head_on_screen);
	void draw();

	~GoldPopupView() = default;
};

#endif // __GOLD_POPUP_VIEW_H__
