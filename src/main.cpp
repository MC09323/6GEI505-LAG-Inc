#include <QApplication>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QRegularExpression>
#include <QMessageBox>
#include <QtGlobal>
#include "views/AuthWindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    // Ne jamais enregistrer les identifiants MySQL dans le dépôt.
    const QString user = qEnvironmentVariable("LAG_DB_USER");
    const QString pilote = qEnvironmentVariable("LAG_DB_DRIVER", "QMYSQL").trimmed().toUpper();
    if (pilote == "QMYSQL" && user.isEmpty()) {
        QMessageBox::critical(nullptr, "MySQL",
            "Configurez LAG_DB_USER et LAG_DB_PASSWORD avant le démarrage. Voir README.md.");
        return 1;
    }
    if (pilote != "QMYSQL" && pilote != "QODBC") {
        QMessageBox::critical(nullptr, "MySQL", "LAG_DB_DRIVER doit être QMYSQL ou QODBC.");
        return 1;
    }
    QSqlDatabase db = QSqlDatabase::addDatabase(pilote);
    if (!db.isValid()) {
        QMessageBox::critical(nullptr, "MySQL", "Pilote Qt indisponible : " + pilote);
        return 1;
    }
    if (pilote == "QODBC") {
        // DSN Windows 64 bits configuré avec MySQL Connector/ODBC.
        db.setDatabaseName(qEnvironmentVariable("LAG_DB_DSN", "LAG_Inc"));
    } else {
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
    }
    // En ODBC, laisser le DSN fournir ses paramètres si aucun utilisateur
    // n'est explicitement renseigné (comportement de l'application initiale).
    if (pilote == "QMYSQL" || !user.isEmpty()) {
        db.setUserName(user);
        db.setPassword(qEnvironmentVariable("LAG_DB_PASSWORD"));
    }
    if (!db.open()) {
        QMessageBox::critical(nullptr, "MySQL", "Connexion impossible : " + db.lastError().text());
        return 1;
    }
    // Permet de sélectionner une base de test distincte du DSN, sans modifier celui-ci.
    if (pilote == "QODBC" && qEnvironmentVariableIsSet("LAG_DB_NAME")) {
        const QString base = qEnvironmentVariable("LAG_DB_NAME");
        if (!QRegularExpression(QStringLiteral("^[A-Za-z0-9_]+$")).match(base).hasMatch()) {
            QMessageBox::critical(nullptr, "MySQL", "Nom de base invalide.");
            return 1;
        }
        QSqlQuery selection(db);
        if (!selection.exec("USE `" + base + "`")) {
            QMessageBox::critical(nullptr, "MySQL", "Base inaccessible : " + selection.lastError().text());
            return 1;
        }
    }
    AuthWindow fenetre;
    fenetre.show();
    return app.exec();
}
