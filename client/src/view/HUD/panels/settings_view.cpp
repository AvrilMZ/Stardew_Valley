#include "settings_view.h"

#include <string>

#include "client/src/view/constants/layout.h"
#include "client/src/view/constants/style.h"
#include "client/src/view/constants/texts.h"

using Layout::Settings::BUTTON_PX;
using Layout::Settings::GAP_PX;
using Layout::Settings::LABEL_W_PX;
using Layout::Settings::PADDING_PX;
using Layout::Settings::ROW_H_PX;
using Layout::Settings::VALUE_W_PX;

SettingsView::SettingsView(Canvas &canvas, SDL2pp::Font &font,
			   const HudCatalog &hud)
	: canvas(canvas)
	, hud(hud)
	, title(canvas, font, HudStyle::TEXT)
	, lower(canvas, font, HudStyle::TEXT)
	, raise(canvas, font, HudStyle::TEXT)
	, rows{ {
		  { TextLabel(canvas, font, HudStyle::TEXT),
		    TextLabel(canvas, font, HudStyle::TEXT),
		    SettingsButton::MUSIC_LOWER, SettingsButton::MUSIC_RAISE },
		  { TextLabel(canvas, font, HudStyle::TEXT),
		    TextLabel(canvas, font, HudStyle::TEXT),
		    SettingsButton::EFFECTS_LOWER,
		    SettingsButton::EFFECTS_RAISE },
	  } }
	, shown(false)
	, screen(0, 0)
{
	// Texts set once; the values change in update.
	title.set_text(SettingsText::TITLE);
	lower.set_text(SettingsText::LOWER);
	raise.set_text(SettingsText::RAISE);
	rows[0].name.set_text(SettingsText::MUSIC);
	rows[1].name.set_text(SettingsText::EFFECTS);
}

// Columns: name, gap, -, value, +. Rows: title, each volume, OK.
SDL2pp::Rect SettingsView::panel_rect() const
{
	int count = static_cast<int>(rows.size());
	int w = LABEL_W_PX + GAP_PX + 2 * BUTTON_PX + VALUE_W_PX +
		2 * PADDING_PX;
	int h = title.height() + count * (GAP_PX + ROW_H_PX) + GAP_PX +
		BUTTON_PX + 2 * PADDING_PX;
	return SDL2pp::Rect((screen.x - w) / 2, (screen.y - h) / 2, w, h);
}

int SettingsView::row_y(const SDL2pp::Rect &panel, std::size_t index) const
{
	return panel.y + PADDING_PX + title.height() + GAP_PX +
	       static_cast<int>(index) * (ROW_H_PX + GAP_PX);
}

SDL2pp::Rect SettingsView::lower_rect(const SDL2pp::Rect &panel,
				      std::size_t index) const
{
	int x = panel.x + PADDING_PX + LABEL_W_PX + GAP_PX;
	int y = row_y(panel, index) + (ROW_H_PX - BUTTON_PX) / 2;
	return SDL2pp::Rect(x, y, BUTTON_PX, BUTTON_PX);
}

// Right of the value, so it doesn't move when the number changes width.
SDL2pp::Rect SettingsView::raise_rect(const SDL2pp::Rect &panel,
				      std::size_t index) const
{
	SDL2pp::Rect button = lower_rect(panel, index);
	button.x += BUTTON_PX + VALUE_W_PX;
	return button;
}

SDL2pp::Rect SettingsView::ok_rect(const SDL2pp::Rect &panel) const
{
	int x = panel.x + (panel.w - BUTTON_PX) / 2;
	int y = panel.y + panel.h - PADDING_PX - BUTTON_PX;
	return SDL2pp::Rect(x, y, BUTTON_PX, BUTTON_PX);
}

std::optional<SettingsButton>
SettingsView::row_button_at(const SDL2pp::Rect &panel, std::size_t index,
			    const SDL2pp::Point &point) const
{
	if (lower_rect(panel, index).Contains(point)) {
		return rows[index].lower;
	}
	if (raise_rect(panel, index).Contains(point)) {
		return rows[index].raise;
	}
	return std::nullopt;
}

void SettingsView::draw_button(const SDL2pp::Rect &button, TextLabel &label)
{
	hud.small_panel().draw(canvas, button);
	label.draw(button.x + (button.w - label.width()) / 2,
		   button.y + (button.h - label.height()) / 2);
}

void SettingsView::draw_row(const SDL2pp::Rect &panel, std::size_t index)
{
	SettingsRow &row = rows[index];
	int y = row_y(panel, index);
	row.name.draw(panel.x + PADDING_PX,
		      y + (ROW_H_PX - row.name.height()) / 2);

	SDL2pp::Rect left = lower_rect(panel, index);
	draw_button(left, lower);
	int value_x = left.x + BUTTON_PX + (VALUE_W_PX - row.value.width()) / 2;
	row.value.draw(value_x, y + (ROW_H_PX - row.value.height()) / 2);
	draw_button(raise_rect(panel, index), raise);
}

void SettingsView::update(const WorldState &state,
			  const SDL2pp::Point &screen_size)
{
	screen = screen_size;
	const SettingsState &settings = state.settings();
	shown = settings.is_open();
	// set_text does nothing if the text didn't change.
	rows[0].value.set_text(std::to_string(settings.music()) +
			       SettingsText::PERCENT);
	rows[1].value.set_text(std::to_string(settings.effects()) +
			       SettingsText::PERCENT);
}

std::optional<SettingsButton> SettingsView::button_at(int x, int y) const
{
	if (!shown) {
		return std::nullopt;
	}
	SDL2pp::Rect panel = panel_rect();
	SDL2pp::Point point(x, y);
	for (std::size_t i = 0; i < rows.size(); ++i) {
		std::optional<SettingsButton> button =
			row_button_at(panel, i, point);
		if (button.has_value()) {
			return button;
		}
	}
	if (ok_rect(panel).Contains(point)) {
		return SettingsButton::OK;
	}
	return std::nullopt;
}

void SettingsView::draw()
{
	if (!shown) {
		return;
	}
	SDL2pp::Rect panel = panel_rect();
	hud.panel().draw(canvas, panel);
	title.draw(panel.x + (panel.w - title.width()) / 2,
		   panel.y + PADDING_PX);
	for (std::size_t i = 0; i < rows.size(); ++i) {
		draw_row(panel, i);
	}
	canvas.draw(Drawable(hud.ok_button(), ok_rect(panel)));
}
