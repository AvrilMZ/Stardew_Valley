#ifndef USERS_MONITOR_H
#define USERS_MONITOR_H

#include <mutex>
#include <stdexcept>
#include <string>
#include <unordered_map>

namespace infrastructure::lobby
{

struct UserAlreadyConnected : public std::runtime_error {
	explicit UserAlreadyConnected(const std::string &username)
		: std::runtime_error("User '" + username +
				     "' is already connected.")
	{
	}
};

/**
 * @brief Monitor que protege el unordered_map que lleva registro de todos
 * los usuarios del juego, ya sea que estén online u offline.
 * 
 * El map protegido tiene como clave el username del usuario, y como valor
 * asociado se guarda un booleano para indicar el estado actual del mismo
 * (si está conectado o desconectado).
 * 
 * Resulta necesario proteger este recurso ya que varios jugadores pueden
 * estar queriendo acceder a él al mismo tiempo para registrarse como nuevo
 * usuario o para actualizar su estado en caso de conexión / desconexión.
 */

class UsersMonitor {
    private:
	std::mutex mtx;
	std::unordered_map<std::string, bool> users;

    public:
	UsersMonitor() = default;

	/**
     * @brief Registra la conexión del usuario de username recibido. Si el
     * username ya existe en el registro pero no está conectado, se actualiza
     * su estado a true. Si no existe, se agrega una nueva entrada en el mapa
     * con el nombre y se inicializa su estado en true.
     * 
     * @throws UserAlreadyConnected si el usuario existe en el registro y ya
     * está conectado.
     */
	void register_connection(const std::string &username);

	/**
     * @brief Registra la desconexión del usuario de username recibido. Si
     * el username ya existe en el registro, se actualiza su estado a false.
     * En caso contrario, no se efectúa ninguna acción.
     */
	void register_disconnection(const std::string &username);
};

} // namespace infrastructure::lobby

#endif // USERS_MONITOR_H
