//
// Created by avril on 22/10/26.
//

#ifndef STARDEW_VALLEY_COMMAND_HANDLER_H
#define STARDEW_VALLEY_COMMAND_HANDLER_H

#include <functional>
#include <unordered_map>

#include "common/protocol/client/opcode.h"
#include "server/application/client_request.h"

namespace infrastructure::game
{
/**
 * @brief Dispatches client requests to the handler registered for their opcode.
 *
 * It does not know about concrete commands. Each feature registers its own
 * handlers through register_handler().
 */
class CommandHandler {
    public:
	CommandHandler() = default;

	using Handler = std::function<void(const application::ClientRequest &)>;

	void register_handler(Protocol::Client::Message::Opcode opcode,
			      Handler handler);

	void handle(const application::ClientRequest &request);

	CommandHandler(const CommandHandler &) = delete;
	CommandHandler &operator=(const CommandHandler &) = delete;

    private:
	std::unordered_map<Protocol::Client::Message::Opcode, Handler> handlers_;
};
} // namespace infrastructure::game

#endif //STARDEW_VALLEY_COMMAND_HANDLER_H
