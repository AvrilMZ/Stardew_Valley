#ifndef __PLAYERS_STATE_H__
#define __PLAYERS_STATE_H__

#include <cstdint>
#include <unordered_map>
#include <vector>

#include "entities/player.h"

// Players in the match. Identifies the local player.
class PlayersState {
    private:
	std::unordered_map<uint16_t, Player> players;
	uint16_t local_id = 0;

	PlayersState(const PlayersState &) = delete;
	PlayersState &operator=(const PlayersState &) = delete;

    public:
	PlayersState() = default;

	void set_local(uint16_t id);
	bool has_local() const;

	void update(uint16_t id, int x, int y, Direction dir, bool moving);
	void remove_missing(const std::vector<uint16_t> &present);

	const std::unordered_map<uint16_t, Player> &get_all() const;
	const Player &get_local() const;

	~PlayersState() = default;
};

#endif // __PLAYERS_STATE_H__
