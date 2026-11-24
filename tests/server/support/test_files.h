#ifndef STARDEW_VALLEY_TEST_FILES_H
#define STARDEW_VALLEY_TEST_FILES_H

#include <atomic>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>

#include <gtest/gtest.h>

namespace tests
{
inline std::string unique_test_name(const std::string &prefix)
{
	static std::atomic<unsigned> counter{ 0 };
	return prefix + std::to_string(counter.fetch_add(1));
}

/** Archivo TOML temporal que se borra solo al terminar la prueba. */
class TempTomlFile {
    public:
	TempTomlFile(const std::string &filename, const std::string &contents)
		: path_(std::filesystem::path{ testing::TempDir() } / filename)
	{
		std::ofstream file{ path_ };
		if (!file) {
			throw std::runtime_error{
				"No se pudo crear el archivo temporal"
			};
		}
		file << contents;
	}

	~TempTomlFile()
	{
		std::error_code error;
		std::filesystem::remove(path_, error);
	}

	TempTomlFile(const TempTomlFile &) = delete;
	TempTomlFile &operator=(const TempTomlFile &) = delete;

	[[nodiscard]] std::string path() const
	{
		return path_.string();
	}

    private:
	std::filesystem::path path_;
};

/** Directorio temporal con archivos TOML, para pruebas de carga de carpetas. */
class TempTomlDir {
    public:
	TempTomlDir()
		: path_(std::filesystem::path{ testing::TempDir() } /
			unique_test_name("sv_worlds_"))
	{
		std::filesystem::create_directories(path_);
	}

	~TempTomlDir()
	{
		std::error_code error;
		std::filesystem::remove_all(path_, error);
	}

	TempTomlDir(const TempTomlDir &) = delete;
	TempTomlDir &operator=(const TempTomlDir &) = delete;

	void add_file(const std::string &filename, const std::string &contents)
	{
		std::ofstream file{ path_ / filename };
		if (!file) {
			throw std::runtime_error{
				"No se pudo crear el archivo temporal"
			};
		}
		file << contents;
	}

	[[nodiscard]] std::string path() const
	{
		return path_.string();
	}

    private:
	std::filesystem::path path_;
};
} // namespace tests

#endif // STARDEW_VALLEY_TEST_FILES_H
