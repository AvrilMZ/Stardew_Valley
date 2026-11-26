#include "community_state.h"

CommunityState::CommunityState()
	: sets()
	, opened(false)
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

bool CommunityState::is_open() const
{
	return opened;
}

void CommunityState::open()
{
	opened = true;
}

void CommunityState::close()
{
	opened = false;
}
