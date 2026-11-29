#ifndef MATCHES_MONITOR_H
#define MATCHES_MONITOR_H

#include <cstdint>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

#include "common/queue.h"
#include "common/customization/character.h"
#include "server/application/farming/crop_registry.h"
#include "server/application/animal/animal_registry.h"
#include "server/core/types.h"
#include "server/domain/config/game_data.h"
#include "server/domain/config/game_config.h"
#include "server/infrastructure/config/world_entry.h"
#include "server/infrastructure/game/match.h"
#include "server/infrastructure/game/member_match.h"
#include "server/infrastructure/game/match_handle.h"
#include "server/infrastructure/game/world_info.h"
#include "server/application/item/item_registry.h"
#include "server/infrastructure/network/server_protocol.h"
#include "server/infrastructure/network/client_handler/player_handle.h"
#include "server/infrastructure/persistence/match_storage.h"

namespace infrastructure::game
{

struct WorldNotFound : public std::runtime_error {
	WorldNotFound()
		: std::runtime_error("World not found")
	{
	}
};
struct MatchNotFound : public std::runtime_error {
	MatchNotFound()
		: std::runtime_error("Match not found")
	{
	}
};

struct MatchFull : public std::runtime_error {
	MatchFull()
		: std::runtime_error(
			  "Match full. New players can no longer join this match.")
	{
	}
};

struct PlayerNameTaken : public std::runtime_error {
	PlayerNameTaken()
		: std::runtime_error(
			  "The entered player name is already used in this match.")
	{
	}
};

struct NotMember : public std::runtime_error {
	NotMember()
		: std::runtime_error("You are not a member of this match.")
	{
	}
};

struct AlreadyMember : public std::runtime_error {
	AlreadyMember()
		: std::runtime_error("You are already a member of this match.")
	{
	}
};

class MatchesMonitor {
    private:
	using ServerMsg = net::ServerProtocol::ServerMsg;
	using PlayerHandle = net::PlayerHandle;

	std::mutex mtx;
	// El Match no es movible (GameLoop y servicios con referencias al World),
	// por eso se guarda en el heap: la dirección permanece estable.
	std::unordered_map<core::MatchId, std::unique_ptr<Match> > matches;
	uint32_t match_counter{ 0 };
	// TODO: Cambiar cuando se genere código más seguro

	// Data necesaria para crear una partida
	const domain::config::GameConfig &config;
	const domain::config::GameData &game_data;
	const application::item::ItemRegistry &items;
	const application::farming::CropRegistry &crops;
	const application::animal::AnimalRegistry &animals;

	// Mundos disponibles. Se cargan una vez en el constructor y no cambian:
	// se pueden leer sin el mutex.
	std::vector<config::WorldEntry> worlds;
	persistence::MatchStorage storage;

	core::MatchId generate_id();

	/**
	 * @brief Reconstruye una partida a partir de sus datos persistidos, la
	 * agrega al diccionario de partidas e inicia su game loop.
	 *
	 * Se llama sólo desde el constructor, antes de aceptar conexiones, por
	 * lo que no necesita tomar el mutex.
	 *
	 * @throws WorldNotFound si el mundo de la partida no existe.
	 */
	void load_match(const persistence::SavedMatch &saved);

	/**
	 * @brief Construye una partida, cargando el TOML del mundo elegido.
	 *
	 * No toma el mutex: sólo usa datos inmutables de la configuración.
	 * Es la parte costosa de crear una partida y se ejecuta fuera del lock.
	 *
	 * @throws toml::parse_error si el archivo del mundo es inválido.
	 */
	std::unique_ptr<Match> build_match(const MatchInfo &info,
					   const config::WorldEntry &world,
					   std::uint32_t initial_day);

	/**
     * @brief Busca en el map de partidas, la partida asociada al id
	 * recibido. No usa un mutex, pero es llamada por funciones con lock.
     * 
     * @return Devuelve una referencia a la partida buscada.
	 * 
	 * @throws MatchNotFound si no existe la partida buscada.
     */
	Match &find_match(core::MatchId match_id);

	/**
     * @brief Busca en el mapa de mundos la entrada correspondiente al mundo
	 * de nombre recibido.
     * 
     * @return Devuelve una referencia a la entrada del mundo buscado.
	 * 
	 * @throws WorldNotFound si no existe el mundo buscado.
     */
	const config::WorldEntry &find_world(const std::string &world_name);

    public:
	MatchesMonitor(const domain::config::GameConfig &config,
		       const domain::config::GameData &game_data,
		       const application::item::ItemRegistry &items,
		       const application::farming::CropRegistry &crops,
		       const application::animal::AnimalRegistry &animals);

	/**
     * @brief Crea una nueva partida, la inicializa y une al creador a la
	 * misma, agregando su queue asociada al monitor de clientes de la partida.
     * 
     * @return Devuelve los recursos necesarios para comunicarse con
     * la partida a la que se unió. Si la acción no pudo efectuarse, los
	 * recursos se devuelven en nullptr.
	 * 
	 * @throws WorldNotFound si el nombre de mundo recibido no existe.
     */
	MatchHandle create_and_join(const std::string &match_name,
				    const std::string &world_name,
				    const std::string &username,
				    const Customization::Character &character,
				    const PlayerHandle &player_handle);

	/**
     * @brief Une al usuario solicitante a una partida ya existente
     * a partir del id (código de invitación) de la partida.
	 * Si es posible unir al cliente, se cambia el modo de la partida
	 * a multiplayer. Actualiza el map de miembros de la partida.
     * 
     * @return Devuelve los recursos necesarios para comunicarse con
     * la partida a la que se unió. Si la acción no pudo efectuarse,
	 * los recursos se devuelven en nullptr.
	 * 
	 * @throws
	 * - MatchNotFound si no se encuentra la partida con ID recibido.
	 * - MatchFull si la partida alcanzó el máximo de jugadores.
	 * - PlayerNameTaken si ya existo otro jugador dentro de la partida
	 *   con el mismo nombre de personaje ingresado.
	 * - AlreadyMember si el usuario ya es miembro de la partida.
     */
	MatchHandle join(core::MatchId match_id, const std::string &username,
			 const Customization::Character &character,
			 const PlayerHandle &player_handle);

	/**
     * @brief Devuelve un listado de la información asociada a las partidas
     * en las que el solicitante es miembro y la customización de su jugador.
     */
	std::vector<MemberMatch> list_matches(const std::string &username);

	/**
     * @brief Crea un listado con los mundos disponibles para elegir al
	 * crear una partida.
	 * 
	 * @return Devuelve un vector con un WorldInfo por mundo, para brindar
	 * los datos del mundo (nombre y cantidad máxima de jugadores).
     */
	std::vector<WorldInfo> list_worlds() const;

	/**
     * @brief Une al usuario solicitante a la partida elegida para
	 * retomarla, utilizando para ello el ID de la misma.
     * 
     * @return Devuelve los recursos necesarios para comunicarse con
     * la partida a la que se unió.
	 * 
	 * @throws
	 * - MatchNotFound si no se encuentra la partida con ID recibido.
	 * - NotMember si el usuario no es miembro de la partida seleccionada.
     */
	MatchHandle resume(core::MatchId match_id, const std::string &username,
			   const PlayerHandle &player_handle);
};

} // namespace infrastructure::game

#endif // MATCHES_MONITOR_H
