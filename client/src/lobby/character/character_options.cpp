#include "character_options.h"
#include <vector>
#include <QString>
#include <QPainter>
#include <QPixmap>

CharacterOptions::CharacterOptions()
{
    loadSprites();
}


void CharacterOptions::createOption(CustomType type, const QRect& down, const QRect& up, const QRect& left, const QRect& right, const QPoint& destination)
{
    SpriteOption option = {
        {type, FarmerBaseType::NONE, down, destination},
        {type, FarmerBaseType::NONE, up, destination},
        {type, FarmerBaseType::NONE, left, destination},
        {type, FarmerBaseType::NONE, right, destination}
    };
    options[type].push_back(option);
}

void CharacterOptions::loadOptions(SpriteAsset& asset) {
    switch (asset.type){
    case FARMER_BASE:
        sprites.push_back({FARMER_BASE, FarmerBaseType::BODY, QRect(0, 0, 16, 32), QPoint(0, 0)});
        sprites.push_back({FARMER_BASE, FarmerBaseType::ARMS, QRect(96, 0, 16, 32), QPoint(0, 0)});
        break;
    case HAIR:
        createOption(
            HAIR, QRect(0, 0, 16, 12), QRect(/* up */),
            QRect(/* left */), QRect(/* right */), QPoint(0, 0));
        break;
    case SHIRTS:
        createOption(SHIRTS, QRect(0, 0, 8, 8), QRect(/* up */),
            QRect(/* left */), QRect(/* right */), QPoint(0, 0));
        createOption(SHIRTS, QRect(8, 0, 8, 8), QRect(/* up */),
            QRect(/* left */), QRect(/* right */), QPoint(0, 0));
        break;
    case PANTS:
        createOption(PANTS, QRect(0, 0, 16, 32), QRect(/* up */),
            QRect(/* left */), QRect(/* right */), QPoint(0, 0));
        
        break;
    case HATS:
        createOption(HATS, QRect(0, 0, 16, 20), QRect(/* up */),
            QRect(/* left */), QRect(/* right */), QPoint(0, 0));
        break;
    case ACCESSORIES:
        createOption(ACCESSORIES, 
            QRect(0, 0, 20, 20), QRect(/* up */),
            QRect(/* left */), QRect(/* right */), QPoint(0, 0));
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

const std::vector<CroppedSprite>& CharacterOptions::getSprites(CustomType type) const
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

const SpriteOption& CharacterOptions::getOption(CustomType type,size_t index) const
{
    return getOptions(type).at(index);
}

const std::vector<SpriteOption>& CharacterOptions::getOptions(CustomType type) const
{
    auto it = options.find(type);
    if (it == options.end()) {
        throw std::runtime_error("No hay opciones para este tipo");
    }
    return it->second;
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
