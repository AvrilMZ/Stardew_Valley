# Servidor

El servidor es la autoridad del juego: el cliente envía intenciones (moverse, usar un item), el servidor las valida y aplica, y luego difunde el estado resultante. El estado vive en el servidor; el cliente no lo modifica directamente.

El estado de juego se muta en un único hilo (`GameLoop`). Los hilos de red solo encolan solicitudes y envían salidas; por eso el dominio no necesita mutex.

## Organización en capas

```
server/
├── core/           vocabulario compartido: IDs, direcciones
├── domain/         estado y reglas del juego
├── application/    casos de uso y puertos
├── infrastructure/ adaptadores: config, bucle, red
├── config/         valores tuneables
├── data/           contenido del juego
├── main.cpp        entrada
└── server.cpp      composición
```

La dirección de dependencias es `infrastructure → application → domain → core`. `domain` no conoce TOML, sockets, hilos ni el protocolo. `application` conoce el dominio y define los puertos que usan sus casos de uso; `infrastructure` implementa esos puertos cuando corresponden a un adaptador (por ejemplo, `IConfigLoader`). `core` no depende de ninguna otra capa.

`infrastructure/network` es el adaptador de transporte. Su diseño (protocolo, serialización, sockets) fue explicado previamente; hacia adentro solo aporta `ClientRequest` y las salidas encoladas.

`common/` (fuera de `server/`) contiene utilidades compartidas con el cliente: matemáticas, colas, hilos y bucle de ritmo constante. El servidor consume lo que necesita; no es una capa propia.

### core

`StrongId`, los aliases de IDs y `Direction`. Es vocabulario estable que usan todas las capas; no contiene reglas.

### domain

`World`, `Map`, `Tile`, `Player`, `Inventory`, `Item`, `Placeable`/`Bed`/`Chest`, `GameClock`/`GameTime` y las estructuras de configuración. Contiene invariantes y transiciones de estado, pero no sabe de dónde vienen los datos.

### application

Casos de uso: `InventoryService`, `PlayerManager`, `PlayerInitializer`, `ItemRegistry`, `TimeService`, los comandos y los puertos (`IPlayerManager`, `IConfigLoader`). Orquesta el dominio sin conocer el transporte.

### infrastructure

`config` carga TOML y devuelve estructuras del dominio. `game` contiene el bucle, el despacho de comandos y los handlers. `network` es el transporte. `main.cpp` y `server.cpp` son el composition root.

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

## Comandos

`ICommand` tiene un único método `execute()`. Cada comando concreto captura los datos de una intención al construirse y los aplica en `execute()`. `execute()` no recibe parámetros: todo lo necesario se captura en el constructor, así el comando se puede ejecutar cuando el bucle lo decida sin reconstruir el contexto. Los comandos dependen de puertos o servicios de aplicación, nunca de mensajes de protocolo ni de infraestructura concreta.

Flujo de una solicitud:

1. El adaptador de red ya deserializó un mensaje y encoló un `ClientRequest` con `type`, `player_id` y `msg`.
2. `GameLoop::process_requests` saca las solicitudes; las de tipo `Message` van a `CommandHandler::handle`.
3. `CommandHandler` busca el handler registrado para ese tipo de mensaje. No conoce comandos concretos: cada feature registra los suyos (`MovementHandlers`, `InventoryHandlers`).
4. El handler traduce los datos al dominio (por ejemplo, la dirección del protocolo a `core::Direction`) y, cuando el comando necesita payload, hace el cast al mensaje concreto; después construye el comando con `player_id` y llama a `execute()`.

Por qué esta forma:

- El handler es un adaptador de protocolo: traduce, no decide reglas.
- El comando es el límite del caso de uso: tiene todos los datos que necesita, así que se puede probar sin socket ni mensaje.
- El despachador es un registro `tipo de mensaje → std::function`. Agregar una feature es registrar handlers, no editar un `switch` central.

> **SEGUIR DOCUMENTANDO**

## Servicios, puertos y composición

- `IPlayerManager` es el puerto que usan los comandos para buscar, agregar, quitar y listar jugadores. `PlayerManager` lo implementa sobre `World`.
- `PlayerManager::add` es idempotente: si el jugador ya existe, lo devuelve sin reinicializarlo. Una reconexión no duplica inventario ni oro. Para uno nuevo ejecuta `PlayerInitializer`, que agrega las herramientas y la cama al inventario; no coloca ninguna cama en el mapa.
- `PlayerInitializer` valida al construirse que el rango de oro sea válido y que todos los items iniciales existan; después `initialize` agrega los items y sortea el oro. Fallar temprano evita dejar un jugador a medio inicializar.
- `ItemRegistry` es un catálogo inmutable construido una vez desde `GameData`. Rechaza IDs vacíos o duplicados, nombres vacíos y stacks fuera de rango. Las búsquedas devuelven `const Item*` o `nullptr`.
- `InventoryService` orquesta operaciones que involucran al jugador, el catálogo y opcionalmente un `IContainer`. Devuelve cantidades realmente movidas (o un `UseItemResult`) en vez de lanzar excepciones por fallos esperables: inventario lleno, slot inválido, item no usable. `transfer_between` quita del origen, agrega al destino y devuelve el remanente al origen si el destino se llenó, para no perder items.
- `TimeService` y `TimeEvents` se explican en la sección de tiempo.
- > **SEGUIR DOCUMENTANDO**

Composición: `main` carga `GameConfig` y `GameData` con los loaders TOML y construye `Server`. `Server` posee el monitor, el mundo, el catálogo, el inicializador, el manager, el bucle y el acceptor como miembros; el orden de miembros es el orden de dependencias (monitor → mundo → datos → registro → inicializador → manager → bucle → acceptor). `Server::run` arranca el bucle y el acceptor, y espera `q` por stdin.

## Modelo de dominio

### Mundo

- `World` posee mapas (`unique_ptr<Map>` por `MapId`) y jugadores (`unique_ptr<Player>` por `PlayerId`), más un acumulador de movimiento por jugador.
- `Map` posee un `vector<Tile>` plano indexado por `y * width + x`, un mapa de placeables por `PlaceableId` y `bed_of_player`, que asocia cada jugador con su cama. `tile_at` devuelve `nullptr` fuera de rango; `is_walkable` devuelve `false` fuera de rango, así las comprobaciones de movimiento no repiten el chequeo de límites.
- Los interiores nuevos se cargan con `[[home_interiors]]`, en el orden declarado.
- Resolución de spawn: si el jugador tiene una cama asignada, se usa su posición; si no, se busca el spawn por defecto del interior de su cabaña, luego el de cualquier otro interior y, por último, el de cualquier mapa. `World::add_player` asigna una cama ya cargada desde el editor cuando hay una disponible y devuelve `nullptr` si no hay spawn.
- `World::update(dt)` avanza el movimiento. Cada jugador acumula segundos reales; cuando el acumulador llega a `seconds_per_tile` (el inverso de los tiles por segundo configurados), intenta moverse un tile en su dirección. Si el destino no es caminable, el movimiento se detiene y el acumulador se reinicia. Así la velocidad no depende del tick y no se atraviesan paredes.
- Los placeables son `unique_ptr<Placeable>` para que los objetos polimórficos tengan dirección estable. `Map` usa `dynamic_cast` solo cuando necesita el `Bed` concreto (asignar/buscar cama); el resto del código usa la interfaz `Placeable`.

> **SEGUIR DOCUMENTANDO**

### Jugador, items e inventario

- `Player` tiene identidad inmutable (`PlayerId`, nombre), posición, estado de movimiento, vida, oro, una hotbar de 9 slots y el slot seleccionado. Implementa las capacidades que soporta.
- `Item` es la definición del catálogo (nombre, categoría, stack máximo, usable/consumible/vendible/descartable, datos opcionales de planta o herramienta). `ItemStack` es una instancia (`ItemId` + cantidad + `Quality`). `InventorySlot` agrega `max_stack` y es lo que guarda el inventario.
- `Inventory` posee `vector<InventorySlot>` y hace cumplir el apilado: `add` completa stacks existentes y después ocupa slots libres, devolviendo lo que no entró; `move` fusiona items iguales hasta `max_stack` o intercambia distintos; `move_to` hace lo mismo entre dos inventarios. Dos stacks sólo se fusionan si coinciden item **y** calidad. `MAX_STACK_SIZE` es el valor de fallback cuando el contenido no especifica uno.
- Las herramientas no son vendibles ni descartables por defecto (`Item::is_sellable`/`is_discardable` las excluyen). Por eso `InventoryService::remove_item` y `drop_item` consultan el catálogo antes de quitar.

### Cultivos y calidad

- `CropRegistry` construye el catálogo de cultivos desde `data/game_data.toml` y lo valida contra `ItemRegistry`: la semilla debe existir, ser de categoría `Seed`, apuntar con `plant_id` al cultivo correcto, y el producto debe existir y ser de categoría `Crop`. También rechaza IDs, semillas o productos duplicados y tiempos de crecimiento/riego/rebrote incoherentes.
- `domain::farming::Crop` es la instancia viva de un tile. Guarda cuántos días creció, los riegos del día, los días del ciclo actual, los días con riego completo, los días que lleva listo y si está rebrotando. La definición (`growth_days`, `waterings_per_day`, `regrow_days`, `regrow_yield`, `tolerates_skipped_watering`) siempre viene del TOML.
- Cada cambio de día cierra el día anterior: si el cultivo recibió todos los riegos requeridos, avanza un día de crecimiento. Un cultivo con `tolerates_skipped_watering` también avanza con al menos un riego, pero ese día no cuenta como día con riego completo. Sin ningún riego no hay crecimiento. El agua no se acumula entre días.
- Al llegar a `growth_days` el cultivo queda listo (`stage == 4`) y deja de necesitar agua. Si no se cosecha, cada día adicional reduce la calidad de la próxima cosecha. La primera cosecha entrega 1 unidad; los cultivos con `regrow_days` (la fresa) quedan plantados y vuelven a producir `regrow_yield` unidades tras esos días. Los demás se retiran del tile.
- La calidad se calcula con `0.5 * proporción de días con riego completo + 0.2 * rapidez de cosecha + 0.3 * suerte`. La rapidez de cosecha baja 0.25 por cada día listo sin cosechar. Los cortes son `good >= 0.45`, `excellent >= 0.60`, `amazing >= 0.78`, `perfect >= 0.92`; por debajo queda `base`. Los multiplicadores de precio (`1, 1.25, 2, 4, 8`) viven en `[quality_multipliers]` de `config/game.toml`. `QualityUtils::quality_multiplier` los consulta y `QualityUtils::adjusted_price` calcula el precio por unidad como `precio base * multiplicador`.
- `FarmService` expone `use_selected_tool` (pala, regadera o semilla), `water`, `harvest` y `advance_day`. Plantar consume una semilla sólo si el tile labrado estaba libre; cosechar verifica primero que el producto entre completo en el inventario para no perder la cosecha. El `HarvestResult` incluye el producto, la cantidad, la calidad y los precios `base_price`, `unit_price` (con calidad aplicada) y `total_price`. `advance_day` avanza todos los mapas y devuelve un `WateringNotice` por cada cultivo que todavía necesita agua; `GameLoop` los convierte en un `ChatUpdate` al comenzar el día.

### Capacidades

Interfaces chicas en vez de una única base `Entity`: `ILocatable`, `INameable`, `IDamageable`, `IContainer` e `ISleepable`. `Player` implementa las primeras cuatro; `Chest` es un `Placeable` + `IContainer`; `Bed` es un `Placeable` + `ISleepable`. Esto permite depender del contrato mínimo: `InventoryService` acepta cualquier `IContainer`, así el inventario del jugador y el del cofre se manipulan con el mismo código. El costo es algún `dynamic_cast` cuando hace falta el tipo concreto.

> **SEGUIR DOCUMENTANDO**

## Tiempo de juego

### Representación

`GameTime` es `{day, hour, minute}`. El día de juego empieza a las 6:00 y termina a las 2:00 del día calendario siguiente. `minutes_into_day()` lleva el reloj a un rango contiguo de 0 a 1200:

- 6:00 → 0
- 23:59 → 1079
- 0:00 → 1080 (las horas menores a 6 se suman a 24)
- 2:00 → 1200

Eso permite que el día cruce la medianoche sin casos especiales: las 0:00–1:59 pertenecen al mismo día de juego que empezó a las 6:00. `is_day_ending()` es exactamente `hour == 2 && minute == 0`.

### `GameClock`

`GameClock` guarda el `GameTime` actual, una tasa en minutos de juego por segundo real y un acumulador de minutos fraccionarios.

`advance(real_dt)`:

1. Suma `real_dt * rate` al acumulador.
2. Extrae los minutos completos con `floor(accumulator + epsilon)`. Si no hay ninguno, vuelve.
3. Conserva la fracción: `accumulator = max(0, accumulator - whole_minutes)`.
4. Llama a `advance_minutes(whole_minutes)`.

El acumulador es imprescindible: a 30 ticks por segundo y velocidad media, cada tick suma ~0.0476 minutos de juego. Sin conservar la fracción, cada tick redondearía a cero y el reloj nunca avanzaría. El epsilon compensa el error de la suma en punto flotante, para que una fracción prácticamente entera, como 0.9999999999999999, no se redondee hacia abajo.

`advance_minutes`:

- Calcula `current = minutes_into_day()`.
- Calcula `until_end = 1200 - current`.
- Avanza `target = current + min(game_minutes, until_end)`: el clamp a las 2:00 impide que un `dt` grande se saltee el final del día.
- Calcula `hour = (6 + target / 60) % 24` y `minute = target % 60`. El `% 24` mapea 24→0, 25→1, 26→2.

`jump_to_next_day` incrementa el día, pone las 6:00 y deja el acumulador fraccionario como está; el siguiente avance sigue desde la fracción sobrante.

### `TimeService` y eventos

`TimeService` envuelve el reloj y una referencia a `TimeEvents`. `update(real_dt)`:

- Si está pausado, no hace nada.
- Captura `previous` y `current` alrededor de `clock_.advance`.
- Si cambió el día, publica `DayChanged`.
- Si cambió la hora, publica `HourChanged` con ambos tiempos.
- Si el reloj cruza a las 2:00 (`!previous.is_day_ending() && current.is_day_ending()`), publica `DayEnding` y llama a `sleep_until_next_day`.

`sleep_until_next_day` guarda el día anterior, ejecuta `clock_.jump_to_next_day()` y publica `DayChanged`. Como `DayEnding` se publica antes del salto, los handlers ven el estado de fin de día antes de que empiece el nuevo. En el tick de las 2:00 el orden es `HourChanged(1:59→2:00)`, `DayEnding`, `DayChanged(día→día+1)`.

`TimeEvents` guarda handlers `std::function` por tipo de evento y los despacha sincrónicamente. La lógica de tiempo no sabe qué reacciona al tiempo (energía, cultivos, iluminación, etc.); cada feature registra su callback. Los handlers corren en el hilo de juego, así que pueden tocar estado sin sincronización.

### Configuración de la velocidad

`TimeConfig::game_minutes_per_real_second()` es `minutes_per_day / (real_minutes_per_day * 60)`. `real_minutes_per_day` se elige de `[time.day_speeds]` según `game.day_speed`: slow = 21, medium = 14, fast = 7 minutos reales. Las tres velocidades tienen los mismos 1200 minutos de juego (20 horas de juego); solo cambia la duración real. En medium: `1200 / (14 * 60) ≈ 1.4286` minutos de juego por segundo; a 30 Hz son ~0.0476 minutos por tick, ~0.7 segundos reales por minuto de juego y 14 minutos reales por día completo.

El bucle alimenta `real_dt` como `frame_duration * elapsed_frames`, donde `elapsed_frames` lo devuelve `ConstantRateLoop`. Si un frame tarda de más, el bucle informa cuántos frames se perdieron y tanto el mundo como el reloj avanzan esa cantidad. Así el tiempo de juego y el movimiento quedan atados al tiempo real y no a la cantidad efectiva de iteraciones.

> **SEGUIR DOCUMENTANDO**

## Configuración y contenido

Hay dos archivos con roles distintos:

- `config/game.toml`: números tuneables (vida, energía, oro, velocidad, tick rate, velocidad del día, precios, stats de enemigos, etc.) y la ruta del mapa en `game.map_path`.
- `data/game_data.toml`: qué existe (items, items iniciales, cultivos, animales).
- `maps/*.toml`: mundos exportados por el editor. `TomlWorldLoader` los valida y carga al crear la partida.

La separación permite ajustar balance sin tocar contenido, y reemplazar contenido sin recompilar. Los loaders viven en infraestructura y devuelven estructuras del dominio (`GameConfig`, `GameData`); el dominio nunca parsea TOML. El loader de configuración usa los defaults de las estructuras cuando falta una clave; el de contenido exige las claves mínimas. Ambos lanzan `ConfigError` con archivo y clave cuando el valor es inválido (versión distinta de 1, enum desconocido, duración de día cero, tablas con forma inválida, etc.). Los IDs duplicados o vacíos se rechazan al construir el `ItemRegistry` o el `CropRegistry`. El loader de mundo (`TomlWorldLoader`) valida la estructura completa y lanza `WorldLoadError`; sólo reemplaza los mapas del mundo si todo es válido.

## Decisiones transversales

- Ownership: `unique_ptr` para objetos polimórficos o de vida larga (mapas, jugadores, placeables); referencias para colaboradores obligatorios; punteros crudos solo como observadores no propietarios que devuelven los `find`.
- Errores: los errores de construcción o configuración lanzan (`std::invalid_argument`, `ConfigError`, `std::runtime_error` si falta spawn); los fallos esperables del juego devuelven `false`, `0`, `nullopt` o un struct de resultado. Así el bucle no usa excepciones para el juego normal.
- `noexcept` en getters y búsquedas que no reservan ni lanzan; `[[nodiscard]]` en consultas cuyo resultado no debería ignorarse.
-

## Compilación y ejecución

```bash
cmake -B build
cmake --build build --target sv_server -j$(nproc)
./build/sv_server <puerto>
```

El servidor espera ejecutarse desde la raíz del repositorio. Se detiene escribiendo `q` por stdin.
