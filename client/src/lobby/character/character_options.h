#ifndef __CHARACTER_OPTIONS_H__
#define __CHARACTER_OPTIONS_H__

#include <QPixmap>
#include <QRect>
#include <QPoint>
#include <vector>
#include <map>
#include <QString>
#include "utils.h"
#include "client/src/lobby/player_appearance.h"
#include "common/direction.h"


class CharacterOptions {
private:
    std::vector<SpriteAsset> assets;
    std::vector<CroppedSprite> sprites;
    CharacterAppearance appearance;
    std::map<CustomType, std::vector<SpriteOption>> options;

    /*
    * Crea la opción pasada por parámetro
    */
    void createOption(CustomType type, const QRect& down, const QRect& up, const QRect& left, const QRect& right, const QPoint& destination);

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
    CharacterAppearance getAppearance() const;

    /*
    * Obtiene la imagen del asset  
    */
    const QPixmap& getSpritesheet(CustomType type) const;

    /*
    * Devuelve los sprites recortados
    */
    const std::vector<CroppedSprite> &getSprites(CustomType type) const;

    /*
    * Obtiene las opciones del tipo de customización
    */
    const std::vector<SpriteOption>& getOptions(CustomType type) const;

    /*
    * Obtiene la opción pedida
    */
    const SpriteOption& getOption(CustomType type,size_t index) const;

    /*
    * Obtiene el sprite dado por la imagen
    */
    QPixmap getSprite(CustomType type, int x, int y, int width, int height) const;
    
    /*
    * Obtiene el sprite de una dirección dada
    */
    const CroppedSprite& getDirectionalSprite(const SpriteOption& option, Direction direction);

    /*
    * Cambio el color del pelo
    */
    QPixmap colorizeHair(const QPixmap& hair, const QColor& color) const;
};

#endif // __CHARACTER_OPTIONS_H__
