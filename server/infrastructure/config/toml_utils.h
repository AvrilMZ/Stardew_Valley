#ifndef STARDEW_VALLEY_TOML_UTILS_H
#define STARDEW_VALLEY_TOML_UTILS_H

#include <string>
#include <string_view>

#include <toml++/toml.hpp>

namespace infrastructure::config
{
class TomlUtils {
    public:
	/**
	 * @brief Lee un valor TOML o aplica un fallback si no coincide el tipo.
	 *
	 * @pre `table` debe ser una tabla TOML válida.
	 * @tparam T Tipo del valor esperado.
	 * @param table Tabla donde buscar la clave.
	 * @param key Clave a leer.
	 * @param fallback Valor a devolver si la clave no es de tipo `T`.
	 * @return El valor leído o `fallback`.
	 */
	template <typename T>
	static T get(const toml::table &table, const std::string_view key,
		     const T fallback)
	{
		return table[key].value<T>().value_or(fallback);
	}

	/**
	 * @brief Lee una cadena TOML.
	 *
	 * @pre `table` debe ser una tabla TOML válida.
	 * @param table Tabla donde buscar la clave.
	 * @param key Clave a leer.
	 * @return La cadena leída o una cadena vacía.
	 */
	static std::string get_string(const toml::table &table,
				      const std::string_view key)
	{
		return get(table, key, std::string{});
	}

	/**
	 * @brief Lee un entero TOML.
	 *
	 * @pre `table` debe ser una tabla TOML válida.
	 * @param table Tabla donde buscar la clave.
	 * @param key Clave a leer.
	 * @param fallback Valor a devolver si la clave no es un entero.
	 * @return El entero leído o `fallback`.
	 */
	static int get_int(const toml::table &table, const std::string_view key,
			   const int fallback = 0)
	{
		return get(table, key, fallback);
	}

	/**
	 * @brief Lee un booleano TOML.
	 *
	 * @pre `table` debe ser una tabla TOML válida.
	 * @param table Tabla donde buscar la clave.
	 * @param key Clave a leer.
	 * @return El booleano leído o `false`.
	 */
	static bool get_bool(const toml::table &table,
			     const std::string_view key)
	{
		return get(table, key, false);
	}

	/**
	 * @brief Ejecuta una función para cada tabla de un arreglo TOML.
	 *
	 * @tparam Function Tipo del callable a invocar.
	 * @param array Arreglo a recorrer; puede ser `nullptr`.
	 * @param function Callable que recibe cada `toml::table` válida.
	 */
	template <typename Function>
	static void for_each_table(const toml::array *array,
				   Function &&function)
	{
		if (array == nullptr) {
			return;
		}
		for (const toml::node &node : *array) {
			if (const toml::table *entry = node.as_table()) {
				function(*entry);
			}
		}
	}

	/**
	 * @brief Ejecuta una función para cada tabla del arreglo bajo una clave.
	 *
	 * @pre `table` debe ser una tabla TOML válida.
	 * @tparam Function Tipo del callable a invocar.
	 * @param table Tabla que contiene el arreglo.
	 * @param key Clave del arreglo a recorrer.
	 * @param function Callable que recibe cada `toml::table` válida.
	 */
	template <typename Function>
	static void for_each_table(const toml::table &table,
				   const std::string_view key,
				   Function &&function)
	{
		for_each_table(table[key].as_array(), function);
	}

    private:
	TomlUtils() = delete; // Evito crear objetos
};
} // namespace infrastructure::config

#endif // STARDEW_VALLEY_TOML_UTILS_H
