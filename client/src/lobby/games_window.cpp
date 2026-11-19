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
	Style::stylizeGamesList(gamesList);

	createButton = new QPushButton("Crear partida");
	joinButton = new QPushButton("Unirse a partida");
	resumeButton = new QPushButton("Retomar partida");
	backButton = new QPushButton("Volver");
	Style::stylizeButton(createButton);
	Style::stylizeButton(joinButton);
	Style::stylizeButton(resumeButton);
	Style::stylizeButton(backButton);
	QHBoxLayout *buttonsLayout = new QHBoxLayout();
	buttonsLayout->addWidget(createButton);
	buttonsLayout->addWidget(joinButton);
	buttonsLayout->addWidget(resumeButton);
	buttonsLayout->addWidget(backButton);

	QVBoxLayout *mainLayout = new QVBoxLayout(this);
	mainLayout->addWidget(title);
	mainLayout->addWidget(gamesList);
	mainLayout->addLayout(buttonsLayout);

	resumeButton->setEnabled(false);

	connect(createButton, &QPushButton::clicked, this,
		&GamesWindow::createGameRequested);
	connect(joinButton, &QPushButton::clicked, this,
		&GamesWindow::joinGameRequested);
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
	Style::stylizePortrait(portrait);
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
	Style::stylizeFrame(card);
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
