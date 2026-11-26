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
#include "common/protocol/server/message/dto/community_set_dto.h"

// Panel in the middle of the screen with the sets of the community center:
// one row for each set, with its name and its state. Uses screen coordinates.
class CommunityView {
    private:
	using CommunitySet = Protocol::Server::Message::DTO::CommunitySet;

	Canvas &canvas;
	const HudCatalog &hud;
	SDL2pp::Font &text_font;
	TextLabel title;
	// Shown instead of the sets while the server didn't send them.
	TextLabel no_data;
	// One label for each set. They are kept when there are fewer sets.
	std::vector<std::unique_ptr<TextLabel> > names;
	std::vector<std::unique_ptr<TextLabel> > states;
	std::size_t rows;
	bool shown;
	SDL2pp::Point screen;

	const std::string &state_text(const CommunitySet &set) const;
	void add_labels(std::size_t count);
	void update_rows(const std::vector<CommunitySet> &sets);

	int row_height() const;
	int rows_width() const;
	int content_width() const;
	int content_height() const;
	SDL2pp::Rect panel_rect() const;

	// Name on the left, state on the right. Returns the y of the next row.
	int draw_row(std::size_t index, const SDL2pp::Rect &panel, int y);

	CommunityView(const CommunityView &) = delete;
	CommunityView &operator=(const CommunityView &) = delete;

    public:
	CommunityView(Canvas &canvas, SDL2pp::Font &title_font,
		      SDL2pp::Font &text_font, const HudCatalog &hud);

	void update(const WorldState &state, const SDL2pp::Point &screen_size);
	void draw();

	~CommunityView() = default;
};

#endif // __COMMUNITY_VIEW_H__
