#ifndef MAP_H
#define MAP_H

#include <QPoint>
#include <QString>
#include <QVector>
#include <QRect>

enum class TileType{
    Ground,
    Grass,
    Path,
    Water
};

struct Tile {
    TileType type;
    QPoint position;
};

enum class TypeZone {
    Farm,
    Market, 
    CommunityCenter,
    Cavern
};

struct Zone {
    QString name;
    TypeZone type;
    QRect area;
};

class Map {
private:
    int width;
    int height;
    QVector<Zone> zones;

public:
    /*
    * Creamos el mapa
    */
    Map(int width, int heigth);

    /*
    * Obtiene el ancho del mapa
    */
    int getWidth() const;

    /*
    * Obtiene el alto del mapa
    */
    int getHeight() const;

    /*
    * Devuelve las zonas del mapa
    */
    const QVector<Zone>& getZones() const;

    // actualizarMapa ?
    // ver posicion ?


};

#endif
