#ifndef __PLAYERS_STATE_H__
#define __PLAYERS_STATE_H__

#include <cstdint>
#include <unordered_map>
#include <vector>

#include "entities/player.h"
#include "common/customization/character.h"
#include "common/protocol/server/message/dto/player_character_dto.h"

// Players in the match. Identifies the local player.
class PlayersState {
    private:
	using PlayerCharacter = Protocol::Server::Message::DTO::PlayerCharacter;

	std::unordered_map<uint16_t, Customization::Character> characters;
	std::unordered_map<uint16_t, Player> players;
	uint16_t local_id;

	PlayersState(const PlayersState &) = delete;
	PlayersState &operator=(const PlayersState &) = delete;

    public:
	PlayersState();

	void set_local(uint16_t id);
	bool has_local() const;
	bool is_local(uint16_t id) const;

	// True once the server sent the character of player `id`.
	bool has_character(uint16_t id) const;
	const Customization::Character &character_of(uint16_t id) const;
	bool has_local_character() const;
	const Customization::Character &local_character() const;
	void

	update_characters(const std::vector<PlayerCharacter> &new_characters);
	void update(uint16_t id, int x, int y, common::Direction dir,
		    bool moving);
	void remove_missing(const std::vector<uint16_t> &present);

	void start_tool_use(uint16_t id, ToolAction action);
	void start_local_tool_use(ToolAction action);
	void local_took_hit();

	const std::unordered_map<uint16_t, Player> &get_all() const;
	const Player &get_local() const;

	~PlayersState() = default;
};

#endif // __PLAYERS_STATE_H__
