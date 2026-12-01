# Cliente

El cliente separa el estado recibido del servidor de su representación visual. En cada frame aplica los mensajes pendientes al modelo local, actualiza las vistas a partir de ese modelo y construye los elementos que se dibujan. La vista no decide el estado autoritativo del juego: transforma el estado conocido en una imagen y ofrece consultas visuales para que el controlador interprete la posición del mouse.

## Organización en capas

```text
client/src/
├── net/          conexión, recepción y envío de mensajes
├── model/        estado local que alimenta la interfaz
├── controller/   interpretación de eventos y acciones del jugador
├── view/         SDL, recursos, catálogos, mundo y HUD
├── sound/        carga y reproducción de audio
└── client.*      composición e integración del cliente
```

`net` entrega los mensajes recibidos y envía los comandos que produce el cliente. `controller` conecta las entradas con esos comandos: consulta `WorldView` para saber qué elemento o control está bajo el cursor y actúa sobre el estado de interfaz correspondiente. `model` conserva la representación local del mundo, inventario y paneles; `SmessageHandler` aplica allí los mensajes del servidor antes de que la vista los use. `view` transforma ese estado en elementos gráficos y los dibuja mediante SDL. `sound` centraliza los recursos y la reproducción de audio asociados a cambios confirmados.

La dependencia principal puede leerse como `net → model → view`, con `controller` coordinando entrada y salida entre esas partes. `Client` es el punto de composición: crea el estado, las colas, los adaptadores de red, la ventana, el controlador y la vista, y ejecuta el ciclo principal. `common/`, fuera de `client/`, aporta tipos y utilidades compartidos con el servidor.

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

## Controlador y mensajes del servidor

El ida y vuelta entre la entrada y el estado visual mantiene separados tres trabajos: el controlador interpreta la intención del jugador, la capa `net` transporta los mensajes y `SmessageHandler` aplica las respuestas al modelo local. El cliente puede iniciar efectos de presentación asociados a una acción —por ejemplo, la animación local de uso de herramienta—, pero los cambios de estado del juego se reflejan a partir de los mensajes recibidos del servidor.

`GameController` distribuye cada evento SDL entre controladores especializados. Paneles que capturan toda la entrada, como sueño, diálogo, cofre o mapa, se procesan antes que movimiento y clics; así una tecla o clic no activa accidentalmente una acción del mundo detrás de un modal. Cada controlador contiene la lógica de esa interacción y, cuando corresponde, consulta `WorldView` para convertir la posición de pantalla en un tile o identificar un botón. Por ejemplo, `ClickController` usa `tile_at()` para crear una acción sobre el tile apuntado; `MovementController` transforma las teclas mantenidas en cambios de dirección o de estado de movimiento y evita encolar órdenes redundantes.

Las órdenes creadas se colocan en la cola de comandos. `ClientSender` las toma y las entrega al servidor; el controlador no modifica directamente el estado autoritativo del mundo. En la dirección de vuelta, `ClientReceiver` deposita cada mensaje entrante en otra cola. Al comienzo de la actualización del frame, `SmessageHandler` consume los mensajes pendientes, selecciona el handler asociado y actualiza el estado correspondiente. Un snapshot modifica el estado del mundo y de los jugadores; otros mensajes pueden actualizar, por ejemplo, inventario, estadísticas, chat, regalos, cofres o paneles. El handler también compara estados anteriores y nuevos para reproducir sonidos cuando el cambio confirmado lo requiere.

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
    handler -->|cambio confirmado| sound["SoundManager"]
    state --> worldView
    worldView --> frame["WorldLayer + HudLayer"]
```


## Ciclo de vida y frame principal

Antes de entrar al loop, `Client::run()` inicializa `Resources`, que carga las hojas de sprites y las fuentes utilizadas por el juego. `TextureManager` y `FontManager` conservan esos recursos en memoria; durante la partida, pedir un recurso que no se precargó es un error, no una carga tardía desde disco. Luego se construyen `WorldView` y `GameController`.

En cada iteración, `GameController` procesa primero los eventos de SDL. Si el juego sigue activo, `Client::update_state_from_server()` aplica los mensajes recibidos al `WorldState` y avisa a las vistas cuando cambian el mapa o sus miniaturas. `WorldView::update()` recibe el estado actualizado y el contador `it`: actualiza animaciones y widgets, reposiciona cámara y elementos dependientes del cursor, y vuelve a recolectar los `Drawable` del mundo. Finalmente `render()` limpia la pantalla, dibuja el mundo, los efectos y el HUD, y presenta el frame. El loop regula la cadencia y devuelve cuántos frames transcurrieron para que las animaciones puedan avanzar incluso si se salteó una iteración.

La colección de `Drawable` del mundo se reconstruye en cada `update`, no se conserva como una escena autoritativa entre frames. Sí hay estado auxiliar en las vistas —por ejemplo, marcas de tiempo de animaciones, posición de widgets y paneles abiertos— que se actualiza para presentar correctamente el estado actual.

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

`GameWindow` es el dueño de la ventana, el renderer y las instancias de SDL/SDL_image/SDL_ttf/SDL_mixer; también posee `TextureManager`, `FontManager` y `Canvas`. El resto de la vista accede a estos componentes mediante referencias, evitando que cada catálogo o widget cree y destruya recursos gráficos por su cuenta.

- `TextureManager` carga cada hoja desde disco una sola vez y conserva sus `SDL2pp::Texture`; `get()` sólo funciona para hojas que ya se cargaron.
- `FontManager` mantiene fuentes indexadas por ruta y tamaño.
- `Resources` centraliza qué hojas y tamaños de fuente precargar. Incluye hojas sueltas, mapas, animaciones de enemigos y recursos de calabozos.
- `SpriteFactory` obtiene una textura ya cargada y la combina con un rectángulo de origen. El `Sprite` resultante contiene una referencia a la textura y el recorte, no es dueño de ella.
- `Canvas` encapsula las operaciones de dibujado en coordenadas de pantalla. Es el punto común que interpreta un `Drawable` y aplica recorte, destino, tintado, transparencia, rotación y flips. También ofrece operaciones sencillas como limpiar, rellenar rectángulos y presentar el frame.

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

`Drawable` describe una instancia visual: el `Sprite` y su rectángulo de destino, además de propiedades opcionales como hitbox, flips, rotación, pivote, tinte y alpha. Su `base_y()` indica el punto de apoyo que se usa para ordenar objetos por profundidad; se puede proporcionar `sort_y` cuando el borde inferior del rectángulo no representa bien esa base.

`Camera` conserva el rectángulo visible del mundo. Sigue los pies del jugador local, limita la vista al tamaño del mapa y convierte posiciones de mundo a pantalla (y viceversa para consultas). La cámara también comprueba qué `Drawable` intersecta la vista, de modo que no se dibujen elementos fuera de pantalla.

`ZRenderer` implementa un algoritmo del pintor de atrás hacia adelante. Los elementos estáticos del mapa y las decoraciones se almacenan y ordenan al cambiar el mapa; en cada frame se ordenan los elementos móviles. Al dibujar, intercala ambos conjuntos comparando su `base_y()`, lo que permite que un personaje pase visualmente por delante o por detrás de una decoración. El suelo del mapa y el suelo labrado se dibujan antes de ese ordenamiento, y las barras de vida de enemigos se dibujan al final.

## Catálogos de sprites

`view/catalogs/` contiene catálogos que separan la identidad del modelo de la ubicación de sus gráficos. Reciben un `SpriteFactory` y traducen un ID, tipo, etapa o pose a un `Sprite`; no mantienen el estado de la entidad ni resuelven cuándo cambia su animación. Las vistas consultan el catálogo y deciden qué sprite usar para el estado y frame actuales.

Por ejemplo, `EnemyView` determina si un enemigo está quieto, caminando, herido o muriendo. `EnemyCatalog` consulta `SpriteSizes::Enemies::LOOKS` usando `EnemyKind` y `EnemyPose`, extrae del spritesheet el frame solicitado y lo devuelve como `Sprite`. `CropCatalog` sigue el mismo patrón con el ID del cultivo y su etapa de crecimiento. Así los consumidores piden “el frame de esta entidad” sin repetir rutas de archivos ni coordenadas de recorte.

## Mundo y HUD

`WorldLayer` reúne lo que está expresado en coordenadas del mundo. Coordina vistas de mapa, jugadores, cultivos, minerales, enemigos, animales y elementos de calabozo. En `update()` avanza sus animaciones, sigue al jugador local con la cámara y reconstruye listas de suelo, elementos móviles, barras de vida y entidades relevantes para interacción. En `draw()` dibuja el suelo, los elementos planos, pasa los móviles al `ZRenderer` y termina con las barras de vida.

`HudLayer` reúne lo que se dibuja en coordenadas de pantalla: barra rápida, reloj, oro, vitales, chat, mapa, paneles, modales y overlays. En cada actualización pasa el `WorldState`, el tamaño de pantalla y el contador a sus widgets; luego `draw()` los recorre en un orden fijo, que define qué panel queda encima de otro. El HUD conserva estado de presentación —por ejemplo, selección, visibilidad y disposición—, pero toma los datos de juego del modelo recibido.

Los `widgets/` son piezas reutilizables con las que se construyen esos paneles: `SlotView` presenta un slot de inventario con icono, cantidad y calidad; `TextLabel` administra la textura de un texto; `NineSlice` estira un marco o panel sin deformar sus esquinas.

`WorldView` es la fachada que compone la pantalla completa. Crea `SpriteFactory`, catálogos, `WorldLayer`, el filtro nocturno y `HudLayer`, y expone `update()` y `render()` al loop principal. También concentra consultas visuales usadas por el input: métodos como `tile_at()`, `answer_at()`, `option_at()` o `chest_slot_at()` convierten una posición del mouse en la celda o control que hay debajo. Así el controlador decide qué acción solicitar sin duplicar la geometría del mundo y del HUD.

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
