#include "map_view.h"
#include <QVector>
#include <QPainter>

MapView::MapView(Map& map): map(map){}

void MapView::setMap(Map& map){
    this->map = map;
    update();
}

void MapView::paintEvent(QPaintEvent* event){
    (void) event;
    QPainter painter(this);
    const QVector<Zone>& zones = map.getZones();

    for (const Zone& zone : zones) {
        QRect area = zone.area;
        painter.drawRect(area);
        painter.drawText(area, Qt::AlignCenter, zone.name);
        // completar esto después
    }

}



