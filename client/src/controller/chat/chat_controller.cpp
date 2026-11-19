#include "chat_controller.h"

#include <stdexcept>
#include <string>

namespace ChatText
{
inline const std::string SYSTEM_SENDER = "Sistema";
inline const std::string OWN_SENDER = "Vos";
} // namespace ChatText

ChatController::ChatController(
	Queue<std::shared_ptr<ClientMsg> > &command_queue, ChatState &chat)
	: command_queue(command_queue)
	, chat(chat)
	, EVENT_HANDLERS({
		  { SDL_TEXTINPUT,
		    [this](const SDL_Event &e) { handle_text(e); } },
		  { SDL_KEYDOWN,
		    [this](const SDL_Event &e) { handle_key(e); } },
	  })
	, KEY_ACTIONS({
		  { SDL_SCANCODE_RETURN, [this]() { send(); } },
		  { SDL_SCANCODE_KP_ENTER, [this]() { send(); } },
		  { SDL_SCANCODE_ESCAPE, [this]() { close(); } },
		  { SDL_SCANCODE_BACKSPACE, [this]() { erase_last(); } },
	  })
{
}

bool ChatController::handle_closed(const SDL_Event &event)
{
	if (event.type != SDL_KEYDOWN || event.key.repeat) {
		return false;
	}
	SDL_Scancode key = event.key.keysym.scancode;
	if (key == SDL_SCANCODE_T) {
		open();
		return true;
	}
	return false;
}

void ChatController::handle_text(const SDL_Event &event)
{
	chat.append(event.text.text);
}

void ChatController::handle_key(const SDL_Event &event)
{
	auto it = KEY_ACTIONS.find(event.key.keysym.scancode);
	if (it != KEY_ACTIONS.end()) {
		it->second();
	}
}

void ChatController::open()
{
	chat.open();
	SDL_StartTextInput();
}

void ChatController::close()
{
	chat.close();
	SDL_StopTextInput();
}

void ChatController::send()
{
	const std::string &line = chat.current();
	if (line != "") {
		try {
			chat.add_message(ChatText::OWN_SENDER, line);
			command_queue.push(parser.parse(line));
		} catch (const std::invalid_argument &e) {
			chat.add_message(ChatText::SYSTEM_SENDER, e.what());
		}
	}
	close();
}

void ChatController::erase_last()
{
	chat.erase_last();
}

bool ChatController::handle_event(const SDL_Event &event)
{
	if (!chat.is_open()) {
		return handle_closed(event);
	}
	auto it = EVENT_HANDLERS.find(event.type);
	if (it != EVENT_HANDLERS.end()) {
		it->second(event);
	}
	return true;
}

bool ChatController::is_open() const
{
	return chat.is_open();
}
