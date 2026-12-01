#ifndef __VIEW_CONSTANTS_H__
#define __VIEW_CONSTANTS_H__

#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include <SDL2pp/SDL2pp.hh>

#include "common/community_kill_condition.h"
#include "common/direction.h"
#include "common/enemy_kind.h"
#include "common/flame_type.h"
#include "common/map_sheet.h"
#include "common/map/point_of_interest_kind.h"
#include "client/src/model/actions/tool_action.h"
#include "client/src/model/menu_state.h"
#include "client/src/view/animation/enemy_pose.h"

// Every constant of the view, grouped by namespace:
//  - Sheets: image files, relative to the assets folder.
//  - Tiles: size of a tile and scale of the whole game.
//  - SpriteSizes: where each sprite is inside its sheet.
//  - HudStyle: font, colors and frame of the HUD.
//  - ModalText: texts of the dialogs shown over the game.
//  - CommunityText: texts of the community center panel.
//  - MenuText: texts of the pause menu.
//  - SettingsText: texts of the settings panel.
//  - WorldStyle: colors of the world.
//  - Layout: where each part of the screen goes.

namespace Sheets
{
inline const std::string FARMER = "farmer/farmer_base.png";
// Clothes, laid out as described in ClothesSheets.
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
	{ MapSheet::FARMBUILDINGS, "farm/environment/Tilesets-Farm-Buildings.png"}
};
} // namespace Sheets

namespace Tiles
{
inline constexpr int TILE_PX = 16;
inline constexpr int SCALE = 3;
// Size on screen of one tile.
inline constexpr int PX_PER_TILE = TILE_PX * SCALE;
} // namespace Tiles

namespace SpriteSizes
{
struct SheetCell {
	int col;
	int row;
};

struct SheetRect {
	int x;
	int y;
	int w;
	int h;
};

struct SheetPoint {
	int x;
	int y;
};

inline const SDL2pp::Color BACKGROUND(0, 0, 0);

namespace Farmer
{
inline constexpr int FRAME_W = 16;
inline constexpr int FRAME_H = 32;
inline constexpr int ARMS_OFFSET_PX = 96;
inline const std::vector<int> WALK_COLUMNS = { 0, 1, 0, 2 };
inline constexpr uint32_t STEP_MS = 133;
// When hit: shakes sideways and blinks half transparent.
inline constexpr uint32_t HURT_STEP_MS = 100;
inline constexpr int HURT_STEPS = 6;
inline constexpr int HURT_SHAKE_PX = 1;
inline constexpr uint8_t HURT_ALPHA = 120;

// How many sheet pixels the head is lower than when standing, per body cell
// { col, row } (missing cells: 0). Clothes above the waist follow it.
// Measured from the top of each cell in farmer_base.png.
inline const std::map<std::pair<int, int>, int> HEAD_DROP = {
	// Walking.
	{ { 1, 0 }, 1 },
	{ { 2, 0 }, 1 },
	{ { 1, 1 }, 1 },
	{ { 2, 1 }, 1 },
	{ { 1, 2 }, 1 },
	{ { 2, 2 }, 1 },
	// Swinging up.
	{ { 2, 6 }, -1 },
	// Swinging sideways.
	{ { 1, 8 }, -1 },
	{ { 2, 8 }, -2 },
	{ { 3, 8 }, -3 },
	{ { 4, 8 }, -2 },
	// Watering down and sideways.
	{ { 0, 9 }, 4 },
	{ { 1, 9 }, 3 },
	{ { 4, 9 }, 2 },
	{ { 5, 9 }, 1 },
	// Watering up.
	{ { 2, 10 }, 3 },
	{ { 3, 10 }, 1 },
	// Swinging down.
	{ { 0, 11 }, 1 },
	{ { 2, 11 }, -1 },
	{ { 3, 11 }, -2 },
};
} // namespace Farmer

// Every sheet of an enemy is a horizontal strip of frames facing right.
namespace Enemies
{
inline constexpr uint32_t STEP_MS = 100;
// How long a dead enemy stays on the floor after its death animation.
inline constexpr uint32_t CORPSE_MS = 3000;
// Health bar over the wounded enemies (screen px).
inline constexpr int HEALTH_BAR_W_PX = 16 * Tiles::SCALE;
inline constexpr int HEALTH_BAR_H_PX = 2 * Tiles::SCALE;
// Space between the top of the sprite and the bar.
inline constexpr int HEALTH_BAR_GAP_PX = 1 * Tiles::SCALE;
inline const SDL2pp::Color HEALTH_BAR_BACK(40, 20, 20);
inline const SDL2pp::Color HEALTH_BAR_FILL(200, 40, 40);
// Enemies that can't be killed: a bar would never go down.
inline const std::set<EnemyKind> NO_HEALTH_BAR = { EnemyKind::Skull };

// One animation: a strip of `frames` cells.
struct Strip {
	std::string sheet;
	int frames;
};

// How one kind of enemy is drawn.
struct Look {
	int cell_w;
	SheetRect frame;
	std::map<EnemyPose, Strip> strips;
};

inline const std::string DIR = "enemies/";

inline Look skeleton()
{
	const std::string path = DIR + "skeleton/enemies-skeleton1_";
	return { 32,
		 { 0, 0, 32, 32 },
		 {
			 { EnemyPose::IDLE, { path + "idle.png", 6 } },
			 { EnemyPose::WALK, { path + "movement.png", 10 } },
			 { EnemyPose::HURT, { path + "take_damage.png", 5 } },
			 { EnemyPose::DEATH, { path + "death.png", 17 } },
		 } };
}

inline Look vampire(const std::string &folder)
{
	const std::string path =
		DIR + "vampire/" + folder + "/enemies-vampire_";
	return { 32,
		 { 0, 0, 32, 32 },
		 {
			 { EnemyPose::IDLE, { path + "idle.png", 6 } },
			 { EnemyPose::WALK, { path + "movement.png", 8 } },
			 { EnemyPose::HURT, { path + "take_damage.png", 5 } },
			 { EnemyPose::DEATH, { path + "death.png", 14 } },
		 } };
}

// Cells are 100x100, but the orc is only in the middle of them.
inline Look orc()
{
	const std::string path = DIR + "orc/orc_";
	return { 100,
		 { 26, 26, 48, 32 },
		 {
			 { EnemyPose::IDLE, { path + "idle.png", 6 } },
			 { EnemyPose::WALK, { path + "walk.png", 8 } },
			 { EnemyPose::HURT, { path + "hurt.png", 4 } },
			 { EnemyPose::DEATH, { path + "death.png", 4 } },
		 } };
}

inline Look skull()
{
	return { 16,
		 { 0, 0, 16, 16 },
		 {
			 { EnemyPose::IDLE,
			   { DIR + "skull/skull_idle.png", 4 } },
		 } };
}

inline const std::map<EnemyKind, Look> LOOKS = {
	{ EnemyKind::Skeleton, skeleton() },
	{ EnemyKind::Orc, orc() },
	{ EnemyKind::VampireMale, vampire("vampire_male") },
	{ EnemyKind::VampireFemale, vampire("vampire_female") },
	{ EnemyKind::Skull, skull() },
};

// 16x16 square around the head of each enemy, in its idle sheet (first
// frame). Used as an icon, where the whole body would look too small.
inline const std::map<EnemyKind, SheetRect> HEADS = {
	{ EnemyKind::Skeleton, { 5, 10, 16, 16 } },
	{ EnemyKind::Orc, { 41, 38, 16, 16 } },
	{ EnemyKind::VampireMale, { 5, 9, 16, 16 } },
	{ EnemyKind::VampireFemale, { 5, 9, 16, 16 } },
	{ EnemyKind::Skull, { 0, 0, 16, 16 } },
};

inline constexpr SheetRect FLAME{ 0, 0, 51, 55 };
inline const std::map<FlameType, std::string> FLAMES = {
	{ FlameType::Blue, DIR + "skull/fire/flame_blue.png" },
	{ FlameType::Green, DIR + "skull/fire/flame_green.png" },
};

// Enemies that leave blood traces.
inline const std::set<EnemyKind> BLEEDING = { EnemyKind::VampireMale,
					      EnemyKind::VampireFemale };
inline const std::string BLOOD = DIR + "vampire/blood.png";
inline constexpr int BLOOD_PX = 16;
inline constexpr int BLOOD_COLUMNS = 5;
inline constexpr uint32_t BLOOD_STEP_MS = 100;
inline const std::vector<int> BLOOD_FALL = { 0, 1, 2, 3, 4 };
inline const std::vector<int> BLOOD_PUDDLE = { 5, 6, 7, 8 };
inline const std::vector<int> BLOOD_DRY = { 10, 11, 12, 13, 14 };
} // namespace Enemies

// Script of each tool animation: what to draw on every step of the swing.
// Starting values: offsets and angles are meant to be tuned in game.
namespace ToolUse
{
// How long each step lasts: the sword swings faster than the tools.
inline const std::map<ToolAction, uint32_t> STEP_MS = {
	{ ToolAction::TILL, 100 },
	{ ToolAction::WATER, 100 },
	{ ToolAction::MINE, 100 },
	{ ToolAction::SLASH, 50 },
};

struct Step {
	// Pose of body and arms in the farmer sheet.
	SheetCell farmer;
	// Tool sprite inside its sheet.
	SheetRect tool;
	// Tool position (sheet px, unscaled) from the body's top-left corner.
	SheetPoint offset;
	// Rotation in degrees.
	double angle;
	// Drawn behind the body.
	bool behind;
	// Empty: its center.
	std::optional<SheetPoint> pivot = std::nullopt;
};

// Rows of the base tier in tools.png (16x32 poses).
inline constexpr int HOE_Y = 16;
inline constexpr int PICKAXE_Y = 80;
// Columns of the poses of a long tool.
inline constexpr int RAISED_X = 0;
inline constexpr int FRONT_X = 16;
inline constexpr int SIDE_X = 32;
inline constexpr int LONG_W = 16;
inline constexpr int LONG_H = 32;

// Watering can (16x16) poses in tools.png.
inline constexpr SheetRect CAN_FRONT{ 0, 224, 16, 16 };
inline constexpr SheetRect CAN_TILTED{ 16, 224, 16, 16 };
inline constexpr SheetRect CAN_SIDE{ 32, 224, 16, 16 };
inline constexpr SheetRect CAN_POURING{ 48, 224, 16, 16 };
inline constexpr SheetRect CAN_BACK{ 64, 224, 16, 16 };

// Sword (16x16) in weapons.png, pointing up and to the right.
inline constexpr SheetRect SWORD{ 0, 0, 16, 16 };
inline constexpr SheetPoint SWORD_HANDLE{ 3, 13 };

inline constexpr SheetRect long_tool(int x, int tool_y)
{
	return SheetRect{ x, tool_y, LONG_W, LONG_H };
}

// Hoe and pickaxe share the same swing; only the tool row changes.
inline std::vector<Step> swing_down(int tool_y)
{
	SheetRect raised = long_tool(RAISED_X, tool_y);
	SheetRect front = long_tool(FRONT_X, tool_y);
	return {
		{ { 0, 11 }, raised, { 0, -10 }, 0.0, false },
		{ { 1, 11 }, raised, { 0, -12 }, 0.0, false },
		{ { 2, 11 }, front, { 0, 0 }, 0.0, false },
		{ { 3, 11 }, front, { 0, 6 }, 0.0, false },
		{ { 4, 11 }, front, { 0, 6 }, 0.0, false },
	};
}

// Drawn facing right; mirrored for left.
inline std::vector<Step> swing_side(int tool_y)
{
	SheetRect side = long_tool(SIDE_X, tool_y);
	return {
		{ { 0, 8 }, side, { -4, -10 }, -30.0, false },
		{ { 1, 8 }, side, { -2, -12 }, 0.0, false },
		{ { 2, 8 }, side, { 4, -6 }, 45.0, false },
		{ { 3, 8 }, side, { 8, 2 }, 90.0, false },
		{ { 4, 8 }, side, { 8, 2 }, 90.0, false },
	};
}

inline std::vector<Step> swing_up(int tool_y)
{
	SheetRect raised = long_tool(RAISED_X, tool_y);
	return {
		{ { 0, 6 }, raised, { 0, -10 }, 0.0, true },
		{ { 1, 6 }, raised, { 0, -12 }, 0.0, true },
		{ { 2, 6 }, raised, { 0, -8 }, 0.0, true },
		{ { 3, 10 }, raised, { 0, -4 }, 0.0, true },
		{ { 2, 10 }, raised, { 0, -4 }, 0.0, true },
	};
}

inline std::vector<Step> slash(int farmer_row, SheetPoint offset,
			       const std::vector<double> &angles, bool behind)
{
	std::vector<Step> steps;
	for (std::size_t i = 0; i < angles.size(); ++i) {
		int column = static_cast<int>(i);
		steps.push_back({ { column, farmer_row },
				  SWORD,
				  offset,
				  angles[i],
				  behind,
				  SWORD_HANDLE });
	}
	return steps;
}

// Sheet that holds each tool.
inline const std::map<ToolAction, std::string> SHEET = {
	{ ToolAction::TILL, Sheets::TOOLS },
	{ ToolAction::WATER, Sheets::TOOLS },
	{ ToolAction::MINE, Sheets::TOOLS },
	{ ToolAction::SLASH, Sheets::WEAPONS },
};

// Key: { action, direction row (0 down, 1 side, 2 up) }.
inline const std::map<std::pair<ToolAction, int>, std::vector<Step> > STEPS = {
	{ { ToolAction::TILL, 0 }, swing_down(HOE_Y) },
	{ { ToolAction::TILL, 1 }, swing_side(HOE_Y) },
	{ { ToolAction::TILL, 2 }, swing_up(HOE_Y) },

	{ { ToolAction::MINE, 0 }, swing_down(PICKAXE_Y) },
	{ { ToolAction::MINE, 1 }, swing_side(PICKAXE_Y) },
	{ { ToolAction::MINE, 2 }, swing_up(PICKAXE_Y) },

	{ { ToolAction::WATER, 0 },
	  {
		  { { 0, 9 }, CAN_FRONT, { 0, 14 }, 0.0, false },
		  { { 1, 9 }, CAN_TILTED, { 0, 16 }, 0.0, false },
		  { { 1, 9 }, CAN_TILTED, { 0, 16 }, 0.0, false },
	  } },
	{ { ToolAction::WATER, 1 },
	  {
		  { { 4, 9 }, CAN_SIDE, { 8, 12 }, 0.0, false },
		  { { 5, 9 }, CAN_POURING, { 10, 12 }, 0.0, false },
		  { { 5, 9 }, CAN_POURING, { 10, 12 }, 0.0, false },
	  } },
	{ { ToolAction::WATER, 2 },
	  {
		  { { 2, 10 }, CAN_BACK, { 0, 8 }, 0.0, true },
		  { { 3, 10 }, CAN_BACK, { 0, 6 }, 0.0, true },
		  { { 3, 10 }, CAN_BACK, { 0, 6 }, 0.0, true },
	  } },

	// Sword: an arc in front of the player, around the hand.
	{ { ToolAction::SLASH, 0 },
	  slash(4, { 5, 5 }, { 45, 80, 115, 150, 185, 220 }, false) },
	{ { ToolAction::SLASH, 1 },
	  slash(5, { 8, 4 }, { -45, -10, 25, 60, 95, 130 }, false) },
	{ { ToolAction::SLASH, 2 },
	  slash(6, { 5, 1 }, { -135, -100, -65, -30, 5, 40 }, true) },
};
} // namespace ToolUse

namespace ItemIcons
{
inline constexpr SheetRect HOE{ 80, 32, 16, 16 };
inline constexpr SheetRect WATERING_CAN{ 32, 224, 16, 16 };
inline constexpr SheetRect PICKAXE{ 80, 96, 16, 16 };
inline constexpr SheetRect SWORD{ 0, 0, 16, 16 };

// Seed packets, in Sheets::ITEMS.
inline constexpr SheetRect STRAWBERRY_SEED{ 16, 496, 16, 16 };
inline constexpr SheetRect GREEN_ONION_SEED{ 240, 320, 16, 16 };
inline constexpr SheetRect POTATO_SEED{ 304, 304, 16, 16 };
inline constexpr SheetRect PUMPKIN_SEED{ 160, 320, 16, 16 };

// Harvested crops, in Sheets::ITEMS.
inline constexpr SheetRect STRAWBERRY{ 256, 256, 16, 16 };
inline constexpr SheetRect GREEN_ONION{ 240, 256, 16, 16 };
inline constexpr SheetRect POTATO{ 0, 128, 16, 16 };
inline constexpr SheetRect PUMPKIN{ 192, 176, 16, 16 };

// Silver has no ore of its own in the sheet: it uses the iron one.
inline constexpr SheetRect SILVER{ 67, 112, 10, 9 };
inline constexpr SheetRect COAL{ 5, 114, 7, 7 };
inline constexpr SheetRect LAPIS_LAZULI{ 356, 53, 10, 12 };
inline constexpr SheetRect GOLD{ 98, 111, 8, 8 };

inline constexpr SheetRect EGG{ 0, 0, 16, 16 };
inline constexpr SheetRect MILK{ 3, 0, 10, 16 };
inline constexpr SheetRect CHICKEN{ 0, 0, 16, 16 };
// Furniture: the same sprite that is drawn on the map.
inline constexpr SheetRect CHEST{ 0, 1221, 16, 27 };
inline constexpr SheetRect CHAIR{ 0, 0, 16, 32 };
inline constexpr SheetRect LAMP{ 496, 876, 16, 36 };
inline constexpr SheetRect HOUSE_PLANT{ 112, 689, 16, 31 };
inline constexpr SheetRect SMALL_PLANT{ 32, 695, 16, 25 };
inline constexpr SheetRect FERN{ 64, 699, 16, 21 };
inline constexpr SheetRect POTTED_CACTUS{ 208, 692, 16, 28 };
inline constexpr SheetRect BONSAI{ 675, 681, 15, 32 };
inline constexpr SheetRect POTTED_PINE{ 304, 864, 16, 32 };
inline constexpr SheetRect CACTUS{ 384, 480, 16, 48 };
inline constexpr SheetRect PALM{ 400, 480, 16, 64 };
inline constexpr SheetRect SUNFLOWER{ 337, 979, 15, 38 };
inline constexpr SheetRect SUNFLOWER_VASE{ 432, 640, 16, 32 };
inline constexpr SheetRect SKELETON_STATUE{ 384, 640, 16, 32 };
inline constexpr SheetRect TIKI_STATUE{ 240, 640, 16, 32 };
inline constexpr SheetRect CHRISTMAS_TREE{ 144, 976, 16, 30 };
inline constexpr SheetRect BIRDHOUSE{ 626, 412, 16, 43 };
inline constexpr SheetRect COAT_RACK{ 610, 414, 16, 43 };
inline constexpr SheetRect GLOBE{ 353, 672, 14, 16 };
inline constexpr SheetRect CRYSTAL{ 387, 673, 11, 14 };
inline constexpr SheetRect STREET_LAMP{ 128, 732, 15, 36 };
inline constexpr SheetRect TABLE_LAMP{ 66, 733, 13, 34 };
inline constexpr SheetRect LANTERN{ 384, 877, 15, 35 };
inline constexpr SheetRect MUSHROOM_LAMP{ 530, 942, 16, 39 };
} // namespace ItemIcons

// Furniture as it is drawn on the map, standing on its tile.
namespace Decorations
{
inline constexpr SheetRect CHEST = ItemIcons::CHEST;
// The chest's lid opening, drawn over the closed chest: one 16x32 cell per
// frame, from closed to open, in the same row as the chest.
inline constexpr int CHEST_LID_Y = 1216;
inline constexpr int CHEST_LID_W = 16;
inline constexpr int CHEST_LID_H = 32;
inline const std::vector<int> CHEST_LID_OPENING = { 1, 2, 3, 4, 5 };
inline const std::vector<int> CHEST_LID_CLOSING = { 5, 4, 3, 2, 1 };
inline constexpr uint32_t CHEST_LID_STEP_MS = 60;
inline constexpr SheetRect CHAIR = ItemIcons::CHAIR;
inline constexpr SheetRect LAMP = ItemIcons::LAMP;
inline constexpr SheetRect HOUSE_PLANT = ItemIcons::HOUSE_PLANT;
inline constexpr SheetRect SMALL_PLANT = ItemIcons::SMALL_PLANT;
inline constexpr SheetRect FERN = ItemIcons::FERN;
inline constexpr SheetRect POTTED_CACTUS = ItemIcons::POTTED_CACTUS;
inline constexpr SheetRect BONSAI = ItemIcons::BONSAI;
inline constexpr SheetRect POTTED_PINE = ItemIcons::POTTED_PINE;
inline constexpr SheetRect CACTUS = ItemIcons::CACTUS;
inline constexpr SheetRect PALM = ItemIcons::PALM;
inline constexpr SheetRect SUNFLOWER = ItemIcons::SUNFLOWER;
inline constexpr SheetRect SUNFLOWER_VASE = ItemIcons::SUNFLOWER_VASE;
inline constexpr SheetRect SKELETON_STATUE = ItemIcons::SKELETON_STATUE;
inline constexpr SheetRect TIKI_STATUE = ItemIcons::TIKI_STATUE;
inline constexpr SheetRect CHRISTMAS_TREE = ItemIcons::CHRISTMAS_TREE;
inline constexpr SheetRect BIRDHOUSE = ItemIcons::BIRDHOUSE;
inline constexpr SheetRect COAT_RACK = ItemIcons::COAT_RACK;
inline constexpr SheetRect GLOBE = ItemIcons::GLOBE;
inline constexpr SheetRect CRYSTAL = ItemIcons::CRYSTAL;
inline constexpr SheetRect STREET_LAMP = ItemIcons::STREET_LAMP;
inline constexpr SheetRect TABLE_LAMP = ItemIcons::TABLE_LAMP;
inline constexpr SheetRect LANTERN = ItemIcons::LANTERN;
inline constexpr SheetRect MUSHROOM_LAMP = ItemIcons::MUSHROOM_LAMP;
} // namespace Decorations

// Rocks in the caverns that drop each mineral. Not every one exists in the
// sheet: each uses the node that looks the most like it.
namespace OreRocks
{
inline constexpr SheetRect SILVER{ 0, 0, 16, 16 };
inline constexpr SheetRect COAL{ 0, 16, 16, 16 };
inline constexpr SheetRect LAPIS_LAZULI{ 96, 0, 16, 16 };
inline constexpr SheetRect GOLD{ 128, 0, 16, 16 };
} // namespace OreRocks

namespace Cursor
{
inline constexpr int CELL_PX = 16;
inline constexpr int HOTSPOT_PX = 0; // tip of the arrow: top-left corner
inline constexpr SheetCell DEFAULT{ 0, 0 };
inline constexpr SheetCell HARVEST{ 6, 0 };
// Grabbing glove: over something the player can interact with.
inline constexpr SheetCell HAND{ 2, 0 };
// Gift box: over another player while holding something that can be given.
inline constexpr SheetCell GIFT{ 3, 0 };
} // namespace Cursor

namespace Hud
{
inline constexpr SheetRect PANEL{ 384, 373, 18, 18 };
// Corner of the 9-slice: a third of the box.
inline constexpr int PANEL_CORNER_PX = 6;
inline constexpr int PANEL_BORDER_PX = 5;
// Small buttons use the same panel, drawn at a smaller scale.
inline constexpr int SMALL_PANEL_SCALE = 2;

inline constexpr int SLOT_PX = 64;
inline constexpr SheetRect SLOT{ 128, 128, SLOT_PX, SLOT_PX };
inline constexpr int SLOT_DIVIDER_PX = 4;
inline constexpr SheetRect SELECTED_SLOT{ 0, 896, SLOT_PX, SLOT_PX };
inline constexpr int SELECTED_SLOT_CORNER_PX = 4;

inline constexpr SheetRect CLOCK{ 333, 431, 71, 43 };
// The text is centered as a whole line of the font, which has empty room
// above the letters: the bands are 1 pixel higher than the boxes they fill.
inline constexpr SheetRect CLOCK_DATE_BAND{ 27, 3, 40, 11 };
inline constexpr SheetRect CLOCK_TIME_BAND{ 27, 26, 40, 11 };
inline constexpr SheetRect CLOCK_HAND{ 324, 477, 7, 19 };
inline constexpr SheetPoint CLOCK_HAND_ORIGIN{ 3, 17 };
inline constexpr SheetPoint CLOCK_HAND_PIVOT{ 22, 22 };

inline constexpr SheetRect MONEY_BOX{ 340, 472, 65, 17 };
inline constexpr SheetPoint MONEY_BOX_OFFSET{ 7, 43 };
inline constexpr int MONEY_CELLS = 8;
inline constexpr SheetPoint MONEY_FIRST_CELL{ 10, 6 };
inline constexpr int MONEY_CELL_STEP = 6;
inline constexpr SheetRect MONEY_DIGIT{ 286, 502, 5, 8 };

inline constexpr SheetRect ENERGY_BAR{ 256, 408, 12, 56 };
inline constexpr SheetRect HEALTH_BAR{ 268, 408, 12, 56 };
inline constexpr SheetRect BAR_FILL{ 3, 13, 6, 41 };

inline constexpr int BUTTON_PX = 64;
inline constexpr SheetRect OK_BUTTON{ 128, 256, BUTTON_PX, BUTTON_PX };
inline constexpr SheetRect CANCEL_BUTTON{ 192, 256, BUTTON_PX, BUTTON_PX };
// Same frame as OK with two sheets inside: copies to the clipboard.
inline constexpr SheetRect COPY_BUTTON{ 274, 284, 16, 16 };
// Green tick: a whole file.
inline constexpr SheetRect CHECK{ 0, 0, 12, 11 };
} // namespace Hud

namespace Chat
{
inline constexpr SheetRect INPUT_BOX{ 0, 0, 75, 14 };
inline constexpr SheetRect HISTORY_BOX{ 0, 14, 75, 57 };
inline constexpr int CORNER_PX = 4;
} // namespace Chat

namespace Ground
{
inline constexpr SheetCell GRASS{ 2, 2 };
inline constexpr SheetCell TILLED{ 3, 12 };
inline constexpr SheetCell WATERED{ 3, 14 };
} // namespace Ground

namespace Crops
{
inline constexpr int FRAME_W = 16;
inline constexpr int FRAME_H = 32;
inline constexpr int STAGES = 5;
inline constexpr int FLAT_STAGES = 1;
inline constexpr int READY_STAGE = STAGES - 1;

struct CropFrames {
	SheetPoint origin;
	std::array<int, STAGES> stage_frames;
};

inline const std::map<std::string, CropFrames> FRAMES = {
	{ "strawberry", { { 0, 576 }, { 0, 2, 3, 5, 6 } } },
	{ "green_onion", { { 0, 64 }, { 0, 2, 3, 4, 5 } } },
	{ "potato", { { 128, 32 }, { 0, 2, 3, 5, 6 } } },
	{ "pumpkin", { { 0, 288 }, { 0, 2, 3, 5, 6 } } },
};
} // namespace Crops

namespace Emotes
{
inline constexpr int CELL_PX = 16;
// The bubble with a water drop, shown over crops that need water.
inline constexpr int WATER_ROW = 7;
inline const std::vector<int> WATER_FRAMES = { 0, 1, 2, 3 };
inline constexpr uint32_t STEP_MS = 150;
// An empty bubble, shown over the animals with milk or eggs to pick up with
// the icon of what they made inside.
inline constexpr SheetRect EMPTY_BUBBLE{ 48, 0, 16, 16 };
// Where the icon goes inside the bubble (sheet px, from its top-left).
inline constexpr int BUBBLE_ICON_PX = 8;
inline constexpr int BUBBLE_ICON_TOP = 3;
} // namespace Emotes

// Dungeon traps and chests. Each frame is a whole file.
namespace Dungeon
{
inline constexpr SheetRect SPIKES{ 0, 0, 16, 16 };
// The flames come out of the wall and cover the tile next to it: one sheet
// goes down, the other one to the right.
inline constexpr SheetRect FLAME_DOWN{ 0, 0, 16, 32 };
inline constexpr SheetRect FLAME_SIDE{ 0, 0, 32, 16 };
inline constexpr SheetRect OPEN_CHEST{ 0, 0, 16, 16 };
// How the flame is drawn for each direction: which sheet, whether it is
// mirrored, and where it starts, in tiles from the wall.
struct FlameLook {
	bool side;
	bool flip;
	bool flip_vertical;
	SheetPoint offset_tiles;
};
inline const std::map<common::Direction, FlameLook> FLAME_LOOKS = {
	{ common::Direction::DOWN, { false, false, false, { 0, 0 } } },
	{ common::Direction::UP, { false, false, true, { 0, -1 } } },
	{ common::Direction::RIGHT, { true, false, false, { 0, 0 } } },
	{ common::Direction::LEFT, { true, true, false, { -1, 0 } } },
};
// Index in Sheets::FLAMES_DOWN / FLAMES_SIDE of each frame of the flame.
inline const std::vector<int> FLAME_FRAMES = { 0, 1 };
inline constexpr uint32_t FLAME_STEP_MS = 120;
} // namespace Dungeon

// Gold coin shown when the player gets gold. Each frame is a whole file.
namespace Coin
{
inline constexpr SheetRect FRAME{ 0, 0, 16, 16 };
// Index in Sheets::COINS of each frame of the spin.
inline const std::vector<int> FRAMES = { 0, 1, 2, 3 };
inline constexpr uint32_t STEP_MS = 100;
} // namespace Coin

// Farm animals. Every row of a sheet faces one way and its columns are the
// walking frames.
namespace Animals
{
struct Facing {
	int row;
	bool flip;
};

struct Look {
	std::string sheet;
	int cell_px;
	std::map<common::Direction, Facing> facings;
};

inline const std::vector<int> WALK_FRAMES = { 0, 1, 2, 3 };
// Column shown while the animal stands still.
inline constexpr int STANDING_FRAME = 0;
inline constexpr uint32_t STEP_MS = 150;

inline const std::map<std::string, Look> LOOKS = {
	{ "cow",
	  { Sheets::COW,
	    32,
	    { { common::Direction::UP, { 2, false } },
	      { common::Direction::DOWN, { 0, false } },
	      { common::Direction::LEFT, { 1, true } },
	      { common::Direction::RIGHT, { 1, false } } } } },
	{ "chicken",
	  { Sheets::CHICKEN,
	    16,
	    { { common::Direction::UP, { 1, false } },
	      { common::Direction::DOWN, { 6, false } },
	      { common::Direction::LEFT, { 3, false } },
	      { common::Direction::RIGHT, { 1, false } } } } },
};
// Empty rows above the head in the cells of each animal (sheet px), so the
// bubble sits on the head instead of on top of the cell.
inline const std::map<std::string, int> HEAD_TOP = {
	{ "cow", 10 },
	{ "chicken", 0 },
};
// What each animal makes, as the id of the item.
inline const std::map<std::string, std::string> PRODUCT_OF = {
	{ "cow", "milk" },
	{ "chicken", "egg" },
};
} // namespace Animals

namespace Floors
{
inline constexpr SheetRect GRASS{ 0, 304, 16, 16 };
inline constexpr SheetRect SAND{ 0, 528, 32, 32 };
inline constexpr SheetRect STONE{ 160, 784, 32, 32 };
inline constexpr SheetRect DIRT{ 128, 496, 32, 32 };
inline constexpr SheetRect WOOD{ 64, 496, 32, 32 };
} // namespace Floors

namespace WorldMap
{
struct PointIcon {
	std::string sheet;
	SheetRect rect;
};
// Drawn over the points of interest shown with an icon.
inline const std::map<PointOfInterestKind, PointIcon> POINT_ICONS = {
	{ PointOfInterestKind::DungeonEntrance,
	  { Sheets::MINE_MARKER, { 0, 0, 16, 16 } } },
};
} // namespace WorldMap
} // namespace SpriteSizes

namespace HudStyle
{
// Pixel font: crisp only at multiples of 16 px. At 48, each pixel of the font
// is as big as a pixel of the HUD sprites (Tiles::SCALE).
inline const std::string FONT = "fonts/m5x7/m5x7.ttf";
inline const std::string CHAT_FONT = "fonts/pixel_operator/pixeloperator.ttf";
inline constexpr int FONT_PX = 48;
inline constexpr int CHAT_FONT_PX = 28;
inline constexpr int QUALITY_STAR_PX = 8;

// Day 1 of every season is a Monday, like in the original game.
inline const std::array<std::string, 7> WEEKDAYS = { "Mon.", "Tue.", "Wed.",
						     "Thu.", "Fri.", "Sat.",
						     "Sun." };

inline const SDL2pp::Color TEXT(86, 22, 12);
inline const SDL2pp::Color CHAT_TEXT(230, 230, 210);
// Messages that confirm something went well, like a copied code.
inline const SDL2pp::Color SUCCESS_TEXT(40, 130, 40);
inline const SDL2pp::Color HEALTH(200, 40, 40);
inline const SDL2pp::Color ENERGY(90, 180, 60);

inline const SDL2pp::Color QUANTITY_TEXT(255, 250, 235);
inline const SDL2pp::Color QUANTITY_OUTLINE(40, 16, 6);
inline constexpr int QUANTITY_OUTLINE_PX = 2;
inline constexpr int QUANTITY_FONT_PX = 32;

inline const SDL2pp::Color GOLD_GAIN(255, 214, 70);
// Items of the community center that were not donated yet.
inline const SDL2pp::Color MISSING_ITEM(90, 90, 90);

inline constexpr int BORDER_PX =
	SpriteSizes::Hud::PANEL_BORDER_PX * Tiles::SCALE;
} // namespace HudStyle

namespace ModalText
{
inline const std::string GIFT_TITLE = "Gift";
// Goes between the name of the sender and the item.
inline const std::string GIFT_BODY = " wants to give you ";
inline const std::string GAME_COMPLETED_TITLE = "Congratulations!";
inline const std::string GAME_COMPLETED_BODY =
	"You completed the community center!";
inline const std::string SLEEP_TITLE = "Go to sleep?";
inline const std::string SLEEP_BODY = "The day ends when everyone is asleep";
inline const std::string CODE_TITLE = "Invite code: ";
// Shown below the code once the copy button is clicked.
inline const std::string CODE_COPIED = "Code copied to clipboard!";
} // namespace ModalText

namespace SleepText
{
inline const std::string WAITING = "Waiting for other players...";
} // namespace SleepText

namespace SleepStyle
{
inline const SDL2pp::Color BACKGROUND(0, 0, 0);
// Over the world while waiting; the new day goes all black.
inline constexpr uint8_t WAITING_ALPHA = 200;
inline constexpr uint8_t BLACK_ALPHA = 255;
// Parts of the new day fade, from 0 to 1: it gets black until FADE_IN_END,
// stays black until FADE_OUT_START, and then the world shows again.
inline constexpr double FADE_IN_END = 0.4;
inline constexpr double FADE_OUT_START = 0.6;
} // namespace SleepStyle

namespace CommunityText
{
inline const std::string TITLE = "Community Center";
// Shown until the server sends the sets, when the player visits the center.
inline const std::string NO_DATA =
	"Visit the community center to see the bundles";
// Nothing is shown: the grey icons already say what is missing. A set that
// is ready shows the claim button instead.
inline const std::string IN_PROGRESS = "";
inline const std::string CLAIMED = "Claimed";
inline const std::string CLAIM = "Claim";
// Shown next to the progress of the combat requirements. Short, so the line
// still fits with the claim button.
inline const std::map<CommunityKillCondition, std::string> CONDITIONS = {
	{ CommunityKillCondition::None, "" },
	{ CommunityKillCondition::ConsecutiveRooms, "in a row" },
	{ CommunityKillCondition::SamePair, "pair" },
	{ CommunityKillCondition::SameGroup, "group" },
	{ CommunityKillCondition::NoDamageInRoom, "no hit" },
};
} // namespace CommunityText

namespace MenuText
{
inline const std::string TITLE = "Menu";
// Text of each button.
inline const std::map<MenuOption, std::string> OPTIONS = {
	{ MenuOption::SETTINGS, "Settings" },
	{ MenuOption::MULTIPLAYER_CODE, "Multiplayer code" },
	{ MenuOption::EXIT, "Exit game" },
};
} // namespace MenuText

namespace SettingsText
{
inline const std::string TITLE = "Settings";
// Name of each volume row.
inline const std::string MUSIC = "Music";
inline const std::string EFFECTS = "Sound";
// Buttons at each side of the value.
inline const std::string LOWER = "-";
inline const std::string RAISE = "+";
inline const std::string PERCENT = "%";
} // namespace SettingsText

namespace WorldStyle
{
inline const SDL2pp::Color BACKGROUND(0, 0, 0);
// Night: a dark blue over the world, from dusk to full night.
inline const SDL2pp::Color NIGHT_COLOR(10, 10, 50);
inline constexpr int NIGHT_MAX_ALPHA = 140;
inline constexpr int DUSK_START_HOUR = 18;
inline constexpr int NIGHT_FULL_HOUR = 22;
inline constexpr int DAY_START_HOUR = 6;
} // namespace WorldStyle

namespace Layout
{
// Space between the HUD and the edges of the window.
inline constexpr int SCREEN_MARGIN_PX = 10;

namespace World
{
// How far (in tiles) beyond the view the camera looks for things to draw.
inline constexpr int SEARCH_MARGIN_TILES = 2;
} // namespace World

namespace Mining
{
inline constexpr int ROCK_W_PX = Tiles::PX_PER_TILE;
inline constexpr int ROCK_H_PX = ROCK_W_PX * SpriteSizes::OreRocks::GOLD.h /
				 SpriteSizes::OreRocks::GOLD.w;
inline constexpr int ROCK_OFFSET_X_PX = (Tiles::PX_PER_TILE - ROCK_W_PX) / 2;
} // namespace Mining

namespace Hotbar
{
inline constexpr int SLOT_PX = SpriteSizes::Hud::SLOT_PX;
inline constexpr int GAP_PX = 0;
inline constexpr int ICON_PX = Tiles::PX_PER_TILE;
inline constexpr int QUANTITY_MARGIN_PX = 6;
inline constexpr int STAR_PX = HudStyle::QUALITY_STAR_PX * Tiles::SCALE;
inline constexpr int STAR_MARGIN_PX = 6;
} // namespace Hotbar

namespace Clock
{
inline constexpr int DAY_START_MINUTES = 6 * 60;
inline constexpr int DAY_LENGTH_MINUTES = 20 * 60;
inline constexpr double HAND_START_DEG = 180.0;
inline constexpr double HAND_SWEEP_DEG = 180.0;
} // namespace Clock

namespace Vitals
{
inline constexpr int BAR_GAP_PX = 6;
inline constexpr int BAR_W = SpriteSizes::Hud::HEALTH_BAR.w * Tiles::SCALE;
inline constexpr int BAR_H = SpriteSizes::Hud::HEALTH_BAR.h * Tiles::SCALE;
} // namespace Vitals

namespace Chat
{
inline constexpr int WIDTH_PX = 640;
inline constexpr int PADDING_PX = 12;
inline constexpr int LINE_GAP_PX = 0;
inline constexpr int LINE_HEIGHT_PX = HudStyle::CHAT_FONT_PX + LINE_GAP_PX;
inline const std::string EMPTY_INPUT = "|";
// How long a message stays on screen while the chat is closed.
inline constexpr std::chrono::milliseconds MESSAGE_VISIBLE{ 5000 };
} // namespace Chat

namespace Modal
{
// Space between the edge of the panel and the text: the border plus a gap.
inline constexpr int PADDING_PX = HudStyle::BORDER_PX + 16;
inline constexpr int LINE_GAP_PX = 8;
inline constexpr int BUTTON_PX = 16 * Tiles::SCALE;
inline constexpr int BUTTON_GAP_PX = 24;
} // namespace Modal

namespace Community
{
// Space between the edge of the panel and the text: the border plus a gap.
inline constexpr int PADDING_PX = HudStyle::BORDER_PX + 16;
// Between the title and the first set.
inline constexpr int TITLE_GAP_PX = 16;
// Between one set and the next one.
inline constexpr int ROW_GAP_PX = 12;
// Between the name of a set and its state.
inline constexpr int COLUMN_GAP_PX = 48;
// The panel doesn't get narrower than this (it fits in a 960 px window), so
// it keeps its size when a claim button shows up or goes away.
inline constexpr int MIN_CONTENT_WIDTH_PX = 876;
// Each item a set asks for: a slot with the icon, and the progress next to
// it. Smaller than the hotbar, so the five sets fit in the window.
inline constexpr int CELL_PX = 48;
inline constexpr int ICON_PX = 2 * Tiles::TILE_PX;
// Between the name of the set and its items.
inline constexpr int ITEMS_GAP_PX = 6;
// Between a slot and its progress.
inline constexpr int PROGRESS_GAP_PX = 6;
// Between one item and the next one.
inline constexpr int ITEM_GAP_PX = 24;
// Quality asked (bottom left) and tick when done (top right), in the corners
// of the slot. Twice the size of their sprites.
inline constexpr int STAR_PX = 2 * HudStyle::QUALITY_STAR_PX;
inline constexpr int CHECK_W_PX = 2 * SpriteSizes::Hud::CHECK.w;
inline constexpr int CHECK_H_PX = 2 * SpriteSizes::Hud::CHECK.h;
inline constexpr int MARK_MARGIN_PX = 2;
// Claim button: at the end of the line of items, as tall as the slots.
// Space between the button and the last item, and between its border and
// the text.
inline constexpr int CLAIM_GAP_PX = 24;
inline constexpr int BUTTON_PAD_X_PX = 20;
} // namespace Community

// "+N" with a coin that rises over the player when they get gold.
namespace GoldPopup
{
inline constexpr int COIN_PX = SpriteSizes::Coin::FRAME.w * Tiles::SCALE;
// Between the coin and the number.
inline constexpr int GAP_PX = 2;
// Between the head of the player and the popup when it appears.
inline constexpr int HEAD_GAP_PX = 4;
inline constexpr int RISE_PX = 48;
inline constexpr uint64_t DURATION_MS = 1200;
} // namespace GoldPopup

// Name of the player the mouse is over, above their head.
namespace NameTag
{
// Between the head of the player and the name.
inline constexpr int HEAD_GAP_PX = 4;
} // namespace NameTag

// Pause menu: a title over a column of buttons, centered on the screen.
namespace Menu
{
// Space between the edge of the panel and its content: the border plus a gap.
inline constexpr int PADDING_PX = HudStyle::BORDER_PX + 16;
// One button per MenuOption.
inline constexpr std::size_t BUTTON_COUNT = 3;
inline constexpr int BUTTON_W_PX = 420;
inline constexpr int BUTTON_H_PX = 72;
// Between the title and the first button, and between buttons.
inline constexpr int GAP_PX = 16;
} // namespace Menu

// Settings: a title over one row per volume, "Music  [-] 80% [+]",
// and the OK button below, centered on the screen.
namespace Settings
{
inline constexpr int PADDING_PX = HudStyle::BORDER_PX + 16;
// Music and Sound.
inline constexpr std::size_t ROW_COUNT = 2;
inline constexpr int ROW_H_PX = 72;
// Space for the name of the row and for "100%".
inline constexpr int LABEL_W_PX = 200;
inline constexpr int VALUE_W_PX = 120;
// The - and + buttons are as big as the OK one.
inline constexpr int BUTTON_PX = Modal::BUTTON_PX;
// Between the title, the rows and the OK button.
inline constexpr int GAP_PX = 16;
// How much each - and + press changes a volume.
inline constexpr int STEP_PERCENT = 10;
} // namespace Settings

// Open chest: its slots in a grid, and the player's inventory below.
namespace Chest
{
inline constexpr int PADDING_PX = HudStyle::BORDER_PX + 16;
inline constexpr int SLOT_PX = Hotbar::SLOT_PX;
inline constexpr int COLUMNS = 10;
// Between the chest and the inventory.
inline constexpr int GAP_PX = 16;
// Right of the inventory, as big as the OK of the dialogs.
inline constexpr int OK_PX = Modal::BUTTON_PX;
} // namespace Chest

} // namespace Layout

#endif // __VIEW_CONSTANTS_H__
