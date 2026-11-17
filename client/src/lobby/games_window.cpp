#include "games_window.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QFrame>
#include <QPixmap>
#include <QSize>

GamesWindow::GamesWindow(QWidget *parent)
	: QWidget(parent)
	, options()
	, renderer(options)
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
	gamesList->setStyleSheet(R"(
		QListWidget {
			background-color: #EBDDBD;
			border: 2px solid #A8733D;
			border-radius: 8px;
			padding: 8px;
			outline: none;
		}

		QListWidget::item {
			border: none;
			background: transparent;
		}

		QListWidget::item:selected {
			background-color: #D6A65C;
			border-radius: 8px;
		}
	)");
	// clang-format on

	QLabel *joinLabel = new QLabel("Unirse mediante código:");
	QLineEdit *input = new QLineEdit();
	input->setPlaceholderText("Ingrese el código de invitación");

	createButton = new QPushButton("Crear partida");
	joinButton = new QPushButton("Unirse a partida");
	resumeButton = new QPushButton("Retomar partida");
	backButton = new QPushButton("Volver");
	stylizeButton(createButton);
	stylizeButton(joinButton);
	stylizeButton(resumeButton);
	stylizeButton(backButton);
	QHBoxLayout *buttonsLayout = new QHBoxLayout();
	buttonsLayout->addWidget(createButton);
	buttonsLayout->addWidget(joinButton);
	buttonsLayout->addWidget(resumeButton);
	buttonsLayout->addWidget(backButton);

	QVBoxLayout *mainLayout = new QVBoxLayout(this);
	mainLayout->addWidget(title);
	mainLayout->addWidget(gamesList);
	mainLayout->addWidget(joinLabel);
	mainLayout->addWidget(input);
	mainLayout->addLayout(buttonsLayout);

	resumeButton->setEnabled(false);

	connect(createButton, &QPushButton::clicked, this,
		&GamesWindow::createGameRequested);
	connect(joinButton, &QPushButton::clicked, this, [this, input]() {
		const QString code = input->text().trimmed();
		if (code.isEmpty()) {
			QMessageBox::warning(
				this, "Código inválido",
				"Ingrese un código de invitación:");
			return;
		}
		emit joinGameRequested();
	});
	connect(resumeButton, &QPushButton::clicked, this, [this]() {
		QListWidgetItem *item = gamesList->currentItem();
		if (!item) {
			return;
		}
		int index = item->data(Qt::UserRole).toInt();
		emit resumeGameRequested(index);
	});
	connect(backButton, &QPushButton::clicked, this,
		&GamesWindow::backRequested);
	connect(gamesList, &QListWidget::itemSelectionChanged, this, [this]() {
		resumeButton->setEnabled(gamesList->currentRow() >= 0);
	});
}

QListWidgetItem *GamesWindow::completeGame(const MatchSummary &match,
					   const QString &mode, int i)
{
	QListWidgetItem *item = new QListWidgetItem();
	item->setData(Qt::UserRole, static_cast<int>(i));
	item->setSizeHint(QSize(0, 100));
	QFrame *card = new QFrame();
	card->setObjectName("matchCard");
	QHBoxLayout *cardLayout = new QHBoxLayout(card);
	cardLayout->setContentsMargins(12, 8, 12, 8);
	cardLayout->setSpacing(15);
	QLabel *portrait = new QLabel();
	portrait->setFixedSize(75, 75);
	portrait->setAlignment(Qt::AlignCenter);
	options.setCustomization(match.character.appearance);
	QPixmap character = renderer.render(options.getCharacterAppearance());
	QPixmap scaledCharacter = character.scaled(
		portrait->size(), Qt::KeepAspectRatio, Qt::FastTransformation);
	portrait->setPixmap(scaledCharacter);
	// clang-format off
	portrait->setStyleSheet(R"(
		QLabel {
			background-color: #EBDDBD;
			border: 2px solid #D6A65C;
			border-radius: 6px;
		}
	)");
		// clang-format on
		QVBoxLayout *infoLayout = new QVBoxLayout();
	QLabel *matchName = new QLabel(QString::fromStdString(match.name));
	QLabel *characterName = new QLabel(
		"Personaje: " + QString::fromStdString(match.character.name));
	QLabel *matchMode = new QLabel(mode);
	matchName->setObjectName("matchName");
	characterName->setObjectName("characterName");
	matchMode->setObjectName("matchMode");

	infoLayout->addWidget(matchName);
	infoLayout->addWidget(characterName);
	infoLayout->addWidget(matchMode);
	infoLayout->addStretch();

	cardLayout->addWidget(portrait);
	cardLayout->addLayout(infoLayout);
	cardLayout->addStretch();
	// clang-format off
	card->setStyleSheet(R"(
		QFrame#matchCard {
			background-color: #FFF4D6;
			border: 2px solid #A8733D;
			border-radius: 8px;
		}

		QLabel#matchName {
			color: #65401F;
			font-size: 18px;
			font-weight: bold;
			border: none;
			background: transparent;
		}

		QLabel#characterName {
			color: #8B5A2B;
			font-size: 14px;
			border: none;
			background: transparent;
		}

		QLabel#matchMode {
			color: #65401F;
			font-size: 12px;
			border: none;
			background: transparent;
		}
	)");
		// clang-format on
		gamesList->addItem(item);
	gamesList->setItemWidget(item, card);
	return item;
}

void GamesWindow::setMatches(const std::vector<MatchSummary> &matches)
{
	gamesList->clear();
	for (size_t i = 0; i < matches.size(); i++) {
		const MatchSummary &match = matches[i];
		QString mode;
		switch (match.mode) {
		case MatchMode::SINGLE_PLAYER:
			mode = "Singleplayer";
			break;
		case MatchMode::MULTIPLAYER:
			mode = "Multiplayer";
			break;
		}
		completeGame(match, mode, i);
	}
	resumeButton->setEnabled(false);
}
