#include "games_window.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>

GamesWindow::GamesWindow(QWidget *parent)
	: QWidget(parent)
{
	setupWindow();
}

void GamesWindow::stylizeButton(QPushButton *button)
{
	// clang-format off
    QString buttonStyle =(R"(
        QPushButton {
            background-color: #8B5A2B;
            color: #FFF4D6;
            border: 2px solid #D6A65C;
            border-radius: 6px;
            padding: 6px;
            font-weight: bold;
        }

        QPushButton:hover {
            background-color: #A8733D;
            border: 2px solid #FFE09A;
        }

        QPushButton:pressed {
            background-color: #65401F;
        }
    )");
    // clang-format on
    button->setStyleSheet(buttonStyle);
}

void GamesWindow::setupWindow()
{
	setWindowTitle("Partidas");

	QLabel *title = new QLabel("Seleccionar partida");
	title->setAlignment(Qt::AlignCenter);
	// clang-format off
    title->setStyleSheet(
        "font-size: 28px;"
        "font-weight: bold;"
        "color: #FFF4D6;");
	// clang-format on

	gamesList = new QListWidget();
	// clang-format off
    gamesList->setStyleSheet(
        "background-color: #F5E6C8;"
        "color: #65401F;"
        "font-size: 16px;");
	// clang-format on

	// TODO: provisorio para poder probar "Unirse"; se va cuando Unirse pida el código
	gamesList->addItem("Test Match");

	createButton = new QPushButton("Crear partida");
	joinButton = new QPushButton("Unirse a partida");
	backButton = new QPushButton("Volver");
	stylizeButton(createButton);
	stylizeButton(joinButton);
	stylizeButton(backButton);
	QHBoxLayout *buttonsLayout = new QHBoxLayout();
	buttonsLayout->addWidget(createButton);
	buttonsLayout->addWidget(joinButton);
	buttonsLayout->addWidget(backButton);

	QVBoxLayout *mainLayout = new QVBoxLayout(this);
	mainLayout->addWidget(title);
	mainLayout->addWidget(gamesList);
	mainLayout->addLayout(buttonsLayout);

	joinButton->setEnabled(false);

	connect(createButton, &QPushButton::clicked, this,
		&GamesWindow::createGameRequested);
	connect(joinButton, &QPushButton::clicked, this, [this]() {
		int index = gamesList->currentRow();
		if (index >= 0) {
			emit joinGameRequested(index);
		}
	});
	connect(backButton, &QPushButton::clicked, this,
		&GamesWindow::backRequested);
	connect(gamesList, &QListWidget::itemSelectionChanged, this, [this]() {
		joinButton->setEnabled(gamesList->currentRow() >= 0);
	});
}
