#include "day_handlers.h"

#include "common/protocol/client/message/msg_day_ok.h"

using application::ClientRequest;
using application::day::DayService;

namespace infrastructure::game
{
void DayHandlers::handle_day_ok(DayService &day_service,
				const ClientRequest &request)
{
	if (dynamic_cast<const Protocol::Client::Message::DayOK *>(
		    request.msg.get()) == nullptr) {
		return;
	}

	(void)day_service.sleep(request.player_id);
}

void DayHandlers::register_handlers(CommandHandler &handler,
				    DayService &day_service)
{
	handler.register_handler(Protocol::Client::Message::Opcode::DAY_OK,
				 [&day_service](const ClientRequest &request) {
					 handle_day_ok(day_service, request);
				 });
}
} // namespace infrastructure::game
