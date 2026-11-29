#ifndef CLIENT_REQUEST_H
#define CLIENT_REQUEST_H

#include <cstdint>
#include <memory>
#include <optional>
#include <string>

#include "common/customization/character.h"
#include "common/protocol/client/message/message.h"
#include "server/core/types.h"

namespace application
{

struct ClientRequest {
	enum class Type : std::uint8_t {
		Message,
		Connected,
		Disconnected,
	};

	Type type{ Type::Message };
	core::PlayerId player_id{ 0 };
	std::optional<Customization::Character> character{};
	std::shared_ptr<Protocol::Client::Message::MessageBase> msg{};
	std::string username{};
};

}

#endif // CLIENT_REQUEST_H
