#ifndef COMMON_COMMUNITY_CLAIM_SET_MSG_H
#define COMMON_COMMUNITY_CLAIM_SET_MSG_H

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "common/protocol/client/message/message.h"

namespace Protocol::Client::Message
{

/**
 * @brief El jugador reclama la recompensa de un set completo
 * del centro comunitario.
 */
class ClaimSet : public MessageBase {
    private:
	const std::string set_id;

    public:
	explicit ClaimSet(const std::string &set_id);

	std::vector<uint8_t> serialize() const override;

	static std::unique_ptr<ClaimSet> deserialize(Socket &skt);

	const std::string &get_set_id() const;
};

} // namespace Protocol::Client::Message

#endif // COMMON_COMMUNITY_CLAIM_SET_MSG_H
