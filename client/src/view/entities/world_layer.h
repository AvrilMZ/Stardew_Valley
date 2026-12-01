#ifndef __WORLD_LAYER_H__
#define __WORLD_LAYER_H__

#include <cstdint>
#include <optional>
#include <vector>

#include <SDL2pp/SDL2pp.hh>

#include "animal_view.h"
#include "blood_view.h"
#include "chest_lid_view.h"
#include "crop_view.h"
#include "dungeon_view.h"
#include "enemy_view.h"
#include "map_view.h"
#include "mineral_view.h"
#include "farmer/player_view.h"
#include "client/src/model/world_state.h"
#include "client/src/view/SDL/canvas.h"
#include "client/src/view/SDL/window_config.h"
#include "client/src/view/catalogs/crop_catalog.h"
#include "client/src/view/catalogs/decoration_catalog.h"
#include "client/src/view/catalogs/dungeon_catalog.h"
#include "client/src/view/catalogs/enemy_catalog.h"
#include "client/src/view/catalogs/farmer_catalog.h"
#include "client/src/view/catalogs/map_catalog.h"
#include "client/src/view/catalogs/mineral_catalog.h"
#include "client/src/view/render/camera.h"
#include "client/src/view/render/drawable.h"
#include "client/src/view/render/health_bar.h"
#include "client/src/view/render/z_renderer.h"
#include "common/math/coordinate.h"

// Everything of the world, in world coordinates: the map, the crops, the
// players, the minerals and the enemies. The camera follows the local player.
class WorldLayer {
    private:
	Canvas &canvas;
	ZRenderer z_renderer;
	MapView map_view;
	Camera camera;
	PlayerView player_view;
	CropView crop_view;
	MineralView mineral_view;
	EnemyView enemy_view;
	BloodView blood_view;
	ChestLidView chest_lid_view;
	AnimalView animal_view;
	DungeonView dungeon_view;

	std::vector<Drawable> soil;
	std::vector<Drawable> moving;
	// Animals with milk or eggs to pick up.
	std::vector<Drawable> ready_animals;
	// Players other than the local one, who can be given a gift.
	std::vector<PlayerBody> other_players;
	// Over the wounded enemies; drawn last, above everything.
	std::vector<HealthBar> health_bars;

	void follow_local_player(const WorldState &state);
	void collect(const WorldState &state);

	void draw_flat(const std::vector<Drawable> &items);
	void draw_health_bars();

	math::Coordinate tile_of(const SDL2pp::Point &world) const;
	// The item drawn in front at a world point, if any.
	std::optional<Drawable> top_at(const std::vector<Drawable> &items,
				       const SDL2pp::Point &world) const;
	// The tile of the entity drawn in front at a world point, if any.
	std::optional<math::Coordinate>
	entity_at(const SDL2pp::Point &world) const;
	// The tile of the decoration drawn in front at a world point, if any.
	std::optional<math::Coordinate>
	decoration_at(const SDL2pp::Point &world) const;
	// The tile of the map element drawn in front at a world point, if any.
	std::optional<math::Coordinate>
	element_at(const SDL2pp::Point &world) const;

	WorldLayer(const WorldLayer &) = delete;
	WorldLayer &operator=(const WorldLayer &) = delete;

    public:
	WorldLayer(Canvas &canvas, const WindowConfig &config,
		   const FarmerCatalog &farmers, const CropCatalog &crops,
		   const MineralCatalog &minerals, const EnemyCatalog &enemies,
		   const AnimalCatalog &animals, const MapCatalog &maps,
		   const DecorationCatalog &decorations,
		   const DungeonCatalog &dungeon, const ItemCatalog &items);

	void set_map(const MapState &map);

	void update(const WorldState &state, uint64_t it,
		    const SDL2pp::Point &screen);
	// Ground first, then everything sorted by depth (painter's algorithm).
	void draw();

	math::Coordinate tile_at(int screen_x, int screen_y) const;
	// Whether the mouse is over an animal with milk or eggs to pick up.
	bool is_ready_animal_at(int screen_x, int screen_y) const;
	// The other player the mouse is over, the one in front if many.
	std::optional<uint16_t> other_player_at(int screen_x,
						int screen_y) const;
	// Whether the mouse is over another player.
	bool is_other_player_at(int screen_x, int screen_y) const;
	// Whether the mouse is over a decoration placed by a player.
	bool is_decoration_at(int screen_x, int screen_y) const;
	std::optional<int> player_feet_on_screen(const WorldState &state) const;
	// Top of the head of a player, on screen.
	SDL2pp::Point player_head_on_screen(const Player &player) const;

	~WorldLayer() = default;
};

#endif // __WORLD_LAYER_H__
