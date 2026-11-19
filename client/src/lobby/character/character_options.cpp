#include "character_options.h"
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


void CharacterOptions::createOption(CustomType type, const QRect& rect, const QPoint& destination)
{
    sprites.push_back({type, FarmerBaseType::NONE, rect, destination});
}

void CharacterOptions::loadhairOptions() {
    for (int x = 0; x < 256; x+= HAIR_WIDTH) {
        createOption(HAIR, QRect(x, 0, HAIR_WIDTH, HAIR_HEIGHT), QPoint(x, 0));
    }
}

void CharacterOptions::loadShirtOptions() {
    for (int x = 0; x < 128; x+= SHIRT_WIDTH) {
        createOption(SHIRTS, QRect(x, 0, SHIRT_WIDTH, SHIRT_HEIGHT), QPoint(x, 0));
    }
}

void CharacterOptions::loadHatsOptions() {
    createOption(HATS, QRect(0, 0, HAT_WIDTH, HAT_HEIGHT), QPoint(0, 0));
    for (int x = 0; x < 240; x += HAT_WIDTH) {
        createOption(HATS, QRect(x, 240, HAT_WIDTH, HAT_HEIGHT), QPoint(x, 240));
    }
}

void CharacterOptions::loadAccesories() {
    createOption(ACCESSORIES, QRect(0, 0, ACCESORIES_WIDTH, ACCESORIES_HEIGHT), QPoint(0, 0));
    createOption(ACCESSORIES, QRect(96, 0, ACCESORIES_WIDTH, ACCESORIES_HEIGHT), QPoint(96, 0));
    createOption(ACCESSORIES, QRect(0, 32, ACCESORIES_WIDTH, ACCESORIES_HEIGHT), QPoint(0, 32));
    createOption(ACCESSORIES, QRect(96, 32, ACCESORIES_WIDTH, ACCESORIES_HEIGHT), QPoint(96, 32));
    createOption(ACCESSORIES, QRect(0, 64, ACCESORIES_WIDTH, ACCESORIES_HEIGHT), QPoint(0, 64));
}

void CharacterOptions::loadOptions(SpriteAsset& asset) {
    switch (asset.type){
    case FARMER_BASE:
        sprites.push_back({FARMER_BASE, FarmerBaseType::BODY, QRect(0, 0, 16, 32), QPoint(0, 0)});
        sprites.push_back({FARMER_BASE, FarmerBaseType::ARMS, QRect(96, 0, 16, 32), QPoint(0, 0)});
        break;
    case HAIR:
        loadhairOptions();
        break;
    case SHIRTS:
        loadShirtOptions();
        break;
    case PANTS:
        createOption(PANTS, QRect(0, 0, PANTS_WIDTH, PANTS_HEIGHT), QPoint(0, 0));
        createOption(PANTS, QRect(960, 0, PANTS_WIDTH, PANTS_HEIGHT), QPoint(960, 0));
        createOption(PANTS, QRect(1152, 0, PANTS_WIDTH, PANTS_HEIGHT), QPoint(1152, 0));
        break;
    case HATS:
        loadHatsOptions();
        break;
    case ACCESSORIES:        
        loadAccesories();
        break;
    default:
        break;
    }
    
}

void CharacterOptions::loadSprites()
{
    std::vector<SpriteAsset> spritesAssets = {
        {FARMER_BASE, ":/img/Character/StardewValley_Character_Farmer_Base.png", {}},
        {HAIR, ":/img/Character/StardewValley_Character_Hairstyles.png", {}},
        {SHIRTS, ":/img/Character/StardewValley_Character_Shirts.png", {}},
        {PANTS, ":/img/Character/StardewValley_Character_Pants.png", {}}, 
        {HATS, ":/img/Character/StardewValley_Character_Hats.png", {}},
        {ACCESSORIES, ":/img/Character/StardewValley_Character_Accessories.png", {}}
    };
    for (SpriteAsset& sprite : spritesAssets) {
        sprite.pixmap.load(sprite.path);
        if (sprite.pixmap.isNull()) {
            throw std::runtime_error("No se pudo cargar el asset");
        }
        assets.push_back(std::move(sprite));
    }
    for (SpriteAsset& asset : assets) {
        loadOptions(asset);
    }
    return;
}

const QPixmap& CharacterOptions::getSpritesheet(CustomType type) const
{
    for (const SpriteAsset& asset : assets) {
        if (asset.type == type) {
            return asset.pixmap;
        }
    }
    throw std::runtime_error("No se encontro el spritesheet");
}

CharacterAppearance CharacterOptions::getCharacterAppearance() const
{
    return appearance;
}

Customization::Appearance CharacterOptions::getCustomization() const
{
	Customization::Accessory accessory;
	if (appearance.accessoryIndex == -1) {
		accessory = Customization::Accessory::NONE;
	} else {
		accessory = static_cast<Customization::Accessory>(
			appearance.accessoryIndex + 1);
	}
	Customization::Hat hat;
	if (appearance.hatIndex == -1) {
		hat = Customization::Hat::NONE;
	} else {
		hat = static_cast<Customization::Hat>(appearance.hatIndex + 1);
	}
	return { static_cast<Customization::Hair>(appearance.hairIndex),
		 static_cast<Customization::Shirt>(appearance.shirtIndex),
		 static_cast<Customization::Pants>(appearance.pantsIndex),
		 accessory,
		 hat,
		 { static_cast<uint8_t>(appearance.hairColor.red()),
		   static_cast<uint8_t>(appearance.hairColor.green()),
		   static_cast<uint8_t>(appearance.hairColor.blue()) } };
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
        appearance.accessoryIndex = static_cast<int>(customization.accessory) - 1;
    }
    appearance.hairColor = QColor(
        customization.hair_color.r,
        customization.hair_color.g,
        customization.hair_color.b
    );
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
    setSprite(ACCESSORIES, appearance.accessoryIndex, appearance.accessories);
}

const std::vector<CroppedSprite> CharacterOptions::getSprites(CustomType type) const
{
    std::vector<CroppedSprite> result;
    for (const CroppedSprite& sprite : sprites) {
        if (sprite.type == type) {
            result.push_back(sprite);
        }
    }
    return result;
}

QPixmap CharacterOptions::getSprite(CustomType type, int x, int y, int width, int height) const
{
    return (getSpritesheet(type)).copy(x, y, width, height);
}

QPixmap CharacterOptions::colorizeHair(const QPixmap& hair, const QColor& color) const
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
