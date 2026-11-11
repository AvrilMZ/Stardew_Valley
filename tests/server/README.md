# Tests del servidor

Las pruebas se agrupan por la capa cuya lógica verifican:

- `application/`: servicios y casos de uso del servidor.
- `domain/`: reglas de entidades y objetos del juego.
- `infrastructure/`: carga de archivos y manejo de mensajes/comandos.
- `support/`: dobles de prueba compartidos, como `FakePlayerManager`.

Cada `TEST` tiene un comentario previo que resume el comportamiento esperado.
Las pruebas de integración pueden usar componentes de varias capas; su ubicación indica el comportamiento principal que se está comprobando.

Desde la raíz del proyecto, configura y ejecuta la suite del servidor con:

```sh
cmake -S . -B build -DSV_CLIENT=OFF -DSV_EDITOR=OFF
cmake --build build --target sv_tests
ctest --test-dir build --output-on-failure
```

`tests/CMakeLists.txt` busca recursivamente los archivos `.cpp`, por lo que las nuevas pruebas en subdirectorios se incorporan al ejecutable de tests.
