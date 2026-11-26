#include "community_view.h"

#include <algorithm>

#include "client/src/view/view_constants.h"

namespace Panel = Layout::Community;

CommunityView::CommunityView(Canvas &canvas, SDL2pp::Font &title_font,
			     SDL2pp::Font &text_font, const HudCatalog &hud,
			     const ItemCatalog &items)
	: canvas(canvas)
	, hud(hud)
	, items(items)
	, text_font(text_font)
	, title(canvas, title_font, HudStyle::TEXT)
	, no_data(canvas, text_font, HudStyle::TEXT)
	, sets()
	, names()
	, states()
	, progress()
	, first_progress()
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

bool CommunityView::is_item(const Requirement &requirement) const
{
	return requirement.kind == CommunityRequirementKind::Item;
}

std::string CommunityView::progress_text(const Requirement &requirement) const
{
	return std::to_string(requirement.current) + "/" +
	       std::to_string(requirement.target);
}

void CommunityView::add_labels(std::vector<std::unique_ptr<TextLabel> > &labels,
			       std::size_t count)
{
	while (labels.size() < count) {
		labels.push_back(std::make_unique<TextLabel>(canvas, text_font,
							     HudStyle::TEXT));
	}
}

void CommunityView::update_progress()
{
	first_progress.clear();
	std::size_t next = 0;
	for (const CommunitySet &set : sets) {
		first_progress.push_back(next);
		for (const Requirement &requirement : set.requirements) {
			if (!is_item(requirement)) {
				continue;
			}
			add_labels(progress, next + 1);
			progress[next]->set_text(progress_text(requirement));
			++next;
		}
	}
}

void CommunityView::update_sets(const std::vector<CommunitySet> &new_sets)
{
	sets = new_sets;
	add_labels(names, sets.size());
	add_labels(states, sets.size());
	for (std::size_t i = 0; i < sets.size(); ++i) {
		names[i]->set_text(sets[i].name);
		states[i]->set_text(state_text(sets[i]));
	}
	update_progress();
}

std::size_t CommunityView::item_count(std::size_t set) const
{
	const std::vector<Requirement> &requirements = sets[set].requirements;
	return static_cast<std::size_t>(
		std::count_if(requirements.begin(), requirements.end(),
			      [this](const Requirement &requirement) {
				      return is_item(requirement);
			      }));
}

int CommunityView::row_height() const
{
	return no_data.height();
}

// The line with the name and state, and the items below if it has any.
int CommunityView::set_height(std::size_t set) const
{
	if (item_count(set) == 0) {
		return row_height();
	}
	return row_height() + Panel::ITEMS_GAP_PX + Panel::CELL_PX;
}

int CommunityView::items_width(std::size_t set) const
{
	std::size_t count = item_count(set);
	int width = 0;
	for (std::size_t i = 0; i < count; ++i) {
		const TextLabel &label = *progress[first_progress[set] + i];
		width +=
			Panel::CELL_PX + Panel::PROGRESS_GAP_PX + label.width();
	}
	if (count > 1) {
		width += static_cast<int>(count - 1) * Panel::ITEM_GAP_PX;
	}
	return width;
}

int CommunityView::sets_width() const
{
	int name_w = 0;
	int state_w = 0;
	int items_w = 0;
	for (std::size_t i = 0; i < sets.size(); ++i) {
		name_w = std::max(name_w, names[i]->width());
		state_w = std::max(state_w, states[i]->width());
		items_w = std::max(items_w, items_width(i));
	}
	return std::max(name_w + Panel::COLUMN_GAP_PX + state_w, items_w);
}

int CommunityView::content_width() const
{
	int body_w = sets.empty() ? no_data.width() : sets_width();
	return std::max(title.width(), body_w);
}

// The title and the sets (or the text that says there are none).
int CommunityView::content_height() const
{
	int body_h = row_height();
	if (!sets.empty()) {
		body_h = static_cast<int>(sets.size() - 1) * Panel::ROW_GAP_PX;
		for (std::size_t i = 0; i < sets.size(); ++i) {
			body_h += set_height(i);
		}
	}
	return title.height() + Panel::TITLE_GAP_PX + body_h;
}

SDL2pp::Rect CommunityView::panel_rect() const
{
	int w = content_width() + 2 * Panel::PADDING_PX;
	int h = content_height() + 2 * Panel::PADDING_PX;
	return SDL2pp::Rect((screen.x - w) / 2, (screen.y - h) / 2, w, h);
}

void CommunityView::draw_icon(const Requirement &requirement,
			      const SDL2pp::Rect &cell)
{
	if (!items.has_icon(requirement.target_id)) {
		return;
	}
	int margin = (Panel::CELL_PX - Panel::ICON_PX) / 2;
	SDL2pp::Rect rect(cell.x + margin, cell.y + margin, Panel::ICON_PX,
			  Panel::ICON_PX);
	Drawable icon(items.icon(requirement.target_id), rect);
	if (!requirement.completed) {
		icon.tint = HudStyle::MISSING_ITEM;
	}
	canvas.draw(icon);
}

void CommunityView::draw_marks(const Requirement &requirement,
			       const SDL2pp::Rect &cell)
{
	if (hud.has_quality_star(requirement.min_quality)) {
		SDL2pp::Rect star(cell.x + Panel::MARK_MARGIN_PX,
				  cell.y + cell.h - Panel::STAR_PX -
					  Panel::MARK_MARGIN_PX,
				  Panel::STAR_PX, Panel::STAR_PX);
		canvas.draw(Drawable(hud.quality_star(requirement.min_quality),
				     star));
	}
	if (requirement.completed) {
		SDL2pp::Rect check(cell.x + cell.w - Panel::CHECK_W_PX -
					   Panel::MARK_MARGIN_PX,
				   cell.y + Panel::MARK_MARGIN_PX,
				   Panel::CHECK_W_PX, Panel::CHECK_H_PX);
		canvas.draw(Drawable(hud.check(), check));
	}
}

int CommunityView::draw_item(const Requirement &requirement, TextLabel &label,
			     int x, int y)
{
	SDL2pp::Rect cell(x, y, Panel::CELL_PX, Panel::CELL_PX);
	canvas.draw(Drawable(hud.slot(), cell));
	draw_icon(requirement, cell);
	draw_marks(requirement, cell);

	int label_x = x + Panel::CELL_PX + Panel::PROGRESS_GAP_PX;
	label.draw(label_x, y + (Panel::CELL_PX - label.height()) / 2);
	return label_x + label.width() + Panel::ITEM_GAP_PX;
}

void CommunityView::draw_items(std::size_t set, const SDL2pp::Rect &panel,
			       int y)
{
	int x = panel.x + Panel::PADDING_PX;
	std::size_t next = first_progress[set];
	for (const Requirement &requirement : sets[set].requirements) {
		if (!is_item(requirement)) {
			continue;
		}
		x = draw_item(requirement, *progress[next], x, y);
		++next;
	}
}

int CommunityView::draw_set(std::size_t set, const SDL2pp::Rect &panel, int y)
{
	TextLabel &state = *states[set];
	names[set]->draw(panel.x + Panel::PADDING_PX, y);
	state.draw(panel.x + panel.w - Panel::PADDING_PX - state.width(), y);
	if (item_count(set) > 0) {
		draw_items(set, panel, y + row_height() + Panel::ITEMS_GAP_PX);
	}
	return y + set_height(set) + Panel::ROW_GAP_PX;
}

void CommunityView::update(const WorldState &state,
			   const SDL2pp::Point &screen_size)
{
	screen = screen_size;
	shown = state.community().is_open();
	if (shown) {
		update_sets(state.community().get_sets());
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

	if (sets.empty()) {
		no_data.draw(panel.x + (panel.w - no_data.width()) / 2, y);
		return;
	}
	for (std::size_t i = 0; i < sets.size(); ++i) {
		y = draw_set(i, panel, y);
	}
}
