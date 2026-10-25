#ifndef EDITOR_ASSETS_MANAGER_H_
#define EDITOR_ASSETS_MANAGER_H_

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
	const QPixmap &getPixMap(const QString &path);
};

#endif // EDITOR_ASSETS_MANAGER_H_
