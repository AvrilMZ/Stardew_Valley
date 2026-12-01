#include "modal_view.h"

#include <algorithm>

#include "client/src/view/constants/layout.h"
#include "client/src/view/constants/style.h"
#include "client/src/view/constants/texts.h"

using Layout::Modal::BUTTON_GAP_PX;
using Layout::Modal::BUTTON_PX;
using Layout::Modal::LINE_GAP_PX;
using Layout::Modal::PADDING_PX;

ModalView::ModalView(Canvas &canvas, SDL2pp::Font &title_font,
		     SDL2pp::Font &text_font, const HudCatalog &hud)
	: canvas(canvas)
	, hud(hud)
	, title(canvas, title_font, HudStyle::TEXT)
	, body(canvas, text_font, HudStyle::TEXT)
	, notice(canvas, text_font, HudStyle::SUCCESS_TEXT)
	, kind(DialogKind::NONE)
	, has_cancel(false)
	, has_copy(false)
	, copied(false)
	, screen(0, 0)
	, SHOW_HANDLERS({
		  { DialogKind::GIFT_OFFER,
		    [this](const DialogState &dialogs) {
			    show_gift(dialogs.get_gift().value());
		    } },
		  { DialogKind::GAME_COMPLETED,
		    [this](const DialogState &) { show_game_completed(); } },
		  { DialogKind::SLEEP_CONFIRM,
		    [this](const DialogState &) { show_sleep_confirm(); } },
		  { DialogKind::MULTIPLAYER_CODE,
		    [this](const DialogState &dialogs) {
			    show_multiplayer_code(
				    dialogs.get_multiplayer_code().value(),
				    dialogs.is_code_copied());
		    } },
	  })
{
	notice.set_text(ModalText::CODE_COPIED);
}

std::string ModalView::formatted(const std::string &item_id) const
{
	std::string text = item_id;
	std::replace(text.begin(), text.end(), '_', ' ');
	return text;
}

void ModalView::show_gift(const PendingGift &gift)
{
	title.set_text(ModalText::GIFT_TITLE);
	body.set_text(gift.sender + ModalText::GIFT_BODY +
		      formatted(gift.item));
	has_cancel = true;
	has_copy = false;
}

void ModalView::show_game_completed()
{
	title.set_text(ModalText::GAME_COMPLETED_TITLE);
	body.set_text(ModalText::GAME_COMPLETED_BODY);
	has_cancel = false;
	has_copy = false;
}

void ModalView::show_sleep_confirm()
{
	title.set_text(ModalText::SLEEP_TITLE);
	body.set_text(ModalText::SLEEP_BODY);
	has_cancel = true;
	has_copy = false;
}

void ModalView::show_multiplayer_code(const std::string &code, bool copied)
{
	title.set_text(ModalText::CODE_TITLE + code);
	this->copied = copied;
	has_cancel = false;
	has_copy = true;
}

int ModalView::buttons_width() const
{
	if (!has_cancel && !has_copy) {
		return BUTTON_PX;
	}
	return 2 * BUTTON_PX + BUTTON_GAP_PX;
}

int ModalView::body_width() const
{
	return has_copy ? notice.width() : body.width();
}

int ModalView::body_height() const
{
	return has_copy ? notice.height() : body.height();
}

int ModalView::content_width() const
{
	return std::max({ title.width(), body_width(), buttons_width() });
}

// Two lines and the row of buttons, with a gap between each of them.
int ModalView::content_height() const
{
	return title.height() + body_height() + BUTTON_PX + 2 * LINE_GAP_PX;
}

SDL2pp::Rect ModalView::panel_rect() const
{
	int w = content_width() + 2 * PADDING_PX;
	int h = content_height() + 2 * PADDING_PX;
	return SDL2pp::Rect((screen.x - w) / 2, (screen.y - h) / 2, w, h);
}

int ModalView::buttons_y(const SDL2pp::Rect &panel) const
{
	return panel.y + PADDING_PX + title.height() + body_height() +
	       2 * LINE_GAP_PX;
}

SDL2pp::Rect ModalView::ok_rect(const SDL2pp::Rect &panel) const
{
	int x = panel.x + (panel.w - buttons_width()) / 2;
	return SDL2pp::Rect(x, buttons_y(panel), BUTTON_PX, BUTTON_PX);
}

SDL2pp::Rect ModalView::second_rect(const SDL2pp::Rect &panel) const
{
	SDL2pp::Rect ok = ok_rect(panel);
	return SDL2pp::Rect(ok.x + BUTTON_PX + BUTTON_GAP_PX, ok.y, BUTTON_PX,
			    BUTTON_PX);
}

int ModalView::draw_centered(TextLabel &label, const SDL2pp::Rect &panel, int y)
{
	label.draw(panel.x + (panel.w - label.width()) / 2, y);
	return y + label.height() + LINE_GAP_PX;
}

void ModalView::draw_buttons(const SDL2pp::Rect &panel)
{
	canvas.draw(Drawable(hud.ok_button(), ok_rect(panel)));
	if (has_cancel) {
		canvas.draw(Drawable(hud.cancel_button(), second_rect(panel)));
	}
	if (has_copy) {
		canvas.draw(Drawable(hud.copy_button(), second_rect(panel)));
	}
}

void ModalView::update(const WorldState &state,
		       const SDL2pp::Point &screen_size)
{
	screen = screen_size;
	kind = state.dialogs().active();
	auto it = SHOW_HANDLERS.find(kind);
	if (it != SHOW_HANDLERS.end()) {
		it->second(state.dialogs());
	}
}

std::optional<DialogAnswer> ModalView::answer_at(int x, int y) const
{
	if (kind == DialogKind::NONE) {
		return std::nullopt;
	}
	SDL2pp::Rect panel = panel_rect();
	SDL2pp::Point point(x, y);
	if (ok_rect(panel).Contains(point)) {
		return DialogAnswer::ACCEPT;
	}
	if (has_cancel && second_rect(panel).Contains(point)) {
		return DialogAnswer::CANCEL;
	}
	if (has_copy && second_rect(panel).Contains(point)) {
		return DialogAnswer::COPY;
	}
	return std::nullopt;
}

void ModalView::draw()
{
	if (kind == DialogKind::NONE) {
		return;
	}
	SDL2pp::Rect panel = panel_rect();
	hud.panel().draw(canvas, panel);

	int y = panel.y + PADDING_PX;
	y = draw_centered(title, panel, y);
	if (!has_copy) {
		draw_centered(body, panel, y);
	} else if (copied) {
		draw_centered(notice, panel, y);
	}
	draw_buttons(panel);
}
