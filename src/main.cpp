#include <QApplication>
#include <QSqlDatabase>
#include <QSqlError>
#include <QMessageBox>
#include <QtGlobal>
#include "views/AuthWindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    // Ne jamais enregistrer les identifiants MySQL dans le dépôt.
    const QString user = qEnvironmentVariable("LAG_DB_USER");
    if (user.isEmpty()) {
        QMessageBox::critical(nullptr, "MySQL",
            "Configurez LAG_DB_USER et LAG_DB_PASSWORD avant le démarrage. Voir README.md.");
        return 1;
    }
    QSqlDatabase db = QSqlDatabase::addDatabase("QMYSQL");
    if (!db.isValid()) {
        QMessageBox::critical(nullptr, "MySQL", "Pilote Qt QMYSQL indisponible.");
        return 1;
    }
    db.setHostName(qEnvironmentVariable("LAG_DB_HOST", "127.0.0.1"));
    bool portOk = false;
    const int port = qEnvironmentVariableIntValue("LAG_DB_PORT", &portOk);
    if (qEnvironmentVariableIsSet("LAG_DB_PORT") &&
        (!portOk || port < 1 || port > 65535)) {
        QMessageBox::critical(nullptr, "MySQL", "LAG_DB_PORT invalide.");
        return 1;
    }
    db.setPort(portOk ? port : 3306);
    db.setDatabaseName(qEnvironmentVariable("LAG_DB_NAME", "lag_inc"));
    db.setUserName(user);
    db.setPassword(qEnvironmentVariable("LAG_DB_PASSWORD"));
    if (!db.open()) {
        QMessageBox::critical(nullptr, "MySQL", "Connexion impossible : " + db.lastError().text());
        return 1;
    }
    AuthWindow fenetre;
    fenetre.show();
    return app.exec();
}
