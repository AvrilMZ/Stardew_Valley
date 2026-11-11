#ifndef __PLAYER_VIEW_H__
#define __PLAYER_VIEW_H__

#include <cstdint>
#include <map>
#include <vector>

#include "client/src/view/animation/animation.h"
#include "client/src/view/render/drawable.h"
#include "client/src/view/catalogs/farmer_catalog.h"
#include "client/src/model/players_state.h"

// Draws the players in the world.
class PlayerView {
    private:
	const FarmerCatalog &catalog;
	std::map<uint16_t, Animation> walks;

	void delete_missing(const PlayersState &players);
	Animation &walk_of(uint16_t id);

	void add_player(const Player &player, int column,
			std::vector<Drawable> &items) const;

	PlayerView(const PlayerView &) = delete;
	PlayerView &operator=(const PlayerView &) = delete;

    public:
	explicit PlayerView(const FarmerCatalog &catalog);

	void update(const PlayersState &players, uint64_t it);
	void collect(const PlayersState &players,
		     std::vector<Drawable> &items) const;

	~PlayerView() = default;
};

#endif // __PLAYER_VIEW_H__
