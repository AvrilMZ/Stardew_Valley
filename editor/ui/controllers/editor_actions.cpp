#include "editor_actions.h"
#include <QActionGroup>
#include <QKeySequence>
#include <QMainWindow>
#include <QSize>
#include <QToolBar>

EditorActions::EditorActions(QMainWindow *window, QObject *parent)
	: QObject(parent)
{
	QToolBar *toolbar = window->addToolBar("Herramientas");
	toolbar->setMovable(false);
	toolbar->setIconSize(QSize(20, 20));
	QAction *exit = toolbar->addAction("Salir");
	QAction *open = toolbar->addAction("Abrir mapa");
	QAction *save = toolbar->addAction("Guardar mapa");
	toolbar->addSeparator();

	undo_action = toolbar->addAction("Deshacer");
	undo_action->setShortcut(QKeySequence::Undo);
	undo_action->setEnabled(false);

	QAction *select = toolbar->addAction("Seleccionar");
	QAction *erase = toolbar->addAction("Borrar");
	select->setCheckable(true);
	erase->setCheckable(true);
	auto *group = new QActionGroup(this);
	group->setExclusive(true);
	group->addAction(select);
	group->addAction(erase);
	select->setChecked(true);

	connect(exit, &QAction::triggered, this, &EditorActions::exit_requested);
	connect(open, &QAction::triggered, this, &EditorActions::open_requested);
	connect(save, &QAction::triggered, this, &EditorActions::save_requested);
	connect(undo_action, &QAction::triggered, this,
		&EditorActions::undo_requested);
	connect(erase, &QAction::toggled, this,
		&EditorActions::erase_mode_toggled);
}

QAction *EditorActions::get_undo_action() const
{
	return undo_action;
}
