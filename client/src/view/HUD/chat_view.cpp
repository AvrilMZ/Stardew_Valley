#include "chat_view.h"

#include <sstream>
#include <string>

#include "client/src/asset_paths.h"
#include "client/src/view/view_constants.h"

using Layout::SCREEN_MARGIN_PX;
using Layout::Chat::EMPTY_INPUT;
using Layout::Chat::LINE_HEIGHT_PX;
using Layout::Chat::MESSAGE_VISIBLE;
using Layout::Chat::PADDING_PX;
using Layout::Chat::WIDTH_PX;

ChatView::ChatView(Canvas &canvas, const HudCatalog &hud, int screen_h)
	: canvas(canvas)
	, hud(hud)
	, screen_height(screen_h)
	, font(AssetPaths::getAssetsPath(HudStyle::CHAT_FONT),
	       HudStyle::CHAT_FONT_PX)
	, input_label(canvas, font, HudStyle::CHAT_TEXT)
{
	for (std::size_t i = 0; i < ChatLimits::MAX_MESSAGES; ++i)
		lines.push_back(std::make_unique<TextLabel>(
			canvas, font, HudStyle::CHAT_TEXT));
}

void ChatView::set_screen_size(int, int screen_h)
{
	screen_height = screen_h;
}

SDL2pp::Rect ChatView::input_rect() const
{
	int h = LINE_HEIGHT_PX + 2 * PADDING_PX;
	return SDL2pp::Rect(SCREEN_MARGIN_PX,
			    screen_height - h - SCREEN_MARGIN_PX, WIDTH_PX, h);
}

SDL2pp::Rect ChatView::history_rect(std::size_t count) const
{
	int h = static_cast<int>(count) * LINE_HEIGHT_PX + 2 * PADDING_PX;
	return SDL2pp::Rect(SCREEN_MARGIN_PX, input_rect().y - h, WIDTH_PX, h);
}

std::string ChatView::format(const ChatMessage &message) const
{
	if (message.sender.empty()) {
		return message.text;
	}
	return message.sender + ": " + message.text;
}

bool ChatView::fits(const std::string &text) const
{
	return font.GetSizeText(text).x <= WIDTH_PX - 2 * PADDING_PX;
}

std::vector<std::string> ChatView::split_by_width(const std::string &row) const
{
	std::vector<std::string> row_parts;
	std::stringstream ss(row);
	std::string word;
	std::string current_row;

	while (ss >> word) {
		std::string new_row = current_row + word + " ";
		if (current_row.empty() || fits(new_row)) {
			current_row = new_row;
			continue;
		}
		row_parts.push_back(current_row);
		current_row = word + " ";
	}
	row_parts.push_back(current_row);
	return row_parts;
}

std::vector<std::string> ChatView::split_message(const std::string &text) const
{
	std::stringstream ss(text);
	std::string row;
	std::vector<std::string> rows;

	while (std::getline(ss, row)) {
		std::vector<std::string> row_parts = split_by_width(row);
		rows.insert(rows.end(), row_parts.begin(), row_parts.end());
	}

	return rows;
}

// Rows of every message, wrapped to the width of the chat.
std::vector<std::string>
ChatView::last_rows(const std::deque<ChatMessage> &messages) const
{
	std::vector<std::string> rows;
	for (const ChatMessage &message : messages) {
		std::vector<std::string> split = split_message(format(message));
		rows.insert(rows.end(), split.begin(), split.end());
	}

	if (rows.size() > lines.size()) {
		auto excess =
			static_cast<std::ptrdiff_t>(rows.size() - lines.size());
		rows.erase(rows.begin(), rows.begin() + excess);
	}
	return rows;
}

int ChatView::row_y(const SDL2pp::Rect &box, std::size_t index) const
{
	return box.y + PADDING_PX + static_cast<int>(index) * LINE_HEIGHT_PX;
}

void ChatView::draw_rows(const std::vector<std::string> &rows,
			 const SDL2pp::Rect &box)
{
	for (std::size_t i = 0; i < rows.size(); ++i) {
		TextLabel &line = *lines[i];
		line.set_text(rows[i]);
		line.draw(box.x + PADDING_PX, row_y(box, i));
	}
}

void ChatView::draw_history(const std::deque<ChatMessage> &messages)
{
	std::vector<std::string> rows = last_rows(messages);
	SDL2pp::Rect box = history_rect(rows.size());
	hud.chat_history_box().draw(canvas, box);
	draw_rows(rows, box);
}

void ChatView::draw_input(const std::string &text)
{
	SDL2pp::Rect box = input_rect();
	hud.chat_input_box().draw(canvas, box);

	input_label.set_text(text.empty() ? EMPTY_INPUT : text);
	input_label.draw(box.x + PADDING_PX, box.y + PADDING_PX);
}

void ChatView::draw(const ChatState &chat)
{
	if (chat.is_open()) {
		if (!chat.messages().empty()) {
			draw_history(chat.messages());
		}
		draw_input(chat.current());
		return;
	}

	std::deque<ChatMessage> recent = chat.recent_messages(MESSAGE_VISIBLE);
	if (!recent.empty()) {
		draw_history(recent);
	}
}
