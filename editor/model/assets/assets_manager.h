#ifndef EDITOR_ASSETS_MANAGER_H_
#define EDITOR_ASSETS_MANAGER_H_

#include <QPixmap>
#include <QString>
#include <map>

class AssetsManager {
    private:
	std::map<QString, QPixmap> assets;

    public:
	AssetsManager() = default;

	/*
	 * Obtiene la imagen optimizada del path pasado por parametro
	 */
	const QPixmap &get_pix_map(const QString &path);
};

#endif // EDITOR_ASSETS_MANAGER_H_
