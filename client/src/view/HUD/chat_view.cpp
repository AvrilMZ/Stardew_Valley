#include "chat_view.h"

#include "client/src/asset_paths.h"
#include "client/src/view/view_constants.h"

using Layout::SCREEN_MARGIN_PX;
using Layout::Chat::EMPTY_INPUT;
using Layout::Chat::LINE_HEIGHT_PX;
using Layout::Chat::PADDING_PX;
using Layout::Chat::WIDTH_PX;

ChatView::ChatView(SDL2pp::Renderer &renderer, const HudCatalog &hud,
		   int screen_h)
	: renderer(renderer)
	, hud(hud)
	, screen_height(screen_h)
	, font(AssetPaths::getAssetsPath(HudStyle::CHAT_FONT),
	       HudStyle::CHAT_FONT_PX)
	, input_label(renderer, font, HudStyle::CHAT_TEXT)
{
	for (std::size_t i = 0; i < ChatLimits::MAX_MESSAGES; ++i)
		lines.push_back(std::make_unique<TextLabel>(
			renderer, font, HudStyle::CHAT_TEXT));
}

SDL2pp::Rect ChatView::input_rect() const
{
	int h = LINE_HEIGHT_PX + 2 * PADDING_PX;
	return SDL2pp::Rect(SCREEN_MARGIN_PX,
			    screen_height - h - SCREEN_MARGIN_PX, WIDTH_PX, h);
}

std::string ChatView::format(const ChatMessage &message) const
{
	if (message.sender.empty()) {
		return message.text;
	}
	return message.sender + ": " + message.text;
}

void ChatView::set_screen_size(int, int screen_h)
{
	screen_height = screen_h;
}

SDL2pp::Rect ChatView::history_rect(std::size_t count) const
{
	int h = static_cast<int>(count) * LINE_HEIGHT_PX + 2 * PADDING_PX;
	return SDL2pp::Rect(SCREEN_MARGIN_PX, input_rect().y - h, WIDTH_PX, h);
}

void ChatView::draw_history(const std::deque<ChatMessage> &messages)
{
	SDL2pp::Rect box = history_rect(messages.size());
	hud.chat_history_box().draw(renderer, box);

	for (std::size_t i = 0; i < messages.size(); ++i) {
		TextLabel &line = *lines[i];
		line.set_text(format(messages[i]));
		line.draw(box.x + PADDING_PX,
			  box.y + PADDING_PX +
				  static_cast<int>(i) * LINE_HEIGHT_PX);
	}
}

void ChatView::draw_input(const std::string &text)
{
	SDL2pp::Rect box = input_rect();
	hud.chat_input_box().draw(renderer, box);

	input_label.set_text(text.empty() ? EMPTY_INPUT : text);
	input_label.draw(box.x + PADDING_PX, box.y + PADDING_PX);
}

void ChatView::draw(const ChatState &chat)
{
	if (!chat.messages().empty()) {
		draw_history(chat.messages());
	}
	if (chat.is_open()) {
		draw_input(chat.current());
	}
}
