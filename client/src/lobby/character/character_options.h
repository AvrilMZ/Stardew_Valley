#ifndef __CHARACTER_OPTIONS_H__
#define __CHARACTER_OPTIONS_H__

#include <QPixmap>
#include <QRect>
#include <QPoint>
#include <vector>
#include <QString>
#include "utils.h"
#include "client/src/lobby/player_appearance.h"


class CharacterOptions {
private:
    std::vector<SpriteAsset> assets;
    std::vector<CroppedSprite> sprites;
    CharacterAppearance appearance;

    /*
    * Crea la opción pasada por parámetro
    */
    void createOption(CustomType type, FarmerBaseType typeFB, QRect source, QPoint destination);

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
    * Obtengo la apariencia serializada para el cliente
    */
    Appearance toAppearance(const CharacterAppearance& appearance) const;

    /*
    * Obtiene la apariencia del personaje
    */
    CharacterAppearance getAppearance() const;

    /*
    * Obtiene la imagen del asset  
    */
    const QPixmap& getSpritesheet(CustomType type) const;

    /*
    * Devuelve los sprites recortados
    */
    std::vector<CroppedSprite> getSprites(CustomType type) const;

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
