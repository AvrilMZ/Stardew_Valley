#include <QApplication>
#include <string>
#include "editor_window.h"

int main(int argc, char *argv[])
{
	QApplication app(argc, argv);
	std::string name = argv[1];
	EditorWindow window(name);
	window.show();
	return app.exec();
}
