#ifndef __CHARACTER_OPTIONS_H__
#define __CHARACTER_OPTIONS_H__

#include <QPixmap>
#include <QRect>
#include <QPoint>
#include <vector>
#include <map>
#include <QString>
#include "utils.h"
#include "common/customization/appearance.h"

#define HAIR_WIDTH 16
#define HAIR_HEIGHT 20
#define SHIRT_WIDTH 8
#define SHIRT_HEIGHT 8
#define PANTS_WIDTH 16
#define PANTS_HEIGHT 32
#define HAT_WIDTH 20
#define HAT_HEIGHT 20
#define ACCESORIES_WIDTH 16
#define ACCESORIES_HEIGHT 16

class CharacterOptions {
private:
    std::vector<SpriteAsset> assets;
    std::vector<CroppedSprite> sprites;
    CharacterAppearance appearance;

    /*
    * Crea la opción pasada por parámetro
    */
    void createOption(CustomType type, const QRect& rect, const QPoint& destination);

    /*
    * Carga las opciones del pelo
    */
    void loadhairOptions();

    /*
    * Carga las opciones de las remeras
    */
    void loadShirtOptions();

    /*
    * Carga los sombreros
    */
    void loadHatsOptions();

    /*
    * Carga las opciones de accesorios
    */
    void loadAccesories();

    /*
    * Carga la opción de una de las categorías
    */
    void loadOptions(SpriteAsset& asset);

    /*
    * Carga los sprites de la costumización
    */
    void loadSprites();

public:
    /*
    * Crea las opciones de costumización
    */
    CharacterOptions();

    /*
    * Obtiene la apariencia del personaje
    */
    CharacterAppearance getCharacterAppearance() const;

    /*
    * Obtiene la apariencia seleccionada
    */
	Customization::Appearance getCustomization() const;

    /*
    * Seteamos la apariencia
    */
    void setCustomization(const Customization::Appearance &appearance);

    /*
    * Obtiene la imagen del asset  
    */
    const QPixmap& getSpritesheet(CustomType type) const;

    /*
    * Devuelve los sprites recortados
    */
    const std::vector<CroppedSprite> getSprites(CustomType type) const;

    /*
    * Obtiene el sprite dado por la imagen
    */
    QPixmap getSprite(CustomType type, int x, int y, int width, int height) const;

    /*
    * Cambio el color del pelo
    */
    QPixmap colorizeHair(const QPixmap& hair, const QColor& color) const;
};

#endif // __CHARACTER_OPTIONS_H__
