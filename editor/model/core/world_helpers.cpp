#include "world_helpers.h"

/*
 * Busca el tile vecino que sea caminable
 */
std::optional<std::pair<int, int> >
WorldHelpers::walkable_neighbor(const Map &map, int x, int y)
{
	const int dx[] = { 1, -1, 0, 0 };
	const int dy[] = { 0, 0, 1, -1 };
	for (int i = 0; i < 4; ++i) {
		const int nx = x + dx[i];
		const int ny = y + dy[i];
		if (nx < 0 || nx >= map.get_width() || ny < 0 ||
		    ny >= map.get_height()) {
			continue;
		}
		if (map.is_spawnable(nx, ny)) {
			return std::make_pair(nx, ny);
		}
	}
	return std::nullopt;
}

/*
 * Guarda los portales de tipo granja
 */
void WorldHelpers::keep_farm_markers(Map &map)
{
	std::vector<MapPortal> keep;
	for (const MapPortal &portal : map.get_portals()) {
		if (portal.type == PortalType::FARM) {
			keep.push_back(portal);
		}
	}
	map.clear_portals();
	for (const MapPortal &p : keep) {
		map.add_portal(p);
	}
}
