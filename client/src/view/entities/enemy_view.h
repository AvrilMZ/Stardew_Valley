#ifndef __ENEMY_VIEW_H__
#define __ENEMY_VIEW_H__

#include <vector>

#include "client/src/model/map_state.h"
#include "client/src/view/catalogs/enemy_catalog.h"
#include "client/src/view/render/drawable.h"

// Draws the enemies of the current map.
class EnemyView {
    private:
	using EnemyState = Protocol::Server::Message::DTO::EnemyState;

	const EnemyCatalog &catalog;

	EnemyPose pose_of(const EnemyState &enemy) const;
	Drawable enemy_drawable(const EnemyState &enemy) const;

	EnemyView(const EnemyView &) = delete;
	EnemyView &operator=(const EnemyView &) = delete;

    public:
	explicit EnemyView(const EnemyCatalog &catalog);

	void collect(const MapState &map, std::vector<Drawable> &out) const;

	~EnemyView() = default;
};

#endif // __ENEMY_VIEW_H__
