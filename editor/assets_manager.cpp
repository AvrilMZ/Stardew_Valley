#include "assets_manager.h"
#include <stdexcept>
#include <utility>

AssetsManager::AssetsManager(){}

const QPixmap& AssetsManager::getPixMap(const QString& path){
    auto it = assets.find(path);
    if (it == assets.end()) {
        QPixmap pixmap(path);
        if (pixmap.isNull()) {
            std::runtime_error("No se pudo cargar el asset");
        }
        it = assets.emplace(path, std::move(pixmap)).first;
    }
    return it->second;
}

