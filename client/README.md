# Cliente

El cliente separa el estado recibido del servidor de su representación visual. En cada frame aplica los mensajes pendientes al modelo, actualiza las vistas a partir del mismo y construye los elementos que se dibujan. La vista no decide el estado del juego: transforma el estado conocido en una imagen y ofrece consultas visuales para que el controlador interprete la posición del mouse.

## Organización en capas

El cliente está organizado siguiendo el patrón MVC (Model View Controller), que reparte las responsabilidades en tres partes independientes:

- **Modelo** (`model/`): guarda el estado local del juego tal como lo conoce el cliente. No sabe cómo se dibuja ni de dónde vienen los eventos.
- **Vista** (`view/`): lee el modelo y lo traduce a elementos gráficos. No modifica el estado; solo lo presenta y responde consultas visuales (qué hay bajo el cursor, dónde está cada control).
- **Controlador** (`controller/`): interpreta la entrada del jugador y los mensajes recibidos, y decide cómo cambia el modelo o qué acción se pide.

Esta separación permite modificar la presentación sin tocar la lógica de estado, y viceversa. Alrededor de estas tres capas se ubican otro módulos de soporte.

```text
client/src/
├── net/                conexión, protocolo, lobby, recepción y envío de mensajes
├── lobby/              ventanas Qt previas a la partida
├── customization/      ubicación de cada prenda en las hojas del personaje
├── model/              estado local de todas las entidades del mundo
├── controller/         eventos del jugador y aplicación de mensajes del servidor
├── view/               SDL, recursos, catálogos, mundo y HUD
├── sound/              carga y reproducción de audio
├── client_launcher     recorrido de pantallas: conexión, lobby y partida
└── client              loop principal de la partida
```

`model` conserva la representación local del mundo, inventario y paneles; `SmessageHandler` (en `controller/handler/`) es quien lo actualiza con la información que llega del servidor. `view` transforma ese estado en elementos gráficos y los dibuja mediante SDL. `controller` traduce la entrada del jugador en acciones: consulta `WorldView` para saber qué elemento o control está bajo el cursor y, según el caso, modifica el estado de interfaz o genera una acción de juego.

La dependencia principal puede verse como `net → model → view`, con `controller` coordinando entrada y salida entre esas partes. `ClientLauncher` recorre las pantallas previas a la partida y `Client` es el punto de composición del juego: crea el estado, las colas, los hilos de red, la ventana, el controlador y la vista, y ejecuta el ciclo principal.

```mermaid
flowchart LR
    server["Servidor"] --> netIn["net: recepción"]
    netIn --> handler["SmessageHandler"]
    handler --> model["model: estado local"]
    model --> view["view: presentación"]
    input["Eventos SDL"] --> controller["controller"]
    controller -->|hit-tests y consultas| view
    controller -->|comandos| netOut["net: envío"]
    netOut --> server
    handler --> sound["sound"]
    client["Client: composición y loop"] -. coordina .-> netIn
    client -. coordina .-> handler
    client -. coordina .-> controller
    client -. coordina .-> view
```

## Conexión, lobby y partida

`main` crea la `QApplication` y delega en `ClientLauncher`, que es dueño de todas las ventanas y las muestra en orden. Cada paso abre su ventana y espera con `app.exec()` hasta que se cierra; si el jugador abandona en un paso, el siguiente no se ejecuta.

1. **Conexión.** `ConnectWindow` pide host, puerto y nombre de usuario. Al confirmar, el launcher crea el `Client` (que abre el socket) y hace el login. Si el servidor rechaza el login, se descarta esa conexión.
2. **Lobby.** `LobbyWindow` permite crear, unirse o retomar una partida, y `CustomizeWindow` elegir la apariencia del personaje.
3. **Partida.** `LoadingWindow` muestra la pantalla de carga y luego se ejecuta `Client::run()`. En ese momento se lanzan los hilos `ClientSender` y `ClientReceiver`; antes, el lobby usa el protocolo directamente. Si la partida termina porque se perdió la conexión, el launcher muestra un aviso antes de cerrar.

```mermaid
flowchart LR
    main["main"] --> launcher["ClientLauncher"]
    launcher --> connect["ConnectWindow: host, puerto, usuario"]
    connect -->|login OK| lobby["LobbyWindow + CustomizeWindow"]
    lobby -->|LobbyHandler: pedidos sincrónicos| server["Servidor"]
    lobby -->|partida elegida| loading["LoadingWindow"]
    loading --> run["Client::run(): hilos + loop SDL"]
    run -->|conexión perdida| lost["Aviso de desconexión"]
```

## Controlador y mensajes del servidor

El controlador toma el input del jugador, el protocolo transporta los mensajes y `SmessageHandler` aplica las respuestas al modelo, actualizando el estado.

`GameController` distribuye cada evento SDL entre controladores especializados, en un orden de prioridad fijo. El primero que toma el evento lo consume y los demás no lo ven:

1. Paneles que capturan toda la entrada mientras están abiertos: sueño, diálogo, cofre, mapa general y configuración (Los `Modals` o popups).
2. Menú de pausa.
3. Chat; mientras está abierto, el teclado escribe en él.
4. Paneles que se abren con una tecla: Centro Comunitario con click, minimapa (`M`) y menú (`Esc`).
5. Juego: movimiento, hotbar y clics sobre el mundo.

Cuando un panel toma un evento, se cancela el movimiento en curso para que el personaje no siga caminando con la ventana abierta. Cada controlador contiene la lógica de esa interacción y, cuando corresponde, consulta `WorldView` para convertir la posición de pantalla en un tile o identificar un botón. Por ejemplo, `ClickController` usa `tile_at()` para crear una acción sobre el tile apuntado.

Las órdenes creadas se colocan en la cola de comandos. `ClientSender` las toma y las entrega al servidor. En la dirección de vuelta, `ClientReceiver` deposita cada mensaje entrante en otra cola. Al comienzo de la actualización del frame, `SmessageHandler` consume los mensajes pendientes, selecciona el handler asociado y actualiza el estado correspondiente. Un snapshot modifica el estado del mundo y de los jugadores; otros mensajes pueden actualizar, por ejemplo, inventario, estadísticas, chat, regalos, cofres o paneles. Antes de aplicar un cambio, el handler guarda lo necesario del estado anterior y se lo pasa a `WorldSounds`, que decide qué sonidos reproducir (ver [Sonido](#sonido)).

`WorldState` agrupa los datos que la interfaz necesita: mapa actual, jugadores, hora, inventario y estadísticas locales, además de estados de chat, diálogos, comunidad, menú, configuración, cofre, mapa general y sueño. Las vistas leen esos estados durante `WorldView::update()` y preparan el frame. De este modo, un mensaje actualiza el modelo y el siguiente paso de vista lo presenta; los hit-tests hacen el camino inverso para que el controlador relacione una entrada de pantalla con un elemento visual.

```mermaid
flowchart LR
    event["Evento SDL"] --> gameController["GameController"]
    gameController --> specific["Controlador especializado"]
    specific -->|consulta posición / control| worldView["WorldView: hit-tests"]
    worldView --> specific
    specific -->|encola intención| commands["Cola de comandos"]
    commands --> sender["ClientSender"]
    sender --> server["Servidor"]
    server --> receiver["ClientReceiver"]
    receiver --> messages["Cola de mensajes"]
    messages --> handler["SmessageHandler"]
    handler -->|actualiza| state["WorldState"]
    handler -->|estado anterior| sound["WorldSounds → SoundManager"]
    state --> worldView
    worldView --> frame["WorldLayer + HudLayer"]
```

## Ciclo de vida y frame principal

Antes de entrar al loop, `Client::run()` lanza los hilos de red e inicializa `Resources`, que carga las hojas de sprites y las fuentes utilizadas por el juego, y `SoundResources`, que hace lo mismo con los sonidos. `TextureManager` y `FontManager` conservan esos recursos en memoria; durante la partida, pedir un recurso que no se precargó es un error, ya que durante la misma no se realizan cargas desde disco. Luego se construyen `WorldView` y `GameController`.

En cada iteración, `GameController` procesa primero los eventos de SDL. Si el juego sigue activo, `Client::update_state_from_server()` aplica los mensajes recibidos al `WorldState` y avisa a la vista cuando se cambia el mapa. `WorldView::update()` recibe el estado actualizado y el contador `it`: actualiza animaciones y widgets, reposiciona cámara y elementos dependientes del cursor, y vuelve a recolectar los `Drawable` del mundo. Finalmente `render()` limpia la pantalla, dibuja el mundo, los efectos y el HUD, y presenta el frame. Se utiliza un constant rate loop para que las animaciones puedan avanzar incluso si se salteó una iteración. Termina cuando el jugador sale desde el menú o cierra la ventana, o cuando muere el hilo receptor porque se cortó la conexión.

La colección de `Drawable` del mundo se reconstruye en cada `update` (ver [Capa SDL](#Capa SDL y recursos)).

```mermaid
flowchart TD
    preload["Resources::init()"] --> textures["TextureManager / FontManager"]
    textures --> view["Construcción de WorldView"]
    view --> events["GameController::process_events()"]
    events --> server["Client::update_state_from_server()"]
    server --> model["WorldState actualizado"]
    model --> update["WorldView::update(state, it)"]
    update --> collect["Actualiza vistas y recolecta Drawable"]
    collect --> render["WorldView::render()"]
    render --> canvas["Canvas dibuja y presenta"]
    canvas --> pace["ConstantRateLoop::sleep_until_next_frame()"]
    pace --> events
```

## Capa SDL y recursos

`GameWindow` es el dueño de la ventana, el renderer y todos los recursos de SDL; también posee `TextureManager`, `FontManager` y `Canvas`. El resto de la vista accede a estos componentes mediante referencias, evitando que cada catálogo o widget cree y destruya recursos gráficos por su cuenta.

- `TextureManager` carga cada hoja desde disco una sola vez y conserva sus `SDL2pp::Texture`; `get()` sólo funciona para hojas que ya se cargaron.
- `FontManager` mantiene fuentes indexadas por ruta y tamaño.
- `Resources` centraliza qué hojas y tamaños de fuente precargar. Incluye hojas sueltas, mapas, animaciones de enemigos y otros recursos.
- `SpriteFactory` obtiene una textura ya cargada y la combina con un rectángulo de origen. El `Sprite` resultante contiene una referencia a la textura y el recorte, no es dueño de ella.
- `Canvas` encapsula las operaciones de dibujado en coordenadas de pantalla. Es el punto común que interpreta un `Drawable` y aplica recorte, destino, tintado, transparencia, rotación y flips según corresponda. También ofrece operaciones como limpiar, rellenar rectángulos y presentar el frame.

```mermaid
flowchart LR
    resources["Resources"] -->|precarga| textures["TextureManager"]
    resources -->|precarga| fonts["FontManager"]
    window["GameWindow"] --> textures
    window --> fonts
    window --> canvas["Canvas"]
    textures --> factory["SpriteFactory"]
    factory --> sprite["Sprite: textura referenciada + recorte"]
    sprite --> drawable["Drawable"]
    drawable --> canvas
    canvas --> renderer["SDL Renderer"]
```

## Representación: `Drawable`, cámara y orden de dibujo

`Drawable` encapsula, para una entidad, qué es y cómo debe ser dibujada: el `Sprite` y su rectángulo de destino, además de propiedades opcionales como hitbox, flips, rotación, pivote, tinte y alpha según se necesite. Su `base_y()` indica el punto de apoyo que se usa para ordenar objetos por profundidad.

`Camera` conserva el rectángulo visible del mundo. Sigue al jugador local, limita la vista al tamaño del mapa y convierte posiciones de mundo a pantalla (y viceversa para consultas). La cámara también comprueba qué `Drawable` intersecta la vista para dibujar únicamente aquellos que son visibles.

`ZRenderer` implementa un algoritmo del pintor de atrás hacia adelante. Los elementos estáticos del mapa y las decoraciones se almacenan y ordenan sólo al cambiar el mapa para evitar ordenar todo en cada frame. Sólo se ordenan siempre los elementos dinámicos / móviles del mundo. Al dibujar, intercala ambos conjuntos comparando su `base_y()`, lo que permite que un personaje pase visualmente por delante o por detrás de un elemento. El suelo del mapa y el suelo labrado se dibujan antes de ese ordenamiento, y las barras de vida de enemigos se dibujan al final.

## Catálogos de sprites

`view/catalogs/` contiene catálogos que separan una entidad del modelo de la ubicación de sus gráficos. Reciben un `SpriteFactory` y traducen un ID, tipo, etapa o pose a un `Sprite`; no mantienen el estado de la entidad ni resuelven cuándo cambia su animación. Las vistas consultan el catálogo y deciden qué sprite usar para el estado y frame actuales.

Por ejemplo, `EnemyView` determina si un enemigo está quieto, caminando, herido o muriendo. `EnemyCatalog` consulta `SpriteSizes::Enemies::LOOKS` usando `EnemyKind` y `EnemyPose`, extrae del spritesheet el frame solicitado y lo devuelve como `Sprite`. `CropCatalog` sigue el mismo patrón con el ID del cultivo y su etapa de crecimiento. Así los consumidores piden “el frame de esta entidad” sin repetir rutas de archivos ni coordenadas de recorte.

## Mundo y HUD

`WorldLayer` reúne lo que está expresado en coordenadas del mundo. Coordina vistas de mapa, jugadores, cultivos, minerales, enemigos, animales y elementos de calabozo. En `update()` avanza sus animaciones, sigue al jugador local con la cámara y reconstruye listas de suelo, elementos móviles, barras de vida y entidades relevantes para interacción. En `draw()` dibuja el suelo, los elementos planos, pasa los móviles al `ZRenderer` y termina con las barras de vida.

`HudLayer` reúne lo que se dibuja en coordenadas de pantalla: reloj, oro, vida, energía, chat, mapa, paneles, modales y overlays. En cada actualización pasa el `WorldState`, el tamaño de pantalla y el contador a sus widgets; luego `draw()` los recorre en un orden fijo, que define qué panel queda encima de otro. El HUD conserva el estado de presentación pero toma los datos de juego del modelo recibido.

Los `widgets/` son piezas reutilizables con las que se construyen esos paneles: `SlotView` presenta un slot de inventario (o de cofre) con icono, cantidad y calidad; `TextLabel` administra la textura de un texto; `NineSlice` estira un marco o panel sin deformar sus esquinas.

`WorldView` compone la pantalla completa; es la "clase orquestadora" de la vista del juego. Crea `SpriteFactory`, catálogos, `WorldLayer`, el filtro nocturno y `HudLayer`, y expone `update()` y `render()` al loop principal. También contiene consultas visuales usadas por el input: aquellos métodos con el sufijo `*_at` convierten una posición del mouse en la celda o control que hay debajo. Así el controlador decide qué acción solicitar.

```mermaid
flowchart TD
    state["WorldState + contador de frame"] --> worldView["WorldView::update()"]
    worldView --> worldLayer["WorldLayer"]
    worldLayer --> entityViews["Vistas de entidades"]
    entityViews --> catalogs["Catálogos"]
    worldLayer --> camera["Camera"]
    worldLayer --> zRenderer["ZRenderer"]
    catalogs --> drawables["Drawable"]
    drawables --> zRenderer
    zRenderer --> canvas["Canvas"]
    worldView --> hudLayer["HudLayer"]
    hudLayer --> widgets["Widgets, paneles y overlays"]
    widgets --> canvas
    worldView --> hitTests["Consultas *_at()"]
    hitTests --> controller["GameController / input"]
```

## Sonido

El audio se organiza en tres piezas, separadas de la recepción de mensajes:

- `SoundManager` es el dueño de los efectos y las pistas de música cargados con SDL_mixer. Aplica los volúmenes generales de música y efectos que el jugador elige en la pantalla de configuración. Para eventos con varias variantes, `play_next()` alterna entre ellas y evita que una acción repetida suene siempre igual.
- `SoundResources` precarga todos los sonidos al iniciar la partida, del mismo modo que `Resources` hace con texturas y fuentes.
- `WorldSounds` decide qué reproducir ante cada cambio confirmado por el servidor. `SmessageHandler` le avisa en cada caso (snapshot, estadísticas, chat, cofres, Centro Comunitario, cambio de mapa) y le pasa el estado anterior; por ejemplo, `SnapshotBefore` guarda la tierra labrada, los enemigos, las trampas y la posición del jugador local. Comparando con el estado nuevo, `WorldSounds` detecta qué pasó: un cultivo cosechado, un enemigo muerto, una trampa activada o un paso sobre cierto terreno. También elige la música según el mapa (granja o mazmorra) y espacia los sonidos de pasos y de animales para que no se superpongan.

Además, los controladores reproducen algunos sonidos en el momento de la acción, como cambiar de herramienta en la hotbar o golpear con una herramienta. Son una respuesta inmediata a la entrada del jugador: no esperan la confirmación del servidor ni modifican el estado del juego.

```mermaid
flowchart LR
    handler["SmessageHandler"] -->|estado anterior + aviso| worldSounds["WorldSounds"]
    state["WorldState: estado nuevo"] --> worldSounds
    worldSounds --> manager["SoundManager"]
    controllers["Controladores: acción del jugador"] --> manager
    settings["Configuración: volúmenes"] --> manager
    resources["SoundResources"] -->|precarga| manager
```
