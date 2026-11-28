#ifndef __MODAL_VIEW_H__
#define __MODAL_VIEW_H__

#include <functional>
#include <map>
#include <optional>
#include <string>

#include <SDL2pp/SDL2pp.hh>

#include "client/src/view/HUD/widgets/text_label.h"
#include "client/src/model/dialog_state.h"
#include "client/src/model/world_state.h"
#include "client/src/view/SDL/canvas.h"
#include "client/src/view/catalogs/hud_catalog.h"

// Draws the active dialog as a panel in the middle of the screen:
// a title, a body and the OK and cancel buttons.
class ModalView {
    private:
	using ShowHandler = std::function<void(const DialogState &)>;

	Canvas &canvas;
	const HudCatalog &hud;
	TextLabel title;
	TextLabel body;
	DialogKind kind;
	// Whether the dialog shown has a cancel button, next to the OK one.
	bool has_cancel;
	SDL2pp::Point screen;
	// Sets the texts and buttons of each kind of dialog.
	const std::map<DialogKind, ShowHandler> SHOW_HANDLERS;

	std::string formatted(const std::string &item_id) const;
	void show_gift(const PendingGift &gift);
	void show_game_completed();
	void show_sleep_confirm();

	// Width of the row of buttons: OK, and cancel if the dialog has it.
	int buttons_width() const;
	int content_width() const;
	int content_height() const;
	SDL2pp::Rect panel_rect() const;

	// Top of the row of buttons, below the body.
	int buttons_y(const SDL2pp::Rect &panel) const;
	SDL2pp::Rect ok_rect(const SDL2pp::Rect &panel) const;
	SDL2pp::Rect cancel_rect(const SDL2pp::Rect &panel) const;

	// Draws the label centered on the panel at height y.
	int draw_centered(TextLabel &label, const SDL2pp::Rect &panel, int y);
	void draw_buttons(const SDL2pp::Rect &panel);

	ModalView(const ModalView &) = delete;
	ModalView &operator=(const ModalView &) = delete;

    public:
	ModalView(Canvas &canvas, SDL2pp::Font &title_font,
		  SDL2pp::Font &text_font, const HudCatalog &hud);

	void update(const WorldState &state, const SDL2pp::Point &screen_size);

	// The button at a point of the screen, if a dialog is shown.
	std::optional<DialogAnswer> answer_at(int x, int y) const;

	void draw();

	~ModalView() = default;
};

#endif // __MODAL_VIEW_H__
