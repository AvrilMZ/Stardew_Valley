#ifndef __MENU_VIEW_H__
#define __MENU_VIEW_H__

#include <array>
#include <optional>

#include <SDL2pp/SDL2pp.hh>

#include "client/src/model/menu_state.h"
#include "client/src/model/world_state.h"
#include "client/src/view/HUD/widgets/text_label.h"
#include "client/src/view/SDL/canvas.h"
#include "client/src/view/catalogs/hud_catalog.h"
#include "client/src/view/constants/layout.h"

// A button of the menu: what it does and the text inside it.
struct MenuButton {
	MenuOption option;
	TextLabel label;
};

// Pause menu: panel with menu buttons for options.
class MenuView {
    private:
	Canvas &canvas;
	const HudCatalog &hud;
	TextLabel title;
	// From top to bottom.
	std::array<MenuButton, Layout::Menu::BUTTON_COUNT> buttons;
	bool shown;
	SDL2pp::Point screen;

	SDL2pp::Rect panel_rect() const;
	// Button at a position of the column, 0 being the top one.
	SDL2pp::Rect button_rect(const SDL2pp::Rect &panel, int index) const;
	void draw_button(const SDL2pp::Rect &button, TextLabel &label);

	MenuView(const MenuView &) = delete;
	MenuView &operator=(const MenuView &) = delete;

    public:
	MenuView(Canvas &canvas, SDL2pp::Font &font, const HudCatalog &hud);

	void update(const WorldState &state, const SDL2pp::Point &screen_size);
	std::optional<MenuOption> option_at(int x, int y) const;
	void draw();

	~MenuView() = default;
};

#endif // __MENU_VIEW_H__
