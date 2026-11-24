#include "resources.h"

#include "view_constants.h"

// Add here every new sheet used on its own: drawing one that isn't loaded
// throws.
std::vector<std::string> Resources::loose_sheets() const
{
	return {
		Sheets::FARMER,	   Sheets::HAIRSTYLES,	  Sheets::SHIRTS,
		Sheets::PANTS,	   Sheets::HATS,	  Sheets::ACCESSORIES,
		Sheets::TOOLS,	   Sheets::WEAPONS,	  Sheets::HUD_PANELS,
		Sheets::HUD_SLOTS, Sheets::QUALITY_STARS, Sheets::GROUND,
		Sheets::CROPS,	   Sheets::ITEMS,	  Sheets::ORE,
		Sheets::CHAT,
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
	return sheets;
}

void Resources::load_all(TextureManager &textures,
			 const std::vector<std::string> &sheets) const
{
	for (const std::string &sheet : sheets) {
		textures.load(sheet);
	}
}

void Resources::init(TextureManager &textures) const
{
	load_all(textures, loose_sheets());
	load_all(textures, map_sheets());
	load_all(textures, enemy_sheets());
}
