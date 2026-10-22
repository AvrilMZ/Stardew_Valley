#ifndef CLIENT_REQUEST_H
#define CLIENT_REQUEST_H

#include <cstdint>
#include <memory>

#include "common/protocol/client/message/message.h"

namespace application
{

struct ClientRequest {
	uint16_t player_id;
	std::shared_ptr<Protocol::Client::Message::IMessage> msg;
};

}

#endif // CLIENT_REQUEST_H
