#ifndef MSG_CHEAT_COMPLETE_BUNDLE_H
#define MSG_CHEAT_COMPLETE_BUNDLE_H

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "common/socket.h"
#include "common/protocol/client/message/message.h"

namespace Protocol::Client::Message::Cheats
{

/**
 * @brief Cheat para completar un bundle específico del centro comunitario.
 */
class CompleteBundle : public MessageBase {
    private:
	std::string bundle_id;

    public:
	explicit CompleteBundle(const std::string &bundle_id);

	std::vector<uint8_t> serialize() const override;

	static std::unique_ptr<CompleteBundle> deserialize(Socket &skt);

	const std::string &get_bundle_id() const;
};

} // namespace Protocol::Client::Message::Cheats

#endif // MSG_CHEAT_COMPLETE_BUNDLE_H
