//
// Creación, movimiento y estado interno de los enemigos.
//

#ifndef STARDEW_VALLEY_ENEMY_SERVICE_H
#define STARDEW_VALLEY_ENEMY_SERVICE_H

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <random>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "behaviors/i_enemy_behavior.h"
#include "server/application/ports/i_player_manager.h"
#include "server/core/types.h"
#include "server/domain/config/game_config.h"
#include "server/domain/enemy/enemy.h"
#include "server/domain/world/map.h"
#include "server/domain/world/map_position.h"
#include "server/domain/world/spawn_zone.h"
#include "server/domain/world/world.h"

namespace application::enemy
{
/**
 * @brief Gestiona la aparición, el movimiento y las habilidades de enemigos.
 *
 * Los enemigos sólo aparecen en las zonas `MONSTERS` declaradas por el editor
 * para mapas de caverna. Si un jugador está dentro del radio de cercanía, el
 * enemigo lo persigue; en caso contrario se mueve en una dirección aleatoria.
 */
class EnemyService final {
    public:
	EnemyService(ports::IPlayerManager &players,
		     domain::world::World &world,
		     const domain::config::GameConfig *config = nullptr);

	/**
	 * @brief Inicia un nuevo día y genera nuevamente los enemigos.
	 *
	 * Elimina los enemigos existentes, sus acumuladores de movimiento
	 * y el registro de jugadores gravemente heridos antes de generar
	 * los enemigos correspondientes al nuevo día.
	 */
	void advance_day();

	/**
	 * @brief Elimina los enemigos actuales y genera los de todas las
	 * zonas de monstruos del mundo.
	 *
	 * Sólo se consideran mapas de tipo caverna y zonas configuradas
	 * para la aparición de monstruos.
	 */
	void spawn_enemies();

	/**
	 * @brief Actualiza el estado y el movimiento de los enemigos.
	 *
	 * Procesa los tiempos de reaparición y acumula el tiempo necesario
	 * para ejecutar los movimientos según la velocidad de la IA y
	 * el multiplicador de velocidad de cada enemigo.
	 *
	 * @param dt Tiempo transcurrido desde la actualización anterior.
	 */
	void update(std::chrono::duration<double> dt);

	/**
	 * @brief Aplica daño a un enemigo y resuelve los efectos de su muerte.
	 *
	 * Las calaveras reciben el impacto, pero no pueden morir.
	 * Los esqueletos programan su reaparición, los orcos pueden
	 * otorgar una recompensa de oro y los vampiros pueden provocar
	 * el frenesí de su pareja.
	 *
	 * @param id Identificador del enemigo.
	 * @param amount Cantidad de daño que se desea aplicar.
	 * @return Resultado del impacto, indicando si fue recibido,
	 * si el enemigo murió y la recompensa de oro obtenida.
	 */
	[[nodiscard]] domain::enemy::AttackOutcome
	damage_enemy(core::EnemyId id, std::int32_t amount);

	/**
	 * @brief Registra que un jugador ha muerto o se encuentra
	 * gravemente herido.
	 *
	 * Registra al jugador y activa el efecto de sangre en su posición,
	 * lo que puede provocar la reaparición de vampiros muertos cercanos.
	 *
	 * @param player_id Identificador del jugador.
	 */
	void notify_player_gravely_wounded(core::PlayerId player_id);

	/**
	 * @brief Busca un enemigo por su identificador.
	 *
	 * @param id Identificador del enemigo.
	 * @return Puntero constante al enemigo o nullptr si no existe.
	 */
	[[nodiscard]] const domain::enemy::Enemy *
	find(core::EnemyId id) const noexcept;

	/**
	 * @brief Obtiene todos los enemigos registrados.
	 *
	 * @return Vector de punteros constantes a los enemigos.
	 * Los punteros no transfieren la propiedad de los objetos.
	 */
	[[nodiscard]] std::vector<const domain::enemy::Enemy *> all() const;

	/**
	 * @brief Obtiene los enemigos ubicados en un mapa.
	 *
	 * @param map_id Identificador del mapa.
	 * @return Vector de punteros constantes a los enemigos ubicados
	 * en el mapa indicado.
	 */
	[[nodiscard]] std::vector<const domain::enemy::Enemy *>
	in_map(core::MapId map_id) const;

	/**
	 * @brief Obtiene la cantidad de enemigos registrados.
	 *
	 * Incluye enemigos vivos y muertos que todavía no han sido
	 * eliminados del servicio.
	 *
	 * @return Cantidad de enemigos registrados.
	 */
	[[nodiscard]] std::size_t count() const noexcept;

	EnemyService(const EnemyService &) = delete;
	EnemyService &operator=(const EnemyService &) = delete;

    private:
	using Enemy = domain::enemy::Enemy;
	using EnemyKind = domain::enemy::EnemyKind;

	ports::IPlayerManager &players_;
	domain::world::World &world_;
	domain::config::GameConfig::EnemyAI ai_;
	std::vector<std::unique_ptr<IEnemyBehavior> > behaviors_;
	std::unordered_map<EnemyKind, const IEnemyBehavior *> behavior_by_kind_;
	std::unordered_map<core::EnemyId, Enemy> enemies_;
	std::unordered_map<core::EnemyId, double> move_accumulators_;
	std::unordered_set<core::PlayerId> wounded_players_;
	mutable std::mt19937 rng_;
	core::EnemyId next_id_{ 1 };
	core::EnemyGroupId next_group_id_{ 1 };

	/**
	 * @brief Busca el comportamiento asociado a un tipo de enemigo.
	 *
	 * @param kind Tipo de enemigo.
	 * @return Puntero constante al comportamiento o nullptr si no existe.
	 */
	[[nodiscard]] const IEnemyBehavior *
	behavior_for(EnemyKind kind) const noexcept;

	/**
	 * @brief Comprueba si el mapa ya contiene un enemigo de cierto tipo.
	 *
	 * @param map Mapa que se desea comprobar.
	 * @param kind Tipo de enemigo buscado.
	 */
	[[nodiscard]] bool has_enemy_kind(const domain::world::Map &map,
					  EnemyKind kind) const noexcept;

	/**
	 * @brief Obtiene los comportamientos que pueden aparecer en un mapa.
	 *
	 * Considera el nivel de la caverna, los pesos de aparición y la
	 * restricción de unicidad de cada comportamiento.
	 *
	 * @param map Mapa donde se generarán los enemigos.
	 * @return Comportamientos habilitados para aparecer.
	 */
	[[nodiscard]] std::vector<const IEnemyBehavior *>
	group_options(const domain::world::Map &map) const;

	/**
	 * @brief Construye un enemigo con sus estadísticas iniciales.
	 *
	 * Inicializa su identificador, tipo y posición, y delega en el
	 * comportamiento del enemigo la configuración de sus estadísticas.
	 *
	 * @param kind Tipo de enemigo.
	 * @param position Posición inicial del enemigo.
	 * @return Enemigo construido.
	 */
	[[nodiscard]] Enemy make_enemy(EnemyKind kind,
				       domain::world::MapPosition position);

	/**
	 * @brief Genera un grupo de enemigos en una zona de aparición.
	 *
	 * Ignora las zonas que no estén configuradas para monstruos.
	 * Selecciona los grupos permitidos según el nivel de la caverna
	 * y las posiciones disponibles.
	 *
	 * @param map Mapa donde se realizará la aparición.
	 * @param zone Zona de aparición que se procesará.
	 */
	void spawn_in_zone(const domain::world::Map &map,
			   const domain::world::SpawnZone &zone);

	/**
	 * @brief Selecciona aleatoriamente un comportamiento de enemigo.
	 *
	 * La selección utiliza los pesos de aparición configurados
	 * para cada comportamiento disponible.
	 *
	 * @param options Comportamientos disponibles.
	 * @return Comportamiento seleccionado.
	 */
	[[nodiscard]] const IEnemyBehavior *
	select_group(const std::vector<const IEnemyBehavior *> &options);

	/**
	 * @brief Genera los integrantes de un grupo en las posiciones
	 * disponibles.
	 *
	 * El comportamiento decide cuántos enemigos forman el grupo y cómo
	 * se vinculan entre sí.
	 *
	 * @param map Mapa donde aparecerán los enemigos.
	 * @param behavior Comportamiento del grupo que se generará.
	 * @param candidates Coordenadas disponibles para la aparición.
	 */
	void spawn_group(const domain::world::Map &map,
			 const IEnemyBehavior &behavior,
			 const std::vector<math::Coordinate> &candidates);

	/**
	 * @brief Ordena las posiciones candidatas según su distancia
	 * respecto de la primera posición del vector.
	 *
	 * @param candidates Coordenadas que se desean ordenar.
	 */
	void sort_by_distance(std::vector<math::Coordinate> &candidates);

	/**
	 * @brief Genera enemigos en todas las zonas de aparición del mapa.
	 *
	 * Sólo procesa mapas de tipo caverna.
	 *
	 * @param map Mapa donde se generarán los enemigos.
	 */
	void spawn_in_map(domain::world::Map &map);

	/**
	 * @brief Obtiene las posiciones disponibles dentro de una zona
	 * de aparición.
	 *
	 * Considera únicamente coordenadas contenidas en la zona,
	 * transitables y que no estén ocupadas por jugadores u otros
	 * enemigos.
	 *
	 * @param map Mapa donde se encuentran las posiciones.
	 * @param zone Zona que delimita las posiciones candidatas.
	 * @return Coordenadas disponibles para generar enemigos.
	 */
	[[nodiscard]] std::vector<math::Coordinate>
	available_tiles(const domain::world::Map &map,
			const domain::world::SpawnZone &zone) const;

	/**
	 * @brief Comprueba si una coordenada está ocupada en un mapa.
	 *
	 * Considera las posiciones de los jugadores y de los enemigos
	 * registrados.
	 *
	 * @param coordinate Coordenada que se desea comprobar.
	 * @param map Mapa al que pertenece la coordenada.
	 * @return true si la posición está ocupada; false en caso contrario.
	 */
	[[nodiscard]] bool is_occupied(const math::Coordinate &coordinate,
				       const domain::world::Map &map) const;

	/**
	 * @brief Actualiza la posición de un enemigo.
	 *
	 * Si encuentra un jugador activo dentro del radio de agresión,
	 * intenta avanzar hacia él por uno de los ejes. En caso contrario,
	 * elige una dirección cardinal aleatoria.
	 *
	 * El movimiento sólo se realiza si la posición resultante está
	 * dentro de los límites del mapa.
	 *
	 * @param enemy Enemigo cuya posición se actualizará.
	 * @param map Mapa en el que se encuentra.
	 */
	void move_enemy(Enemy &enemy, const domain::world::Map &map) const;

	/**
	 * @brief Busca el jugador activo más cercano a un enemigo.
	 *
	 * Sólo considera jugadores que puedan actuar, pertenezcan al
	 * mismo mapa y estén dentro del radio de agresión configurado.
	 *
	 * @param enemy Enemigo desde cuya posición se calcula la distancia.
	 * @return Puntero constante al jugador más cercano o nullptr
	 * si no existe un objetivo válido.
	 */
	[[nodiscard]] const domain::player::Player *
	nearest_player(const Enemy &enemy) const;

	/**
	 * @brief Comprueba si un jugador está gravemente herido.
	 *
	 * Considera al jugador gravemente herido si está inconsciente
	 * o si su salud es menor o igual al porcentaje configurado
	 * de su salud máxima.
	 *
	 * @param player Jugador que se desea comprobar.
	 * @return true si está gravemente herido; false en caso contrario.
	 */
	[[nodiscard]] bool
	is_gravely_wounded(const domain::player::Player &player) const noexcept;

	/**
	 * @brief Actualiza el registro de jugadores gravemente heridos.
	 *
	 * Elimina del registro a los jugadores que ya no cumplen
	 * la condición de gravedad y registra a los nuevos, activando
	 * el efecto de sangre cuando corresponde.
	 */
	void update_wounded_players();

	/**
	 * @brief Activa el efecto de sangre en una posición del mundo.
	 *
	 * Los vampiros muertos que se encuentren dentro del radio de sangre
	 * pueden comenzar su temporizador de reaparición o revivir
	 * inmediatamente, según la configuración.
	 *
	 * @param position Posición del jugador que provoca el efecto.
	 */
	void trigger_blood(const domain::world::MapPosition &position);
};
} // namespace application::enemy

#endif // STARDEW_VALLEY_ENEMY_SERVICE_H
