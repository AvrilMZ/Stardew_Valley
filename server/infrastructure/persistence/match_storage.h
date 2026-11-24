#ifndef MATCH_STORAGE_H
#define MATCH_STORAGE_H

#include <stdexcept>
#include <string>
#include <toml++/toml.hpp>

#include "server/core/types.h"

namespace infrastructure::persistence
{

struct SaveError : public std::runtime_error {
	explicit SaveError(const std::string &match_id)
		: std::runtime_error("No se pudo guardar la partida " +
				     match_id)
	{
	}
};

class MatchStorage {
    private:
	const std::string saves_dir;

	void write_match(toml::table &root, const core::MatchId &match_id,
			 const std::string &match_name,
			 const std::string &world_name,
			 std::uint32_t day) const;

    public:
	explicit MatchStorage(const std::string &saves_dir);

	/**
     * @brief Guarda en un .toml dentro de 'saves_dir' la información asociada
     * a una partida.
     * 
     * Se utiliza std::filesystem::create_directories para crear el directorio
     * de ruta 'saves_dir' en caso de que no exista. Si existe, no hace nada.
     * 
     * Primero crea un archivo temporal en el que se vuelca todo el contenido.
     * Luego, si la escritura concluyó correctamente se renombra el archivo sin
     * .tmp. Si falla, el archivo temporal queda en el directorio pero se en el
     * próximo guardado se vacía y reusa.
     * 
     * @throws SaveError si hubo un error al escribir el archivo.
     */
	void save(const core::MatchId &match_id, const std::string &match_name,
		  const std::string &world_name, std::uint32_t day);
};

} // namespace infrastructure::persistence

#endif // MATCH_STORAGE_H
