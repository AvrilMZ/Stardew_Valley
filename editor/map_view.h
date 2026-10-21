#ifndef EDITOR_MAP_VIEW_H_
#define EDITOR_MAP_VIEW_H_

#include <QWidget>
#include "map.h"
#include "assets_manager.h"
#include <QString>
#include <QRect>
#include <QMouseEvent>
#include <map>
#include <tuple>
#include <QPixmap>

#define TILE_SIZE 16

using SpriteKey = std::tuple<TilesetType, int, int>;

class MapView : public QWidget {
	Q_OBJECT
    private:
	Map *map;
	AssetsManager &assetsManager;
	Tile selectedTile;
	std::map<std::tuple<TilesetType, int, int>, QPixmap> sprites;

	/*
    * Actualizamos el tamaño del mapa
    */
	void updateMapSize();

    protected:
	/*
    * Dibujamos el mapa en pantalla
    */
	void paintEvent(QPaintEvent *event) override;

	/*
    * Pintamos el tile donde se hizo click por la opción dada
    */
	void mousePressEvent(QMouseEvent *event) override;

    public:
	/*
    * Creamos el mapa que se muestra en pantalla
    */
	explicit MapView(Map *map, AssetsManager &assetsManager);

	/*
    * Seteamos un nuevo mapa
    */
	void setMap(Map &newMap);

	/*
    * Cambia el tile que se colocará al hacer click
    */
	void setSelectedTile(const Tile &tile);

	/*
    * Devuelve el sprite del tile
    */
	const QPixmap *getSprite(Tile &tile) const;

	/*
    * Agrega un tile asociado a su sprite
    */
	void addSprite(const Tile &tile, const QPixmap &pixMap);

	/*
    * Actualiza la representación visual del mapa.
    */
	void refresh();
};

#endif // EDITOR_MAP_VIEW_H_
