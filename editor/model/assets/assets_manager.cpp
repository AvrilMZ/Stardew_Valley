#include "assets_manager.h"
#include <stdexcept>
#include <utility>

const QPixmap &AssetsManager::get_pix_map(const QString &path)
{
	auto it = assets.find(path);
	if (it == assets.end()) {
		QPixmap pixmap(path);
		if (pixmap.isNull()) {
			throw std::runtime_error("No se pudo cargar el asset");
		}
		it = assets.emplace(path, std::move(pixmap)).first;
	}
	return it->second;
}
