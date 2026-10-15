#ifndef MAP_VIEW_H
#define MAP_VIEW_H

#include <QWidget>
#include "map.h"

class MapView : public QWidget {
    Q_OBJECT
private:
    Map& map;

protected:
    /*
    * Dibujamos el mapa en pantalla
    */
    void paintEvent(QPaintEvent* event) override;

public:
    /*
    * Creamos el mapa que se muestra en pantalla
    */
    MapView(Map& map);

    /*
    * Seteamos al mapa
    */
    void setMap(Map& map);

};

#endif
