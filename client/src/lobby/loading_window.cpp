#include "loading_window.h"
#include <QFont>
#include <QPixmap>
#include <QApplication>
#include <QWindow>
#include <QElapsedTimer>

namespace
{
constexpr const char *LOADING_BACKGROUND = ":/img/fondo_lobby.png";
constexpr int MIN_VISIBLE_MS = 800;
} // namespace

LoadingWindow::LoadingWindow(const QSize &size)
	: splash(QPixmap(LOADING_BACKGROUND)
			 .scaled(size, Qt::IgnoreAspectRatio,
				 Qt::SmoothTransformation))
{
	QFont font = splash.font();
	font.setPointSize(28);
	font.setBold(true);
	splash.setFont(font);
	splash.showMessage("Cargando...", Qt::AlignCenter, QColor("#FFF4D6"));
}

void LoadingWindow::show()
{
	splash.show();
	QElapsedTimer timer;
	timer.start();
	while (!(splash.windowHandle() && splash.windowHandle()->isExposed()) &&
	       timer.elapsed() < 1000) {
		QApplication::processEvents(QEventLoop::AllEvents, 10);
	}
	visibleTimer.start();
}

void LoadingWindow::close()
{
	while (visibleTimer.isValid() &&
	       visibleTimer.elapsed() < MIN_VISIBLE_MS) {
		QApplication::processEvents(QEventLoop::AllEvents, 10);
	}
	splash.close();
	QApplication::processEvents();
}
