#ifndef __PLAYER_VIEW_H__
#define __PLAYER_VIEW_H__

#include <cstdint>
#include <map>
#include <optional>
#include <vector>

#include "farmer_drawer.h"
#include "player_body.h"
#include "client/src/model/players_state.h"
#include "client/src/view/animation/player_anim.h"
#include "client/src/view/catalogs/farmer_catalog.h"
#include "client/src/view/render/drawable.h"
#include "common/customization/appearance.h"

// Every player in the world: keeps the animation of each one and hands them
// to the FarmerDrawer.
class PlayerView {
    private:
	// Empty until the server sends the player's character.
	using Look = std::optional<Customization::Appearance>;

	const FarmerCatalog &catalog;
	FarmerDrawer drawer;
	std::map<uint16_t, PlayerAnim> anims;

	void delete_missing(const PlayersState &players);
	PlayerAnim &anim_of(uint16_t id, const Player &player);
	Look look_of(const PlayersState &players, uint16_t id) const;

	PlayerView(const PlayerView &) = delete;
	PlayerView &operator=(const PlayerView &) = delete;

    public:
	explicit PlayerView(const FarmerCatalog &catalog);

	void update(const PlayersState &players, uint64_t it);
	void collect(const PlayersState &players,
		     std::vector<Drawable> &items) const;

	// The body of every player but the local one, to know which one the
	// mouse is over.
	void collect_others(const PlayersState &players,
			    std::vector<PlayerBody> &bodies) const;

	~PlayerView() = default;
};

#endif // __PLAYER_VIEW_H__
