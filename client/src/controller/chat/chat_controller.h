#ifndef __CHAT_CONTROLLER_H__
#define __CHAT_CONTROLLER_H__

#include <functional>
#include <map>
#include <memory>
#include <string>

#include <SDL2/SDL.h>

#include "common/queue.h"
#include "client/src/controller/chat/parser.h"
#include "client/src/model/chat_state.h"
#include "client/src/net/client_protocol.h"

// Turns the keyboard into chat input: opens the chat, edits the line being
// written and sends it parsed as a protocol message.
class ChatController {
    private:
	using ClientMsg = ClientProtocol::ClientMsg;
	using EventHandler = std::function<void(const SDL_Event &)>;
	using KeyAction = std::function<void()>;

	Queue<std::shared_ptr<ClientMsg> > &command_queue;
	ChatState &chat;
	Parser parser;
	const std::map<Uint32, EventHandler> EVENT_HANDLERS;
	const std::map<SDL_Scancode, KeyAction> KEY_ACTIONS;

	bool handle_closed(const SDL_Event &event);
	void handle_text(const SDL_Event &event);
	void handle_key(const SDL_Event &event);

	void open();
	void close();
	void send();
	void erase_last();

	ChatController(const ChatController &) = delete;
	ChatController &operator=(const ChatController &) = delete;

    public:
	ChatController(Queue<std::shared_ptr<ClientMsg> > &command_queue,
		       ChatState &chat);

	bool handle_event(const SDL_Event &event);
	bool is_open() const;

	~ChatController() = default;
};

#endif // __CHAT_CONTROLLER_H__
