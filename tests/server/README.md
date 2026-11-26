# Tests del servidor

Las pruebas se agrupan por la capa cuya lógica verifican:

- `application/`: servicios y casos de uso del servidor.
- `domain/`: reglas de entidades y objetos del juego.
- `infrastructure/`: carga de archivos y manejo de mensajes/comandos.
- `support/`: dobles y fábricas compartidas.

Desde la raíz del proyecto, configura y ejecuta la suite del servidor con:

```sh
cmake -S . -B build
cmake --build build -j$(nproc)
cd build && ctest
```
