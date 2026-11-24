#include "care_all_crops.h"

#include "../../../domain/world/map/map.h"
#include "server/domain/farming/crop.h"

namespace application::command
{
CareAllCropsCommand::CareAllCropsCommand(domain::world::World &world)
	: world_(world)
{
}

void CareAllCropsCommand::execute()
{
	for (domain::world::Map *map : world_.all_maps()) {
		for (const math::Coordinate &coordinate :
		     map->tilled_positions()) {
			domain::farming::Crop *crop = map->crop_at(coordinate);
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