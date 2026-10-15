#include "map.h"

Map::Map(int width, int height)
	: width(width)
	, height(height)
{
	//temporalmente creo un mapa constante
	zones.append(Zone{ "Granja", TypeZone::Farm, QRect(20, 70, 30, 80) });
	zones.append(
		Zone{ "Mercado", TypeZone::Market, QRect(10, 10, 30, 20) });
	zones.append(Zone{ "Centro comunitario", TypeZone::CommunityCenter,
			   QRect(65, 40, 15, 25) });
	zones.append(Zone{ "Entrada a la mazmorra", TypeZone::Cavern,
			   QRect(50, 10, 10, 20) });
}

int Map::getWidth() const
{
	return width;
}

int Map::getHeight() const
{
	return height;
}

const QVector<Zone> &Map::getZones() const
{
	return zones;
}
