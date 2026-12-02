# Stardew_Valley

[Trailer completo](https://www.youtube.com/watch?v=1SJ7cw8v7RA)

## Integrantes

- **112563** - [Avril Victoria Morfeo Zerbi](https://github.com/AvrilMZ)
- **112534** - [Lourdes Verónica Lier](https://github.com/lourdeslier)
- **112602** - [Melina Canal](https://github.com/melicanal)
- **112606** - [Sofía Alvarado Mudir](https://github.com/salvaradom1)

## Instalación

- **Distros:** Fedora, Debian y Arch.
- **Descarga:** Qt y toolchain vía gestor de paquetes; SDL2, SDL_image, SDL_mixer, SDL_ttf, libSDL2pp, tomlplusplus y
  googletest vía `FetchContent`.

```bash
./install.sh # dependencias, compilación, tests e instalación en ~/.local
```

## Desinstalación

- **Desinstala:** `~/.local/bin/{sv_client,sv_server,sv_editor}`, `~/.local/share/stardew_valley/` (assets, mapas y
  saves) y `~/.config/stardew_valley/`.

```bash
./uninstall.sh # borra binarios, datos y configuración
```

## Ejecución

Si los binarios se instalaron en `~/.local/bin`, se requiere añadir ese directorio al `PATH` en la terminal actual:

```bash
export PATH="$HOME/.local/bin:$PATH" # si hace falta
```

Si ya están en `/usr/local/bin` o similar, omita este paso.

### Server

```bash
sv_server <port>
```

### Cliente

```bash
sv_client
```

El host, el puerto y el nombre de usuario se ingresan en la primera pantalla.

### Editor

```bash
sv_editor
```

## Creditos

Los siguientes archivos fueron provistos por Martín Di Paola desde el
repositorio [hands-on-sockets-in-cpp](https://github.com/eldipa/hands-on-sockets-in-cpp) (commit `907a5be`):

- [`liberror.h`](https://github.com/eldipa/hands-on-sockets-in-cpp/blob/907a5be/liberror.h)
- [`liberror.cpp`](https://github.com/eldipa/hands-on-sockets-in-cpp/blob/907a5be/liberror.cpp)
- [`resolver.h`](https://github.com/eldipa/hands-on-sockets-in-cpp/blob/907a5be/resolver.h)
- [`resolver.cpp`](https://github.com/eldipa/hands-on-sockets-in-cpp/blob/907a5be/resolver.cpp)
- [`resolvererror.h`](https://github.com/eldipa/hands-on-sockets-in-cpp/blob/907a5be/resolvererror.h)
- [`resolvererror.cpp`](https://github.com/eldipa/hands-on-sockets-in-cpp/blob/907a5be/resolvererror.cpp)
- [`socket.h`](https://github.com/eldipa/hands-on-sockets-in-cpp/blob/907a5be/socket.h)
- [`socket.cpp`](https://github.com/eldipa/hands-on-sockets-in-cpp/blob/907a5be/socket.cpp)

Además se utilizó del respositorio [hands-on-threads](https://github.com/eldipa/hands-on-threads) (commit `03f9245`):

- [`queue.h`](https://github.com/eldipa/hands-on-threads/blob/master/libs/queue.h)
- [`thread.h`](https://github.com/eldipa/hands-on-threads/blob/master/libs/thread.h)

Licencia: GPL v2
