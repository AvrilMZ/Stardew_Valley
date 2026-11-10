#include "character_options.h"
#include <vector>
#include <QString>
#include <QPainter>
#include <QPixmap>

CharacterOptions::CharacterOptions()
{
    loadSprites();
}

void CharacterOptions::createOption(CustomType type, FarmerBaseType typeFB, QRect source, QPoint destination) {
    sprites.push_back({type, typeFB, source, destination});
}

void CharacterOptions::loadOptions(SpriteAsset& asset) {
    switch (asset.type){
    case FARMER_BASE:
        createOption(FARMER_BASE, FarmerBaseType::BODY,  QRect(0, 0, 16, 32), QPoint(0, 0));
        createOption(FARMER_BASE, FarmerBaseType::ARMS, QRect(96, 0, 16, 32), QPoint(0, 0));
        break;
    case HAIR:
        createOption(HAIR, FarmerBaseType::NONE,  
            QRect(0, 0, 16, 12), QPoint(0, 0));
        break;
    case SHIRTS:
        createOption(SHIRTS, FarmerBaseType::NONE,  
            QRect(0, 0, 8, 8), QPoint(0, 0));
        createOption(SHIRTS, FarmerBaseType::NONE,  
            QRect(8, 0, 8, 8), QPoint(8, 0));
        break;
    case PANTS:
        createOption(PANTS, FarmerBaseType::NONE,  
            QRect(0, 0, 16, 32), QPoint(0, 0));
        break;
    case HATS:
        createOption(HATS, FarmerBaseType::NONE,  
            QRect(0, 0, 16, 20), QPoint(0, 0));
        break;
    case ACCESSORIES:
        createOption(ACCESSORIES, FarmerBaseType::NONE,  
            QRect(0, 0, 20, 20), QPoint(0, 0));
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

CharacterAppearance CharacterOptions::getAppearance() const
{
    return appearance;
}

Appearance CharacterOptions::toAppearance(const CharacterAppearance& appearance) const
{
    return {
        {
            appearance.base.x(),
            appearance.base.y(),
            appearance.base.width(),
            appearance.base.height()
        },
        {
            appearance.arms.x(),
            appearance.arms.y(),
            appearance.arms.width(),
            appearance.arms.height()
        },
        {
            appearance.hair.x(),
            appearance.hair.y(),
            appearance.hair.width(),
            appearance.hair.height()
        },
        {
            appearance.shirt.x(),
            appearance.shirt.y(),
            appearance.shirt.width(),
            appearance.shirt.height()
        },
        {
            appearance.pants.x(),
            appearance.pants.y(),
            appearance.pants.width(),
            appearance.pants.height()
        },
        {
            appearance.hats.x(),
            appearance.hats.y(),
            appearance.hats.width(),
            appearance.hats.height()
        },
        {
            appearance.accessories.x(),
            appearance.accessories.y(),
            appearance.accessories.width(),
            appearance.accessories.height()
        },
        static_cast<uint8_t>(appearance.hairColor.red()),
        static_cast<uint8_t>(appearance.hairColor.green()),
        static_cast<uint8_t>(appearance.hairColor.blue())
    };
}

std::vector<CroppedSprite> CharacterOptions::getSprites(CustomType type) const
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
