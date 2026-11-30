#include "world_file_controller.h"
#include <QFileDialog>
#include <QInputDialog>
#include <QLineEdit>
#include <QMessageBox>
#include <QString>
#include <exception>
#include "world_serializer.h"
#include "world_validator.h"

WorldFileController::WorldFileController(World &world, SpriteSheet &sheet,
					 QWidget *parent_widget, QObject *parent)
	: QObject(parent)
	, world(world)
	, sheet(sheet)
	, parent_widget(parent_widget)
{
}

void WorldFileController::open()
{
	const QString path = QFileDialog::getOpenFileName(parent_widget, "Abrir mundo",
						    QString(),
						    "Archivos TOML (*.toml)");
	if (path.isEmpty()) {
		return;
	}
	try {
		World loaded_world =
			WorldSerializer::load(path.toStdString(), sheet);
		world.swap(loaded_world);
		emit world_loaded();
		QMessageBox::information(parent_widget, "Mundo cargado",
					 "El mundo se cargó correctamente.");
	} catch (const std::exception &error) {
		QMessageBox::critical(parent_widget, "Error al abrir el mundo",
				      QString::fromUtf8(error.what()));
	}
}

void WorldFileController::save()
{
	// El mundo debe ser jugable antes de escribir el archivo.
	std::optional<std::string> error = WorldValidator::validate(world);
	if (error) {
		QMessageBox::warning(parent_widget, "No se puede guardar",
				     QString::fromStdString(*error));
		return;
	}
	bool ok;
	QString world_name = QInputDialog::getText(
		parent_widget, "Guardar mundo",
		"Ingresá el nombre del mundo:", QLineEdit::Normal,
		QString::fromStdString(world.get_name()), &ok);
	if (!ok || world_name.trimmed().isEmpty()) {
		return;
	}
	world.set_name(world_name.trimmed().toStdString());
	QString path = QFileDialog::getSaveFileName(
		parent_widget, "Guardar mundo",
		QString::fromStdString(world.get_name()) + ".toml",
		"Archivos TOML (*.toml)");
	if (path.isEmpty()) {
		return;
	}
	if (!path.endsWith(".toml", Qt::CaseInsensitive)) {
		path += ".toml";
	}
	try {
		WorldSerializer::save(world, sheet, path.toStdString());
		QMessageBox::information(parent_widget, "Mundo guardado",
					 "El mundo se guardó correctamente.");
	} catch (const std::exception &error) {
		QMessageBox::critical(parent_widget, "Error al guardar",
				      QString::fromUtf8(error.what()));
	}
}
