#include "community_view.h"

#include <algorithm>

#include "client/src/view/view_constants.h"

namespace Panel = Layout::Community;

CommunityView::CommunityView(Canvas &canvas, SDL2pp::Font &title_font,
			     SDL2pp::Font &text_font, const HudCatalog &hud)
	: canvas(canvas)
	, hud(hud)
	, text_font(text_font)
	, title(canvas, title_font, HudStyle::TEXT)
	, no_data(canvas, text_font, HudStyle::TEXT)
	, names()
	, states()
	, rows(0)
	, shown(false)
	, screen(0, 0)
{
	title.set_text(CommunityText::TITLE);
	no_data.set_text(CommunityText::NO_DATA);
}

const std::string &CommunityView::state_text(const CommunitySet &set) const
{
	if (set.claimed) {
		return CommunityText::CLAIMED;
	}
	if (set.completed) {
		return CommunityText::READY;
	}
	return CommunityText::IN_PROGRESS;
}

void CommunityView::add_labels(std::size_t count)
{
	while (names.size() < count) {
		names.push_back(std::make_unique<TextLabel>(canvas, text_font,
							    HudStyle::TEXT));
		states.push_back(std::make_unique<TextLabel>(canvas, text_font,
							     HudStyle::TEXT));
	}
}

void CommunityView::update_rows(const std::vector<CommunitySet> &sets)
{
	rows = sets.size();
	add_labels(rows);
	for (std::size_t i = 0; i < rows; ++i) {
		names[i]->set_text(sets[i].name);
		states[i]->set_text(state_text(sets[i]));
	}
}

int CommunityView::row_height() const
{
	return no_data.height();
}

// The widest name and the widest state, side by side.
int CommunityView::rows_width() const
{
	int name_w = 0;
	int state_w = 0;
	for (std::size_t i = 0; i < rows; ++i) {
		name_w = std::max(name_w, names[i]->width());
		state_w = std::max(state_w, states[i]->width());
	}
	return name_w + Panel::COLUMN_GAP_PX + state_w;
}

int CommunityView::content_width() const
{
	int body_w = rows == 0 ? no_data.width() : rows_width();
	return std::max(title.width(), body_w);
}

// The title and, below it, the rows (or the text that says there are none).
int CommunityView::content_height() const
{
	int body_rows = rows == 0 ? 1 : static_cast<int>(rows);
	return title.height() + Panel::TITLE_GAP_PX + body_rows * row_height() +
	       (body_rows - 1) * Panel::ROW_GAP_PX;
}

SDL2pp::Rect CommunityView::panel_rect() const
{
	int w = content_width() + 2 * Panel::PADDING_PX;
	int h = content_height() + 2 * Panel::PADDING_PX;
	return SDL2pp::Rect((screen.x - w) / 2, (screen.y - h) / 2, w, h);
}

int CommunityView::draw_row(std::size_t index, const SDL2pp::Rect &panel, int y)
{
	TextLabel &state = *states[index];
	names[index]->draw(panel.x + Panel::PADDING_PX, y);
	state.draw(panel.x + panel.w - Panel::PADDING_PX - state.width(), y);
	return y + row_height() + Panel::ROW_GAP_PX;
}

void CommunityView::update(const WorldState &state,
			   const SDL2pp::Point &screen_size)
{
	screen = screen_size;
	shown = state.community().is_open();
	if (shown) {
		update_rows(state.community().get_sets());
	}
}

void CommunityView::draw()
{
	if (!shown) {
		return;
	}
	SDL2pp::Rect panel = panel_rect();
	hud.panel().draw(canvas, panel);

	int y = panel.y + Panel::PADDING_PX;
	title.draw(panel.x + (panel.w - title.width()) / 2, y);
	y += title.height() + Panel::TITLE_GAP_PX;

	if (rows == 0) {
		no_data.draw(panel.x + (panel.w - no_data.width()) / 2, y);
		return;
	}
	for (std::size_t i = 0; i < rows; ++i) {
		y = draw_row(i, panel, y);
	}
}
