#!/usr/bin/env bash
set -eu

cd "$(dirname "$0")"

NAME=stardew_valley
SHARE="$HOME/.local/share/$NAME"
CONFIG="$HOME/.config/$NAME"
SUDO=sudo
command -v sudo >/dev/null || SUDO=

# SDL2, SDL_image/mixer/ttf, libSDL2pp, tomlplusplus y gtest los descarga CMake.
# Qt y el toolchain se instalan según el gestor de paquetes disponible.
if command -v dnf >/dev/null; then # Fedora
    $SUDO dnf install -y cmake gcc-c++ git qt6-qtbase-devel qt6-qtmultimedia-devel
elif command -v apt-get >/dev/null; then # Debian
    $SUDO apt-get update
    $SUDO apt-get install -y build-essential cmake git qt6-base-dev qt6-multimedia-dev ||
        $SUDO apt-get install -y build-essential cmake git qtbase5-dev qtmultimedia5-dev
elif command -v pacman >/dev/null; then # Arch
    $SUDO pacman -S --noconfirm base-devel cmake git qt6-base qt6-multimedia
else
    echo "Instalá manualmente: cmake, compilador C++, git y Qt (base + multimedia)"
fi

cmake -S . -B build-install \
    -DCMAKE_INSTALL_PREFIX="$HOME/.local" \
    -DSV_ASSETS_INSTALL_DIR="$SHARE/assets" \
    -DSV_SERVER_CONFIG_PATH="$CONFIG/game.toml" \
    -DSV_SERVER_DATA_PATH="$CONFIG/game_data.toml" \
    -DSV_CLIENT=ON -DSV_SERVER=ON -DSV_EDITOR=ON -DSV_TESTS=ON

cmake --build build-install --parallel "$(nproc)"
ctest --test-dir build-install --output-on-failure || echo "Advertencia: algunos tests fallaron"

cmake --install build-install

# El servidor lee mapas y partidas con rutas relativas: las dejamos absolutas.
mkdir -p "$SHARE/saves"
sed -i "s|^maps_dir = .*|maps_dir = \"$SHARE/maps\"|; s|^saves_dir = .*|saves_dir = \"$SHARE/saves\"|" "$CONFIG/game.toml"
