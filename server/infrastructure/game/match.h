#ifndef MATCH_H
#define MATCH_H

#include <string>
#include <unordered_map>

#include "common/queue.h"
#include "common/customization/character.h"
#include "server/application/item/item_registry.h"
#include "server/application/player/player_initializer.h"
#include "server/application/player/player_manager.h"
#include "server/infrastructure/game/game_loop.h"
#include "server/infrastructure/config/world_entry.h"
#include "server/application/animal/animal_registry.h"
#include "server/infrastructure/game/match_info.h"
#include "server/infrastructure/game/match_member.h"
#include "server/infrastructure/network/clients_monitor.h"
#include "server/domain/world/world.h"
#include "server/domain/config/game_config.h"
#include "server/domain/config/game_data.h"

namespace infrastructure::game
{

class Match {
    private:
	MatchInfo info;
	std::unordered_map<std::string, MatchMember> members;
	// todos los jugadores
	net::ClientsMonitor clients_monitor;
	// jugadores conectados
	domain::world::World world;
	application::player::PlayerInitializer initializer;
	application::player::PlayerManager players;
	GameLoop loop;
	bool started = false;

	/**
	 * @brief Lee el TOML del mundo elegido y arma el mundo de la partida.
	 *
	 * @throws toml::parse_error si el archivo del mundo es inválido.
	 */
	void setup_world(const config::WorldEntry &world_entry);

	/**
	 * @brief Agrega un jugador restaurado desde persistencia al listado de miembros
	 * y al gameloop.
	 * 
	 * Sólo se llama al restaurar una partida guardada, antes de aceptar conexiones,
	 * por lo que no requiere mutex.
	 */
	void restore_player(const persistence::SavedPlayer &player);

    public:
	Match(const MatchInfo &info, const config::WorldEntry &world_entry,
	      std::uint32_t initial_day,
	      const domain::config::GameConfig &config,
	      const domain::config::GameData &game_data,
	      const application::item::ItemRegistry &items,
	      const application::farming::CropRegistry &crops,
	      const application::animal::AnimalRegistry &animals);
	~Match();

	void start();

	const MatchInfo &get_info() const;

	net::ClientsMonitor &get_clients_monitor();

	Queue<application::ClientRequest> &get_requests_queue();

	/**
	 * @brief Restaura una partida guardada: sus jugadores (miembros y
	 * gameloop) y el estado del mundo.
	 *
	 * Sólo se llama al restaurar una partida guardada, antes de aceptar
	 * conexiones, por lo que no requiere mutex.
	 */
	void restore(const persistence::SavedMatch &saved);

	// Funciones llamadas sólo con mutex por el monitor de partidas
	void set_multiplayer_mode();

	size_t members_count() const;

	bool is_member(const std::string &username) const;

	bool is_name_taken(const std::string &player_name) const;

	core::PlayerId add_member(const std::string &username,
				  const Customization::Character &character);

	/**
	 * @brief Devuelve el id de un miembro existente de la partida.
	 */
	core::PlayerId member_id(const std::string &username) const;

	/**
	 * @brief Devuelve la customización de un miembro existente de la partida.
	 */
	Customization::Character
	member_character(const std::string &username) const;
};

} // namespace infrastructure::game

#endif // MATCH_H
