#include <QApplication>
#include <string>
#include <iostream>
#include "editor_window.h"

int main(int argc, char *argv[])
{
	try {
		QApplication app(argc, argv);
		std::string name = argv[1];
		EditorWindow window(name);
		window.show();
		return app.exec();
	} catch(std::exception& e) {
		std::cout << "Error dentro del editor: " << e.what() << std::endl;
		return 1;
	} catch (...) {
        return 1;
	}
}
