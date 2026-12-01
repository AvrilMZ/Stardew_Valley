#include "character_options.h"
#include <algorithm>
#include <iterator>
#include <vector>
#include <QString>
#include <QPainter>
#include <QPixmap>
#include <QImage>
#include <QTransform>
#include <stdexcept>
#include <utility>

CharacterOptions::CharacterOptions()
{
	loadSprites();
}

void CharacterOptions::createOption(CustomType type, const QRect &rect,
				    const QPoint &destination)
{
	sprites.push_back({ type, FarmerBaseType::NONE, rect, destination });
}

template <std::size_t N>
void CharacterOptions::createOptions(CustomType type,
				     const ClothesSheets::Sheet &sheet,
				     const std::array<int, N> &picks, int width,
				     int height)
{
	for (int pick : picks) {
		int x = (pick % sheet.columns) * sheet.step_x;
		int y = (pick / sheet.columns) * sheet.step_y;
		createOption(type, QRect(x, y, width, height), QPoint(x, y));
	}
}

void CharacterOptions::loadOptions(const SpriteAsset &asset)
{
	switch (asset.type) {
	case FARMER_BASE:
		sprites.push_back({ FARMER_BASE, FarmerBaseType::BODY,
				    QRect(0, 0, 16, 32), QPoint(0, 0) });
		sprites.push_back({ FARMER_BASE, FarmerBaseType::ARMS,
				    QRect(96, 0, 16, 32), QPoint(0, 0) });
		break;
	case HAIR:
		createOptions(HAIR, ClothesSheets::HAIR,
			      ClothesSheets::HAIR_PICKS, HAIR_WIDTH,
			      HAIR_HEIGHT);
		break;
	case SHIRTS:
		createOptions(SHIRTS, ClothesSheets::SHIRT,
			      ClothesSheets::SHIRT_PICKS, SHIRT_WIDTH,
			      SHIRT_HEIGHT);
		break;
	case PANTS:
		createOptions(PANTS, ClothesSheets::PANTS,
			      ClothesSheets::PANTS_PICKS, PANTS_WIDTH,
			      PANTS_HEIGHT);
		break;
	case HATS:
		createOptions(HATS, ClothesSheets::HAT,
			      ClothesSheets::HAT_PICKS, HAT_WIDTH, HAT_HEIGHT);
		break;
	case ACCESSORIES:
		createOptions(ACCESSORIES, ClothesSheets::ACCESSORY,
			      ClothesSheets::ACCESSORY_PICKS, ACCESORIES_WIDTH,
			      ACCESORIES_HEIGHT);
		break;
	default:
		break;
	}
}

void CharacterOptions::loadSprites()
{
	std::vector<SpriteAsset> spritesAssets = {
		{ FARMER_BASE,
		  ":/img/character/stardewvalley_character_farmer_base.png",
		  {} },
		{ HAIR,
		  ":/img/character/stardewvalley_character_hairstyles.png",
		  {} },
		{ SHIRTS,
		  ":/img/character/stardewvalley_character_shirts.png",
		  {} },
		{ PANTS,
		  ":/img/character/stardewvalley_character_pants.png",
		  {} },
		{ HATS, ":/img/character/stardewvalley_character_hats.png", {} },
		{ ACCESSORIES,
		  ":/img/character/stardewvalley_character_accessories.png",
		  {} }
	};
	for (SpriteAsset &sprite : spritesAssets) {
		sprite.pixmap.load(sprite.path);
		if (sprite.pixmap.isNull()) {
			throw std::runtime_error("No se pudo cargar el asset");
		}
		assets.push_back(std::move(sprite));
	}
	for (const SpriteAsset &asset : assets) {
		loadOptions(asset);
	}
	return;
}

const QPixmap &CharacterOptions::getSpritesheet(CustomType type) const
{
	auto found = std::find_if(assets.begin(), assets.end(),
				  [type](const SpriteAsset &asset) {
					  return asset.type == type;
				  });
	if (found == assets.end()) {
		throw std::runtime_error("No se encontro el spritesheet");
	}
	return found->pixmap;
}

CharacterAppearance CharacterOptions::getCharacterAppearance() const
{
	return appearance;
}

void CharacterOptions::setCustomization(
	const Customization::Appearance &customization)
{
	appearance.hairIndex = static_cast<int>(customization.hair);
	appearance.shirtIndex = static_cast<int>(customization.shirt);
	appearance.pantsIndex = static_cast<int>(customization.pants);
	if (customization.hat == Customization::Hat::NONE) {
		appearance.hatIndex = -1;
	} else {
		appearance.hatIndex = static_cast<int>(customization.hat) - 1;
	}
	if (customization.accessory == Customization::Accessory::NONE) {
		appearance.accessoryIndex = -1;
	} else {
		appearance.accessoryIndex =
			static_cast<int>(customization.accessory) - 1;
	}
	appearance.hairColor = QColor(customization.hair_color.r,
				      customization.hair_color.g,
				      customization.hair_color.b);
	auto setSprite = [this](CustomType type, int index, QRect &rect) {
		if (index < 0) {
			rect = QRect();
			return;
		}
		const auto sprites = getSprites(type);
		if (index >= static_cast<int>(sprites.size())) {
			return;
		}
		rect = sprites[index].sourceRect;
	};
	setSprite(HAIR, appearance.hairIndex, appearance.hair);
	setSprite(SHIRTS, appearance.shirtIndex, appearance.shirt);
	setSprite(PANTS, appearance.pantsIndex, appearance.pants);
	setSprite(HATS, appearance.hatIndex, appearance.hats);
	setSprite(ACCESSORIES, appearance.accessoryIndex,
		  appearance.accessories);
}

const std::vector<CroppedSprite>
CharacterOptions::getSprites(CustomType type) const
{
	std::vector<CroppedSprite> result;
	std::copy_if(sprites.begin(), sprites.end(), std::back_inserter(result),
		     [type](const CroppedSprite &sprite) {
			     return sprite.type == type;
		     });
	return result;
}

QPixmap CharacterOptions::getSprite(CustomType type, int x, int y, int width,
				    int height) const
{
	return (getSpritesheet(type)).copy(x, y, width, height);
}

QPixmap CharacterOptions::colorizeHair(const QPixmap &hair,
				       const QColor &color) const
{
	QImage image = hair.toImage().convertToFormat(QImage::Format_ARGB32);
	for (int y = 0; y < image.height(); y++) {
		for (int x = 0; x < image.width(); x++) {
			QColor pixel = image.pixelColor(x, y);
			if (pixel.alpha() == 0)
				continue;
			int gray = pixel.red();
			pixel.setRed(color.red() * gray / 255);
			pixel.setGreen(color.green() * gray / 255);
			pixel.setBlue(color.blue() * gray / 255);
			image.setPixelColor(x, y, pixel);
		}
	}
	return QPixmap::fromImage(image);
}
