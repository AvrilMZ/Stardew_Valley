#ifndef __CONNECT_WINDOW_H__
#define __CONNECT_WINDOW_H__

#include <QLabel>
#include <QLineEdit>
#include <QString>
#include <QWidget>
#include <functional>
#include <optional>
#include <string>

#include "client/src/net/lobby_handler.h"

/*
* Primera pantalla: pide el servidor (host y puerto) y el nombre de usuario.
* Al aceptar se conecta y hace el login; si algo falla muestra el error en la
* misma pantalla. Si sale bien, se cierra.
*/
class ConnectWindow : public QWidget {
	Q_OBJECT
    public:
	using LoginStatus = LobbyHandler::LoginStatus;
	/*
	* Se conecta al host y puerto y hace el login con el usuario. Vacío si
	* no se pudo conectar; si no, cómo resultó el login.
	*/
	using ConnectAttempt = std::function<std::optional<LoginStatus>(
		const std::string &host, const std::string &port,
		const std::string &username)>;

    private:
	ConnectAttempt connectTo;
	bool connected;
	QLineEdit *hostInput;
	QLineEdit *portInput;
	QLineEdit *usernameInput;
	QLabel *errorLabel;

	/*
	* Crea un campo del formulario ya estilizado
	*/
	QLineEdit *createInput(const QString &placeholder);

	/*
	* Crea el recuadro con los tres campos y el texto de error
	*/
	QWidget *createForm();

	/*
	* Se conecta al servidor y hace el login con lo ingresado
	*/
	void tryConnect();

    public:
	/*
	* Crea la pantalla con los tres campos vacíos: son obligatorios
	*/
	explicit ConnectWindow(ConnectAttempt connectTo);

	/*
	* Devuelve el nombre de usuario con el que se hizo el login
	*/
	QString getUsername() const;

	/*
	* Indica si se conectó o si se cerró la ventana sin hacerlo
	*/
	bool isConnected() const;
};

#endif // __CONNECT_WINDOW_H__
