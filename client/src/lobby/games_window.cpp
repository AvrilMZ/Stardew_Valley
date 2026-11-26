#include "games_window.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QFrame>
#include <QPixmap>
#include <QSize>

namespace
{
constexpr int PAGE_LIST = 0;
constexpr int PAGE_CREATE = 1;
constexpr int PAGE_JOIN = 2;
constexpr int FORM_WIDTH = 360;
const QSize buttonSize(150, 80);
const QRect buttonRect(1, 0, 133, 125);
constexpr int PANEL_WIDTH = 750;
constexpr int PANEL_HEIGHT = 420;
}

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

	const QSize navButtonSize(120, 100);
	newButton = Style::createSpriteButton(IMG::LOBBY_TILESET,
					      QRect(0, 164, 64, 51),
					      navButtonSize, false);
	loadButton = Style::createSpriteButton(IMG::LOBBY_TILESET,
					       QRect(64, 164, 64, 51),
					       navButtonSize, false);
	coopButton = Style::createSpriteButton(IMG::LOBBY_TILESET,
					       QRect(128, 164, 64, 51),
					       navButtonSize, false);
	backButton = Style::createSpriteButton(IMG::LOBBY_TILESET,
					       QRect(258, 222, 50, 22),
					       navButtonSize, false);

	QHBoxLayout *buttonsLayout = new QHBoxLayout();
	buttonsLayout->addWidget(newButton);
	buttonsLayout->addWidget(loadButton);
	buttonsLayout->addWidget(coopButton);
	buttonsLayout->addWidget(backButton);

	pages = new QStackedWidget();
	pages->addWidget(createListPage());
	pages->addWidget(createCreatePage());
	pages->addWidget(createJoinPage());

	QWidget *panel = new QWidget();
	panel->setFixedSize(PANEL_WIDTH, PANEL_HEIGHT);
	Style::addBackground(panel, IMG::BACKGROUND_CUSTOMIZATION,
			     "gamesPanel");
	QVBoxLayout *panelLayout = new QVBoxLayout(panel);
	panelLayout->setContentsMargins(40, 40, 40, 40);
	panelLayout->addWidget(pages);

	QVBoxLayout *mainLayout = new QVBoxLayout(this);
	mainLayout->addWidget(title);
	mainLayout->addWidget(panel, 0, Qt::AlignHCenter);
	mainLayout->addLayout(buttonsLayout);

	connect(newButton, &QPushButton::clicked, this,
		[this]() { showPage(PAGE_CREATE); });
	connect(loadButton, &QPushButton::clicked, this,
		[this]() { showPage(PAGE_LIST); });
	connect(coopButton, &QPushButton::clicked, this,
		[this]() { showPage(PAGE_JOIN); });
	connect(backButton, &QPushButton::clicked, this,
		&GamesWindow::backRequested);
}

void GamesWindow::showPage(int index)
{
	createErrorLabel->clear();
	joinErrorLabel->clear();
	pages->setCurrentIndex(index);
}

QLabel *GamesWindow::createFormLabel(const QString &text)
{
	QLabel *label = new QLabel(text);
	label->setAlignment(Qt::AlignCenter);
	label->setStyleSheet(
		"color: #65401F; font-size: 16px; font-weight: bold; background: transparent;");
	return label;
}

QLabel *GamesWindow::createErrorText()
{
	QLabel *label = new QLabel;
	label->setAlignment(Qt::AlignCenter);
	label->setFixedHeight(20);
	label->setStyleSheet(
		"color: #802c22; font-size: 12px; font-weight: bold; background: transparent;");
	return label;
}

QWidget *GamesWindow::createListPage()
{
	gamesList = new QListWidget();
	gamesList->setObjectName("gamesList");
	// clang-format off
	gamesList->setStyleSheet(R"(
		QListWidget#gamesList {
			background: transparent;
			border: none;
			outline: none;
		}
		QListWidget#gamesList::item,
		QListWidget#gamesList::item:selected {
			background: transparent;
			border: none;
		}
	)");
	// clang-format on
	gamesList->setFixedWidth(560);

	resumeButton = Style::createSpriteButton(IMG::BUTTON_WITHOUT_TEXT,
						 buttonRect, buttonSize, false,
						 "RESUME");
	resumeButton->setEnabled(false);

	QWidget *page = new QWidget;
	QVBoxLayout *layout = new QVBoxLayout(page);
	layout->setContentsMargins(0, 0, 0, 0);
	layout->addStretch(1);
	layout->addWidget(gamesList, 0, Qt::AlignHCenter);
	layout->addWidget(resumeButton, 0, Qt::AlignHCenter);
	layout->addStretch(1);

	auto resume = [this]() {
		QListWidgetItem *item = gamesList->currentItem();
		if (item) {
			emit resumeGameRequested(
				item->data(Qt::UserRole).toInt());
		}
	};
	connect(resumeButton, &QPushButton::clicked, this, resume);
	connect(gamesList, &QListWidget::itemDoubleClicked, this, resume);
	connect(gamesList, &QListWidget::itemSelectionChanged, this, [this]() {
		resumeButton->setEnabled(gamesList->currentRow() >= 0);
	});
	return page;
}

QWidget *GamesWindow::createCreatePage()
{
	matchNameInput = new QLineEdit();
	matchNameInput->setPlaceholderText("Insert a name...");
	matchNameInput->setStyleSheet(Style::nameInputStyle(false));

	worldSelector = new QSpinBox();
	worldSelector->setRange(1, worlds.size());
	worldSelector->setPrefix("World ");
	QWidget *worldRow = Style::createArrowSelector(worldSelector);
	worldInfoLabel = new QLabel();
	worldInfoLabel->setAlignment(Qt::AlignCenter);
	worldInfoLabel->setStyleSheet(
		"color: #65401F; font-size: 13px; background: transparent;");

	createErrorLabel = createErrorText();

	QPushButton *confirm =
		Style::createSpriteButton(IMG::BUTTON_WITHOUT_TEXT, buttonRect,
					  buttonSize, false, "CREATE");

	QWidget *form = new QWidget();
	form->setMaximumWidth(FORM_WIDTH);
	QVBoxLayout *l = new QVBoxLayout(form);
	l->setContentsMargins(0, 0, 0, 0);
	l->setSpacing(8);
	l->addWidget(createFormLabel("World's name:"), 0, Qt::AlignHCenter);
	l->addWidget(matchNameInput, 0, Qt::AlignHCenter);
	l->addWidget(createFormLabel("World:"), 0, Qt::AlignHCenter);
	l->addWidget(worldRow, 0, Qt::AlignHCenter);
	l->addWidget(worldInfoLabel, 0, Qt::AlignHCenter);
	l->addWidget(createErrorLabel, 0, Qt::AlignHCenter);
	l->addWidget(confirm, 0, Qt::AlignHCenter);

	QWidget *page = new QWidget;
	QVBoxLayout *pageLayout = new QVBoxLayout(page);
	pageLayout->addStretch();
	pageLayout->addWidget(form, 0, Qt::AlignHCenter);
	pageLayout->addStretch();

	auto create = [this]() {
		const QString name = matchNameInput->text().trimmed();
		if (name.isEmpty()) {
			createErrorLabel->setText("Insert a world's name.");
			return;
		}
		if (worlds.empty()) {
			createErrorLabel->setText(
				"There are no worlds available.");
			return;
		}
		const WorldSummary &world = worlds[worldSelector->value() - 1];
		emit createGameRequested(name,
					 QString::fromStdString(world.name));
	};
	connect(confirm, &QPushButton::clicked, this, create);
	connect(matchNameInput, &QLineEdit::returnPressed, this, create);
	connect(matchNameInput, &QLineEdit::textChanged, this,
		[this]() { createErrorLabel->clear(); });
	connect(worldSelector, qOverload<int>(&QSpinBox::valueChanged), this,
		[this]() { updateWorldInfo(); });
	return page;
}

QWidget *GamesWindow::createJoinPage()
{
	codeInput = new QLineEdit;
	codeInput->setPlaceholderText("Invitation code...");
	codeInput->setStyleSheet(Style::nameInputStyle(false));
	joinErrorLabel = createErrorText();

	QPushButton *confirm =
		Style::createSpriteButton(IMG::BUTTON_WITHOUT_TEXT, buttonRect,
					  buttonSize, false, "JOIN");

	QWidget *form = new QWidget;
	form->setMaximumWidth(FORM_WIDTH);
	QVBoxLayout *l = new QVBoxLayout(form);
	l->setContentsMargins(0, 0, 0, 0);
	l->setSpacing(8);
	l->addWidget(createFormLabel("Invitation code:"));
	l->addWidget(codeInput, 0, Qt::AlignHCenter);
	l->addWidget(joinErrorLabel);
	l->addWidget(confirm, 0, Qt::AlignHCenter);

	QWidget *page = new QWidget;
	QVBoxLayout *pageLayout = new QVBoxLayout(page);
	pageLayout->addStretch();
	pageLayout->addWidget(form, 0, Qt::AlignHCenter);
	pageLayout->addStretch();

	auto join = [this]() {
		const QString code = codeInput->text().trimmed();
		if (code.isEmpty()) {
			joinErrorLabel->setText("Insert an invitation's code.");
			return;
		}
		emit joinGameRequested(code);
	};
	connect(confirm, &QPushButton::clicked, this, join);
	connect(codeInput, &QLineEdit::returnPressed, this, join);
	connect(codeInput, &QLineEdit::textChanged, this,
		[this]() { joinErrorLabel->clear(); });
	return page;
}

QListWidgetItem *GamesWindow::completeGame(const MatchSummary &match,
					   const QString &mode, int i)
{
	const QPixmap original(IMG::LIST_ITEM);
	const QPixmap list_item = original.copy(QRect(0, 0, 519, 83));
	QListWidgetItem *item = new QListWidgetItem();
	item->setData(Qt::UserRole, static_cast<int>(i));
	const QSize cardSize(520, 100);
	item->setSizeHint(cardSize + QSize(0, 8));

	QFrame *card = new QFrame();
	card->setObjectName("matchCard");
	card->setFixedSize(cardSize);
	card->setAttribute(Qt::WA_TransparentForMouseEvents, true);
	// clang-format off
	card->setStyleSheet(R"(
		QLabel { background: transparent; border: none; }
		QLabel#matchName { color: #65401F; font-size: 16px; font-weight: bold; }
		QLabel#matchDetails { color: #8B5A2B; font-size: 13px; }
	)");
		// clang-format on

		QLabel *backgroundLabel = new QLabel(card);
	backgroundLabel->setPixmap(list_item);
	backgroundLabel->setGeometry(card->rect());

	QLabel *portrait = new QLabel();
	portrait->setFixedSize(52, 52);
	portrait->setAlignment(Qt::AlignCenter);
	options.setCustomization(match.character.appearance);
	QPixmap character = renderer.render(options.getCharacterAppearance());
	QPixmap scaledCharacter = character.scaled(
		portrait->size(), Qt::KeepAspectRatio, Qt::FastTransformation);
	portrait->setPixmap(scaledCharacter);
	Style::stylizePortrait(portrait);

	QLabel *matchName = new QLabel(QString::fromStdString(match.name));
	matchName->setObjectName("matchName");
	QLabel *details = new QLabel(
		QString::fromStdString(match.character.name) + " · " + mode);
	details->setObjectName("matchDetails");

	QVBoxLayout *infoLayout = new QVBoxLayout();
	infoLayout->setSpacing(2);
	infoLayout->addStretch();
	infoLayout->addWidget(matchName);
	infoLayout->addWidget(details);
	infoLayout->addStretch();

	QHBoxLayout *cardLayout = new QHBoxLayout(card);
	cardLayout->setContentsMargins(28, 16, 28, 16);
	cardLayout->setSpacing(14);
	cardLayout->addWidget(portrait);
	cardLayout->addLayout(infoLayout, 1);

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

void GamesWindow::setWorlds(const std::vector<WorldSummary> &newWorlds)
{
	worlds = newWorlds;
	worldSelector->setRange(1, qMax(1, static_cast<int>(worlds.size())));
	worldSelector->setValue(1);
	updateWorldInfo();
}

void GamesWindow::updateWorldInfo()
{
	const int index = worldSelector->value() - 1;
	if (index < 0 || index >= static_cast<int>(worlds.size())) {
		worldInfoLabel->clear();
		return;
	}
	const WorldSummary &world = worlds[index];
	worldInfoLabel->setText("Up to " + QString::number(world.max_players) +
				" players");
}
