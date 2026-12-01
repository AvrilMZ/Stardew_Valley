#ifndef __BLOOD_VIEW_H__
#define __BLOOD_VIEW_H__

#include <cstdint>
#include <map>
#include <set>
#include <vector>

#include "client/src/model/map_state.h"
#include "client/src/view/animation/animation.h"
#include "client/src/view/catalogs/enemy_catalog.h"
#include "client/src/view/render/drawable.h"

// Draws the blood that makes dead vampires revive, under the wounded player:
// it falls, stays as a puddle while they revive and dries when they do.
class BloodView {
    private:
	using EnemyState = Protocol::Server::Message::DTO::EnemyState;

	enum class Phase { FALLING, PUDDLE, DRYING };

	// Frames of a phase and whether they repeat.
	struct PhaseLook {
		std::vector<int> frames;
		bool loops;
	};

	// The blood of one vampire and how far its animation went.
	struct Spill {
		// Where it fell: the tile of the wounded player, not the vampire.
		math::Coordinate tile;
		Phase phase;
		Animation animation;
	};

	const EnemyCatalog &catalog;
	const std::map<Phase, PhaseLook> PHASES;
	// By the id of the vampire it belongs to.
	std::map<uint32_t, Spill> spills;

	Animation animation_of(Phase phase) const;
	void start_phase(Spill &spill, Phase phase) const;
	// Only vampires leave blood when they revive; skeletons revive alone.
	bool bleeds(const EnemyState &enemy) const;
	// Ids of the enemies of the map that are waiting to revive.
	std::set<uint32_t> reviving_ids(const MapState &map) const;
	// Blood falls under the vampires that just started to revive.
	void start_new(const MapState &map);
	// The blood of the vampires that already revived starts drying.
	void dry_revived(const std::set<uint32_t> &reviving);
	// Moves every animation forward: the fall ends in the puddle, and
	// the blood that finished drying is removed.
	void advance(uint64_t it);
	Drawable spill_drawable(const Spill &spill) const;

	BloodView(const BloodView &) = delete;
	BloodView &operator=(const BloodView &) = delete;

    public:
	explicit BloodView(const EnemyCatalog &catalog);

	void update(const MapState &map, uint64_t it);
	void collect(std::vector<Drawable> &out) const;

	~BloodView() = default;
};

#endif // __BLOOD_VIEW_H__
