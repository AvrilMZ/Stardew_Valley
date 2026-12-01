#include "world_sounds.h"

#include <algorithm>

#include "sound_constants.h"
#include "sound_manager.h"
#include "common/config.h"

// Snapshots arrive faster than the player can take two steps.
constexpr auto STEP_GAP = std::chrono::milliseconds(300);
// Animal calls are background noise: one at a time, well separated.
constexpr auto ANIMAL_GAP = std::chrono::seconds(12);

WorldSounds::WorldSounds(SoundManager &sounds, const WorldState &world_state)
	: sounds(sounds)
	, world_state(world_state)
	, STEP_SOUNDS{
		{ MapState::Terrain::GRASS,
		  { "grassy_step", SoundEvents::GRASSY_STEP } },
		{ MapState::Terrain::DIRT,
		  { "grassy_step", SoundEvents::GRASSY_STEP } },
		{ MapState::Terrain::SAND,
		  { "sandy_step", SoundEvents::SANDY_STEP } },
		{ MapState::Terrain::STONE,
		  { "stone_step", SoundEvents::STONE_STEP } },
		{ MapState::Terrain::WOOD,
		  { "woody_step", SoundEvents::WOODY_STEP } },
	}
	, ANIMAL_SOUNDS{
		{ "cow", { "cow", SoundEvents::COW } },
		{ "chicken", { "chicken", SoundEvents::CHICKEN } },
	}
	, last_step()
	, last_animal_call()
	, next_animal_is_cow(false)
{
}

void WorldSounds::play(const SoundEvent &event)
{
	sounds.play_next(event.first, event.second);
}

void WorldSounds::play_crop_sounds(const std::vector<TilledTile> &old_tilled)
{
	for (const TilledTile &tile : world_state.map().get_tilled_tiles()) {
		auto previous = std::find_if(old_tilled.begin(),
					     old_tilled.end(),
					     [&tile](const TilledTile &old) {
						     return old.coordinate ==
							    tile.coordinate;
					     });
		bool was_tilled = previous != old_tilled.end();
		bool had_crop = was_tilled && !previous->crop_id.empty();
		if (was_tilled && !had_crop && !tile.crop_id.empty()) {
			sounds.play_next("harvest", SoundEvents::HARVEST);
		}
	}
}

std::string WorldSounds::animal_species_to_play()
{
	const std::vector<AnimalState> &animals =
		world_state.map().get_animals();
	// Alternate animal sounds.
	const bool want_cow = next_animal_is_cow;
	next_animal_is_cow = !next_animal_is_cow;

	auto wanted = std::find_if(animals.begin(), animals.end(),
				   [want_cow](const AnimalState &animal) {
					   return (animal.species == "cow") ==
						  want_cow;
				   });
	if (wanted == animals.end()) {
		return animals.front().species;
	}
	return wanted->species;
}

void WorldSounds::play_animal_sounds()
{
	if (world_state.map().get_animals().empty()) {
		return;
	}

	// One call for the whole farm, spaced out to stay in the background.
	const auto now = std::chrono::steady_clock::now();
	if (now - last_animal_call < ANIMAL_GAP) {
		return;
	}
	last_animal_call = now;

	auto call = ANIMAL_SOUNDS.find(animal_species_to_play());
	if (call != ANIMAL_SOUNDS.end()) {
		play(call->second);
	}
}

std::optional<WorldSounds::EnemyState>
WorldSounds::previous_enemy(const std::vector<EnemyState> &old_enemies,
			    const EnemyState &enemy) const
{
	auto previous = std::find_if(old_enemies.begin(), old_enemies.end(),
				     [&enemy](const EnemyState &old) {
					     return old.id == enemy.id;
				     });
	if (previous == old_enemies.end()) {
		return std::nullopt;
	}
	return *previous;
}

void WorldSounds::play_enemy_death(const EnemyState &enemy)
{
	// Skeletons have their own death sound; the rest share one.
	if (enemy.kind == EnemyKind::Skeleton) {
		sounds.play_next("skeleton_die", SoundEvents::SKELETON_DIE);
	} else {
		sounds.play_next("monster_dead", SoundEvents::MONSTER_DEAD);
	}
}

void WorldSounds::play_enemy_sounds(const std::vector<EnemyState> &old_enemies)
{
	for (const EnemyState &enemy : world_state.map().get_enemies()) {
		const std::optional<EnemyState> before =
			previous_enemy(old_enemies, enemy);
		if (!before.has_value()) {
			continue;
		}
		if (before->alive && !enemy.alive) {
			play_enemy_death(enemy);
		} else if (!before->hurt && enemy.hurt &&
			   enemy.kind == EnemyKind::Skeleton) {
			sounds.play_next("skeleton_hit",
					 SoundEvents::SKELETON_HIT);
		} else if (!before->moving && enemy.moving &&
			   enemy.kind == EnemyKind::Skeleton) {
			sounds.play_next("skeleton_step",
					 SoundEvents::SKELETON_STEP);
		}
	}
}

bool WorldSounds::trap_just_activated(
	const TrapState &trap, const std::vector<TrapState> &old_traps) const
{
	auto previous = std::find_if(old_traps.begin(), old_traps.end(),
				     [&trap](const TrapState &old) {
					     return old.coordinate ==
							    trap.coordinate &&
						    old.type == trap.type;
				     });
	return previous != old_traps.end() && !previous->active;
}

void WorldSounds::play_trap_sounds(const std::vector<TrapState> &old_traps)
{
	for (const TrapState &trap : world_state.map().get_traps()) {
		if (trap.type != TrapType::WallFlamethrower || !trap.active) {
			continue;
		}
		if (trap_just_activated(trap, old_traps)) {
			// Many traps can switch on at once: one sound is enough.
			sounds.play_next("fireball", SoundEvents::FIREBALL);
			break;
		}
	}
}

void WorldSounds::play_step_sounds(bool had_local, int old_x, int old_y)
{
	// Only the local player keeps a position across snapshots.
	if (!had_local || !world_state.players().has_local()) {
		return;
	}
	const Player &current = world_state.players().get_local();

	// Standing still is not a step, even if snapshots keep arriving.
	if (current.get_x() == old_x && current.get_y() == old_y) {
		return;
	}

	const auto now = std::chrono::steady_clock::now();
	if (now - last_step < STEP_GAP) {
		return;
	}
	last_step = now;

	const math::Coordinate tile{ current.get_x() / UNITS_PER_TILE,
				     current.get_y() / UNITS_PER_TILE };
	auto step = STEP_SOUNDS.find(world_state.map().terrain_at(tile));
	if (step != STEP_SOUNDS.end()) {
		play(step->second);
	}
}

void WorldSounds::on_chat(const std::string &sender, const std::string &text)
{
	// Market trades are confirmed only by a vendor chat message.
	const bool bought = text.starts_with("You bought ");
	const bool sold = text.starts_with("You sold ");
	if (bought) {
		sounds.play_next("purchase", SoundEvents::PURCHASE);
	} else if (sold) {
		sounds.play_next("sell", SoundEvents::SELL);
	} else if (sender != world_state.chat().get_own_name()) {
		sounds.play_next("dialogue", SoundEvents::DIALOGUE);
	}
}

void WorldSounds::on_map_loaded()
{
	const std::string &track = world_state.map().is_dungeon() ?
					   SoundSheets::DARK_CAVE :
					   SoundSheets::SPRING_DAY;
	sounds.play_music(track);
}

void WorldSounds::on_first_snapshot()
{
	last_animal_call = std::chrono::steady_clock::now();
}

void WorldSounds::on_snapshot(const SnapshotBefore &before)
{
	play_crop_sounds(before.tilled);
	play_animal_sounds();
	play_enemy_sounds(before.enemies);
	play_trap_sounds(before.traps);
	play_step_sounds(before.had_local, before.local_x, before.local_y);
}

void WorldSounds::on_stats_changed(const Stats &before)
{
	const Stats &after = world_state.get_stats();
	if (after.health == 0 && before.health > 0) {
		sounds.play_next("death", SoundEvents::DEATH);
	} else if (after.health > before.health) {
		sounds.play_next("heal", SoundEvents::HEAL);
	}
	if (after.gold > before.gold) {
		sounds.play_next("coin", SoundEvents::COIN);
	}
}

void WorldSounds::on_chests_changed(
	const std::vector<DungeonChestState> &old_chests)
{
	for (const DungeonChestState &chest :
	     world_state.map().get_dungeon_chests()) {
		auto previous = std::find_if(
			old_chests.begin(), old_chests.end(),
			[&chest](const DungeonChestState &old) {
				return old.coordinate == chest.coordinate;
			});
		bool was_closed = previous != old_chests.end() &&
				  !previous->opened;
		if (was_closed && chest.opened) {
			sounds.play_next("open_chest", SoundEvents::OPEN_CHEST);
		}
	}
}

void WorldSounds::on_community_changed(const std::vector<CommunitySet> &old_sets)
{
	for (const CommunitySet &set : world_state.community().get_sets()) {
		auto previous = std::find_if(old_sets.begin(), old_sets.end(),
					     [&set](const CommunitySet &old) {
						     return old.id == set.id;
					     });
		bool was_incomplete = previous != old_sets.end() &&
				      !previous->completed;
		if (was_incomplete && set.completed) {
			sounds.play_next("quest_complete",
					 SoundEvents::QUEST_COMPLETE);
		}
	}
}

void WorldSounds::on_chest_opened()
{
	sounds.play_next("open_chest", SoundEvents::OPEN_CHEST);
}

void WorldSounds::on_game_completed()
{
	sounds.play_next("stardrop", SoundEvents::STARDROP);
}
