#include <string>
#include <unordered_map>
#include <vector>

#include "match_storage.h"
#include "server/core/types.h"
#include "server/application/animal/animal_service.h"
#include "server/application/community/community_center_service.h"
#include "server/application/decoration/decoration_service.h"
#include "server/application/farming/farm_service.h"
#include "server/application/player/player_manager.h"

namespace infrastructure::persistence
{

class MatchRestorer {
    private:
	application::player::PlayerManager &players_;
	std::unordered_map<core::PlayerId, std::string> &usernames_;
	application::farming::FarmService &farm_;
	application::decoration::DecorationService &decorations_;
	application::animal::AnimalService &animals_;
	application::community::CommunityCenterService &community_;

	/**
	 * @brief Restaura los tiles labrados de una partida guardada y, si
	 * tienen, sus cultivos.
	 *
	 * Debe llamarse antes de iniciar el loop.
	 */
	void restore_tiles(const std::vector<SavedTile> &tiles);

	/**
	 * @brief Carga en `inventory` los slots guardados, cada uno en su
	 * posición. Se usa para el inventario de los jugadores y el de los
	 * cofres.
	 */
	static void restore_inventory(domain::inventory::Inventory &inventory,
				      const std::vector<SavedSlot> &slots);

	/**
	 * @brief Vuelve a colocar las decoraciones guardadas en sus mapas y, si
	 * son cofres, restaura su contenido.
	 */
	void
	restore_decorations(const std::vector<SavedDecoration> &decorations);

	/**
	 * @brief Vuelve a agregar a la granja los animales guardados.
	 */
	void restore_animals(const std::vector<SavedAnimal> &animals);

	/**
	 * @brief Restaura el progreso de los sets del centro comunitario.
	 */
	void restore_community(const std::vector<SavedSet> &sets);

    public:
	MatchRestorer(
		application::player::PlayerManager &players,
		std::unordered_map<core::PlayerId, std::string> &usernames,
		application::farming::FarmService &farm,
		application::decoration::DecorationService &decorations,
		application::animal::AnimalService &animals,
		application::community::CommunityCenterService &community);

	/**
	 * @brief Inicializa un Player a partir de los datos persistidos en disco
	 * y lo agrega al map `usernames_` y a la lista de desconectados.
	 * 
	 * Sólo se llama al restaurar una partida guardada, antes de iniciar el loop,
	 * por lo que no requiere mutex.
	 */
	void restore_player(const SavedPlayer &saved);

	/**
	 * @brief Restaura el estado del mundo de una partida guardada.
	 */
	void restore_world(const SavedMatch &saved);
};

}
