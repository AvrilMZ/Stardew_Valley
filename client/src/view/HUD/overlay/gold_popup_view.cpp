#include "gold_popup_view.h"

#include <string>

#include "client/src/view/constants/layout.h"
#include "client/src/view/constants/sprite_sizes.h"
#include "client/src/view/constants/style.h"
#include "common/config.h"

namespace Popup = Layout::GoldPopup;

GoldPopupView::GoldPopupView(Canvas &canvas, SDL2pp::Font &font,
			     const HudCatalog &hud)
	: canvas(canvas)
	, hud(hud)
	, amount_label(canvas, font, HudStyle::GOLD_GAIN,
		       TextOutline{ HudStyle::QUANTITY_OUTLINE,
				    HudStyle::QUANTITY_OUTLINE_PX })
	, coin_anim(SpriteSizes::Coin::FRAMES, SpriteSizes::Coin::STEP_MS, FPS)
	, last_gold(std::nullopt)
	, gained(0)
	, shown_ticks(std::nullopt)
	, head(0, 0)
{
}

uint64_t GoldPopupView::shown_ms() const
{
	return shown_ticks.value_or(0) * MS_PER_SECOND / FPS;
}

bool GoldPopupView::is_shown() const
{
	return shown_ticks.has_value() && shown_ms() < Popup::DURATION_MS;
}

void GoldPopupView::show_gain(uint32_t amount)
{
	gained = is_shown() ? gained + amount : amount;
	shown_ticks = 0;
	amount_label.set_text("+" + std::to_string(gained));
}

// The first gold received is the one the player starts with, not a gain.
void GoldPopupView::track_gold(const PlayerStats &stats)
{
	if (stats.max_health == 0) {
		return;
	}
	if (last_gold.has_value() && stats.gold > last_gold.value()) {
		show_gain(stats.gold - last_gold.value());
	}
	last_gold = stats.gold;
}

int GoldPopupView::width() const
{
	return Popup::COIN_PX + Popup::GAP_PX + amount_label.width();
}

// "Going up" animation.
int GoldPopupView::rise_px() const
{
	return static_cast<int>(shown_ms() * Popup::RISE_PX /
				Popup::DURATION_MS);
}

void GoldPopupView::update(const WorldState &state, uint64_t it)
{
	coin_anim.update(it);
	if (shown_ticks.has_value()) {
		shown_ticks = shown_ticks.value() + it;
	}
	track_gold(state.get_stats());
}

void GoldPopupView::set_head(const SDL2pp::Point &head_on_screen)
{
	head = head_on_screen;
}

void GoldPopupView::draw()
{
	if (!is_shown()) {
		return;
	}
	int x = head.x - width() / 2;
	int y = head.y - Popup::HEAD_GAP_PX - Popup::COIN_PX - rise_px();

	SDL2pp::Rect coin(x, y, Popup::COIN_PX, Popup::COIN_PX);
	canvas.draw(Drawable(hud.coin(coin_anim.current_frame()), coin));

	int label_y = y + (Popup::COIN_PX - amount_label.height()) / 2;
	amount_label.draw(x + Popup::COIN_PX + Popup::GAP_PX, label_y);
}
