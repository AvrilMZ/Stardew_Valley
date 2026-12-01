# Servidor

El servidor es la autoridad del juego: el cliente envía intenciones (moverse, usar un item), el servidor las valida y aplica, y luego difunde el estado resultante. El estado vive en el servidor; el cliente no lo modifica directamente.

## Compilación y ejecución

```bash
cmake -B build
cmake --build build --target sv_server -j$(nproc)
./build/sv_server <puerto>
```

El servidor espera ejecutarse desde la raíz del repositorio. Se detiene escribiendo `q` por stdin.

## Organización en capas

```
server/
├── core/           IDs, direcciones
├── domain/         estado y reglas del juego
├── application/    casos de uso
├── infrastructure/ config, bucle, red
├── config/         valores tuneables
├── data/           contenido del juego
├── main.cpp        entrada
└── server.cpp      composición
```

La dirección de dependencias es `infrastructure → application → domain → core`. `domain` contiene el modelo y las reglas; `application` orquesta los casos de uso y define los puertos que necesitan; `infrastructure` conecta esos casos con la configuración, el bucle y las entradas/salidas del juego. `core` aporta tipos compartidos y no depende de las otras capas.

`common/` (fuera de `server/`) reúne tipos y utilidades compartidas con el cliente, como coordenadas y direcciones. No es una capa del servidor.

### core

`StrongId`, los aliases de IDs y `Direction`. Es vocabulario estable que usan todas las capas; no contiene reglas.

### domain

`World`, `Map`, `Tile`, `Player`, `Inventory`, `Item`, `Placeable`/`Bed`/`Chest`, `GameClock`/`GameTime` y las estructuras de configuración. Contiene invariantes y transiciones de estado, pero no sabe de dónde vienen los datos.

### application

Casos de uso: `InventoryService`, `PlayerManager`, `PlayerInitializer`, `ItemRegistry`, `TimeService`, los comandos. Orquesta el dominio sin conocer el transporte.

### infrastructure

`config` carga TOML y devuelve estructuras del dominio. `game` contiene el bucle, el despacho de comandos y los handlers. `network` es el transporte. `main.cpp` y `server.cpp` son el composition root.

## Configuración y contenido

- `config/game.toml` define valores ajustables —por ejemplo, atributos del jugador, precios, velocidad del día, límites y estadísticas— y rutas como `game.maps_dir` y `game.saves_dir`.
- `data/game_data.toml` define el contenido que usa el juego: items y selección inicial, cultivos, animales, vendedores y sets del centro comunitario.
- `maps/*.toml` contiene mundos exportados por el editor. Cada archivo incluye metadatos para mostrar el mundo en la lista y los datos de sus mapas.

Al construir `MatchesMonitor`, `WorldListLoader` recorre `game.maps_dir` y lee de cada TOML sólo `[world].name` y `[world].max_players` para armar el listado; descarta los archivos sin esos metadatos válidos y limita el máximo de jugadores al de `game.toml`. Cuando se crea una partida con un mundo elegido, `Match` pasa el archivo completo a `TomlWorldLoader`, que convierte sus datos en mapas y elementos del dominio. El mundo anterior se reemplaza una vez que terminó de construir la colección de mapas. Si no se encuentra ningún archivo con metadatos válidos, `WorldListLoader` lanza `WorldLoadError`.

```mermaid
flowchart TD
    configFile["config/game.toml"] --> configLoader["TomlConfigLoader"]
    configLoader --> gameConfig["GameConfig"]
    dataFile["data/game_data.toml"] --> dataLoader["TomlGameDataLoader"]
    dataLoader --> gameData["GameData"]
    gameData --> itemRegistry["ItemRegistry"]
    gameData --> cropRegistry["CropRegistry"]
    gameData --> animalRegistry["AnimalRegistry"]
    gameConfig --> animalRegistry
    gameData --> gameServer["Server / servicios de partida"]
    gameConfig --> gameServer
    mapsDir["game.maps_dir"] --> worldList["WorldListLoader"]
    worldList --> selected["WorldEntry elegido"]
    selected --> worldLoader["TomlWorldLoader"]
    worldLoader --> world["World de la partida"]
```


## Identificadores tipados: `StrongId`

Un ID suelto (`uint16_t`, `std::string`) no distingue entidades: nada impide pasar un `MapId` donde va un `PlayerId`. `StrongId` agrega un tag fantasma que solo existe en tiempo de compilación:

```cpp
struct PlayerTag {};
struct MapTag {};
struct ItemTag {};
...

using PlayerId = StrongId<PlayerTag, std::uint16_t>;
using MapId = StrongId<MapTag, std::uint16_t>;
using ItemId = StrongId<ItemTag, std::string>;
...
```

`StrongId` guarda un único valor, expone `.value()`, comparación, `<`, `++` y una especialización de `std::hash`. Consecuencias:

- `PlayerId` y `MapId` son tipos distintos aunque ambos envuelvan `uint16_t`; intercambiarlos no compila.
- El constructor es `explicit`: no hay conversiones implícitas desde el entero o string subyacente. Las conversiones se ven en el código (`PlayerId{ id }`).
- Sirve como clave de `unordered_map` gracias al hash; `<` queda disponible para contenedores ordenados.
- `ItemId` usa `std::string` porque los items se definen en el TOML de contenido con IDs legibles y estables. Los IDs de entidades generadas en runtime (jugadores, mapas, placeables) usan enteros; `PlaceableId` es `uint32_t` porque crece con los objetos colocados.

La alternativa `using PlayerId = uint16_t` no da ninguna seguridad. Un `enum class` serviría para IDs numéricos fijos, pero no para un `ItemId` basado en string ni para reutilizar comparación, hash e incremento sin duplicar código. El template cubre ambos casos. El costo es más verbosidad en firmas y mensajes de error; se acepta porque los cruces de IDs se detectan al compilar.

## Movimiento de entidades y colisiones

`MovableEntity` es la base común de jugadores, enemigos y animales. Guarda dos coordenadas sincronizadas: `MapPosition` indica el tile que la entidad ocupa principalmente, mientras `units` conserva su posición precisa. Un tile mide 16 unidades (`UNITS_PER_TILE`, igual al tamaño de los sprites); las entidades ocupan un área de un tile. Al moverse, el tile lógico cambia al cruzar la mitad del siguiente, aunque la entidad se detenga entre tiles. `TileUnits` centraliza las conversiones y calcula qué tiles toca esa área.

La orden de movimiento sólo guarda dirección y estado `is_moving` en el jugador. Después, `WorldMovementService` acumula el tiempo transcurrido y lo convierte a unidades según la velocidad configurada y el multiplicador del jugador. Consume el acumulador de a una unidad por paso: antes de actualizar la posición exacta, pregunta a `World::can_occupy` si el destino está libre. Si queda bloqueado, detiene el movimiento y descarta el resto acumulado. Al cruzar a otro tile, revisa si hay un portal y, de ser así, cambia al destino. Enemigos y animales tienen sus propios servicios de movimiento, pero también consultan `World::can_occupy`.

La validación combina dos fuentes de colisión:

- **Estática, definida por el mapa:** `TileProperties::walkable` indica si el suelo permite pasar. `Map::is_area_walkable` comprueba todos los tiles que toca el área de la entidad, y también rechaza posiciones fuera del mapa o sobre un nodo mineral. Los placeables añadidos durante la partida registran una celda no transitable y la liberan al retirarse.
- **Dinámica, definida por ocupantes actuales:** `GameLoop` mantiene actualizada la lista que entrega a `World`: jugadores, enemigos vivos y animales. `DynamicCollision` descarta a la entidad que intenta moverse y a ocupantes de otros mapas; para el resto, bloquea si el tile de destino está ocupado o si sus áreas en unidades se solapan. En tiles de portal no se aplica esta colisión dinámica, para permitir que las entidades coincidan allí y puedan entrar.

El editor comparte `TileProperties` con el servidor. Cada definición de tile del editor aporta valores de `walkable`, `tillable`, `plantable`, `interactable`, `spawn_zone` y `mineral_zone`.`walkable` alimenta la colisión estática; las demás propiedades habilitan reglas como labrar/plantar, interacción y zonas de aparición.

```mermaid
flowchart TD
    command["StartMovementCommand: fija dirección y estado"] --> player["Player / MovableEntity"]
    loop["GameLoop: actualiza el mundo"] --> movement["WorldMovementService"]
    loop --> refresh["GameLoop::refresh_collisions"]
    refresh --> participants["Lista de jugadores, enemigos vivos y animales"]
    player --> movement
    movement --> step["Propone el siguiente paso de 1 unidad"]
    step --> check{"World::can_occupy"}
    check --> static["Map::is_area_walkable<br/>walkable, celdas y minerales"]
    check --> dynamic["DynamicCollision::is_occupied"]
    participants --> dynamic
    static --> accepted{"¿Ambas comprobaciones están libres?"}
    dynamic --> accepted
    accepted -->|Sí| units["MovableEntity::set_units"]
    accepted -->|No| stop["Detiene movimiento y limpia acumulador"]
    units --> position["Actualiza unidades y tile ocupado"]
    position --> portal["Si cruza de tile: busca y entra al portal"]
```

## Comandos

`CommandHandler` mantiene un registro de tipo de solicitud a handler. Los handlers se agrupan por responsabilidad (`MovementHandlers`, `InventoryHandlers`, `MarketHandlers`, etc.) y se registran al construir `GameHandlers`; así cada feature agrega sus entradas sin ampliar un `switch` global. El handler identifica la solicitud concreta, toma sus datos (jugador, coordenada, slot, cantidad) y los convierte a tipos del dominio cuando hace falta.

Cuando una operación es un comando aislado, el handler crea un `ICommand` concreto. Su constructor captura el contexto necesario y `execute()` coordina el caso de uso; por ejemplo, `StartMovementCommand` aplica el inicio del movimiento y `MoveItemCommand` solicita el movimiento entre slots. En operaciones con una respuesta específica, el handler puede llamar directamente al servicio de aplicación y usar su resultado para responder. En ambos casos las reglas quedan en servicios y objetos del dominio, no en la selección del handler.

Las acciones sobre el mundo tienen dos rutas compuestas. La interacción prueba objetivos en un orden definido: regalo, cama, comerciante, centro comunitario, cofre de mazmorra, cofre colocado, cosecha y ordeño; el primer objetivo reconocido termina la búsqueda. El uso del objeto seleccionado intenta recoger o colocar decoración, atacar, minar y, finalmente, delega en herramientas/semillas de granja o en el uso normal del inventario. Esta prioridad evita que una sola intención modifique varios subsistemas.

```mermaid
flowchart TD
    A[Solicitud del jugador] --> B[GameLoop procesa la solicitud]
    B --> C[CommandHandler encuentra el handler registrado]
    C --> D{Tipo de acción}
    D -->|Movimiento / slots| E[Handler crea ICommand]
    D -->|INTERACT| F[Busca el objetivo según prioridad]
    D -->|USE_ITEM| G[Prueba decoración, combate, minería y granja]
    D -->|Mercado / Centro / cofres| H[Handler llama al servicio correspondiente]
    E --> I[Servicio de aplicación]
    F --> I
    G --> I
    H --> I
    I --> J[Servicio valida y modifica el dominio]
    J --> K[El caso de uso devuelve un resultado]
    K --> L[Handler y publisher reflejan el estado actualizado]
```

El handler actúa como borde de entrada: extrae datos y selecciona el caso de uso, pero no contiene reglas del juego. La aplicación valida y coordina; el dominio protege las transiciones de estado. Luego el handler puede traducir el resultado de una acción puntual, mientras `GameStatePublisher` recopila cambios persistentes de mundo, inventario y estadísticas.

```mermaid
flowchart TD
    loop["game_loop.cpp"] --> dispatch["command_handler.cpp"]
    dispatch --> register["game_handlers.cpp"]
    register --> inventoryHandler["command_handlers/inventory_handlers.cpp"]
    register --> marketHandler["command_handlers/market_handlers.cpp"]
    inventoryHandler --> command["application/command/use_item_cmd.cpp"]
    command --> farm["application/farming/farm_service.cpp"]
    farm --> crop["domain/farming/crop.cpp"]
    farm --> map["domain/world/map/map.cpp"]
    marketHandler --> market["application/market/market_service.cpp"]
    market --> vendor["domain/market/vendor.cpp"]
    market --> player["domain/player/player.cpp"]
    publisher["state/game_state_publisher.cpp"] --> worldState["state/world_state_builder.cpp"]
    publisher --> playerState["state/player_state_builder.cpp"]
```

## Tiempo de juego

### Representación

`GameTime` es `{day, hour, minute}`. El día de juego empieza a las 6:00 y termina a las 2:00 del día calendario siguiente. `minutes_into_day()` lleva el reloj a un rango contiguo de 0 a 1200:

- 6:00 → 0
- 23:59 → 1079
- 0:00 → 1080 (las horas menores a 6 se suman a 24)
- 2:00 → 1200

Eso permite que el día cruce la medianoche sin casos especiales: las 0:00–1:59 pertenecen al mismo día de juego que empezó a las 6:00. `is_day_ending()` es exactamente `hour == 2 && minute == 0`.

### `GameClock`

`GameClock` guarda el `GameTime` actual, una tasa en minutos de juego por segundo real y un acumulador de minutos fraccionarios. El `GameLoop` le pasa el tiempo real transcurrido desde su última actualización, calculado a partir de los frames transcurridos y la duración objetivo del frame; si el bucle se atrasa, se incluyen los frames perdidos para que el reloj no dependa de la frecuencia con que se ejecutó esa iteración.

`advance(real_dt)`:

1. Suma `real_dt * rate` al acumulador.
2. Extrae los minutos completos con `floor(accumulator + epsilon)`. Si no hay ninguno, vuelve.
3. Conserva la fracción: `accumulator = max(0, accumulator - whole_minutes)`.
4. Llama a `advance_minutes(whole_minutes)`.

El acumulador evita perder progreso por redondeo: a 30 ticks por segundo y velocidad media, cada tick suma ~0.0476 minutos de juego, por lo que la mayoría de los ticks no alcanza un minuto entero. El epsilon compensa el error de punto flotante cuando la fracción está prácticamente en el siguiente entero.

`advance_minutes` representa el día como un tramo continuo de 1200 minutos desde las 6:00:

- Calcula los minutos actuales mediante `GameTime::minutes_into_day()` y limita el avance a los minutos que faltan para llegar a 1200. Por eso un `dt` grande puede alcanzar el final, pero no avanzar el reloj más allá de las 2:00.
- Reconstruye hora y minuto desde el tramo: `hour = (6 + target / 60) % 24`, `minute = target % 60`. El módulo convierte las horas 24 y 25 en 0 y 1, manteniéndolas dentro del mismo día de juego.

`jump_to_next_day` es una transición aparte de `advance_minutes`: incrementa el número de día y fija el reloj en 6:00. No reinicia el acumulador fraccionario; la fracción que todavía no completó un minuto se conserva para el siguiente avance.

### `TimeService` y eventos

`TimeService` envuelve el reloj y una referencia a `TimeEvents`. `update(real_dt)` guarda la hora anterior, avanza el reloj y comprueba si llegó al límite de las 2:00. Al cruzarlo, publica `DayEnding`; `DayService`, suscripto a ese evento al construirse, procesa el cierre antes de que el reloj salte al día siguiente. Después `TimeService` llama a `sleep_until_next_day`, que avanza el día, vuelve a las 6:00 y publica `DayChanged`.

Hay otras dos rutas para dormir y avanzar el día. Si todos los jugadores quedan inconscientes, `DayService::update()` procesa el cierre y llama a `sleep_until_next_day`; si todos los jugadores conectados confirmaron que están listos, `finish_early_day()` hace lo mismo sin esperar a las 2:00. En cambio, al llegar naturalmente a las 2:00, el callback de `DayEnding` procesa el cierre y es `TimeService` quien realiza el salto. En todos los casos, `DayChanged` se emite después del salto, para que los suscriptores trabajen sobre el nuevo día.

`GameLoop` se suscribe a `DayChanged`. Su callback actualiza el día del mercado, regenera minerales, enemigos y cofres de mazmorra, limpia los cooldowns de combate, avanza cultivos y producción animal, y guarda el estado de inicio del nuevo día. En paralelo, `DayService` se ocupa del cierre de los jugadores: colapsa a quienes no durmieron cuando el cierre es forzado, los lleva a sus puntos de reaparición, aplica el descanso correspondiente y reinicia el estado de espera. Así el reloj emite hitos; los servicios de aplicación deciden qué estado del juego cambia en cada hito.

### Configuración de la velocidad

`TimeConfig::game_minutes_per_real_second()` calcula `1200 / (real_minutes_per_day * 60)`: el tramo del reloj de 6:00 a 2:00 dura 1200 minutos de juego. El loader elige `real_minutes_per_day` de `[time.day_speeds]` usando `game.day_speed`: slow = 21, medium = 14 y fast = 7 minutos reales. Las tasas resultantes son aproximadamente 0.9524, 1.4286 y 2.8571 minutos de juego por segundo real, respectivamente. En medium, un minuto de juego tarda unos 0.7 segundos reales y el tramo completo de 20 horas dura 14 minutos reales; a 30 Hz, un tick ideal representa ~0.0476 minutos de juego.

La única variable temporal expuesta en la configuración es la velocidad real del día (`time.day_speeds`, seleccionada por `game.day_speed`). El reloj mantiene fijo el horario de 6:00 a 2:00 y sus 1200 minutos de juego; `GameClock` y `GameTime::is_day_ending()` aplican esos límites.

```mermaid
flowchart TD
    loop["GameLoop: actualización"] --> time["TimeService::update"]
    time --> advance["GameClock::advance"]
    advance --> ending{"¿Llegó a las 02:00?"}
    ending -->|No| continues["El día continúa"]
    ending -->|Sí| dayEnding["Publica DayEnding"]
    dayEnding --> forcedClose["DayService procesa el cierre forzado"]
    forcedClose --> sleep

    loop --> dayUpdate["DayService::update"]
    dayUpdate --> unconscious{"¿Todos están inconscientes?"}
    unconscious -->|Sí| collapseClose["Procesa el cierre forzado"]
    collapseClose --> sleep
    unconscious -->|No| ready{"¿Todos confirmaron que están listos?"}
    ready -->|Sí| earlyClose["finish_early_day: procesa el cierre"]
    earlyClose --> sleep
    ready -->|No| continues

    sleep["TimeService::sleep_until_next_day"]
    sleep --> clockJump["GameClock::jump_to_next_day<br/>avanza el día y fija 06:00"]
    clockJump --> dayChanged["Publica DayChanged"]
    dayChanged --> dayChange["GameLoop::on_day_changed"]
    dayChange --> farm["application/farming/farm_service.cpp"]
    dayChange --> animals["application/animal/animal_service.cpp"]
    dayChange --> dungeon["application/dungeon/dungeon_service.cpp"]
    dayChange --> combat["application/enemy/combat_service.cpp"]
    farm --> crop["domain/farming/crop.cpp"]
    animals --> animal["domain/animal/animal.cpp"]
    forcedClose --> player["domain/player/player.cpp"]
    collapseClose --> player
    earlyClose --> player
```

## Minería

La generación de nodos y la extracción están en `MiningService`; el estado por tile (mineral y golpes restantes) pertenece a `Map`. Para generar, el servicio combina el nivel de caverna, los pesos y límites de `GameConfig` con las zonas válidas del mapa y el `ItemRegistry`. Descarta tiles ocupados o no habilitados, calcula cuántos nodos ubicar y crea cada nodo con su cantidad de golpes.

En una extracción, `use_selected_tool` primero identifica al jugador y verifica que el item seleccionado sea una herramienta de tipo pico. Luego resuelve el click al mapa y tile objetivo dentro del radio permitido, y consulta el nodo. Si el golpe lo agotaría, precomprueba que el item exista y haya capacidad en el inventario; sólo después cobra energía y pide a `Map` aplicar el golpe. Al agotarse, calcula la posibilidad de rotura; si el nodo no se rompe, deposita una unidad, y luego evalúa el posible evento de manada. El resultado diferencia acción reconocida, éxito, agotamiento, rotura y evento secundario, de modo que la capa que llamó al servicio sabe si debe continuar probando otros usos del item.

```mermaid
flowchart TD
    handler["command_handlers/inventory_handlers.cpp"] --> mining["application/mining/mining_service.cpp"]
    mining --> player["domain/player/player.cpp"]
    mining --> map["domain/world/map/map.cpp"]
    map --> node["domain/mining/mineral_node.h"]
    mining --> items["application/item/item_registry.cpp"]
    mining --> inventory["domain/inventory/inventory.cpp"]
    dungeon["application/dungeon/dungeon_service.cpp"] --> mining
```

## Enemigos

### Aparición y políticas por tipo

`GameServices` crea un `EnemyService` con jugadores, mundo y `GameConfig`. Durante la composición, `EnemyService` crea una política por tipo y las indexa por `EnemyKind`. `StatsEnemyBehavior` comparte reglas comunes: lee estadísticas iniciales, nivel mínimo, peso de aparición y recompensas probabilísticas. Las clases concretas sobrescriben sólo las diferencias, mediante `IEnemyBehavior`; por eso el algoritmo de aparición no necesita ramas específicas para cada enemigo.

`DungeonService::spawn_initial()` solicita la primera generación al iniciar la partida; `advance_day()` repite la generación al comenzar cada nuevo día. Ambos delegan en `EnemyService::spawn_enemies()`, que limpia las instancias de enemigos y estado de movimiento anteriores, y pasa el trabajo a `EnemySpawnService`. Este recorre mapas de caverna y, por cada grupo configurado, arma las opciones elegibles: el comportamiento debe poder liderar grupos, tener peso positivo y aceptar el nivel de caverna y las restricciones de unicidad. Luego elige una opción con una distribución ponderada por `spawn_weight`.

El comportamiento elegido entrega la composición del grupo. El esqueleto retorna un integrante; el orco sortea la cantidad entre sus mínimos y máximos; la vampira genera una pareja fija y vincula los IDs de ambos miembros. El spawn busca tiles libres marcados como `spawn_zone`, excluye áreas ocupadas por jugadores y enemigos, y crea cada entidad usando sus estadísticas iniciales. Si una política exige grupo completo y no hay suficientes ubicaciones, no genera un grupo parcial. Las instancias conservan su propio estado mutable (vida, dirección, posición, daño y temporizadores) en `Enemy`.

```mermaid
flowchart TD
    initial["game_loop.cpp: spawn_initial_dungeon"] --> dungeon["application/dungeon/dungeon_service.cpp"]
    daily["game_loop.cpp: on_day_changed"] --> dungeon
    dungeon --> service["application/enemy/enemy_service.cpp: spawn_enemies"]
    service --> spawn["application/enemy/enemy_spawn_service.cpp"]
    service --> behavior["IEnemyBehavior + políticas concretas"]
    behavior --> config["GameConfig: elegibilidad, peso y stats"]
    spawn --> candidates["PositionSearch + tiles spawn_zone"]
    candidates --> occupied["PlayerManager + enemigos existentes"]
    spawn --> entity["domain/enemy/enemy.cpp: instancias y estado"]
    behavior --> link["link_group: partner_id"]
    link --> entity
```

### Movimiento y seguimiento de jugadores

En cada frame, `GameLoop` llama primero a `EnemyService::update(dt)`. Para cada enemigo, el servicio actualiza sus temporizadores mediante `Enemy::tick`: los enemigos muertos esperan su reanimación y, si un jugador ocupa el área de reaparición, el contador se pausa hasta que quede libre. Al revivir, se descarta el acumulador de movimiento pendiente para que no avance de golpe.

Para enemigos activos, `NearestPlayerService` busca al jugador accionable más cercano en el mismo mapa y dentro de `aggro_radius`; la distancia se calcula en unidades y se convierte a tiles. El movimiento se acumula según el tiempo transcurrido, la velocidad configurada y el multiplicador particular del enemigo. Al principio de cada tile, si encontró objetivo ordena direcciones candidatas hacia el jugador (primero el eje de mayor separación, luego alternativas para rodear obstáculos); si no encontró a nadie dentro del radio, elige una dirección aleatoria. `World::can_occupy` valida cada paso contra colisiones. Si un obstáculo dinámico bloquea a un enemigo a mitad de tile, puede retroceder al inicio para volver a elegir dirección en la siguiente actualización.

Cuando el objetivo ya está dentro de `attack_radius`, el movimiento se detiene. El acercamiento y el golpe son responsabilidades distintas: `EnemyService` mueve y frena al enemigo; `CombatService::update(dt)`, que `GameLoop` ejecuta después, decide si puede atacar según su cooldown.

```mermaid
flowchart TD
    loop["game_loop.cpp: update del frame"] --> service["application/enemy/enemy_service.cpp: update"]
    service --> tick["domain/enemy/enemy.cpp: tick y timers"]
    service --> target["application/enemy/nearest_player_service.cpp"]
    target --> players["PlayerManager: jugador accionable, mismo mapa y aggro_radius"]
    target --> move["EnemyService: acumula velocidad y elige dirección"]
    move --> world["domain/world/world.cpp: can_occupy"]
    world --> entity["domain/enemy/enemy.cpp: posición y dirección"]
    service -->|en rango de ataque| combat["application/enemy/combat_service.cpp: update"]
```

### Ataques y efectos de muerte

Para el ataque del jugador, `InventoryHandlers` prueba el uso seleccionado. `CombatService::player_attack` reconoce una espada, resuelve el mapa y el enemigo vivo más cercano al click que esté dentro del radio de interacción y del radio de ataque, y sólo entonces consume energía. Antes de aplicar el golpe captura un `EnemyDefeat` con el atacante, tipo de enemigo, nivel de caverna e IDs de pareja/grupo; ese snapshot es necesario porque una entidad derrotada puede cambiar de estado al resolverse el daño.

El daño y la muerte se aplican en `EnemyService::damage_enemy`, que consulta la política del tipo. `Enemy::take_damage` reduce la vida y marca la entidad muerta cuando llega a cero; el comportamiento construye un `DeathResolution` con los efectos configurados. `EnemyService` aplica la muerte y sus efectos (el esqueleto programa su reanimación; la muerte de un vampiro solicita frenesí de la pareja y el efecto de sangre), y devuelve la recompensa en el resultado. `CombatService` acredita ese oro al jugador y, si el enemigo murió, notifica a los listeners con el snapshot `EnemyDefeat`.

El efecto de sangre se dispara cuando muere un vampiro cerca de un jugador gravemente herido o cuando un jugador entra por primera vez en ese estado (por debajo de la fracción de vida configurada). `EnemyService` busca vampiros muertos elegibles dentro del radio de sangre y programa su reanimación. El seguimiento de jugadores heridos evita volver a disparar el efecto en cada frame mientras sigan heridos; al recuperarse, se quitan de ese registro.

```mermaid
flowchart TD
    playerHandler["command_handlers/inventory_handlers.cpp"] --> combat["application/enemy/combat_service.cpp: player_attack"]
    combat --> validate["arma, objetivo, mapa, rango y energía"]
    validate --> snapshot["EnemyDefeat capturado antes del daño"]
    snapshot --> damage["application/enemy/enemy_service.cpp: damage_enemy"]
    damage --> entity["domain/enemy/enemy.cpp: take_damage y die"]
    damage --> policy["IEnemyBehavior: death_effect"]
    policy --> entity
    combat --> listener["ICombatEventListener: sólo si murió"]
    listener --> community["CommunityCenterService -> CommunityCenter"]
    loop["game_loop.cpp: registro de daño recibido"] --> service["EnemyService: update_wounded_players"]
    service --> blood["EnemyService: trigger_blood"]
    blood --> entity
```

Los ataques de los enemigos siguen otro recorrido. `CombatService::update(dt)` busca para cada enemigo vivo y con daño al jugador más cercano dentro de `attack_radius`, reduce el cooldown existente y ataca cuando éste llega a cero. Emite un `EnemyAttackEvent`; `GameLoop` registra el daño recibido en `CommunityCenterService` para invalidar el seguimiento de salas sin daño. Así la muerte provocada por el jugador y el daño recibido por el jugador alimentan flujos distintos.

### Eventos para el Centro Comunitario

Al producirse una muerte, `CombatService` notifica a los listeners registrados con el snapshot `EnemyDefeat`. `GameServices` registra a `CommunityCenterService` como `ICombatEventListener`; el centro interpreta los campos para los requisitos de niveles consecutivos y parejas. En el requisito de grupo, `CommunityCenter` acumula enemigos distintos por `EnemyGroupId`.

`EnemySpawnService::spawn_group()` asigna un único ID a todos los integrantes generados juntos, lo que permite que las derrotas de varios orcos del mismo grupo contribuyan al objetivo.

La condición de supervivencia se registra por separado: `GameLoop::observe_community_rooms()` comunica el mapa actual, si hay una calavera viva en él y si el jugador sigue consciente; los eventos de daño de `CombatService::update()` se registran aparte. El centro decide si la visita satisface el requisito cuando cambia el contexto de la sala.

```mermaid
flowchart LR
    combat["CombatService: EnemyDefeat"] --> listener["ICombatEventListener"]
    listener --> service["CommunityCenterService"]
    service --> domain["CommunityCenter::record_enemy_defeat"]
    domain --> consecutive["niveles consecutivos por jugador"]
    domain --> pair["IDs de pareja derrotados"]
    domain --> group["muertes agrupadas por EnemyGroupId"]
    loop["GameLoop: observe_community_rooms"] --> service
    attack["CombatService: EnemyAttackEvent"] --> loop
    loop -->|daño al jugador| service
```

## Cultivos

`CropRegistry` indexa definiciones por ID y por semilla. Cada `Crop` en el mapa conserva su progreso particular: días de crecimiento del ciclo, riegos de hoy, días regados completamente, días listo, cosecha hecha y si está en rebrote. El objeto de dominio es quien implementa `water`, `advance_day`, `is_ready` y `harvest`; `FarmService` resuelve jugador/tile/mapa, herramienta, catálogo e inventario para coordinar esas transiciones.

El cierre del día descarta el contador de riegos y sólo suma crecimiento según la regla de la definición. La cosecha se divide en previsualización y confirmación: `preview_harvest(luck)` calcula producto, cantidad y calidad sin mutar el cultivo; el servicio verifica que el item exista y que quepa la pila completa. Recién entonces `Map::harvest` cambia la instancia (la marca cosechada o reinicia su ciclo para rebrote) y el producto se agrega al inventario. Este orden evita que un inventario lleno consuma una cosecha. El mismo `luck` se usa para la vista previa y la mutación final, para que ambos resultados coincidan.

```mermaid
flowchart TD
    harvestHandler["command_handlers/interaction_handlers.cpp"] --> farm["application/farming/farm_service.cpp"]
    useHandler["command_handlers/inventory_handlers.cpp"] --> farm
    dayLoop["game_loop.cpp: on_day_changed"] --> farm
    farm --> registry["application/farming/crop_registry.cpp"]
    farm --> map["domain/world/map/map.cpp"]
    map --> crop["domain/farming/crop.cpp"]
    farm --> items["application/item/item_registry.cpp"]
    farm --> inventory["domain/inventory/inventory.cpp"]
```

## Animales

`Animal` concentra la máquina de estados de producción: días desde la última producción y cantidad pendiente. `advance_day` incrementa el contador hasta el umbral; al alcanzarlo, crea un producto pendiente y reinicia el contador. Si la definición no acumula, no genera más mientras haya uno sin recoger; si acumula, puede seguir produciendo. `AnimalService` administra el conjunto de instancias, aplica límites por especie y busca tiles libres para agregar/restaurar animales; asigna una posición y la quita de la lista de candidatos para no repetirla.

La recolección calcula cuánto cabe en el inventario con la definición del producto antes de consumir los pendientes. `Animal::milk(cantidad)` reduce únicamente lo recogido; lo que no entró permanece para más tarde. Este contrato evita que las reglas de producción dependan de un jugador específico y permite que distintos casos de uso (interacción, comandos de cuidado o recompensa) llamen al mismo servicio.

```mermaid
flowchart TD
    interaction["command_handlers/interaction_handlers.cpp"] --> service["application/animal/animal_service.cpp"]
    dayLoop["game_loop.cpp: on_day_changed"] --> service
    reward["application/community/community_center_service.cpp"] --> service
    service --> animal["domain/animal/animal.cpp"]
    service --> registry["application/item/item_registry.cpp"]
    service --> inventory["domain/inventory/inventory.cpp"]
```

## Decoración

`DecorationService` convierte el item del catálogo en un `Placeable` concreto, lo registra en `Map` y agrega una celda no caminable. Antes de hacerlo resuelve jugador, slot, categoría, tipo de mapa, límites y ocupación. La confirmación consume el item después de registrar el placeable; si falla el descuento, elimina tanto el objeto como la celda para restaurar el estado inicial. `Map` mantiene los placeables y una revisión del layout, de modo que el publisher puede detectar cuándo necesita reconstruirlo.

La recolección sigue el orden transaccional inverso. Primero valida destino y slot vacío; después toma una copia de los slots y del flag de cambio del inventario. Si el objeto es un cofre, intenta agregar cada stack del contenido y luego el cofre mismo. Si algún stack no cabe, restaura exactamente la copia y el flag: el mapa todavía no fue tocado. Sólo cuando todo cabe retira el placeable y libera su celda.

```mermaid
flowchart TD
    handler["command_handlers/inventory_handlers.cpp"] --> service["application/decoration/decoration_service.cpp"]
    service --> item["application/item/item_registry.cpp"]
    service --> placeable["domain/decoration/placeable.cpp"]
    service --> map["domain/world/map/map.cpp"]
    service --> inventory["domain/inventory/inventory.cpp"]
```

### Cofres y transferencia entre inventarios

Un cofre común es un `Placeable` que implementa `IContainer`; `CommonChestService` guarda qué `PlaceableId` tiene abierto cada jugador, pero la carga está en el propio `Chest`. Al abrir/cerrar, el servicio resuelve el cofre por mapa/coordenada y valida distancia. Antes de transferir vuelve a resolver el cofre abierto, comprueba que siga existiendo y esté al alcance, valida lado y rangos de ambos slots, y rechaza el origen vacío.

Luego hay dos formas de mover. Si la cantidad es cero, se usa `Inventory::move_to`: mueve el stack entero a un slot vacío, combina stacks compatibles respetando calidad y máximo, o intercambia stacks incompatibles. Si la cantidad es positiva, `InventoryService::transfer_between` captura ID, calidad y límite del stack, retira hasta la cantidad pedida y agrega al destino; si queda remanente, lo devuelve al origen. De esa manera el caso de uso comparte las reglas de inventario entre cofre y jugador sin duplicar apilado, calidad ni límites. Si el jugador se aleja o el cofre deja de existir, `prune_stale` elimina la asociación abierta.

Los cofres de mazmorra no implementan `IContainer`: son entidades de recompensa con estado abierto/cerrado y cantidad de oro. Se mantienen en `DungeonChestService`, aparte de los muebles colocables, y abrir uno es una transición idempotente: sólo la primera apertura acredita el oro.

```mermaid
flowchart TD
    interaction["command_handlers/interaction_handlers.cpp"] --> common["application/decoration/common_chest_service.cpp"]
    interaction --> dungeon["application/dungeon/dungeon_chest_service.cpp"]
    containerHandler["command_handlers/container_handlers.cpp"] --> common
    common --> chest["domain/decoration/chest.cpp"]
    common --> inventoryService["application/inventory/inventory_service.cpp"]
    inventoryService --> inventory["domain/inventory/inventory.cpp"]
    dungeon --> player["domain/player/player.cpp"]
    dungeon --> map["domain/world/map/map.cpp"]
```

## Mercado

`MarketService` separa la definición del vendedor, el catálogo del día, las tablas de precio y la ejecución de la operación. La conversación guarda el ID del vendedor asociado al jugador; después cada compra/venta vuelve a validar el jugador, el vendedor y su proximidad, así que recordar una conversación no equivale a autorizar una transacción.

La compra comprueba cantidad, producto, disponibilidad del vendedor, precio y oro. Para un item normal también calcula espacio para toda la cantidad antes de agregar; cobra sólo después de confirmar el agregado. Un animal usa otra ruta porque se registra en `AnimalService`, no como stack. La venta resuelve el stack por ID y calidad, confirma cantidad, categoría vendible, aceptación del vendedor y precio; retira primero el producto y luego acredita el oro. Ambos caminos devuelven `TradeResult`/`TradeStatus` para que la capa de entrada pueda presentar éxito o una causa concreta sin implementar reglas comerciales.

Los precios base se seleccionan por categoría del item y se ajustan mediante `QualityUtils`; los bonos temporales se programan para el próximo día a través de `IMarketBonusReceiver`. `CommunityCenterService` depende de esa interfaz en vez de incluir o conocer `MarketService`; durante la composición, `GameServices` conecta el receptor.

```mermaid
flowchart TD
    handler["command_handlers/market_handlers.cpp"] --> market["application/market/market_service.cpp"]
    market --> vendor["domain/market/vendor.cpp"]
    market --> item["domain/item/item.h"]
    market --> inventory["domain/inventory/inventory.cpp"]
    market --> player["domain/player/player.cpp"]
    market --> animals["application/animal/animal_service.cpp"]
    community["application/community/community_center_service.cpp"] --> receiver["application/community/i_market_bonus_receiver.h"]
    receiver -. implemented by .-> market
```

## Centro Comunitario

`CommunityCenter` mantiene por índice el progreso, completitud y reclamo de cada requisito/set. Las definiciones vienen de datos, mientras el estado de runtime se inicializa aparte y se puede restaurar. `add_progress` limita el incremento al faltante y sólo admite requisitos acumulativos de objetos/oro; `refresh_set` deriva la completitud general a partir de sus requisitos. `CommunityCenterService` valida la identidad y solicitud, coordina retiros de inventario/oro, actualiza el centro y aplica la recompensa al reclamar un set completo que aún no estaba reclamado.

Las reglas no acumulativas se conectan como observadores de eventos del dominio: derrota de enemigo y daño del jugador se registran en el centro; la observación de entrada/salida de mapa mantiene el contexto de la visita a una sala. Este diseño permite que los casos de combate y movimiento informen hechos, y que sólo el centro interprete si esos hechos satisfacen un requisito.

### Set de cultivos y de metales

Ambos son requisitos acumulativos de tipo `Item`. Comparten el mismo flujo: localizar el requisito definido, verificar que el set no esté reclamado y que el objetivo no esté completo, revisar calidad cuando corresponda, calcular `min(solicitado, faltante, disponible)`, retirar esa cantidad y sumar progreso. Los distintos objetivos no requieren condicionales nuevos en el servicio; cambian los datos declarados.

```mermaid
flowchart TD
    handler["command_handlers/community_center_handlers.cpp"] --> service["application/community/community_center_service.cpp"]
    service --> center["domain/community/community_center.cpp"]
    service --> set["domain/community/community_set.h"]
    service --> inventory["domain/inventory/inventory.cpp"]
```

### Set de productor animales

La recompensa es un dato de tipo `Animals`. Al reclamarla, `CommunityCenterService` delega el alta en `AnimalService`, que aplica definiciones, capacidad y ubicaciones disponibles. Si el servicio devuelve una cantidad rechazada y la recompensa permite fallback, el centro convierte sólo esa diferencia a oro. La recompensa reutiliza el mismo límite que una compra del mercado, sin implementar una segunda colección de animales.

```mermaid
flowchart TD
    handler["command_handlers/community_center_handlers.cpp"] --> service["application/community/community_center_service.cpp"]
    service --> animals["application/animal/animal_service.cpp"]
    animals --> registry["application/animal/animal_registry.cpp"]
    animals --> animal["domain/animal/animal.cpp"]
    service --> player["domain/player/player.cpp"]
```

### Set de pelea

`EnemyDefeat` lleva el ID del atacante, el tipo, `EnemyGroupId`, el ID de pareja y el nivel de caverna; `CombatService` captura estos valores antes de que la resolución de muerte altere al enemigo. Al notificar, `CommunityCenter` aplica la condición configurada: guarda niveles derrotados por jugador y calcula la mayor racha consecutiva; para pareja conserva los IDs muertos y cuenta una pareja cuando ambos IDs asociados aparecen; para grupos cuenta enemigos distintos bajo el mismo `EnemyGroupId` y conserva el mejor conteo.

La condición de supervivencia no nace de una muerte. El bucle mantiene por jugador el mapa visitado, si observó una calavera y si recibió daño. Al salir del mapa, el centro acredita el avance sólo cuando se habían cumplido esas condiciones; luego inicializa el seguimiento de la nueva sala. La composición registra una sola conexión `CombatService → ICombatEventListener → CommunityCenterService`, así el combate no necesita una referencia directa a bundles ni una llamada específica por cada set.

```mermaid
flowchart TD
    attackHandler["command_handlers/inventory_handlers.cpp"] --> combat["application/enemy/combat_service.cpp"]
    combat --> enemies["application/enemy/enemy_service.cpp"]
    combat --> listener["application/enemy/i_combat_event_listener.h"]
    listener --> communityService["application/community/community_center_service.cpp"]
    loop["infrastructure/game/game_loop.cpp"] --> communityService
    communityService --> center["domain/community/community_center.cpp"]
```

### Set de dinero y aplicación de recompensas

La donación de oro usa el mismo acumulador que un requisito de ítem, con `amount` como objetivo y el oro actual como límite de disponibilidad. La recompensa de mercado se ilustra como: `CommunityCenterService` llama a `IMarketBonusReceiver`, y `MarketService` conserva el bono programado hasta el día indicado. Otras recompensas se resuelven con colaboradores dedicados para inventarios, stats y animales; el `RewardKind` decide qué datos de `Reward` aplicar.

```mermaid
flowchart TD
    handler["command_handlers/community_center_handlers.cpp"] --> service["application/community/community_center_service.cpp"]
    service --> center["domain/community/community_center.cpp"]
    service --> player["domain/player/player.cpp"]
    service --> inventory["domain/inventory/inventory.cpp"]
    service --> animalService["application/animal/animal_service.cpp"]
    service --> bonusPort["application/community/i_market_bonus_receiver.h"]
    bonusPort -. implemented by .-> market["application/market/market_service.cpp"]
```

## Regalos entre jugadores

El regalo se inicia desde la interacción con otro jugador, no desde una transferencia inmediata del inventario. `InteractionHandlers` busca un jugador distinto del que interactúa, en el mismo mapa, en la coordenada seleccionada y dentro del radio de interacción. Si lo encuentra, toma el objeto seleccionado por el oferente: `InventoryService::is_giftable()` consulta su definición en `ItemRegistry`, y `Item::is_giftable()` permite objetos que no sean herramientas ni la cama. Si no hay objeto seleccionado, la interacción se consume sin crear una oferta; si no es regalable, se informa al oferente y no se crea.

`GiftService` mantiene cada oferta pendiente como datos temporales: identificador, oferente, destinatario, slot del inventario e ID del objeto. Crear la oferta no descuenta ni reserva el objeto; el destinatario decide antes de que ocurra cualquier cambio en los inventarios. Al rechazar, se elimina la oferta y se informa al oferente. Al aceptar, `InventoryService::transfer_item()` intenta pasar una unidad desde el slot guardado. La transferencia preserva la calidad, respeta la capacidad y los límites de apilado del inventario receptor, y devuelve al origen cualquier parte que no pudo agregar. Si no se transfirió nada, el oferente recibe un aviso; si tuvo éxito, ambos jugadores reciben la confirmación.

Las ofertas también se limpian cuando un jugador se desconecta: si era oferente, se eliminan sus ofertas y se notifica a los destinatarios; si era destinatario, se eliminan las ofertas dirigidas a él.

```mermaid
flowchart TD
    interact["InteractionHandlers::handle_interact()"] --> gift["InteractionHandlers::try_gift()"]
    gift --> proximity{"Otro jugador en el mapa,\ncoordenada y radio válidos"}
    proximity -->|no| other["Continúa con otras interacciones"]
    proximity -->|sí| selected["Player::get_selected_item()"]
    selected --> eligibility["InventoryService::is_giftable()"]
    eligibility --> item["Item::is_giftable()"]
    item -->|no| rejectItem["No crea oferta"]
    item -->|sí| offer["GiftService::create_offer()"]
    offer --> response["InteractionHandlers::handle_gift_response()"]
    response --> take["GiftService::take_offer()"]
    take --> decision{"Acepta"}
    decision -->|no| remove["Oferta eliminada;\navisa al oferente"]
    decision -->|sí| transfer["InventoryService::transfer_item()"]
    transfer --> inventory["Inventarios de ambos jugadores"]
    disconnect["GameLoop::on_player_disconnected()"] --> cancel["InteractionHandlers::cancel_offers_by()"]
    cancel --> cleanup["GiftService::cancel_by_player()"]
    cleanup --> notify["Notifica a destinatarios\nsi se desconecta el oferente"]
```
