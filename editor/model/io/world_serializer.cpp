#include "world_serializer.h"
#include "serializer_helpers.h"
#include <toml++/toml.hpp>
#include <fstream>
#include <stdexcept>
#include <string>
#include <sstream>
#include <utility>
#include <vector>

void WorldSerializer::save(World &world, const SpriteSheet &sheet,
			   const std::string &path)
{
	world.generate_home_interiors();
	world.configure_portals();

	toml::table world_table;
	world_table.insert("name", world.get_name());
	world_table.insert("max_players", world.get_max_players());

	toml::table root;
	root.insert("farm",
		    SerializerHelpers::map_to_toml(world.get_farm(), sheet));
	root.insert("town",
		    SerializerHelpers::map_to_toml(world.get_town(), sheet));
	toml::array interiors;
	for (int i = 0; i < world.get_home_interior_count(); ++i) {
		toml::table interior = SerializerHelpers::map_to_toml(
			world.get_home_interior(i), sheet);
		interior.insert("number", i);
		interiors.push_back(std::move(interior));
	}
	root.insert("home_interiors", std::move(interiors));
	toml::array levels;
	for (int i = 1; i <= world.get_count_cavern_levels(); ++i) {
		toml::table level = SerializerHelpers::map_to_toml(
			world.get_cavern_level(i), sheet);
		level.insert("number", i);
		levels.push_back(std::move(level));
	}
	root.insert("cavern_levels", std::move(levels));
	std::ofstream file(path);
	if (!file) {
		throw std::runtime_error(
			"No se pudo abrir el archivo para guardar");
	}

	std::ostringstream world_stream;
	world_stream << toml::toml_formatter{
		world_table, toml::toml_formatter::default_flags &
				    ~toml::format_flags::indentation
	};

	std::ostringstream root_stream;
	root_stream << toml::toml_formatter{
		root, toml::toml_formatter::default_flags &
			      ~toml::format_flags::indentation
	};

	file << "[world]\n" << world_stream.str() << "\n\n" << root_stream.str();
	if (!file) {
		throw std::runtime_error("Error al escribir el archivo TOML");
	}
}

toml::table WorldSerializer::parse_root(const std::string &path)
{
	try {
		return toml::parse_file(path);
	} catch (const toml::parse_error &error) {
		throw std::runtime_error("TOML inválido: " +
					 std::string(error.description()));
	}
}

std::pair<std::string, int> WorldSerializer::read_header(
	const toml::table &root)
{
	auto world_data = root["world"].as_table();
	if (!world_data) {
		throw std::runtime_error("Falta la sección [world]");
	}
	auto name = (*world_data)["name"].value<std::string>();
	auto max_players = (*world_data)["max_players"].value<int>();
	if (!name || name->empty() || !max_players || *max_players < 0) {
		throw std::runtime_error("Nombre o versión de mundo inválidos");
	}
	return std::make_pair(*name, *max_players);
}

const toml::table *WorldSerializer::home_table(const toml::table &root)
{
	auto home = root["home_interior"].as_table();
	auto homes = root["home_interiors"].as_array();
	if (!home && homes && !homes->empty()) {
		home = (*homes)[0].as_table();
	}
	return home;
}

void WorldSerializer::check_maps(const toml::table &root)
{
	auto farm = root["farm"].as_table();
	auto town = root["town"].as_table();
	auto levels = root["cavern_levels"].as_array();
	if (!farm || !town || !home_table(root) ||
	    !root["home_interiors"].as_array() || !levels) {
		throw std::runtime_error("Faltan mapas obligatorios del mundo");
	}
	if (levels->size() != 10) {
		throw std::runtime_error(
			"El mundo debe tener diez niveles de caverna");
	}
}

void WorldSerializer::load_base_maps(const toml::table &root, World &world,
				     const SpriteSheet &sheet)
{
	SerializerHelpers::load_map(*root["farm"].as_table(), world.get_farm(),
				    sheet);
	SerializerHelpers::load_map(*root["town"].as_table(), world.get_town(),
				    sheet);
	SerializerHelpers::load_map(*home_table(root),
				    world.get_home_interior_template(), sheet);
}

void WorldSerializer::load_interiors(const toml::table &root, World &world,
				     const SpriteSheet &sheet)
{
	auto homes = root["home_interiors"].as_array();
	world.generate_home_interiors();
	if (homes->size() !=
	    static_cast<std::size_t>(world.get_home_interior_count())) {
		throw std::runtime_error(
			"La cantidad de interiores no coincide con las cabañas");
	}
	for (std::size_t i = 0; i < homes->size(); ++i) {
		auto interior = (*homes)[i].as_table();
		if (!interior) {
			throw std::runtime_error("Interior de cabaña inválido");
		}
		auto number = (*interior)["number"].value<int>();
		if (!number || *number != static_cast<int>(i)) {
			throw std::runtime_error(
				"Numeración de interiores inválida");
		}
		SerializerHelpers::load_map(
			*interior, world.get_home_interior(static_cast<int>(i)),
			sheet);
	}
}

void WorldSerializer::load_caverns(const toml::table &root, World &world,
				   const SpriteSheet &sheet)
{
	auto levels = root["cavern_levels"].as_array();
	for (std::size_t i = 0; i < levels->size(); ++i) {
		auto level = (*levels)[i].as_table();
		if (!level) {
			throw std::runtime_error("Nivel de caverna inválido");
		}
		auto number = (*level)["number"].value<int>();
		if (!number || *number != static_cast<int>(i + 1)) {
			throw std::runtime_error(
				"Numeración de niveles inválida");
		}
		SerializerHelpers::load_map(
			*level, world.get_cavern_level(static_cast<int>(i + 1)),
			sheet);
	}
}

World WorldSerializer::load(const std::string &path, const SpriteSheet &sheet)
{
	toml::table root = parse_root(path);
	auto header = read_header(root);
	check_maps(root);
	World world(header.first);
	load_base_maps(root, world, sheet);
	load_interiors(root, world, sheet);
	load_caverns(root, world, sheet);
	if (world.get_max_players() != header.second) {
		throw std::runtime_error(
			"La cantidad máxima de jugadores no coincide con la cantidad de cabañas");
	}
	return world;
}
