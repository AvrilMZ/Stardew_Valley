#ifndef __PLAYER_MANAGER_H__
#define __PLAYER_MANAGER_H__

#include <cstdint>
#include <unordered_map>
#include <vector>

#include "entities/player.h"

class PlayerManager {
    private:
	std::unordered_map<uint16_t, Player> players;
	uint16_t local_id = 0;

	PlayerManager(const PlayerManager &) = delete;
	PlayerManager &operator=(const PlayerManager &) = delete;

    public:
	PlayerManager() = default;

	bool has_local() const;
	void set_local(uint16_t id);
	uint16_t get_local_id() const;

	void update(uint16_t id, int x, int y, Direction dir, bool moving);
	void remove(uint16_t id);
	void remove_missing(const std::vector<uint16_t> &present);

	const std::unordered_map<uint16_t, Player> &get_all() const;
	const Player &get_local() const;

	~PlayerManager() = default;
};

#endif //__PLAYER_MANAGER_H__
