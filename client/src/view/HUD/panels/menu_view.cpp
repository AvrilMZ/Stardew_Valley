#include "menu_view.h"

#include "client/src/view/constants/layout.h"
#include "client/src/view/constants/style.h"
#include "client/src/view/constants/texts.h"

using Layout::Menu::BUTTON_H_PX;
using Layout::Menu::BUTTON_W_PX;
using Layout::Menu::GAP_PX;
using Layout::Menu::PADDING_PX;

MenuView::MenuView(Canvas &canvas, SDL2pp::Font &font, const HudCatalog &hud)
	: canvas(canvas)
	, hud(hud)
	, title(canvas, font, HudStyle::TEXT)
	, buttons{ {
		  { MenuOption::SETTINGS,
		    TextLabel(canvas, font, HudStyle::TEXT) },
		  { MenuOption::MULTIPLAYER_CODE,
		    TextLabel(canvas, font, HudStyle::TEXT) },
		  { MenuOption::EXIT, TextLabel(canvas, font, HudStyle::TEXT) },
	  } }
	, shown(false)
	, screen(0, 0)
{
	// Texts set once.
	title.set_text(MenuText::TITLE);
	for (MenuButton &button : buttons) {
		button.label.set_text(MenuText::OPTIONS.at(button.option));
	}
}

// The title and the column of buttons, with a gap over each button.
SDL2pp::Rect MenuView::panel_rect() const
{
	int count = static_cast<int>(buttons.size());
	int w = BUTTON_W_PX + 2 * PADDING_PX;
	int h = title.height() + count * (GAP_PX + BUTTON_H_PX) +
		2 * PADDING_PX;
	return SDL2pp::Rect((screen.x - w) / 2, (screen.y - h) / 2, w, h);
}

SDL2pp::Rect MenuView::button_rect(const SDL2pp::Rect &panel, int index) const
{
	int x = panel.x + PADDING_PX;
	int y = panel.y + PADDING_PX + title.height() + GAP_PX +
		index * (BUTTON_H_PX + GAP_PX);
	return SDL2pp::Rect(x, y, BUTTON_W_PX, BUTTON_H_PX);
}

void MenuView::draw_button(const SDL2pp::Rect &button, TextLabel &label)
{
	hud.small_panel().draw(canvas, button);
	label.draw(button.x + (button.w - label.width()) / 2,
		   button.y + (button.h - label.height()) / 2);
}

void MenuView::update(const WorldState &state, const SDL2pp::Point &screen_size)
{
	screen = screen_size;
	shown = state.menu().is_open();
}

std::optional<MenuOption> MenuView::option_at(int x, int y) const
{
	if (!shown) {
		return std::nullopt;
	}
	SDL2pp::Rect panel = panel_rect();
	SDL2pp::Point point(x, y);
	for (std::size_t i = 0; i < buttons.size(); ++i) {
		if (button_rect(panel, static_cast<int>(i)).Contains(point)) {
			return buttons[i].option;
		}
	}
	return std::nullopt;
}

void MenuView::draw()
{
	if (!shown) {
		return;
	}
	SDL2pp::Rect panel = panel_rect();
	hud.panel().draw(canvas, panel);
	title.draw(panel.x + (panel.w - title.width()) / 2,
		   panel.y + PADDING_PX);
	for (std::size_t i = 0; i < buttons.size(); ++i) {
		draw_button(button_rect(panel, static_cast<int>(i)),
			    buttons[i].label);
	}
}
