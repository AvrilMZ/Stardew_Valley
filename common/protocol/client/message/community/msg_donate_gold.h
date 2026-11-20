#ifndef COMMON_COMMUNITY_DONATE_GOLD_MSG_H
#define COMMON_COMMUNITY_DONATE_GOLD_MSG_H

#include <cstdint>
#include <memory>
#include <vector>

#include "common/protocol/client/message/message.h"

namespace Protocol::Client::Message
{

/**
 * @brief El jugador dona oro al centro comunitario.
 *
 * No indica el set: el servidor busca el requisito de donación de oro.
 */
class DonateGold : public MessageBase {
    private:
	const uint32_t amount;

    public:
	explicit DonateGold(uint32_t amount);

	std::vector<uint8_t> serialize() const override;

	static std::unique_ptr<DonateGold> deserialize(Socket &skt);

	uint32_t get_amount() const;
};

} // namespace Protocol::Client::Message

#endif // COMMON_COMMUNITY_DONATE_GOLD_MSG_H
