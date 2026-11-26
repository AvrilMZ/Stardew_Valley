//
// Casos de uso del centro comunitario.
//

#ifndef STARDEW_VALLEY_COMMUNITY_CENTER_SERVICE_H
#define STARDEW_VALLEY_COMMUNITY_CENTER_SERVICE_H

#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "common/quality.h"
#include "server/application/community/i_market_bonus_receiver.h"
#include "server/application/enemy/i_combat_event_listener.h"
#include "server/application/item/item_registry.h"
#include "server/application/player/player_manager.h"
#include "server/application/animal/animal_service.h"
#include "server/application/community/community_center_status_formatter.h"
#include "server/core/types.h"
#include "server/domain/community/community_center.h"
#include "server/domain/config/game_config.h"

namespace application::community
{
/**
 * @brief Resultado posible de una acción sobre el centro comunitario.
 */
enum class CommunityActionStatus : std::uint8_t {
	Ok,
	UnknownPlayer,
	UnknownSet,
	UnknownRequirement,
	WrongRequirementKind,
	InvalidAmount,
	AlreadyClaimed,
	RequirementComplete,
	NotEnoughItems,
	NotEnoughGold,
	QualityTooLow,
	SetNotComplete,
};

/**
 * @brief Resultado de un depósito o de una verificación.
 *
 * `amount` es solo para depósitos, puede ser menor a lo pedido..
 */
struct CommunityActionResult {
	CommunityActionStatus status{ CommunityActionStatus::InvalidAmount };
	std::int32_t amount{ 0 };
	std::string set_name{};
	bool set_completed{ false };
	bool game_completed{ false };
};

/**
 * @brief Coordina el progreso compartido del centro comunitario.
 *
 * Los depósitos descuentan inventario u oro del jugador que los realiza y
 * suman progreso al estado compartido por toda la partida. Al verificar un
 * set completo se entrega su recompensa a todos los jugadores y el set queda
 * reclamado para que no pueda volver a cobrarse.
 *
 * También observa las muertes de enemigos y las salas de caverna para
 * completar los requisitos de combate.
 */
class CommunityCenterService final : public enemy::ICombatEventListener {
    public:
	CommunityCenterService(player::PlayerManager &players,
			       const item::ItemRegistry &items,
			       std::vector<domain::community::CommunitySet> sets,
			       const domain::config::GameConfig &config);

	/**
	 * @brief Restaura el progreso de un set del centro comunitario desde
	 * una partida guardada.
	 */
	void restore(const std::string_view &set_id,
		     const domain::community::SetProgress &progress) noexcept;

	/**
	 * @brief Deposita unidades de un ítem en un requisito de tipo ítem.
	 *
	 * @param player_id Jugador que realiza el depósito.
	 * @param set_id Identificador del set.
	 * @param requirement_index Índice del requisito dentro del set.
	 * @param quantity Cantidad máxima a depositar.
	 * @param quality Calidad exacta de los ítems aceptados.
	 * @return Resultado de la acción y cantidad depositada.
	 */
	[[nodiscard]] CommunityActionResult
	deposit_item(core::PlayerId player_id, const std::string_view &set_id,
		     std::size_t requirement_index, std::uint16_t quantity,
		     Quality quality);

	/**
	 * @brief Deposita oro en un requisito de tipo donación.
	 *
	 * @param player_id Jugador que realiza el depósito.
	 * @param set_id Identificador del set.
	 * @param requirement_index Índice del requisito dentro del set.
	 * @param amount Cantidad máxima de oro a depositar.
	 * @return Resultado de la acción y cantidad depositada.
	 */
	[[nodiscard]] CommunityActionResult
	deposit_gold(core::PlayerId player_id, const std::string_view &set_id,
		     std::size_t requirement_index, std::int32_t amount);

	/**
	 * @brief Dona oro al primer requisito de oro encontrado.
	 *
	 * @pre El orden de sets del centro determina cuál requisito se elige.
	 * @param player_id Jugador que realiza la donación.
	 * @param amount Cantidad máxima de oro a donar.
	 * @return UnknownRequirement si ningún set pide oro; de lo contrario, el
	 * resultado del depósito.
	 */
	[[nodiscard]] CommunityActionResult
	donate_gold(core::PlayerId player_id, std::int32_t amount);

	/**
	 * @brief Dona unidades al primer requisito que pide el ítem.
	 *
	 * @pre El orden de sets del centro determina cuál requisito se elige.
	 * @param player_id Jugador que realiza la donación.
	 * @param item_id Ítem solicitado por el requisito.
	 * @param quantity Cantidad máxima a donar.
	 * @param quality Calidad de los ítems disponibles.
	 * @return UnknownRequirement si ningún set pide el ítem; QualityTooLow
	 * si la calidad no alcanza; en otro caso, el resultado del depósito.
	 */
	[[nodiscard]] CommunityActionResult
	donate_item(core::PlayerId player_id, const core::ItemId &item_id,
		    std::uint16_t quantity, Quality quality);

	/**
	 * @brief Reclama un set completo y entrega su recompensa a todos.
	 *
	 * @param player_id Jugador que solicita reclamar el set.
	 * @param set_id Identificador del set a reclamar.
	 * @return Resultado con game_completed true al reclamar el último set.
	 */
	[[nodiscard]] CommunityActionResult
	verify(core::PlayerId player_id, const std::string_view &set_id);

	/**
	 * @brief Registra una muerte de enemigo para requisitos de combate.
	 *
	 * @pre event contiene los datos de la muerte ya resuelta.
	 * @param event Datos del enemigo derrotado.
	 */
	void
	on_enemy_killed(const domain::community::EnemyDefeat &event) override;

	/**
	 * @brief Registra daño recibido por un jugador.
	 *
	 * @param player_id Jugador que recibió daño.
	 */
	void record_player_damage(core::PlayerId player_id) noexcept;

	/**
	 * @brief Actualiza la observación de sala usada por requisitos de combate.
	 *
	 * @pre Debe invocarse al cambiar de mapa o la presencia de calaveras.
	 * @param player_id Jugador observado.
	 * @param map_id Mapa de la sala actual.
	 * @param has_skull true si la sala contiene una calavera viva.
	 * @param alive true si el jugador sigue consciente.
	 */
	void observe_player_room(core::PlayerId player_id, core::MapId map_id,
				 bool has_skull, bool alive);

	/**
	 * @brief Devuelve una copia del estado compartido de todos los sets.
	 *
	 * @return Snapshot de los estados.
	 */
	[[nodiscard]] std::vector<domain::community::SetStatus>
	statuses() const;

	/**
	 * @brief Construye un resumen legible del estado de todos los sets.
	 *
	 * @return Texto formateado del progreso.
	 */
	[[nodiscard]] std::string status_text() const;

	/**
	 * @brief Indica si todos los sets están completos.
	 *
	 * @return true si todos los sets están completos.
	 */
	[[nodiscard]] bool all_complete() const noexcept;

	/**
	 * @brief Indica si todos los sets fueron reclamados.
	 *
	 * @return true si todos los sets fueron reclamados.
	 */
	[[nodiscard]] bool all_claimed() const noexcept;

	/**
	 * @brief Completa y reclama un set existente, entregando su recompensa.
	 *
	 * Si el set ya estaba reclamado no vuelve a entregar la recompensa.
	 *
	 * @param set_id Identificador del set.
	 */
	void force_complete(const std::string_view &set_id);

	/**
	 * @brief Completa y reclama todos los sets, entregando cada recompensa.
	 */
	void force_complete_all();

	/**
	 * @brief Acceso de sólo lectura al estado de dominio.
	 *
	 * @return Referencia constante al centro.
	 */
	[[nodiscard]] const domain::community::CommunityCenter &
	center() const noexcept;

	/**
	 * @brief Conecta el receptor de bonos diarios del mercado.
	 *
	 * @param receiver Receptor que aplicará los bonos.
	 */
	void set_market_bonus_receiver(IMarketBonusReceiver *receiver) noexcept;

	/**
	 * @brief Conecta el servicio de animales de granja.
	 *
	 * @param animals Servicio que recibe las recompensas de animales.
	 */
	void set_animal_service(animal::AnimalService *animals) noexcept;

	/**
	 * @brief Registra una acción para ejecutar al completarse la partida.
	 *
	 * @param handler Función que se invoca al reclamar el último set.
	 */
	void set_completion_handler(std::function<void()> handler);

	CommunityCenterService(const CommunityCenterService &) = delete;
	CommunityCenterService &
	operator=(const CommunityCenterService &) = delete;

    private:
	/**
	 * @brief Ubicación de un requisito: el set al que pertenece y su
	 * posición dentro de ese set.
	 */
	struct RequirementLocation {
		std::string set_id;
		std::size_t index{ 0 };
	};

	player::PlayerManager &players_;
	const item::ItemRegistry &items_;
	domain::community::CommunityCenter center_;
	IMarketBonusReceiver *market_bonus_{ nullptr };
	animal::AnimalService *animals_{ nullptr };
	std::unordered_map<std::string, domain::config::GameConfig::AnimalStats>
		animal_caps_;
	domain::config::GameConfig::PriceTable animal_prices_;
	std::function<void()> completion_handler_;
	CommunityCenterStatusFormatter status_formatter_;

	/**
	 * @brief Convierte el identificador de especie al ítem que la representa.
	 *
	 * @pre animal_id contiene un identificador de contenido válido.
	 * @param animal_id Identificador de la especie.
	 * @return Identificador del ítem correspondiente.
	 */
	[[nodiscard]] core::ItemId
	animal_item_id(const core::AnimalId &animal_id) const noexcept;

	/**
	 * @brief Resuelve el set y el requisito activo de una donación.
	 *
	 * @param set_id Identificador del set.
	 * @param requirement_index Índice del requisito dentro del set.
	 * @param kind Tipo de requisito esperado.
	 * @param error Estado de error si no se puede donar.
	 * @return Índice del set, o std::nullopt con el error correspondiente.
	 */
	[[nodiscard]] std::optional<std::size_t>
	resolve_deposit_requirement(std::string_view set_id,
				    std::size_t requirement_index,
				    domain::community::RequirementKind kind,
				    CommunityActionStatus &error) const;

	/**
	 * @brief Cuenta ítems que coinciden con el requisito y la calidad.
	 *
	 * @param player Jugador cuyo inventario se inspecciona.
	 * @param requirement Requisito de ítem que se compara.
	 * @param quality Calidad exacta que se cuenta.
	 * @return Cantidad coincidente, limitada al tipo de retorno.
	 */
	[[nodiscard]] std::uint16_t
	count_items(const domain::player::Player &player,
		    const domain::community::Requirement &requirement,
		    Quality quality) const;

	/**
	 * @brief Descuenta hasta quantity ítems válidos del inventario.
	 *
	 * @param player Jugador cuyo inventario se modifica.
	 * @param requirement Requisito de ítem que se compara.
	 * @param quantity Cantidad máxima a descontar.
	 * @param quality Calidad exacta que se descuenta.
	 * @return Cantidad realmente removida.
	 */
	[[nodiscard]] std::uint16_t
	remove_items(domain::player::Player &player,
		     const domain::community::Requirement &requirement,
		     std::uint16_t quantity, Quality quality) const;

	/**
	 * @brief Aplica una recompensa a todos los jugadores conectados.
	 *
	 * @param reward Recompensa que se distribuye.
	 */
	void apply_reward(const domain::community::Reward &reward);

	/**
	 * @brief Completa y reclama un set por índice, entregando su recompensa.
	 *
	 * No hace nada si el set ya estaba reclamado, para no cobrar dos veces.
	 * Avisa del fin de la partida al reclamar el último set pendiente.
	 *
	 * @param set_index Índice del set a completar.
	 */
	void force_complete_set(std::size_t set_index);

	/**
	 * @brief Entrega animales a la granja compartida.
	 *
	 * @param player Jugador que recibe el oro si hay excedente.
	 * @param reward Recompensa con las especies y cantidades.
	 */
	void grant_animals_via_service(
		domain::player::Player &player,
		const domain::community::Reward &reward) const;

	/**
	 * @brief Entrega animales como objetos cuando no hay servicio de animales.
	 *
	 * @param player Jugador que recibe los animales.
	 * @param reward Recompensa con las especies y cantidades.
	 */
	void
	grant_animals_as_items(domain::player::Player &player,
			       const domain::community::Reward &reward) const;

	/**
	 * @brief Agrega las semillas de una recompensa al inventario.
	 *
	 * @param player Jugador que recibe las semillas.
	 * @param reward Recompensa con las semillas a agregar.
	 */
	void grant_seeds(domain::player::Player &player,
			 const domain::community::Reward &reward) const;

	/**
	 * @brief Suma oro sin superar el máximo representable.
	 *
	 * @param player Jugador que recibe oro.
	 * @param amount Oro a agregar; cantidades no positivas no producen cambios.
	 */
	void grant_gold(domain::player::Player &player,
			std::int32_t amount) const noexcept;

	/**
	 * @brief Agrega animales respetando el límite de la granja.
	 *
	 * @param player Jugador que recibe la recompensa.
	 * @param reward Recompensa de animales y configuración de compensación.
	 */
	void grant_animals(domain::player::Player &player,
			   const domain::community::Reward &reward) const;

	/**
	 * @brief Aumenta vida y energía máximas según los porcentajes.
	 *
	 * @param player Jugador cuyos atributos se actualizan.
	 * @param reward Recompensa con los porcentajes aplicables.
	 */
	void
	grant_stats(domain::player::Player &player,
		    const domain::community::Reward &reward) const noexcept;

	/**
	 * @brief Calcula el oro de compensación por un animal no entregado.
	 *
	 * @param animal_id Especie que no pudo otorgarse.
	 * @return Precio de referencia configurado, o 0 si no existe.
	 */
	[[nodiscard]] std::int32_t
	animal_fallback_gold(const core::AnimalId &animal_id) const noexcept;

	/**
	 * @brief Ejecuta el callback de partida completada, si está conectado.
	 */
	void notify_completion() const;

	/**
	 * @brief Busca el primer requisito del tipo solicitado.
	 *
	 * @pre El orden de sets y requisitos define el primer resultado.
	 * @param kind Tipo de requisito buscado.
	 * @param item_id Ítem que debe coincidir para requisitos de ítem.
	 * @return Ubicación del requisito o std::nullopt si no hay coincidencia.
	 */
	[[nodiscard]] std::optional<RequirementLocation>
	find_requirement(domain::community::RequirementKind kind,
			 const core::ItemId &item_id = {}) const;
};
} // namespace application::community

#endif // STARDEW_VALLEY_COMMUNITY_CENTER_SERVICE_H
