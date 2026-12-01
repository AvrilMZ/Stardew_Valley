#ifndef __ENEMY_VIEW_H__
#define __ENEMY_VIEW_H__

#include <cstdint>
#include <functional>
#include <map>
#include <vector>

#include "client/src/model/map_state.h"
#include "client/src/view/catalogs/enemy_catalog.h"
#include "client/src/view/render/drawable.h"
#include "client/src/view/render/health_bar.h"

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
	// Ticks when each dead enemy was first seen dead, by its id.
	std::map<uint32_t, uint64_t> death_ticks;

	uint64_t elapsed_ms(uint64_t since) const;
	EnemyPose pose_of(const EnemyState &enemy) const;
	int frame_of(const EnemyState &enemy, EnemyPose pose) const;
	int death_frame(const EnemyState &enemy) const;

	bool corpse_visible(const EnemyState &enemy) const;
	void track_deaths(const MapState &map);
	Drawable enemy_drawable(const EnemyState &enemy) const;
	// Only alive enemies that were hurt and can die have one.
	bool has_health_bar(const EnemyState &enemy) const;
	// Centered over the top of its sprite.
	HealthBar health_bar_of(const EnemyState &enemy) const;

	EnemyView(const EnemyView &) = delete;
	EnemyView &operator=(const EnemyView &) = delete;

    public:
	explicit EnemyView(const EnemyCatalog &catalog);

	void update(const MapState &map, uint64_t it);

	void collect(const MapState &map, std::vector<Drawable> &out) const;
	void collect_bars(const MapState &map,
			  std::vector<HealthBar> &out) const;

	~EnemyView() = default;
};

#endif // __ENEMY_VIEW_H__
