//
// Created by avril on 22/10/26.
//

#include "command_handler.h"

#include <utility>

namespace infrastructure::game
{
void CommandHandler::register_handler(
	const Protocol::Client::Message::Opcode opcode, Handler handler)
{
	handlers_[opcode] = std::move(handler);
}

void CommandHandler::handle(const application::ClientRequest &request)
{
	if (!request.msg) {
		return;
	}

	const std::unordered_map<Protocol::Client::Message::Opcode,
				 Handler>::iterator it =
		handlers_.find(request.msg->get_opcode());
	if (it != handlers_.end()) {
		it->second(request);
	}
}
} // namespace infrastructure::game
