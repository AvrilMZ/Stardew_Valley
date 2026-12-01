#include "client_launcher.h"

#include <exception>

#include <QMessageBox>
#include <QString>

#include "lobby/style.h"

const QString LOST_CONNECTION_TITLE = "Connection lost";
const QString LOST_CONNECTION_TEXT = "The connection to the server was closed.";

ClientLauncher::ClientLauncher(QApplication &app)
	: app(app)
	, client()
	, connect_window([this](const std::string &host,
				const std::string &port,
				const std::string &username) {
		return connect_and_login(host, port, username);
	})
	, lobby()
	, loading()
{
}

std::optional<ClientLauncher::LoginStatus>
ClientLauncher::connect_and_login(const std::string &host,
				  const std::string &port,
				  const std::string &username)
{
	try {
		client = std::make_unique<Client>(host.c_str(), port.c_str());
	} catch (const std::exception &) {
		return std::nullopt;
	}
	LoginStatus status = client->get_lobby_handler().login(username);
	if (status != LoginStatus::OK) {
		client.reset();
	}
	return status;
}

void ClientLauncher::show_and_wait(QWidget &window)
{
	window.show();
	app.exec();
}

void ClientLauncher::show_lost_connection()
{
	QMessageBox box(QMessageBox::Warning, LOST_CONNECTION_TITLE,
			LOST_CONNECTION_TEXT);
	Style::stylizeDialog(box);
	box.show();
	app.exec();
}

bool ClientLauncher::connect()
{
	show_and_wait(connect_window);
	return connect_window.isConnected();
}

bool ClientLauncher::enter_lobby()
{
	lobby.emplace(client->get_lobby_handler(),
		      connect_window.getUsername());
	show_and_wait(lobby.value());
	return lobby.value().entered_match();
}

void ClientLauncher::play()
{
	loading.emplace(lobby.value().size());
	loading.value().show();
	loading.value().close();
	client->run();
	if (client->lost_connection()) {
		show_lost_connection();
	}
}
