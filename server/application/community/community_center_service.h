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
	CommunityCenterService(
		player::PlayerManager &players, const item::ItemRegistry &items,
		std::vector<domain::community::CommunitySet> sets,
		const domain::config::GameConfig *config = nullptr);

	/**
	 * @brief Deposita unidades de un item en un requisito de tipo item.
	 *
	 * Sólo deposita ítems de la calidad indicada.
	 *
	 * Si el inventario tiene menos unidades que las pedidas, deposita las
	 * disponibles.
	 */
	[[nodiscard]] CommunityActionResult
	deposit_item(core::PlayerId player_id, const std::string_view &set_id,
		     std::size_t requirement_index, std::uint16_t quantity,
		     Quality quality);

	/**
	 * @brief Deposita oro en un requisito de tipo donación.
	 *
	 * Si el jugador no tiene el total del oro pedido, se dona lo disponible.
	 */
	[[nodiscard]] CommunityActionResult
	deposit_gold(core::PlayerId player_id, const std::string_view &set_id,
		     std::size_t requirement_index, std::int32_t amount);

	/**
	 * @brief Dona oro al requisito de donación de oro, sin indicar el set.
	 *
	 * Busca el requisito de tipo donación y deposita en él. Si el jugador no
	 * tiene el total pedido, se dona lo disponible.
	 *
	 * @return UnknownRequirement si ningún set pide oro; si no, el resultado
	 * del depósito.
	 */
	[[nodiscard]] CommunityActionResult
	donate_gold(core::PlayerId player_id, std::int32_t amount);

	/**
	 * @brief Dona unidades de un item, sin indicar el set ni el requisito.
	 *
	 * Busca el requisito que pide item_id y deposita sólo unidades de la
	 * calidad indicada. Si el inventario tiene menos, dona las disponibles.
	 *
	 * @return UnknownRequirement si ningún set pide el item, QualityTooLow
	 * si la calidad no alcanza el mínimo del requisito; si no, el resultado
	 * del depósito.
	 */
	[[nodiscard]] CommunityActionResult
	donate_item(core::PlayerId player_id, const core::ItemId &item_id,
		    std::uint16_t quantity, Quality quality);

	/**
	 * @brief Verifica un set completo y entrega su recompensa a todos.
	 *
	 * @return Resultado con `game_completed` en true cuando se reclamó el
	 * último set pendiente.
	 */
	[[nodiscard]] CommunityActionResult
	verify(core::PlayerId player_id, const std::string_view &set_id);

	/**
	 * @brief Registra una muerte de enemigo para los requisitos de combate.
	 */
	void
	on_enemy_killed(const domain::community::EnemyDefeat &event) override;

	/**
	 * @brief Registra daño de enemigo recibido por un jugador.
	 *
	 * Sólo afecta al requisito de supervivencia si el jugador está dentro de
	 * una sala observada actualmente.
	 */
	void record_player_damage(core::PlayerId player_id) noexcept;

	/**
	 * @brief Observa la sala actual de un jugador.
	 *
	 * La capa de infraestructura debe llamar a este metodo cuando el jugador
	 * cambie de mapa o cuando cambie la presencia de calaveras. Al abandonar
	 * una sala con calavera sin daño, el progreso de supervivencia avanza.
	 *
	 * @param has_skull Indica si la sala contiene una calavera viva.
	 * @param alive Indica si el jugador sigue consciente.
	 */
	void observe_player_room(core::PlayerId player_id, core::MapId map_id,
				 bool has_skull, bool alive);

	/**
	 * @brief Devuelve una copia del estado compartido de todos los sets.
	 */
	[[nodiscard]] std::vector<domain::community::SetStatus>
	statuses() const;

	/**
	 * @brief Construye un resumen legible del estado de todos los sets.
	 */
	[[nodiscard]] std::string status_text() const;

	/**
	 * @brief Indica si todos los sets están completos.
	 */
	[[nodiscard]] bool all_complete() const noexcept;

	/**
	 * @brief Indica si todos los sets fueron reclamados.
	 */
	[[nodiscard]] bool all_claimed() const noexcept;

	/**
	 * @brief Fuerza la completitud de un set.
	 *
	 * Pensado para cheats de servidor.
	 */
	void force_complete(const std::string_view &set_id);

	/**
	 * @brief Fuerza la completitud de todos los sets.
	 *
	 * Pensado para cheats de servidor.
	 */
	void force_complete_all();

	/**
	 * @brief Acceso de sólo lectura al estado de dominio.
	 */
	[[nodiscard]] const domain::community::CommunityCenter &
	center() const noexcept;

	/**
	 * @brief Conecta el servicio con el mercado para los bonus diarios.
	 */
	void set_market_bonus_receiver(IMarketBonusReceiver *receiver) noexcept;

	/**
	 * @brief Conecta el servicio de animales de granja.
	 *
	 * Cuando está conectado, las recompensas de animales crean instancias
	 * en la granja del jugador en vez de agregar items al inventario.
	 */
	void set_animal_service(animal::AnimalService *animals) noexcept;

	/**
	 * @brief Registra una acción a ejecutar al completarse la partida.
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
	domain::config::PriceTable animal_prices_;
	std::function<void()> completion_handler_;

	/**
	 * @brief Cuenta los items del jugador que cumplen calidad indicada y tipo.
	 */
	[[nodiscard]] std::uint16_t
	count_items(const domain::player::Player &player,
		    const domain::community::Requirement &requirement,
		    Quality quality) const;

	/**
	 * @brief Descuenta hasta `quantity` items válidos del inventario.
	 *
	 * @return Cantidad realmente removida.
	 */
	[[nodiscard]] std::uint16_t
	remove_items(domain::player::Player &player,
		     const domain::community::Requirement &requirement,
		     std::uint16_t quantity, Quality quality) const;

	/**
	 * @brief Aplica una recompensa a todos los jugadores.
	 */
	void apply_reward(const domain::community::Reward &reward);

	/**
	 * @brief Agrega las semillas de la recompensa al inventario.
	 */
	void grant_seeds(domain::player::Player &player,
			 const domain::community::Reward &reward) const;

	/**
	 * @brief Suma oro sin superar el máximo representable.
	 */
	static void grant_gold(domain::player::Player &player,
			       std::int32_t amount) noexcept;

	/**
	 * @brief Agrega animales respetando el límite de la granja.
	 *
	 * Si no caben y la recompensa lo permite, el excedente se paga en oro.
	 */
	void grant_animals(domain::player::Player &player,
			   const domain::community::Reward &reward) const;

	/**
	 * @brief Aumenta vida y energía máximas según los porcentajes.
	 */
	static void
	grant_stats(domain::player::Player &player,
		    const domain::community::Reward &reward) noexcept;

	/**
	 * @brief Calcula el oro que compensa un animal que no pudo entregarse.
	 *
	 * Usa el precio de compra configurado como valor de referencia.
	 */
	[[nodiscard]] std::int32_t
	animal_fallback_gold(const core::AnimalId &animal_id) const noexcept;

	/**
	 * @brief Ejecuta el callback de partida completada, si está conectado.
	 */
	void notify_completion() const;

	/**
	 * @brief Busca el requisito del tipo pedido, recorriendo los sets en orden.
	 *
	 * Para los de tipo item también compara item_id.
	 *
	 * @return Ubicación del requisito o std::nullopt si ningún set lo pide.
	 */
	[[nodiscard]] std::optional<RequirementLocation>
	find_requirement(domain::community::RequirementKind kind,
			 const core::ItemId &item_id = {}) const;
};
} // namespace application::community

#endif // STARDEW_VALLEY_COMMUNITY_CENTER_SERVICE_H
