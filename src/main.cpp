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

    // Informations de l'application

    app.setApplicationName("LAG Inc.");
    app.setApplicationVersion("1.0.0");
    app.setOrganizationName("LAG Inc.");

    // ==========================================
    // CONFIGURATION DE LA BASE DE DONNEES
    // ==========================================

    const QString user =
        qEnvironmentVariable("LAG_DB_USER");

    const QString pilote =
        qEnvironmentVariable(
            "LAG_DB_DRIVER", "QMYSQL")
            .trimmed().toUpper();

    if (pilote == "QMYSQL" && user.isEmpty()) {

        QMessageBox::critical(
            nullptr,
            "Connexion MySQL",
            "Configurez LAG_DB_USER et "
            "LAG_DB_PASSWORD avant le démarrage.");

        return 1;
    }

    // Vérification du pilote

    if (pilote != "QMYSQL" &&
        pilote != "QODBC") {

        QMessageBox::critical(
            nullptr,
            "Connexion MySQL",
            "LAG_DB_DRIVER doit être "
            "QMYSQL ou QODBC.");

        return 1;
    }

    QSqlDatabase db =
        QSqlDatabase::addDatabase(pilote);

    if (!db.isValid()) {

        QMessageBox::critical(
            nullptr,
            "Connexion MySQL",
            "Pilote Qt indisponible : " + pilote);

        return 1;
    }

    // ==========================================
    // CONNEXION AVEC QODBC
    // ==========================================

    if (pilote == "QODBC") {

        db.setDatabaseName(
            qEnvironmentVariable(
                "LAG_DB_DSN", "LAG_Inc"));
    }

    // ==========================================
    // CONNEXION DIRECTE AVEC QMYSQL
    // ==========================================

    else {

        db.setHostName(
            qEnvironmentVariable(
                "LAG_DB_HOST", "127.0.0.1"));

        bool portOk = false;

        const int port =
            qEnvironmentVariableIntValue(
                "LAG_DB_PORT", &portOk);

        if (qEnvironmentVariableIsSet("LAG_DB_PORT") &&
            (!portOk || port < 1 || port > 65535)) {

            QMessageBox::critical(
                nullptr,
                "Connexion MySQL",
                "Le port MySQL est invalide.");

            return 1;
        }

        db.setPort(portOk ? port : 3306);

        db.setDatabaseName(
            qEnvironmentVariable(
                "LAG_DB_NAME", "lag_inc"));
    }

    // Identifiants de connexion

    if (pilote == "QMYSQL" || !user.isEmpty()) {

        db.setUserName(user);

        db.setPassword(
            qEnvironmentVariable("LAG_DB_PASSWORD"));
    }

    // ==========================================
    // OUVERTURE DE LA CONNEXION
    // ==========================================

    if (!db.open()) {

        QMessageBox::critical(
            nullptr,
            "Erreur de connexion",
            "Impossible de se connecter à MySQL.\n\n"
            + db.lastError().text());

        return 1;
    }

    // Sélection de la base en mode QODBC

    if (pilote == "QODBC" &&
        qEnvironmentVariableIsSet("LAG_DB_NAME")) {

        const QString base =
            qEnvironmentVariable("LAG_DB_NAME");

        const QRegularExpression expression(
            QStringLiteral("^[A-Za-z0-9_]+$"));

        if (!expression.match(base).hasMatch()) {

            QMessageBox::critical(
                nullptr,
                "Connexion MySQL",
                "Nom de base de données invalide.");

            return 1;
        }

        QSqlQuery selection(db);

        if (!selection.exec("USE `" + base + "`")) {

            QMessageBox::critical(
                nullptr,
                "Connexion MySQL",
                "Base de données inaccessible : "
                + selection.lastError().text());

            return 1;
        }
    }

    // ==========================================
    // DEMARRAGE DE L'APPLICATION
    // ==========================================

    AuthWindow fenetre;

    fenetre.show();

    return app.exec();
}