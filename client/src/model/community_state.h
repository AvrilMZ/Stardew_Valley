#ifndef __COMMUNITY_STATE_H__
#define __COMMUNITY_STATE_H__

#include <vector>

#include "common/protocol/server/message/dto/community_set_dto.h"

// Sets of the community center and how close they are to be completed.
class CommunityState {
    private:
	using CommunitySet = Protocol::Server::Message::DTO::CommunitySet;

	std::vector<CommunitySet> sets;

	CommunityState(const CommunityState &) = delete;
	CommunityState &operator=(const CommunityState &) = delete;

    public:
	CommunityState();

	const std::vector<CommunitySet> &get_sets() const;
	void update_sets(const std::vector<CommunitySet> &new_sets);

	~CommunityState() = default;
};

#endif // __COMMUNITY_STATE_H__
