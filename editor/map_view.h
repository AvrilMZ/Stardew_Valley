#ifndef EDITOR_MAP_VIEW_H_
#define EDITOR_MAP_VIEW_H_

#include <QWidget>
#include "map.h"

#define TILE_SIZE 32

class MapView : public QWidget {
	Q_OBJECT
    private:
	Map &map;

    protected:
	/*
    * Dibujamos el mapa en pantalla
    */
	void paintEvent(QPaintEvent *event) override;

    public:
	/*
    * Creamos el mapa que se muestra en pantalla
    */
	explicit MapView(Map &map);

	/*
    * Actualiza la representación visual del mapa.
    */
	void refresh();
};

#endif // EDITOR_MAP_VIEW_H_
