#ifndef __ENEMY_VIEW_H__
#define __ENEMY_VIEW_H__

#include <cstdint>
#include <functional>
#include <vector>

#include "client/src/model/map_state.h"
#include "client/src/view/catalogs/enemy_catalog.h"
#include "client/src/view/render/drawable.h"

// Draws the enemies of the current map.
class EnemyView {
    private:
	using EnemyState = Protocol::Server::Message::DTO::EnemyState;

	// A pose and when the enemy is in it.
	struct PoseCondition {
		EnemyPose pose;
		std::function<bool(const EnemyState &)> applies;
	};

	const EnemyCatalog &catalog;
	uint64_t ticks;
	// By priority: the first that applies and has a strip is drawn.
	// IDLE if none does.
	const std::vector<PoseCondition> POSE_CONDITIONS;

	EnemyPose pose_of(const EnemyState &enemy) const;
	// Frame of the strip of the pose, cycling every Enemies::STEP_MS.
	int frame_of(const EnemyState &enemy, EnemyPose pose) const;
	Drawable enemy_drawable(const EnemyState &enemy) const;

	EnemyView(const EnemyView &) = delete;
	EnemyView &operator=(const EnemyView &) = delete;

    public:
	explicit EnemyView(const EnemyCatalog &catalog);

	void update(uint64_t it);

	void collect(const MapState &map, std::vector<Drawable> &out) const;

	~EnemyView() = default;
};

#endif // __ENEMY_VIEW_H__
