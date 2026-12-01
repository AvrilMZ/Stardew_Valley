#include "community_view.h"

#include <algorithm>

#include "client/src/view/constants/layout.h"
#include "client/src/view/constants/style.h"
#include "client/src/view/constants/texts.h"

namespace Panel = Layout::Community;

CommunityView::CommunityView(Canvas &canvas, SDL2pp::Font &title_font,
			     SDL2pp::Font &text_font, const HudCatalog &hud,
			     const ItemCatalog &items,
			     const EnemyCatalog &enemies)
	: canvas(canvas)
	, hud(hud)
	, items(items)
	, enemies(enemies)
	, text_font(text_font)
	, title(canvas, title_font, HudStyle::TEXT)
	, no_data(canvas, text_font, HudStyle::TEXT)
	, claim_label(canvas, text_font, HudStyle::TEXT)
	, sets()
	, names()
	, states()
	, progress()
	, first_progress()
	, shown(false)
	, screen(0, 0)
	, ENEMY_KINDS({
		  { "skeleton", EnemyKind::Skeleton },
		  { "orc", EnemyKind::Orc },
		  { "vampire_female", EnemyKind::VampireFemale },
		  { "vampire_male", EnemyKind::VampireMale },
		  { "skull", EnemyKind::Skull },
	  })
	, ICON_SOURCES({
		  { CommunityRequirementKind::Item,
		    [this](const Requirement &r) { return item_icon(r); } },
		  { CommunityRequirementKind::KillEnemy,
		    [this](const Requirement &r) { return enemy_icon(r); } },
		  { CommunityRequirementKind::SurviveEnemy,
		    [this](const Requirement &r) { return enemy_icon(r); } },
		  { CommunityRequirementKind::DonateGold,
		    [this](const Requirement &) { return gold_icon(); } },
	  })
{
	title.set_text(CommunityText::TITLE);
	no_data.set_text(CommunityText::NO_DATA);
	claim_label.set_text(CommunityText::CLAIM);
}

bool CommunityView::can_claim(const CommunitySet &set) const
{
	return set.completed && !set.claimed;
}

const std::string &CommunityView::state_text(const CommunitySet &set) const
{
	if (set.claimed) {
		return CommunityText::CLAIMED;
	}
	return CommunityText::IN_PROGRESS;
}

bool CommunityView::has_cell(const Requirement &requirement) const
{
	return ICON_SOURCES.find(requirement.kind) != ICON_SOURCES.end();
}

std::string CommunityView::progress_text(const Requirement &requirement) const
{
	std::string text = std::to_string(requirement.current) + "/" +
			   std::to_string(requirement.target);
	const std::string &condition =
		CommunityText::CONDITIONS.at(requirement.condition);
	if (!condition.empty()) {
		text += " " + condition;
	}
	return text;
}

std::optional<Sprite>
CommunityView::item_icon(const Requirement &requirement) const
{
	if (!items.has_icon(requirement.target_id)) {
		return std::nullopt;
	}
	return items.icon(requirement.target_id);
}

// The head of the enemy, so it can be told apart in a small slot.
std::optional<Sprite>
CommunityView::enemy_icon(const Requirement &requirement) const
{
	auto it = ENEMY_KINDS.find(requirement.target_id);
	if (it == ENEMY_KINDS.end() || !enemies.has_head(it->second)) {
		return std::nullopt;
	}
	return enemies.head(it->second);
}

// The first frame of the spinning coin.
std::optional<Sprite> CommunityView::gold_icon() const
{
	return hud.coin(0);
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
			if (!has_cell(requirement)) {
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

std::size_t CommunityView::cell_count(std::size_t set) const
{
	const std::vector<Requirement> &requirements = sets[set].requirements;
	return static_cast<std::size_t>(
		std::count_if(requirements.begin(), requirements.end(),
			      [this](const Requirement &requirement) {
				      return has_cell(requirement);
			      }));
}

int CommunityView::row_height() const
{
	return no_data.height();
}

// The line with the name and state, and the items below if it has any.
int CommunityView::set_height(std::size_t set) const
{
	if (cell_count(set) == 0 && !can_claim(sets[set])) {
		return row_height();
	}
	return row_height() + Panel::ITEMS_GAP_PX + Panel::CELL_PX;
}

int CommunityView::items_width(std::size_t set) const
{
	std::size_t count = cell_count(set);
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

int CommunityView::claim_width() const
{
	return claim_label.width() + 2 * Panel::BUTTON_PAD_X_PX;
}

int CommunityView::sets_width() const
{
	int name_w = 0;
	int state_w = 0;
	int items_w = 0;
	for (std::size_t i = 0; i < sets.size(); ++i) {
		name_w = std::max(name_w, names[i]->width());
		state_w = std::max(state_w, states[i]->width());
		int line_w = items_width(i);
		if (can_claim(sets[i])) {
			line_w += Panel::CLAIM_GAP_PX + claim_width();
		}
		items_w = std::max(items_w, line_w);
	}
	return std::max(name_w + Panel::COLUMN_GAP_PX + state_w, items_w);
}

int CommunityView::content_width() const
{
	int body_w = sets.empty() ? no_data.width() : sets_width();
	return std::max({ title.width(), body_w, Panel::MIN_CONTENT_WIDTH_PX });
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

int CommunityView::set_y(std::size_t set, const SDL2pp::Rect &panel) const
{
	int y = panel.y + Panel::PADDING_PX + title.height() +
		Panel::TITLE_GAP_PX;
	for (std::size_t i = 0; i < set; ++i) {
		y += set_height(i) + Panel::ROW_GAP_PX;
	}
	return y;
}

SDL2pp::Rect CommunityView::claim_rect(const SDL2pp::Rect &panel, int y) const
{
	int w = claim_width();
	return SDL2pp::Rect(panel.x + panel.w - Panel::PADDING_PX - w, y, w,
			    Panel::CELL_PX);
}

SDL2pp::Rect CommunityView::icon_rect(const Sprite &icon,
				      const SDL2pp::Rect &cell) const
{
	int longest = std::max(icon.src.w, icon.src.h);
	int w = icon.src.w * Panel::ICON_PX / longest;
	int h = icon.src.h * Panel::ICON_PX / longest;
	return SDL2pp::Rect(cell.x + (cell.w - w) / 2,
			    cell.y + (cell.h - h) / 2, w, h);
}

void CommunityView::draw_icon(const Requirement &requirement,
			      const SDL2pp::Rect &cell)
{
	std::optional<Sprite> sprite =
		ICON_SOURCES.at(requirement.kind)(requirement);
	if (!sprite.has_value()) {
		return;
	}
	Drawable icon(sprite.value(), icon_rect(sprite.value(), cell));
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
		if (!has_cell(requirement)) {
			continue;
		}
		x = draw_item(requirement, *progress[next], x, y);
		++next;
	}
}

void CommunityView::draw_claim(const SDL2pp::Rect &panel, int y)
{
	SDL2pp::Rect button = claim_rect(panel, y);
	hud.small_panel().draw(canvas, button);
	claim_label.draw(button.x + (button.w - claim_label.width()) / 2,
			 button.y + (button.h - claim_label.height()) / 2);
}

int CommunityView::draw_set(std::size_t set, const SDL2pp::Rect &panel, int y)
{
	TextLabel &state = *states[set];
	names[set]->draw(panel.x + Panel::PADDING_PX, y);
	state.draw(panel.x + panel.w - Panel::PADDING_PX - state.width(), y);

	int items_y = y + row_height() + Panel::ITEMS_GAP_PX;
	if (cell_count(set) > 0) {
		draw_items(set, panel, items_y);
	}
	if (can_claim(sets[set])) {
		draw_claim(panel, items_y);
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

std::optional<std::string> CommunityView::claim_at(int x, int y) const
{
	if (!shown) {
		return std::nullopt;
	}
	SDL2pp::Rect panel = panel_rect();
	SDL2pp::Point point(x, y);
	for (std::size_t i = 0; i < sets.size(); ++i) {
		if (can_claim(sets[i]) &&
		    claim_rect(panel, set_y(i, panel) + row_height() +
					      Panel::ITEMS_GAP_PX)
			    .Contains(point)) {
			return sets[i].id;
		}
	}
	return std::nullopt;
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
