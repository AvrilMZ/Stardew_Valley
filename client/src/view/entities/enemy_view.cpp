#include "enemy_view.h"

#include "client/src/view/sprite_layout.h"

EnemyView::EnemyView(const EnemyCatalog &catalog)
	: catalog(catalog)
{
}

EnemyPose EnemyView::pose_of(const EnemyState &enemy) const
{
	if (enemy.hurt && catalog.has_pose(enemy.kind, EnemyPose::HURT)) {
		return EnemyPose::HURT;
	}
	return EnemyPose::IDLE;
}

Drawable EnemyView::enemy_drawable(const EnemyState &enemy) const
{
	Sprite sprite = catalog.frame(enemy.kind, pose_of(enemy), 0);
	int feet_x = Tiles::feet_x_px(enemy.coordinate.x);
	int feet_y = Tiles::feet_y_px(enemy.coordinate.y);
	SDL2pp::Rect dst = Tiles::place_on_feet(sprite, feet_x, feet_y);
	bool flip = enemy.direction == common::Direction::LEFT;
	return Drawable(sprite, dst, flip);
}

void EnemyView::collect(const MapState &map, std::vector<Drawable> &out) const
{
	for (const EnemyState &enemy : map.get_enemies()) {
		if (!enemy.alive) {
			continue;
		}
		if (!catalog.has_pose(enemy.kind, EnemyPose::IDLE)) {
			continue;
		}
		out.push_back(enemy_drawable(enemy));
	}
}
