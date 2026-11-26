//
// Estado compartido del centro comunitario.
//

#ifndef STARDEW_VALLEY_COMMUNITY_CENTER_H
#define STARDEW_VALLEY_COMMUNITY_CENTER_H

#include <cstddef>
#include <cstdint>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "server/core/types.h"
#include "server/domain/community/community_set.h"

namespace domain::community
{
/**
 * @brief Derrota de un enemigo notificada al centro comunitario.
 */
struct EnemyDefeat {
	core::PlayerId player_id{}; // El que dio el golpe final
	core::EnemyId enemy_id{};
	std::string enemy_type;
	std::optional<core::EnemyGroupId> group_id{}; // Si es un orco
	std::optional<core::EnemyId> partner_id{}; // Si es vampiro
	std::int32_t cavern_level{ 0 };
};

/**
 * @brief Progreso de un requisito dentro de un set.
 *
 * Es una vista de sólo lectura armada por `CommunityCenter::status_of`.
 */
struct RequirementStatus {
	const Requirement *definition{ nullptr };
	std::int32_t current{ 0 };
	std::int32_t target{ 0 };
	bool complete{ false };
};

/**
 * @brief Progreso de un set completo.
 *
 * `definition` apunta al set original y el resto de los campos describen su
 * estado compartido actual. Es una copia: modificarla no altera al centro.
 */
struct SetStatus {
	const CommunitySet *definition{ nullptr };
	bool complete{ false };
	bool claimed{ false }; // Recompensa
	std::vector<RequirementStatus> requirements; // Progreso de cada requisito
};

/**
 * @brief Progreso de un requisito que cambia durante el juego.
 *
 * Permite restaurar un requisito al cargar una partida guardada.
 */
struct RequirementProgress {
	std::int32_t current{ 0 };
	bool complete{ false };
};

/**
 * @brief Progreso de un set que cambia durante el juego: si está completo,
 * si ya se cobró la recompensa y el progreso de cada requisito.
 *
 * Permite restaurar un set al cargar una partida guardada.
 */
struct SetProgress {
	bool complete{ false };
	bool claimed{ false };
	std::vector<RequirementProgress> requirements;
};

/**
 * @brief Estado compartido de todos los sets del centro comunitario.
 *
 * El estado es único por partida y compartido por todos los jugadores:
 * - Los requisitos se completan si cualquier jugador aporta el progreso.
 * - Los depósitos de items y oro se acumulan entre jugadores.
 * - Las condiciones de combate combinan eventos de toda la partida.
 */
class CommunityCenter {
    public:
	explicit CommunityCenter(std::vector<CommunitySet> sets);

	/**
	 * @brief Restaura el progreso de un set desde una partida guardada.
	 *
	 * Busca el set por su id y le copia si está completo, si ya se cobró la
	 * recompensa y el progreso de cada requisito.
	 * 
	 * Las recompensas no se vuelven a aplicar.
	 *
	 * Si el id no existe, no hace nada. Si la cantidad de requisitos no
	 * coincide con la config, se restauran solo los que existen en ambos.
	 */
	void restore(const std::string_view &set_id,
		     const SetProgress &progress) noexcept;

	/**
	 * @brief Obtiene las definiciones originales de los sets.
	 */
	[[nodiscard]] const std::vector<CommunitySet> &sets() const noexcept;

	/**
	 * @brief Busca un set por identificador.
	 *
	 * @return Puntero al set o `nullptr` si no existe.
	 */
	[[nodiscard]] const CommunitySet *
	find(std::string_view id) const noexcept;

	/**
	 * @brief Obtiene el índice posicional de un set.
	 *
	 * @return Índice del set o `std::nullopt` si no existe.
	 */
	[[nodiscard]] std::optional<std::size_t>
	index_of(std::string_view id) const noexcept;

	/**
	 * @brief Cantidad de sets declarados.
	 */
	[[nodiscard]] std::size_t size() const noexcept;

	/**
	 * @brief Devuelve una copia del estado de todos los sets.
	 *
	 * El orden coincide con `sets()`.
	 */
	[[nodiscard]] std::vector<SetStatus> statuses() const;

	/**
	 * @brief Devuelve el estado de un set.
	 *
	 * @return `std::nullopt` si el índice no existe.
	 */
	[[nodiscard]] std::optional<SetStatus>
	status_of(std::size_t set_index) const;

	/**
	 * @brief Indica si todos los requisitos de un set están completos.
	 */
	[[nodiscard]] bool set_complete(std::size_t set_index) const noexcept;

	/**
	 * @brief Indica si la recompensa de un set ya fue reclamada.
	 */
	[[nodiscard]] bool set_claimed(std::size_t set_index) const noexcept;

	/**
	 * @brief Indica si todos los sets están completos.
	 */
	[[nodiscard]] bool all_complete() const noexcept;

	/**
	 * @brief Indica si todos los sets fueron reclamados.
	 */
	[[nodiscard]] bool all_claimed() const noexcept;

	/**
	 * @brief Marca forzosamente un set como completo.
	 *
	 * Pensado para cheats de servidor: completa todos sus requisitos sin
	 * necesidad de aportar progreso real.
	 */
	void force_complete(std::size_t set_index) noexcept;

	/**
	 * @brief Suma progreso a un requisito de item u oro.
	 *
	 * No descuenta inventarios ni oro: eso lo resuelve la capa de aplicación
	 * antes de llamar.
	 *
	 * @return Cantidad de progreso efectivamente aceptada.
	 */
	[[nodiscard]] std::int32_t add_progress(std::size_t set_index,
						std::size_t requirement_index,
						std::int32_t amount) noexcept;

	/**
	 * @brief Registra la derrota de un enemigo.
	 *
	 * Recorre todos los sets y actualiza los requisitos de combate cuyo tipo y
	 * condición coincidan con el evento. Las muertes pueden provenir de
	 * cualquier jugador porque el progreso es compartido.
	 */
	void record_enemy_defeat(const EnemyDefeat &defeat);

	/**
	 * @brief Registra que un jugador recibió daño en la sala actual.
	 *
	 * Invalida la condición de sobrevivir a una calavera sin daño de enemigos.
	 * Si el jugador no tiene una visita activa, el daño no tiene efecto.
	 */
	void record_player_damage(core::PlayerId player_id) noexcept;

	/**
	 * @brief Observa la sala en la que está un jugador.
	 *
	 * Mantiene una visita por jugador. Si la sala cambia y la anterior tenía
	 * una calavera, el jugador seguía consciente y no recibió daño, se avanza
	 * el requisito de supervivencia. Repetir la misma sala sólo actualiza el
	 * indicador de calavera.
	 *
	 * @param player_id Jugador observado.
	 * @param map_id Sala o mapa actual.
	 * @param has_skull Indica si la sala contiene una calavera viva.
	 * @param alive Indica si el jugador sigue consciente al salir.
	 */
	void observe_player_room(core::PlayerId player_id, core::MapId map_id,
				 bool has_skull, bool alive);

	/**
	 * @brief Marca la recompensa de un set como reclamada.
	 *
	 * @return `false` si el set no existe, no está completo o ya fue
	 * reclamado.
	 */
	[[nodiscard]] bool claim(std::size_t set_index) noexcept;

	CommunityCenter(const CommunityCenter &) = delete;
	CommunityCenter &operator=(const CommunityCenter &) = delete;

    private:
	/**
	 * @brief Estado acumulado de un requisito.
	 *
	 * Sólo se usan los campos que corresponden al tipo y a la condición del
	 * requisito. Los contenedores guardan información auxiliar que no cabe en
	 * un simple contador.
	 */
	struct RequirementState {
		std::int32_t current{ 0 }; // Progreso (entre cero y el objetivo)
		bool complete{ false };

		/**
		 * @brief Salas donde cada jugador derrotó al enemigo.
		 *
		 * Se usa con `KillCondition::ConsecutiveRooms` para calcular la
		 * corrida consecutiva más larga de cada jugador.
		 */
		std::unordered_map<core::PlayerId, std::set<std::int32_t> >
			rooms_by_player;

		/**
		 * @brief Enemigos de una pareja que ya fueron derrotados.
		 *
		 * Se usa con `KillCondition::SamePair`.
		 */
		std::unordered_set<core::EnemyId> dead_pair_members;

		/**
		 * @brief Identificadores de parejas completas ya contabilizadas.
		 *
		 * Se usa con `KillCondition::SamePair` para no contar dos veces la
		 * misma pareja cuando los eventos llegan en distinto orden.
		 */
		std::unordered_set<core::EnemyId> completed_pairs;

		/**
		 * @brief Miembros derrotados por cada grupo de aparición.
		 *
		 * Se usa con `KillCondition::SameGroup`; el progreso es el tamaño del
		 * grupo con más bajas.
		 */
		std::unordered_map<core::EnemyGroupId,
				   std::unordered_set<core::EnemyId> >
			group_members;
	};

	/**
	 * @brief Estado compartido de un set y de cada uno de sus requisitos.
	 */
	struct SetState {
		std::vector<RequirementState> requirements;
		bool complete{ false };
		bool claimed{ false };
	};

	/**
	 * @brief Última sala observada para un jugador.
	 *
	 * Permite detectar el cambio de sala y saber si la sala abandonada tenía
	 * una calavera y si el jugador recibió daño mientras estuvo allí.
	 */
	struct RoomVisit {
		core::MapId map_id{};
		bool had_skull{ false };
		bool damaged{ false };
		bool valid{ false }; // Veo si me sirven los datos
	};

	std::vector<CommunitySet> sets_;
	std::vector<SetState> states_;
	std::unordered_map<core::PlayerId, RoomVisit> room_visits_;

	/**
	 * @brief Comprueba si un enemigo satisface el tipo pedido por el requisito.
	 *
	 * Las parejas aceptan cualquier variante de vampiro; el resto compara el
	 * tipo exacto.
	 */
	[[nodiscard]] bool
	matches_enemy(const Requirement &requirement,
		      std::string_view enemy_type) const noexcept;

	/**
	 * @brief Indica si el tipo de enemigo comienza con `vampire`.
	 */
	[[nodiscard]] static bool
	is_vampire(std::string_view enemy_type) noexcept;

	/**
	 * @brief Calcula la corrida de números de sala consecutivos más larga.
	 */
	[[nodiscard]] static std::int32_t
	longest_consecutive_run(const std::set<std::int32_t> &rooms) noexcept;

	/**
	 * @brief Recalcula si un set está completo tras cambiar un requisito.
	 */
	void refresh_set(std::size_t set_index) noexcept;

	/**
	 * @brief Avanza los requisitos de supervivencia pendientes.
	 *
	 * Se llama cuando un jugador abandona una sala con calavera sin daño.
	 */
	void complete_survival_requirements();

	/**
	 * @brief Aplica una muerte al requisito según su condición.
	 *
	 * @return `true` si el requisito quedó completo con este evento.
	 */
	bool apply_kill_requirement(const Requirement &requirement,
				    RequirementState &state,
				    const EnemyDefeat &defeat);

	/**
	 * @brief Cuenta una muerte sin condición adicional.
	 *
	 * @return `true` si el requisito quedó completo con este evento.
	 */
	bool apply_count_kill(const Requirement &requirement,
			      RequirementState &state);

	/**
	 * @brief Actualiza el progreso de salas consecutivas para un jugador.
	 *
	 * La racha se calcula por jugador.
	 *
	 * @return `true` si el requisito quedó completo con este evento.
	 */
	bool apply_consecutive_rooms(const Requirement &requirement,
				     RequirementState &state,
				     const EnemyDefeat &defeat);

	/**
	 * @brief Contabiliza una pareja de vampiros completa.
	 *
	 * @return `true` si el requisito quedó completo con este evento.
	 */
	bool apply_same_pair(const Requirement &requirement,
			     RequirementState &state,
			     const EnemyDefeat &defeat);

	/**
	 * @brief Actualiza el grupo con más bajas.
	 *
	 * @return `true` si el requisito quedó completo con este evento.
	 */
	bool apply_same_group(const Requirement &requirement,
			      RequirementState &state,
			      const EnemyDefeat &defeat);

	/**
	 * @brief Marca el requisito como completo si alcanzó su objetivo.
	 *
	 * @return `true` si quedó completo.
	 */
	static bool mark_complete_if_reached(const Requirement &requirement,
					     RequirementState &state) noexcept;

	/**
	 * @brief Suma un paso a un requisito contable, como la supervivencia.
	 *
	 * @return `true` si el requisito quedó completo con este paso.
	 */
	static bool advance_requirement(const Requirement &requirement,
					RequirementState &state) noexcept;
};
} // namespace domain::community

#endif // STARDEW_VALLEY_COMMUNITY_CENTER_H
