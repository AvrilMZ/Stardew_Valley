#include "care_all_crops.h"

#include "server/domain/world/map/map.h"
#include "server/domain/farming/crop.h"

namespace application::command
{
using domain::farming::Crop;
using domain::world::Map;
using domain::world::World;

CareAllCropsCommand::CareAllCropsCommand(World &world)
	: world_(world)
{
}

void CareAllCropsCommand::execute()
{
	for (Map *map : world_.all_maps()) {
		for (const math::Coordinate &coordinate :
		     map->tilled_positions()) {
			Crop *crop = map->crop_at(coordinate);
			if (crop == nullptr) {
				continue;
			}
			while (crop->needs_water()) {
				if (!crop->water()) {
					break;
				}
			}
		}
	}
}
} // namespace application::command