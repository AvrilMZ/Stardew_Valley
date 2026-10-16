#ifndef EDITOR_MAP_VIEW_H_
#define EDITOR_MAP_VIEW_H_

#include <QWidget>
#include "map.h"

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
    * Seteamos al mapa
    */
	void setMap(const Map &map);
};

#endif // EDITOR_MAP_VIEW_H_
