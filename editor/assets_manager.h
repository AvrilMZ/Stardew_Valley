#ifndef ASSETS_MANAGER_H
#define ASSETS_MANAGER_H

#include <QPixmap>
#include <QString>
#include <map>

class AssetsManager {
private:
    std::map<QString, QPixmap> assets;

public:
    /*
    * Creamos el gestor de los assets
    */
    AssetsManager();

    /*
    * Obtiene la imagen optimizada del path pasado por parametro
    */
    const QPixmap& getPixMap(const QString& path);

};

#endif
