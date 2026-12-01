#include "item_catalog.h"

#include "client/src/view/sprite_layout.h"

namespace ItemIcons = SpriteSizes::ItemIcons;

ItemCatalog::ItemCatalog(SpriteFactory &factory)
	: factory(factory)
	, ICONS({
		  { "hoe", { Sheets::TOOLS, ItemIcons::HOE } },
		  { "shovel", { Sheets::TOOLS, ItemIcons::HOE } },
		  { "watering_can",
		    { Sheets::TOOLS, ItemIcons::WATERING_CAN } },
		  { "pickaxe", { Sheets::TOOLS, ItemIcons::PICKAXE } },
		  { "sword", { Sheets::WEAPONS, ItemIcons::SWORD } },
		  { "strawberry_seed",
		    { Sheets::ITEMS, ItemIcons::STRAWBERRY_SEED } },
		  { "green_onion_seed",
		    { Sheets::ITEMS, ItemIcons::GREEN_ONION_SEED } },
		  { "potato_seed", { Sheets::ITEMS, ItemIcons::POTATO_SEED } },
		  { "pumpkin_seed",
		    { Sheets::ITEMS, ItemIcons::PUMPKIN_SEED } },
		  { "strawberry", { Sheets::ITEMS, ItemIcons::STRAWBERRY } },
		  { "green_onion", { Sheets::ITEMS, ItemIcons::GREEN_ONION } },
		  { "potato", { Sheets::ITEMS, ItemIcons::POTATO } },
		  { "pumpkin", { Sheets::ITEMS, ItemIcons::PUMPKIN } },
		  { "silver", { Sheets::ORE, ItemIcons::SILVER } },
		  { "coal", { Sheets::ORE, ItemIcons::COAL } },
		  { "lapis_lazuli", { Sheets::ORE, ItemIcons::LAPIS_LAZULI } },
		  { "gold", { Sheets::ORE, ItemIcons::GOLD } },
		  { "egg", { Sheets::EGG, ItemIcons::EGG } },
		  { "milk", { Sheets::MILK, ItemIcons::MILK } },
		  { "chicken", { Sheets::CHICKEN, ItemIcons::CHICKEN } },
		  { "chest", { Sheets::CRAFTABLES, ItemIcons::CHEST } },
		  { "chair", { Sheets::FURNITURE, ItemIcons::CHAIR } },
		  { "lamp", { Sheets::FURNITURE, ItemIcons::LAMP } },
		  { "house_plant",
		    { Sheets::FURNITURE, ItemIcons::HOUSE_PLANT } },
		  { "small_plant",
		    { Sheets::FURNITURE, ItemIcons::SMALL_PLANT } },
		  { "fern", { Sheets::FURNITURE, ItemIcons::FERN } },
		  { "potted_cactus",
		    { Sheets::FURNITURE, ItemIcons::POTTED_CACTUS } },
		  { "bonsai", { Sheets::FURNITURE, ItemIcons::BONSAI } },
		  { "potted_pine",
		    { Sheets::FURNITURE, ItemIcons::POTTED_PINE } },
		  { "cactus", { Sheets::FURNITURE, ItemIcons::CACTUS } },
		  { "palm", { Sheets::FURNITURE, ItemIcons::PALM } },
		  { "sunflower", { Sheets::FURNITURE, ItemIcons::SUNFLOWER } },
		  { "sunflower_vase",
		    { Sheets::FURNITURE, ItemIcons::SUNFLOWER_VASE } },
		  { "skeleton_statue",
		    { Sheets::FURNITURE, ItemIcons::SKELETON_STATUE } },
		  { "tiki_statue",
		    { Sheets::FURNITURE, ItemIcons::TIKI_STATUE } },
		  { "christmas_tree",
		    { Sheets::FURNITURE, ItemIcons::CHRISTMAS_TREE } },
		  { "birdhouse", { Sheets::FURNITURE, ItemIcons::BIRDHOUSE } },
		  { "coat_rack", { Sheets::FURNITURE, ItemIcons::COAT_RACK } },
		  { "globe", { Sheets::FURNITURE, ItemIcons::GLOBE } },
		  { "crystal", { Sheets::FURNITURE, ItemIcons::CRYSTAL } },
		  { "street_lamp",
		    { Sheets::FURNITURE, ItemIcons::STREET_LAMP } },
		  { "table_lamp",
		    { Sheets::FURNITURE, ItemIcons::TABLE_LAMP } },
		  { "lantern", { Sheets::FURNITURE, ItemIcons::LANTERN } },
		  { "mushroom_lamp",
		    { Sheets::FURNITURE, ItemIcons::MUSHROOM_LAMP } },
	  })
{
}

bool ItemCatalog::has_icon(const std::string &item_id) const
{
	return ICONS.find(item_id) != ICONS.end();
}

Sprite ItemCatalog::icon(const std::string &item_id) const
{
	const ItemIcon &icon = ICONS.at(item_id);
	return factory.from_rect(icon.sheet,
				 SDL2pp::Rect(icon.rect.x, icon.rect.y,
					      icon.rect.w, icon.rect.h));
}
