#include "resources.h"

#include "client/src/view/constants/sheets.h"
#include "client/src/view/constants/sprite_sizes.h"
#include "client/src/view/constants/style.h"

std::vector<std::string> Resources::loose_sheets() const
{
	return {
		Sheets::FARMER,	   Sheets::HAIRSTYLES,	  Sheets::SHIRTS,
		Sheets::PANTS,	   Sheets::HATS,	  Sheets::ACCESSORIES,
		Sheets::TOOLS,	   Sheets::WEAPONS,	  Sheets::HUD_PANELS,
		Sheets::HUD_SLOTS, Sheets::QUALITY_STARS, Sheets::CHECK,
		Sheets::GROUND,	   Sheets::CROPS,	  Sheets::ITEMS,
		Sheets::ORE,	   Sheets::CHAT,	  Sheets::EMOTES,
		Sheets::COW,	   Sheets::CHICKEN,	  Sheets::EGG,
		Sheets::MILK,	   Sheets::CRAFTABLES,	  Sheets::MINE_MARKER,
	};
}

std::vector<std::string> Resources::map_sheets() const
{
	std::vector<std::string> sheets;
	for (const auto &[map_sheet, path] : Sheets::MAP) {
		sheets.push_back(path);
	}
	return sheets;
}

std::vector<std::string> Resources::enemy_sheets() const
{
	std::vector<std::string> sheets;
	for (const auto &[kind, look] : SpriteSizes::Enemies::LOOKS) {
		for (const auto &[pose, strip] : look.strips) {
			sheets.push_back(strip.sheet);
		}
	}
	sheets.push_back(SpriteSizes::Enemies::BLOOD);
	return sheets;
}

std::vector<std::string> Resources::dungeon_sheets() const
{
	std::vector<std::string> sheets = { Sheets::SPIKES_UP,
					    Sheets::SPIKES_DOWN,
					    Sheets::OPEN_CHEST };
	sheets.insert(sheets.end(), Sheets::FLAMES_DOWN.begin(),
		      Sheets::FLAMES_DOWN.end());
	sheets.insert(sheets.end(), Sheets::FLAMES_SIDE.begin(),
		      Sheets::FLAMES_SIDE.end());
	sheets.insert(sheets.end(), Sheets::COINS.begin(), Sheets::COINS.end());
	return sheets;
}

void Resources::load_all(TextureManager &textures,
			 const std::vector<std::string> &sheets) const
{
	for (const std::string &sheet : sheets) {
		textures.load(sheet);
	}
}

void Resources::load_fonts(FontManager &fonts) const
{
	fonts.load(HudStyle::FONT, HudStyle::FONT_PX);
	fonts.load(HudStyle::FONT, HudStyle::QUANTITY_FONT_PX);
	fonts.load(HudStyle::CHAT_FONT, HudStyle::CHAT_FONT_PX);
}

void Resources::init(TextureManager &textures, FontManager &fonts) const
{
	load_all(textures, loose_sheets());
	load_all(textures, map_sheets());
	load_all(textures, enemy_sheets());
	load_all(textures, dungeon_sheets());
	load_fonts(fonts);
}
