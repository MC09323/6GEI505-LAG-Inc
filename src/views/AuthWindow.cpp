
#include "AuthWindow.h"

#include <QCheckBox>
#include <QComboBox>
#include <QCryptographicHash>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QRandomGenerator>
#include <QRegularExpression>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QVBoxLayout>

namespace {

QString hacherMotDePasse(const QString &motDePasse,
                         const QByteArray &sel)
{
    QByteArray valeur = sel + motDePasse.toUtf8();

    for (int i = 0; i < 120000; ++i) {
        valeur = QCryptographicHash::hash(
            valeur, QCryptographicHash::Sha256);
    }

    return QStringLiteral("sha256-120000$")
           + QString::fromLatin1(sel.toHex())
           + QStringLiteral("$")
           + QString::fromLatin1(valeur.toHex());
}

QString nouveauHash(const QString &motDePasse)
{
    QByteArray sel(16, '\0');

    for (int i = 0; i < sel.size(); ++i) {
        sel[i] = char(
            QRandomGenerator::system()->generate() & 0xff);
    }

    return hacherMotDePasse(motDePasse, sel);
}

bool verifierMotDePasse(const QString &motDePasse,
                        const QString &stocke)
{
    const QStringList parties = stocke.split('$');

    if (parties.size() != 3 ||
        parties[0] != QStringLiteral("sha256-120000")) {
        return false;
    }

    const QByteArray sel =
        QByteArray::fromHex(parties[1].toLatin1());

    if (sel.size() != 16) {
        return false;
    }

    const QByteArray attendu =
        hacherMotDePasse(motDePasse, sel).toUtf8();

    const QByteArray obtenu = stocke.toUtf8();

    if (attendu.size() != obtenu.size()) {
        return false;
    }

    unsigned char difference = 0;

    for (int i = 0; i < attendu.size(); ++i) {
        difference |= static_cast<unsigned char>(
            attendu[i] ^ obtenu[i]);
    }

    return difference == 0;
}

bool baseDisponible(QWidget *parent)
{
    if (!QSqlDatabase::contains()) {
        QMessageBox::critical(
            parent, "MySQL",
            "Aucune connexion MySQL n'est configurée dans main.cpp.");
        return false;
    }

    QSqlDatabase db = QSqlDatabase::database();

    if (!db.isOpen() && !db.open()) {
        QMessageBox::critical(
            parent, "MySQL",
            "Connexion impossible : " + db.lastError().text());
        return false;
    }

    return true;
}

}

AuthWindow::AuthWindow(QWidget *parent)
    : QWidget(parent)
{
    setWindowTitle("LAG Inc. - Gestion de projets et du temps");
    resize(1200, 720);
    setMinimumSize(1000, 650);
    setObjectName("authRoot");

    // Création des champs
    auto creerChamp = [](const QString &placeholder,
                         bool motDePasse = false) {
        auto *champ = new QLineEdit;
        champ->setPlaceholderText(placeholder);

        if (motDePasse) {
            champ->setEchoMode(QLineEdit::Password);
        }

        return champ;
    };

    auto ajouterChamp = [](QVBoxLayout *layout,
                           const QString &titre,
                           QWidget *champ) {
        auto *label = new QLabel(titre);
        label->setObjectName("fieldLabel");

        layout->addWidget(label);
        layout->addWidget(champ);
    };

    // Disposition principale
    auto *principal = new QVBoxLayout(this);
    principal->setContentsMargins(25, 20, 25, 25);
    principal->setSpacing(22);

    // Barre supérieure
    auto *entete = new QFrame;
    entete->setObjectName("topBar");
    entete->setMinimumHeight(65);

    auto *layoutEntete = new QHBoxLayout(entete);
    layoutEntete->setContentsMargins(25, 10, 25, 10);

    auto *logo = new QLabel("LAG Inc.");
    logo->setObjectName("brand");

    auto *description =
        new QLabel("Gestion de projets et du temps");
    description->setObjectName("headerDescription");

    layoutEntete->addWidget(logo);
    layoutEntete->addSpacing(40);
    layoutEntete->addWidget(description);
    layoutEntete->addStretch();

    principal->addWidget(entete);

    // Deux panneaux
    auto *panneaux = new QHBoxLayout;
    panneaux->setSpacing(25);

    // PANNEAU GAUCHE : INSCRIPTION
    auto *carteInscription = new QFrame;
    carteInscription->setObjectName("authCard");

    auto *layoutInscription =
        new QVBoxLayout(carteInscription);

    layoutInscription->setContentsMargins(35, 28, 35, 28);
    layoutInscription->setSpacing(9);

    auto *titreInscription =
        new QLabel("Créer un compte");

    titreInscription->setObjectName("sectionTitle");
    titreInscription->setAlignment(Qt::AlignCenter);

    auto *sousTitreInscription = new QLabel(
        "Créez votre compte pour accéder à l'application.");

    sousTitreInscription->setAlignment(Qt::AlignCenter);
    sousTitreInscription->setObjectName("subtitle");

    layoutInscription->addWidget(titreInscription);
    layoutInscription->addWidget(sousTitreInscription);
    layoutInscription->addSpacing(10);

    auto *prenom = creerChamp("Entrez votre prénom");
    auto *nom = creerChamp("Entrez votre nom");
    auto *courriel = creerChamp("exemple@laginc.com");

    auto *role = new QComboBox;
    role->addItem("Employé");
    role->addItem("Gestionnaire");

    auto *motDePasse =
        creerChamp("Entrez un mot de passe", true);

    auto *confirmation =
        creerChamp("Confirmez votre mot de passe", true);

    ajouterChamp(layoutInscription, "Prénom *", prenom);
    ajouterChamp(layoutInscription, "Nom *", nom);
    ajouterChamp(layoutInscription, "Courriel *", courriel);
    ajouterChamp(layoutInscription, "Rôle *", role);
    ajouterChamp(layoutInscription, "Mot de passe *", motDePasse);
    ajouterChamp(layoutInscription,
                 "Confirmer le mot de passe *", confirmation);

    auto *boutonInscription =
        new QPushButton("Créer le compte");

    boutonInscription->setObjectName("primaryButton");

    layoutInscription->addSpacing(10);
    layoutInscription->addWidget(boutonInscription);

    // PANNEAU DROIT : CONNEXION
    auto *carteConnexion = new QFrame;
    carteConnexion->setObjectName("authCard");

    auto *layoutConnexion =
        new QVBoxLayout(carteConnexion);

    layoutConnexion->setContentsMargins(45, 35, 45, 35);
    layoutConnexion->setSpacing(13);
    layoutConnexion->addStretch();

    auto *titreConnexion = new QLabel("Se connecter");
    titreConnexion->setObjectName("sectionTitle");
    titreConnexion->setAlignment(Qt::AlignCenter);

    auto *sousTitreConnexion = new QLabel(
        "Accédez à votre espace de gestion de projets et du temps.");

    sousTitreConnexion->setObjectName("subtitle");
    sousTitreConnexion->setAlignment(Qt::AlignCenter);
    sousTitreConnexion->setWordWrap(true);

    layoutConnexion->addWidget(titreConnexion);
    layoutConnexion->addWidget(sousTitreConnexion);
    layoutConnexion->addSpacing(20);

    auto *courrielConnexion =
        creerChamp("Entrez votre courriel");

    auto *motDePasseConnexion =
        creerChamp("Entrez votre mot de passe", true);

    ajouterChamp(layoutConnexion,
                 "Courriel *", courrielConnexion);

    ajouterChamp(layoutConnexion,
                 "Mot de passe *", motDePasseConnexion);

    auto *options = new QHBoxLayout;

    auto *souvenir =
        new QCheckBox("Se souvenir de moi");

    auto *motDePasseOublie =
        new QPushButton("Mot de passe oublié ?");

    motDePasseOublie->setObjectName("textButton");

    options->addWidget(souvenir);
    options->addStretch();
    options->addWidget(motDePasseOublie);

    layoutConnexion->addLayout(options);
    layoutConnexion->addSpacing(10);

    auto *boutonConnexion =
        new QPushButton("Se connecter");

    boutonConnexion->setObjectName("primaryButton");
    layoutConnexion->addWidget(boutonConnexion);

    auto *ou = new QLabel("ou");
    ou->setAlignment(Qt::AlignCenter);
    layoutConnexion->addWidget(ou);

    auto *boutonCreerCompte =
        new QPushButton("Créer un compte");

    boutonCreerCompte->setObjectName("secondaryButton");

    layoutConnexion->addWidget(boutonCreerCompte);
    layoutConnexion->addStretch();

    panneaux->addWidget(carteInscription, 1);
    panneaux->addWidget(carteConnexion, 1);

    principal->addLayout(panneaux);

    // APPARENCE
    setStyleSheet(R"(
        QWidget#authRoot {
            background-color: #F3F6FB;
            font-family: Arial;
            font-size: 13px;
            color: #253247;
        }

        QFrame#topBar {
            background-color: #12366E;
            border-radius: 5px;
        }

        QLabel#brand {
            color: white;
            font-size: 21px;
            font-weight: bold;
        }

        QLabel#headerDescription {
            color: white;
            font-size: 16px;
        }

        QFrame#authCard {
            background-color: white;
            border: 1px solid #DCE4F0;
            border-radius: 25px;
        }

        QLabel#sectionTitle {
            font-size: 25px;
            font-weight: bold;
            color: #303846;
        }

        QLabel#subtitle {
            color: #657286;
            font-size: 12px;
        }

        QLabel#fieldLabel {
            color: #354154;
            font-weight: bold;
        }

        QLineEdit, QComboBox {
            background-color: white;
            border: 1px solid #C6D2E2;
            border-radius: 6px;
            padding: 8px;
            min-height: 22px;
            color: #253247;
        }

        QLineEdit:focus, QComboBox:focus {
            border: 2px solid #2867B2;
        }

        QPushButton#primaryButton {
            background-color: #153E7E;
            color: white;
            font-weight: bold;
            border: none;
            border-radius: 6px;
            min-height: 43px;
        }

        QPushButton#primaryButton:hover {
            background-color: #245AA2;
        }

        QPushButton#secondaryButton {
            background-color: white;
            color: #153E7E;
            border: 1px solid #153E7E;
            border-radius: 6px;
            min-height: 40px;
        }

        QPushButton#textButton {
            background: transparent;
            color: #153E7E;
            border: none;
        }

        QCheckBox {
            color: #566174;
        }
    )");

    // INSCRIPTION MYSQL
    connect(boutonInscription, &QPushButton::clicked,
            this, [=]() {

        const QString p = prenom->text().trimmed();
        const QString n = nom->text().trimmed();
        const QString email =
            courriel->text().trimmed().toLower();

        const QString mdp = motDePasse->text();

        if (p.isEmpty() || n.isEmpty() ||
            email.isEmpty() || mdp.isEmpty() ||
            confirmation->text().isEmpty()) {

            QMessageBox::warning(
                this, "Inscription",
                "Veuillez remplir tous les champs.");
            return;
        }

        const QRegularExpression formatEmail(
            QStringLiteral(R"(^[^\s@]+@[^\s@]+\.[^\s@]+$)"));

        if (!formatEmail.match(email).hasMatch()) {
            QMessageBox::warning(
                this, "Inscription",
                "Adresse courriel invalide.");
            return;
        }

        if (mdp.size() < 8) {
            QMessageBox::warning(
                this, "Inscription",
                "Utilisez au moins 8 caractères pour le mot de passe.");
            return;
        }

        if (mdp != confirmation->text()) {
            QMessageBox::warning(
                this, "Inscription",
                "Les mots de passe ne correspondent pas.");
            return;
        }

        if (!baseDisponible(this)) {
            return;
        }

        QSqlQuery requete;

        requete.prepare(
            "INSERT INTO utilisateurs "
            "(prenom, nom, courriel, mot_de_passe_hash, role) "
            "VALUES (:prenom, :nom, :courriel, :hash, :role)");

        requete.bindValue(":prenom", p);
        requete.bindValue(":nom", n);
        requete.bindValue(":courriel", email);
        requete.bindValue(":hash", nouveauHash(mdp));

        requete.bindValue(
            ":role",
            role->currentIndex() == 1
                ? "gestionnaire" : "employe");

        if (!requete.exec()) {
            QMessageBox::warning(
                this, "Inscription",
                "Impossible de créer le compte.\n"
                + requete.lastError().text());
            return;
        }

        QMessageBox::information(
            this, "Inscription",
            "Compte créé avec succès !");

        courrielConnexion->setText(email);

        prenom->clear();
        nom->clear();
        courriel->clear();
        motDePasse->clear();
        confirmation->clear();

        motDePasseConnexion->setFocus();
    });

    // CONNEXION MYSQL
    connect(boutonConnexion, &QPushButton::clicked,
            this, [=]() {

        const QString email =
            courrielConnexion->text().trimmed().toLower();

        const QString mdp = motDePasseConnexion->text();

        if (email.isEmpty() || mdp.isEmpty()) {
            QMessageBox::warning(
                this, "Connexion",
                "Entrez votre courriel et votre mot de passe.");
            return;
        }

        if (!baseDisponible(this)) {
            return;
        }

        QSqlQuery requete;

        requete.prepare(
            "SELECT prenom, mot_de_passe_hash, actif "
            "FROM utilisateurs "
            "WHERE courriel = :courriel LIMIT 1");

        requete.bindValue(":courriel", email);

        if (!requete.exec()) {
            QMessageBox::critical(
                this, "Connexion",
                "Erreur MySQL : "
                + requete.lastError().text());
            return;
        }

        if (!requete.next() ||
            !requete.value(2).toBool() ||
            !verifierMotDePasse(
                mdp, requete.value(1).toString())) {

            QMessageBox::warning(
                this, "Connexion",
                "Identifiants invalides ou compte inactif.");
            return;
        }

        QMessageBox::information(
            this, "Connexion",
            "Bienvenue "
            + requete.value(0).toString() + " !");
    });

    // AUTRES BOUTONS
    connect(boutonCreerCompte, &QPushButton::clicked,
            this, [=]() {
        prenom->setFocus();
    });

    connect(motDePasseOublie, &QPushButton::clicked,
            this, [=]() {
        QMessageBox::information(
            this, "Mot de passe oublié",
            "Cette fonctionnalité sera ajoutée ultérieurement.");
    });
}
