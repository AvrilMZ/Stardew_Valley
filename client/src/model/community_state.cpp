#include "community_state.h"

CommunityState::CommunityState()
	: sets()
{
}

const std::vector<CommunityState::CommunitySet> &
CommunityState::get_sets() const
{
	return sets;
}

void CommunityState::update_sets(const std::vector<CommunitySet> &new_sets)
{
	sets = new_sets;
}
