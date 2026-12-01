#ifndef __SETTINGS_VIEW_H__
#define __SETTINGS_VIEW_H__

#include <array>
#include <cstddef>
#include <optional>

#include <SDL2pp/SDL2pp.hh>

#include "client/src/model/settings_state.h"
#include "client/src/model/world_state.h"
#include "client/src/view/HUD/widgets/text_label.h"
#include "client/src/view/SDL/canvas.h"
#include "client/src/view/catalogs/hud_catalog.h"
#include "client/src/view/constants/layout.h"

// A volume row
struct SettingsRow {
	TextLabel name;
	TextLabel value;
	SettingsButton lower;
	SettingsButton raise;
};

// Settings panel: a title, one row per volume and the OK button.
class SettingsView {
    private:
	Canvas &canvas;
	const HudCatalog &hud;
	TextLabel title;
	TextLabel lower;
	TextLabel raise;
	// From top to bottom.
	std::array<SettingsRow, Layout::Settings::ROW_COUNT> rows;
	bool shown;
	SDL2pp::Point screen;

	SDL2pp::Rect panel_rect() const;
	int row_y(const SDL2pp::Rect &panel, std::size_t index) const;
	SDL2pp::Rect lower_rect(const SDL2pp::Rect &panel,
				std::size_t index) const;
	SDL2pp::Rect raise_rect(const SDL2pp::Rect &panel,
				std::size_t index) const;
	SDL2pp::Rect ok_rect(const SDL2pp::Rect &panel) const;
	// The - or + of a row at a point, if any.
	std::optional<SettingsButton>
	row_button_at(const SDL2pp::Rect &panel, std::size_t index,
		      const SDL2pp::Point &point) const;

	void draw_button(const SDL2pp::Rect &button, TextLabel &label);
	void draw_row(const SDL2pp::Rect &panel, std::size_t index);

	SettingsView(const SettingsView &) = delete;
	SettingsView &operator=(const SettingsView &) = delete;

    public:
	SettingsView(Canvas &canvas, SDL2pp::Font &font, const HudCatalog &hud);

	// Also writes the current volumes in the rows.
	void update(const WorldState &state, const SDL2pp::Point &screen_size);
	std::optional<SettingsButton> button_at(int x, int y) const;
	void draw();

	~SettingsView() = default;
};

#endif // __SETTINGS_VIEW_H__
