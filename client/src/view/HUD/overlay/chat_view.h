#ifndef __CHAT_VIEW_H__
#define __CHAT_VIEW_H__

#include <cstddef>
#include <deque>
#include <memory>
#include <string>
#include <vector>

#include <SDL2pp/SDL2pp.hh>

#include "client/src/model/world_state.h"
#include "client/src/model/chat_state.h"
#include "client/src/view/SDL/canvas.h"
#include "client/src/view/catalogs/hud_catalog.h"
#include "client/src/view/HUD/widgets/text_label.h"

// Draws the last chat messages and, while the chat is open, the line being
// written. Anchored to the bottom-left corner of the screen.
class ChatView {
    private:
	Canvas &canvas;
	const HudCatalog &hud;
	int screen_height;

	SDL2pp::Font &font;
	std::vector<std::unique_ptr<TextLabel> > lines;
	TextLabel input_label;
	std::size_t shown_rows = 0;
	bool open = false;

	SDL2pp::Rect input_rect() const;
	SDL2pp::Rect history_rect(std::size_t count) const;

	std::string format(const ChatMessage &message) const;
	bool fits(const std::string &text) const;

	std::vector<std::string> split_by_width(const std::string &row) const;
	std::vector<std::string> split_message(const std::string &text) const;
	std::vector<std::string>
	last_rows(const std::deque<ChatMessage> &messages) const;
	int row_y(const SDL2pp::Rect &box, std::size_t index) const;

	void update_rows(const std::deque<ChatMessage> &messages);
	void update_input(const std::string &text);

	void draw_rows(const SDL2pp::Rect &box);
	void draw_history();
	void draw_input();

	ChatView(const ChatView &) = delete;
	ChatView &operator=(const ChatView &) = delete;

    public:
	ChatView(Canvas &canvas, SDL2pp::Font &font, const HudCatalog &hud);

	void update(const WorldState &state, const SDL2pp::Point &screen);
	void draw();

	~ChatView() = default;
};

#endif // __CHAT_VIEW_H__
