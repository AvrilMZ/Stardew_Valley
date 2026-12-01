#include "connect_window.h"

#include <QFrame>
#include <QGridLayout>
#include <QPushButton>
#include <QVBoxLayout>
#include <optional>
#include <unordered_map>
#include <utility>

#include "style.h"

namespace
{
using LoginStatus = ConnectWindow::LoginStatus;

const int INPUT_WIDTH = 260;

const std::unordered_map<LoginStatus, const char *> LOGIN_ERRORS = {
	{ LoginStatus::INVALID_USERNAME, "El nombre de usuario no es válido." },
	{ LoginStatus::ALREADY_CONNECTED, "Ese usuario ya está conectado." },
};

QString login_error_text(const LoginStatus status)
{
	const auto it = LOGIN_ERRORS.find(status);
	if (it == LOGIN_ERRORS.end()) {
		return QString::fromUtf8("No se pudo iniciar sesión.");
	}
	return QString::fromUtf8(it->second);
}

QLabel *createFormLabel(const QString &text)
{
	QLabel *label = new QLabel(text);
	label->setStyleSheet(
		"color: #65401F; font-size: 16px; font-weight: bold; background: transparent;");
	return label;
}
} // namespace

ConnectWindow::ConnectWindow(ConnectAttempt connectTo)
	: connectTo(std::move(connectTo))
	, connected(false)
	, hostInput(createInput("Host..."))
	, portInput(createInput("Puerto..."))
	, usernameInput(createInput("Nombre de usuario..."))
	, errorLabel(new QLabel())
{
	setWindowTitle("Stardew Valley");

	QVBoxLayout *layout = new QVBoxLayout(this);
	layout->setContentsMargins(0, 0, 0, 0);
	layout->setSizeConstraint(QLayout::SetFixedSize);
	layout->addWidget(createForm());

	for (QLineEdit *input : { hostInput, portInput, usernameInput }) {
		connect(input, &QLineEdit::returnPressed, this,
			&ConnectWindow::tryConnect);
	}
	hostInput->setFocus();
}

QLineEdit *ConnectWindow::createInput(const QString &placeholder)
{
	QLineEdit *input = new QLineEdit();
	input->setPlaceholderText(placeholder);
	input->setFixedWidth(INPUT_WIDTH);
	input->setStyleSheet(Style::nameInputStyle(false));
	return input;
}

QWidget *ConnectWindow::createForm()
{
	QFrame *form = new QFrame(this);
	form->setObjectName("connectForm");
	// clang-format off
	form->setStyleSheet(R"(
		QFrame#connectForm {
			background-color: #EBDDBD;
			border: 3px solid #8B5A2B;
			border-radius: 8px;
		}
	)");
		// clang-format on
		errorLabel->setAlignment(Qt::AlignCenter);
	errorLabel->setStyleSheet(
		"color: #802c22; font-size: 12px; font-weight: bold; background: transparent;");

	const QRect buttonRect(1, 0, 133, 125);
	QPushButton *okButton =
		Style::createSpriteButton(IMG::BUTTON_WITHOUT_TEXT, buttonRect,
					  QSize(70, 65), false, "CONNECT");
	connect(okButton, &QPushButton::clicked, this,
		&ConnectWindow::tryConnect);

	QGridLayout *grid = new QGridLayout(form);
	grid->setContentsMargins(20, 16, 20, 12);
	grid->setHorizontalSpacing(12);
	grid->addWidget(createFormLabel("Host"), 0, 0);
	grid->addWidget(hostInput, 0, 1);
	grid->addWidget(createFormLabel("Puerto"), 1, 0);
	grid->addWidget(portInput, 1, 1);
	grid->addWidget(createFormLabel("Usuario"), 2, 0);
	grid->addWidget(usernameInput, 2, 1);
	grid->addWidget(errorLabel, 3, 0, 1, 2);
	grid->addWidget(okButton, 4, 0, 1, 2, Qt::AlignHCenter);
	return form;
}

void ConnectWindow::tryConnect()
{
	const QString host = hostInput->text().trimmed();
	const QString port = portInput->text().trimmed();
	const QString username = usernameInput->text().trimmed();
	if (host.isEmpty() || port.isEmpty() || username.isEmpty()) {
		errorLabel->setText("Completá todos los campos.");
		return;
	}
	const std::optional<LoginStatus> status = connectTo(
		host.toStdString(), port.toStdString(), username.toStdString());
	if (!status.has_value()) {
		errorLabel->setText("No se pudo conectar al servidor.");
		return;
	}
	if (status.value() != LoginStatus::OK) {
		errorLabel->setText(login_error_text(status.value()));
		return;
	}
	connected = true;
	close();
}

QString ConnectWindow::getUsername() const
{
	return usernameInput->text().trimmed();
}

bool ConnectWindow::isConnected() const
{
	return connected;
}
