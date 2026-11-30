#include "editor_window.h"
#include "editor_style.h"

#include <QApplication>
#include <iostream>

int main(int argc, char *argv[])
{
	try {
		QApplication app(argc, argv);
		EditorStyle::apply(app);
		EditorWindow window;
		window.show();
		return app.exec();
	} catch (const std::exception &error) {
		std::cout << "Error dentro del editor: " << error.what()
			  << std::endl;
		return 1;
	} catch (...) {
		return 1;
	}
}
