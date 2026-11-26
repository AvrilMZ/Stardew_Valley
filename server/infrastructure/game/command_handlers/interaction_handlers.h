#ifndef STARDEW_VALLEY_INTERACTION_HANDLERS_H
#define STARDEW_VALLEY_INTERACTION_HANDLERS_H

#include <cstdint>

#include "common/math/coordinate.h"
#include "server/core/types.h"
#include "server/domain/world/world.h"
#include "server/domain/world/map_position.h"
#include "../../../application/decoration/common_chest_service.h"
#include "server/infrastructure/game/command_handlers/container_handlers.h"
#include "server/application/community/community_center_service.h"
#include "server/domain/config/game_config.h"
#include "server/application/day/day_service.h"
#include "server/application/inventory/inventory_service.h"
#include "server/application/dungeon/dungeon_chest_service.h"
#include "server/application/farming/farm_service.h"
#include "server/application/market/market_service.h"
#include "server/application/animal/animal_service.h"
#include "server/infrastructure/game/command_handler.h"
#include "server/application/gift/gift_service.h"
#include "server/infrastructure/network/clients_monitor.h"
#include "common/protocol/client/message/msg_gift_response.h"

namespace infrastructure::game
{
/**
 * @brief Dependencias de las funciones de interacción del mundo.
 */
struct InteractionServices {
	application::day::DayService &day_service;
	domain::world::World &world;
	application::market::MarketService &market;
	net::ClientsMonitor &monitor;
	application::farming::FarmService *farm{ nullptr };
	application::animal::AnimalService *animals{ nullptr };
	application::dungeon::DungeonChestService *chests{ nullptr };
	application::chest::CommonChestService *common_chests{ nullptr };
	application::community::CommunityCenterService *community{ nullptr };
	application::inventory::InventoryService *inventory{ nullptr };
	const domain::config::GameConfig &config;
};

/**
 * @brief Registra las interacciones del mundo por funcionalidad.
 */
class InteractionHandlers final {
    public:
	/**
	 * @brief Registra el manejador de interacciones del mundo.
	 *
	 * @param handler Registro de comandos que recibirá el manejador.
	 * @param services Servicios obligatorios y opcionales de las interacciones.
	 */
	void register_handlers(CommandHandler &handler,
			       const InteractionServices &services);

	/**
	 * @brief Cancela las ofertas pendientes originadas por un jugador.
	 */
	void cancel_offers_by(core::PlayerId player_id,
			      net::ClientsMonitor &monitor);

    private:
	double interaction_radius_{ 2.5 };
	application::gift::GiftService gift_service_;

	/**
	 * @brief Despacha regalo, cama, comerciante, centro, cofre, cosecha y ordeño
	 * en ese orden de prioridad.
	 *
	 * @param services Servicios obligatorios y opcionales de las interacciones.
	 * @param request Solicitud de interacción del cliente.
	 */
	void handle_interact(const InteractionServices &services,
			     const application::ClientRequest &request);

	/**
	 * @brief Comprueba si dos posiciones están dentro del radio válido.
	 *
	 * @pre Ambas posiciones son válidas.
	 * @param player_position Posición del jugador.
	 * @param target_position Posición del objetivo.
	 * @return true si pertenecen al mismo mapa y están al alcance.
	 */
	bool is_near(const domain::world::MapPosition &player_position,
		     const domain::world::MapPosition &target_position);

	/**
	 * @brief Procesa un clic sobre la cama del jugador: si puede dormir,
	 * le pide que confirme.
	 *
	 * @param day_service Servicio que indica si el jugador puede dormir.
	 * @param world Mundo que contiene su cama.
	 * @param player_id Jugador que interactúa.
	 * @param player_position Posición actual del jugador.
	 * @param clicked_coordinate Coordenada cliqueada.
	 * @param monitor Monitor que envía el pedido de confirmación.
	 * @return true si el clic fue sobre la cama, aunque el jugador esté lejos.
	 */
	bool try_sleep(application::day::DayService &day_service,
		       domain::world::World &world, core::PlayerId player_id,
		       const domain::world::MapPosition &player_position,
		       const math::Coordinate &clicked_coordinate,
		       net::ClientsMonitor &monitor);

	/**
	 * @brief Inicia una conversación con el comerciante cliqueado.
	 *
	 * @param player_id Jugador que interactúa.
	 * @param player_position Posición actual del jugador.
	 * @param clicked_coordinate Coordenada cliqueada.
	 * @param market Servicio que valida e inicia la conversación.
	 * @param monitor Monitor que envía el saludo.
	 * @return true si el clic correspondió a un comerciante.
	 */
	bool
	try_talk_to_merchant(core::PlayerId player_id,
			     const domain::world::MapPosition &player_position,
			     const math::Coordinate &clicked_coordinate,
			     application::market::MarketService &market,
			     net::ClientsMonitor &monitor);

	/**
	 * @brief Detecta el centro comunitario y envía su estado por chat.
	 *
	 * @param player_id Jugador que interactúa.
	 * @param world Mundo donde se busca el centro.
	 * @param player_position Posición actual del jugador.
	 * @param clicked_coordinate Coordenada cliqueada.
	 * @param community Servicio que provee el estado.
	 * @param monitor Monitor que envía la respuesta.
	 * @return true si el clic correspondió al centro.
	 */
	bool try_use_community_center(
		core::PlayerId player_id, domain::world::World &world,
		const domain::world::MapPosition &player_position,
		const math::Coordinate &clicked_coordinate,
		const application::community::CommunityCenterService &community,
		net::ClientsMonitor &monitor);

	/**
	 * @brief Intenta abrir el cofre situado en la coordenada cliqueada.
	 *
	 * @param chests Servicio que abre cofres.
	 * @param player_id Jugador que interactúa.
	 * @param clicked_coordinate Coordenada cliqueada.
	 * @return true si el servicio reclamó la interacción.
	 */
	bool try_open_chest(application::dungeon::DungeonChestService &chests,
			    core::PlayerId player_id,
			    const math::Coordinate &clicked_coordinate);

	/**
	 * @brief Abre (o cierra) el cofre colocado en la coordenada.
	 *
	 * @param chests Servicio de cofres comunes.
	 * @param monitor Monitor que notifica el estado del popup al cliente.
	 * @param player_id Jugador que interactúa.
	 * @param clicked_coordinate Coordenada del cofre.
	 * @return true si el clic correspondió a un cofre colocado.
	 */
	bool
	try_use_common_chest(application::chest::CommonChestService &chests,
			     net::ClientsMonitor &monitor,
			     core::PlayerId player_id,
			     const math::Coordinate &clicked_coordinate);

	/**
	 * @brief Intenta cosechar en la coordenada cliqueada.
	 *
	 * @param farm Servicio que realiza la cosecha.
	 * @param player_id Jugador que cosecha.
	 * @param clicked_coordinate Coordenada cliqueada.
	 * @return true si se cosechó un cultivo.
	 */
	bool try_harvest(const application::farming::FarmService &farm,
			 core::PlayerId player_id,
			 const math::Coordinate &clicked_coordinate);

	/**
	 * @brief Ordeña el animal clickeado si el jugador está en una granja.
	 *
	 * @param world Mundo usado para comprobar el mapa actual.
	 * @param animals Servicio que recolecta el producto.
	 * @param monitor Monitor que informa si faltó espacio.
	 * @param player_id Jugador que ordeña.
	 * @param player_position Posición actual del jugador.
	 * @param clicked_coordinate Tile del animal sobre el que se hizo clic.
	 */
	void try_milk(domain::world::World &world,
		      application::animal::AnimalService &animals,
		      net::ClientsMonitor &monitor, core::PlayerId player_id,
		      const domain::world::MapPosition &player_position,
		      const math::Coordinate &clicked_coordinate);

	/**
	 * @brief Intenta transferir el objeto seleccionado a otro jugador.
	 *
	 * @param player_id Jugador que regala.
	 * @param world Mundo con jugadores conectados.
	 * @param inventory Servicio de inventario opcional.
	 * @param monitor Monitor que notifica a los jugadores.
	 * @param player_position Posición actual del jugador.
	 * @param clicked_coordinate Coordenada cliqueada.
	 * @return true si el clic se dirigió a un jugador válido.
	 */
	bool try_gift(core::PlayerId player_id, domain::world::World &world,
		      application::inventory::InventoryService *inventory,
		      net::ClientsMonitor &monitor,
		      const domain::world::MapPosition &player_position,
		      const math::Coordinate &clicked_coordinate);

	/**
	 * @brief Procesa la respuesta de aceptación/rechazo de un regalo.
	 */
	void handle_gift_response(
		const Protocol::Client::Message::GiftResponse &response,
		application::inventory::InventoryService *inventory,
		net::ClientsMonitor &monitor, domain::world::World &world);
};
} // namespace infrastructure::game

#endif // STARDEW_VALLEY_INTERACTION_HANDLERS_H
