#ifndef __COMMUNITY_VIEW_H__
#define __COMMUNITY_VIEW_H__

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

#include <SDL2pp/SDL2pp.hh>

#include "text_label.h"
#include "client/src/model/world_state.h"
#include "client/src/view/SDL/canvas.h"
#include "client/src/view/catalogs/hud_catalog.h"
#include "client/src/view/catalogs/item_catalog.h"
#include "common/protocol/server/message/dto/community_set_dto.h"

// Panel in the middle of the screen with the sets of the community center.
class CommunityView {
    private:
	using CommunitySet = Protocol::Server::Message::DTO::CommunitySet;
	using Requirement =
		Protocol::Server::Message::DTO::CommunityRequirement;

	Canvas &canvas;
	const HudCatalog &hud;
	const ItemCatalog &items;
	SDL2pp::Font &text_font;
	TextLabel title;
	// Shown instead of the sets while the server didn't send them.
	TextLabel no_data;
	std::vector<CommunitySet> sets;
	// One label for each set and one for each item asked.
	std::vector<std::unique_ptr<TextLabel> > names;
	std::vector<std::unique_ptr<TextLabel> > states;
	std::vector<std::unique_ptr<TextLabel> > progress;
	// Index in progress of the first item of each set.
	std::vector<std::size_t> first_progress;
	bool shown;
	SDL2pp::Point screen;

	const std::string &state_text(const CommunitySet &set) const;
	bool is_item(const Requirement &requirement) const;
	std::string progress_text(const Requirement &requirement) const;
	void add_labels(std::vector<std::unique_ptr<TextLabel> > &labels,
			std::size_t count);
	void update_progress();
	void update_sets(const std::vector<CommunitySet> &new_sets);

	std::size_t item_count(std::size_t set) const;
	int row_height() const;
	int set_height(std::size_t set) const;
	int items_width(std::size_t set) const;
	int sets_width() const;
	int content_width() const;
	int content_height() const;
	SDL2pp::Rect panel_rect() const;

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
	// Returns the y of the next set.
	int draw_set(std::size_t set, const SDL2pp::Rect &panel, int y);

	CommunityView(const CommunityView &) = delete;
	CommunityView &operator=(const CommunityView &) = delete;

    public:
	CommunityView(Canvas &canvas, SDL2pp::Font &title_font,
		      SDL2pp::Font &text_font, const HudCatalog &hud,
		      const ItemCatalog &items);

	void update(const WorldState &state, const SDL2pp::Point &screen_size);
	void draw();

	~CommunityView() = default;
};

#endif // __COMMUNITY_VIEW_H__
