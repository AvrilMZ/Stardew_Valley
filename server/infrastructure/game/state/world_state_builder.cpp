#include "world_state_builder.h"

namespace infrastructure::game
{

WorldStateBuilder::WorldStateBuilder(
	const application::dungeon::TrapService &traps,
	const application::enemy::EnemyService &enemies,
	const application::animal::AnimalService &animals)
	: traps_(traps)
	, enemies_(enemies)
	, animals_(animals)
{
}

std::vector<WorldStateBuilder::TilledTile>
WorldStateBuilder::tilled_tiles_of(const domain::world::Map &map) const
{
	std::vector<WorldStateBuilder::TilledTile> tilled_tiles;
	for (const auto &position : map.tilled_positions()) {
		const auto *crop = map.crop_at(position);

		if (crop) {
			// Tile labrada y cultivada
			tilled_tiles.push_back(
				TilledTile{ position, crop->get_definition().id,
					    crop->stage(), crop->needs_water(),
					    crop->is_watered_today() });
		} else {
			// Tile labrada sin cultivo
			tilled_tiles.push_back(TilledTile{ position });
		}
	}
	return tilled_tiles;
}

std::vector<WorldStateBuilder::MineralTile>
WorldStateBuilder::mineral_tiles_of(const domain::world::Map &map) const
{
	std::vector<WorldStateBuilder::MineralTile> mineral_tiles;
	for (const auto &position : map.mineral_positions()) {
		const auto *mineral = map.mineral_at(position);
		if (!mineral) {
			continue;
		}
		mineral_tiles.push_back(
			MineralTile{ position, mineral->mineral_id.value() });
	}
	return mineral_tiles;
}

std::vector<WorldStateBuilder::TrapState>
WorldStateBuilder::traps_of(const domain::world::Map &map) const
{
	std::vector<WorldStateBuilder::TrapState> traps;
	traps.reserve(traps_.count());
	for (const application::dungeon::Trap &trap : traps_.get_traps()) {
		if (trap.position.map_id == map.get_id()) {
			traps.push_back(TrapState{
				trap.position.coordinate, trap.type,
				trap.active,
				core::DirectionUtils::to_protocol_direction(
					trap.direction) });
		}
	}
	return traps;
}

std::vector<WorldStateBuilder::EnemyState>
WorldStateBuilder::enemies_of(const domain::world::Map &map) const
{
	std::vector<WorldStateBuilder::EnemyState> enemies;
	enemies.reserve(enemies_.count());
	for (const auto *enemy : enemies_.in_map(map.get_id())) {
		// cppcheck-suppress useStlAlgorithm
		enemies.push_back(EnemyState{
			enemy->get_id().value(), enemy->get_units(),
			core::DirectionUtils::to_protocol_direction(
				enemy->get_direction()),
			static_cast<uint32_t>(enemy->get_health()),
			static_cast<uint32_t>(enemy->get_max_health()),
			enemy->get_kind(), enemy->get_flame(),
			enemy->is_alive(), enemy->get_movement().is_moving,
			enemy->is_hurt(), enemy->is_attacking(),
			enemy->is_revive_pending(), enemy->get_blood_tile() });
	}
	return enemies;
}

std::vector<WorldStateBuilder::AnimalState>
WorldStateBuilder::animals_of(const domain::world::Map &map) const
{
	std::vector<WorldStateBuilder::AnimalState> animals;
	animals.reserve(animals_.animals().size());
	for (const auto *animal : animals_.in_map(map.get_id())) {
		// cppcheck-suppress useStlAlgorithm
		animals.push_back(AnimalState{
			animal->get_species().value(), animal->get_units(),
			core::DirectionUtils::to_protocol_direction(
				animal->get_direction()),
			animal->get_movement().is_moving,
			animal->is_ready_to_milk() });
	}
	return animals;
}

} // namespace infrastructure::game
