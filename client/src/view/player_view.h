#ifndef __PLAYER_VIEW_H__
#define __PLAYER_VIEW_H__

#include <cstdint>
#include <map>
#include <vector>

#include <SDL2pp/SDL2pp.hh>

#include "animation/animation.h"
#include "render/drawable.h"
#include "SDL/sprite.h"
#include "SDL/sprite_factory.h"
#include "client/src/model/player_manager.h"

// Turns the players of the model into things to draw: picks the frame of the
// farmer sheet for each one (walking animation and direction) and places it
// on the player's feet.
class PlayerView {
    private:
	Sprite farmer; // farmer sheet; each frame only changes its src
	std::map<uint16_t, Animation> walks; // walking animation of each player

	int current_column(uint16_t id) const;
	SDL2pp::Rect frame_src(int column, Direction dir) const;

	PlayerView(const PlayerView &) = delete;
	PlayerView &operator=(const PlayerView &) = delete;

    public:
	explicit PlayerView(SpriteFactory &sprites);

	// Advances the walking animations. Called once per frame.
	void update(const PlayerManager &players, uint64_t it);

	// Adds two drawables per player: body and, on top of it, arms.
	void collect(const PlayerManager &players,
		     std::vector<Drawable> &items) const;

	~PlayerView() = default;
};

#endif // __PLAYER_VIEW_H__
