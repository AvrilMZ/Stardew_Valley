//
// Created by avril on 29/10/26.
//

#include "day_handlers.h"

#include "common/protocol/client/message/msg_day_ok.h"

namespace infrastructure::game
{
void DayHandlers::handle_day_ok(application::day::DayService &day_service,
				const application::ClientRequest &request)
{
	if (dynamic_cast<const Protocol::Client::Message::DayOK *>(
		    request.msg.get()) == nullptr) {
		return;
	}

	day_service.request_day_ok(request.player_id);
}

void DayHandlers::register_handlers(CommandHandler &handler,
				    application::day::DayService &day_service)
{
	handler.register_handler(
		Protocol::Client::Message::Opcode::DAY_OK,
		[&day_service](const application::ClientRequest &request) {
			handle_day_ok(day_service, request);
		});
}
} // namespace infrastructure::game
