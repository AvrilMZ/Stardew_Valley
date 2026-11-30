#ifndef __COMMUNITY_VIEW_H__
#define __COMMUNITY_VIEW_H__

#include <cstddef>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include <SDL2pp/SDL2pp.hh>

#include "client/src/view/HUD/widgets/text_label.h"
#include "client/src/model/world_state.h"
#include "client/src/view/SDL/canvas.h"
#include "client/src/view/catalogs/enemy_catalog.h"
#include "client/src/view/catalogs/hud_catalog.h"
#include "client/src/view/catalogs/item_catalog.h"
#include "common/protocol/server/message/dto/community_set_dto.h"

// Panel in the middle of the screen with the sets of the community center.
class CommunityView {
    private:
	using CommunitySet = Protocol::Server::Message::DTO::CommunitySet;
	using Requirement =
		Protocol::Server::Message::DTO::CommunityRequirement;
	using IconSource =
		std::function<std::optional<Sprite>(const Requirement &)>;

	Canvas &canvas;
	const HudCatalog &hud;
	const ItemCatalog &items;
	const EnemyCatalog &enemies;
	SDL2pp::Font &text_font;
	TextLabel title;
	// Shown instead of the sets while the server didn't send them.
	TextLabel no_data;
	TextLabel claim_label;
	std::vector<CommunitySet> sets;
	// One label for each set and one for each item asked.
	std::vector<std::unique_ptr<TextLabel> > names;
	std::vector<std::unique_ptr<TextLabel> > states;
	std::vector<std::unique_ptr<TextLabel> > progress;
	// Index in progress of the first item of each set.
	std::vector<std::size_t> first_progress;
	bool shown;
	SDL2pp::Point screen;
	// Enemy of each target_id of the combat requirements.
	const std::map<std::string, EnemyKind> ENEMY_KINDS;
	// Where the icon of each kind of requirement comes from.
	const std::map<CommunityRequirementKind, IconSource> ICON_SOURCES;

	// Completed, but the reward was not given yet.
	bool can_claim(const CommunitySet &set) const;
	const std::string &state_text(const CommunitySet &set) const;
	// Items, enemies and gold are shown in a slot.
	bool has_cell(const Requirement &requirement) const;
	// The progress, and the condition of the combat requirements.
	std::string progress_text(const Requirement &requirement) const;
	std::optional<Sprite> item_icon(const Requirement &requirement) const;
	std::optional<Sprite> enemy_icon(const Requirement &requirement) const;
	std::optional<Sprite> gold_icon() const;
	void add_labels(std::vector<std::unique_ptr<TextLabel> > &labels,
			std::size_t count);
	void update_progress();
	void update_sets(const std::vector<CommunitySet> &new_sets);

	std::size_t cell_count(std::size_t set) const;
	int row_height() const;
	int set_height(std::size_t set) const;
	int items_width(std::size_t set) const;
	int claim_width() const;
	int sets_width() const;
	int content_width() const;
	int content_height() const;
	SDL2pp::Rect panel_rect() const;
	// Top of a set, on screen.
	int set_y(std::size_t set, const SDL2pp::Rect &panel) const;
	// At the end of the line of items that starts at height y.
	SDL2pp::Rect claim_rect(const SDL2pp::Rect &panel, int y) const;

	// Fits the icon in the middle of the slot, without stretching it.
	SDL2pp::Rect icon_rect(const Sprite &icon,
			       const SDL2pp::Rect &cell) const;
	// Grey while the item is missing, in color once it was donated.
	void draw_icon(const Requirement &requirement,
		       const SDL2pp::Rect &cell);
	// Quality asked, bottom left, and a tick if it is done, top right.
	void draw_marks(const Requirement &requirement,
			const SDL2pp::Rect &cell);
	// Slot with the icon, and the progress next to it. Returns the x of the
	// next item.
	int draw_item(const Requirement &requirement, TextLabel &label, int x,
		      int y);
	void draw_items(std::size_t set, const SDL2pp::Rect &panel, int y);
	void draw_claim(const SDL2pp::Rect &panel, int y);
	// Returns the y of the next set.
	int draw_set(std::size_t set, const SDL2pp::Rect &panel, int y);

	CommunityView(const CommunityView &) = delete;
	CommunityView &operator=(const CommunityView &) = delete;

    public:
	CommunityView(Canvas &canvas, SDL2pp::Font &title_font,
		      SDL2pp::Font &text_font, const HudCatalog &hud,
		      const ItemCatalog &items, const EnemyCatalog &enemies);

	void update(const WorldState &state, const SDL2pp::Point &screen_size);

	// Id of the set whose claim button is at a point of the screen, if any.
	std::optional<std::string> claim_at(int x, int y) const;
	void draw();

	~CommunityView() = default;
};

#endif // __COMMUNITY_VIEW_H__
