#include "blood_view.h"

#include <algorithm>
#include <iterator>

#include "client/src/view/sprite_layout.h"
#include "client/src/view/view_constants.h"
#include "common/config.h"

namespace Enemies = SpriteSizes::Enemies;

BloodView::BloodView(const EnemyCatalog &catalog)
	: catalog(catalog)
	, PHASES({
		  { Phase::FALLING, { Enemies::BLOOD_FALL, false } },
		  { Phase::PUDDLE, { Enemies::BLOOD_PUDDLE, true } },
		  { Phase::DRYING, { Enemies::BLOOD_DRY, false } },
	  })
{
}

Animation BloodView::animation_of(Phase phase) const
{
	const PhaseLook &look = PHASES.at(phase);
	return Animation(look.frames, Enemies::BLOOD_STEP_MS, FPS, look.loops);
}

void BloodView::start_phase(Spill &spill, Phase phase) const
{
	spill.phase = phase;
	spill.animation = animation_of(phase);
}

bool BloodView::bleeds(const EnemyState &enemy) const
{
	return enemy.reviving && Enemies::BLEEDING.count(enemy.kind) > 0;
}

std::set<uint32_t> BloodView::reviving_ids(const MapState &map) const
{
	std::set<uint32_t> ids;
	for (const EnemyState &enemy : map.get_enemies()) {
		if (bleeds(enemy)) {
			ids.insert(enemy.id);
		}
	}
	return ids;
}

void BloodView::start_new(const MapState &map)
{
	for (const EnemyState &enemy : map.get_enemies()) {
		if (!bleeds(enemy) || spills.count(enemy.id) > 0) {
			continue;
		}
		spills.emplace(enemy.id,
			       Spill{ enemy.blood_tile, Phase::FALLING,
				      animation_of(Phase::FALLING) });
	}
}

void BloodView::dry_revived(const std::set<uint32_t> &reviving)
{
	for (auto &[id, spill] : spills) {
		if (reviving.count(id) == 0 && spill.phase != Phase::DRYING) {
			start_phase(spill, Phase::DRYING);
		}
	}
}

void BloodView::advance(uint64_t it)
{
	for (auto &[id, spill] : spills) {
		spill.animation.update(it);
		if (spill.phase == Phase::FALLING &&
		    spill.animation.finished()) {
			start_phase(spill, Phase::PUDDLE);
		}
	}
	std::erase_if(spills, [](const auto &entry) {
		const Spill &spill = entry.second;
		return spill.phase == Phase::DRYING &&
		       spill.animation.finished();
	});
}

Drawable BloodView::spill_drawable(const Spill &spill) const
{
	Sprite sprite = catalog.blood(spill.animation.current_frame());
	// The tile is in tiles, not in units like the enemies: its feet are
	// the middle of its bottom edge.
	int feet_x = Tiles::tile_to_px(spill.tile.x) + Tiles::PX_PER_TILE / 2;
	int feet_y = Tiles::tile_to_px(spill.tile.y) + Tiles::PX_PER_TILE;
	return Drawable(sprite, Tiles::place_on_feet(sprite, feet_x, feet_y));
}

void BloodView::update(const MapState &map, uint64_t it)
{
	start_new(map);
	dry_revived(reviving_ids(map));
	advance(it);
}

void BloodView::collect(std::vector<Drawable> &out) const
{
	std::transform(spills.begin(), spills.end(), std::back_inserter(out),
		       [this](const auto &entry) {
			       return spill_drawable(entry.second);
		       });
}
