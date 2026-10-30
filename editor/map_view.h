#ifndef EDITOR_MAP_VIEW_H_
#define EDITOR_MAP_VIEW_H_

#include <QWidget>
#include "map.h"
#include "sprite_sheet.h"
#include <QString>
#include <QRect>
#include <QMouseEvent>
#include <map>
#include <tuple>
#include <QPixmap>

class MapView : public QWidget {
	Q_OBJECT
    private:
	Map *map;
	SpriteSheet &sheet;
	Tile selectedTile;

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
	explicit MapView(Map *map, SpriteSheet &sheet);

	/*
    * Seteamos un nuevo mapa
    */
	void setMap(Map &newMap);

	/*
    * Cambia el tile que se colocará al hacer click
    */
	void setSelectedTile(const Tile &tile);

	/*
    * Actualiza la representación visual del mapa.
    */
	void refresh();
};

#endif // EDITOR_MAP_VIEW_H_
