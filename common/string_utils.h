#ifndef STRING_UTILS_H
#define STRING_UTILS_H

#include <string>

class StringUtils {
    public:
	/*
	 * Convierte todos los caracteres de una string a minúsculas.
	 */
	static std::string to_lower(const std::string &s);

    private:
	StringUtils() = delete; // Evito crear objetos
};

#endif // STRING_UTILS_H
