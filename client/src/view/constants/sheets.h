#ifndef __VIEW_CONSTANTS_SHEETS_H__
#define __VIEW_CONSTANTS_SHEETS_H__

#include <map>
#include <string>
#include <vector>

#include "common/map_sheet.h"

// Image files, relative to the assets folder.

namespace Sheets
{
inline const std::string FARMER = "farmer/farmer_base.png";
inline const std::string HAIRSTYLES = "farmer/clothes/hairstyles.png";
inline const std::string SHIRTS = "farmer/clothes/shirts.png";
inline const std::string PANTS = "farmer/clothes/pants.png";
inline const std::string HATS = "farmer/clothes/hats.png";
inline const std::string ACCESSORIES = "farmer/clothes/accessories.png";
inline const std::string TOOLS = "tools/tools.png";
inline const std::string WEAPONS = "tools/weapons.png";
inline const std::string CURSORS = "hud/cursors.png";
inline const std::string HUD_PANELS = CURSORS;
inline const std::string HUD_SLOTS = "hud/menutiles.png";
inline const std::string QUALITY_STARS = "hud/quality_stars.png";
inline const std::string CHECK = "hud/check.png";
inline const std::string GROUND = "farm/environment/ground_01_16x16.png";
inline const std::string CROPS = "farm/crops/crops.png";
inline const std::string ITEMS = "farm/crops/various_items.png";
inline const std::string ORE = "caverns/mining/ore.png";
inline const std::string MINE_MARKER = "caverns/mining/mine_marker.png";
inline const std::string EGG = "farm/animals/egg.png";
inline const std::string MILK = "farm/animals/milk.png";
inline const std::string CHICKEN = "farm/animals/chicken-brown.png";
inline const std::string COW = "farm/animals/calf-white.png";
inline const std::string CRAFTABLES = "farm/environment/chest.png";
inline const std::string FURNITURE = "farm/environment/tilesets_furniture.png";
inline const std::string CHAT = "hud/chat_box.png";
inline const std::string EMOTES = "misc/misc-emotes.png";
// Dungeon traps and chests: one file per frame.
inline const std::string SPIKES_UP = "caverns/traps/peaks_1.png";
inline const std::string SPIKES_DOWN = "caverns/traps/peaks_3.png";
inline const std::vector<std::string> FLAMES_DOWN = {
	"caverns/traps/flamethrower_1_1.png",
	"caverns/traps/flamethrower_1_2.png",
};
inline const std::vector<std::string> FLAMES_SIDE = {
	"caverns/traps/flamethrower_2_1.png",
	"caverns/traps/flamethrower_2_2.png",
};
inline const std::string OPEN_CHEST = "caverns/traps/chest_open_4.png";
// Spinning gold coin: one file per frame.
inline const std::vector<std::string> COINS = {
	"misc/coin/coin_1.png",
	"misc/coin/coin_2.png",
	"misc/coin/coin_3.png",
	"misc/coin/coin_2.png",
};

inline const std::map<MapSheet, std::string> MAP = {
	{ MapSheet::TILESETS,
	  "farm/environment/environment-stardew-valley-tilesets.png" },
	{ MapSheet::WALLS_AND_FLOORS,
	  "farm/environment/tilesets-wallsandfloors.png" },
	{ MapSheet::FENCE, "farm/environment/fence.png" },
	{ MapSheet::FURNITURE, FURNITURE },
	{ MapSheet::TREES, "farm/environment/environment-trees.png" },
	{ MapSheet::CABINS, "farm/environment/tilesets_cabins.png" },
	{ MapSheet::TOWN_BUILDINGS,
	  "market/world/stardewvalley/pelicantown_buildings.png" },
	{ MapSheet::NPC_CLINT, "market/npcs/npc_clint.png" },
	{ MapSheet::NPC_MARNIE, "market/npcs/npc_marnie.png" },
	{ MapSheet::NPC_PIERRE, "market/npcs/npc_pierre.png" },
	{ MapSheet::NPC_ROBIN, "market/npcs/npc_robin.png" },
	{ MapSheet::GRASS, "farm/environment/environment-grass.png" },
	{ MapSheet::DUNGEON, "caverns/environment/dungeon_tileset.png" },
	{ MapSheet::FARMHOUSE, "farm/environment/tilesets_farmhouse.png" },
	{ MapSheet::FARMBUILDINGS,
	  "farm/environment/Tilesets-Farm-Buildings.png" }
};
} // namespace Sheets

#endif // __VIEW_CONSTANTS_SHEETS_H__
