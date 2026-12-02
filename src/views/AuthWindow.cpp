
#include "AuthWindow.h"
#include "DashboardWindow.h"
#include "../security/PasswordHash.h"

#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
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
#include <QStackedWidget>
#include <QStringList>
#include <QVBoxLayout>
#include <QVariant>

namespace {

using namespace LagAuth;

bool baseDisponible(QWidget *parent)
{
    if (!QSqlDatabase::contains()) {
        QMessageBox::critical(
            parent, "MySQL",
            "Aucune connexion MySQL n'est configurée.");
        return false;
    }

    QSqlDatabase db = QSqlDatabase::database();

    if (!db.isOpen() && !db.open()) {
        QMessageBox::critical(
            parent, "MySQL",
            "Connexion impossible :\n"
            + db.lastError().text());
        return false;
    }

    return true;
}

QLineEdit *creerChamp(const QString &placeholder,
                      bool motDePasse = false)
{
    auto *champ = new QLineEdit;
    champ->setPlaceholderText(placeholder);
    champ->setMinimumHeight(38);

    if (motDePasse) {
        champ->setEchoMode(QLineEdit::Password);
    }

    return champ;
}

void ajouterChamp(QVBoxLayout *layout,
                  const QString &titre,
                  QWidget *champ)
{
    auto *label = new QLabel(titre);
    label->setObjectName("fieldLabel");

    layout->addWidget(label);
    layout->addWidget(champ);
}

}

// ==========================================
// FENETRE D'AUTHENTIFICATION
// ==========================================

AuthWindow::AuthWindow(QWidget *parent)
    : QWidget(parent)
{
    setWindowTitle(
        "LAG Inc. - Gestion de projets et du temps");

    resize(1100, 700);
    setMinimumSize(850, 600);
    setObjectName("authRoot");

    auto *principal = new QVBoxLayout(this);
    principal->setContentsMargins(35, 25, 35, 25);
    principal->setSpacing(15);

    // ======================================
    // EN-TETE
    // ======================================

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
    layoutEntete->addSpacing(30);
    layoutEntete->addWidget(description);
    layoutEntete->addStretch();

    principal->addWidget(entete);

    // ======================================
    // PAGE DE CONNEXION
    // ======================================

    auto *pages = new QStackedWidget;
    principal->addWidget(pages, 1);

    auto *pageConnexion = new QWidget;
    auto *layoutPageConnexion =
        new QHBoxLayout(pageConnexion);

    layoutPageConnexion->setContentsMargins(
        30, 25, 30, 25);
    layoutPageConnexion->setSpacing(45);

    auto *presentation = new QVBoxLayout;

    auto *grandLogo = new QLabel("LAG Inc.");
    grandLogo->setObjectName("heroTitle");

    auto *textePresentation = new QLabel(
        "Une solution simple pour organiser "
        "vos projets, suivre vos tâches et "
        "gérer votre temps de travail.");

    textePresentation->setObjectName("heroText");
    textePresentation->setWordWrap(true);

    presentation->addStretch();
    presentation->addWidget(grandLogo);
    presentation->addSpacing(15);
    presentation->addWidget(textePresentation);
    presentation->addStretch();

    auto *carteConnexion = new QFrame;
    carteConnexion->setObjectName("authCard");
    carteConnexion->setFixedWidth(390);

    auto *layoutConnexion =
        new QVBoxLayout(carteConnexion);

    layoutConnexion->setContentsMargins(
        35, 35, 35, 35);
    layoutConnexion->setSpacing(12);

    auto *titreConnexion =
        new QLabel("Se connecter");

    titreConnexion->setObjectName("sectionTitle");
    titreConnexion->setAlignment(Qt::AlignCenter);

    auto *sousTitreConnexion = new QLabel(
        "Accédez à votre espace LAG Inc.");

    sousTitreConnexion->setObjectName("subtitle");
    sousTitreConnexion->setAlignment(Qt::AlignCenter);

    auto *courrielConnexion =
        creerChamp("Entrez votre courriel");

    auto *motDePasseConnexion =
        creerChamp("Entrez votre mot de passe", true);

    auto *boutonConnexion =
        new QPushButton("Se connecter");

    boutonConnexion->setObjectName("primaryButton");

    auto *boutonCreerCompte =
        new QPushButton("Créer un compte");

    boutonCreerCompte->setObjectName("secondaryButton");

    layoutConnexion->addStretch();
    layoutConnexion->addWidget(titreConnexion);
    layoutConnexion->addWidget(sousTitreConnexion);
    layoutConnexion->addSpacing(20);

    ajouterChamp(
        layoutConnexion, "Courriel", courrielConnexion);

    ajouterChamp(
        layoutConnexion, "Mot de passe",
        motDePasseConnexion);

    layoutConnexion->addSpacing(15);
    layoutConnexion->addWidget(boutonConnexion);

    auto *boutonOublie = new QPushButton("Mot de passe oublié ?");
    boutonOublie->setObjectName("secondaryButton");
    layoutConnexion->addWidget(boutonOublie);
    connect(boutonOublie, &QPushButton::clicked, this, [this]() {
        QMessageBox::information(this, "Mot de passe oublié",
            "Contactez votre administrateur avec votre courriel. "
            "Il pourra vous attribuer un mot de passe temporaire. "
            "Ne communiquez jamais votre mot de passe personnel.");
    });
    layoutConnexion->addSpacing(12);

    auto *separateur = new QLabel(
        "Vous n'avez pas encore de compte ?");

    separateur->setAlignment(Qt::AlignCenter);
    separateur->setObjectName("subtitle");

    layoutConnexion->addWidget(separateur);
    layoutConnexion->addWidget(boutonCreerCompte);
    layoutConnexion->addStretch();

    layoutPageConnexion->addLayout(presentation, 1);
    layoutPageConnexion->addWidget(carteConnexion);

    pages->addWidget(pageConnexion);

    // ======================================
    // PAGE D'INSCRIPTION
    // ======================================

    auto *pageInscription = new QWidget;

    auto *layoutPageInscription =
        new QVBoxLayout(pageInscription);

    layoutPageInscription->setContentsMargins(
        20, 15, 20, 15);

    auto *carteInscription = new QFrame;
    carteInscription->setObjectName("authCard");
    carteInscription->setMaximumWidth(520);

    auto *layoutInscription =
        new QVBoxLayout(carteInscription);

    layoutInscription->setContentsMargins(
        40, 25, 40, 25);
    layoutInscription->setSpacing(7);

    auto *titreInscription =
        new QLabel("Créer un compte");

    titreInscription->setObjectName("sectionTitle");
    titreInscription->setAlignment(Qt::AlignCenter);

    auto *sousTitreInscription = new QLabel(
        "Remplissez les informations ci-dessous.");

    sousTitreInscription->setObjectName("subtitle");
    sousTitreInscription->setAlignment(Qt::AlignCenter);

    auto *prenom = creerChamp("Entrez votre prénom");
    auto *nom = creerChamp("Entrez votre nom");
    auto *courriel = creerChamp("exemple@laginc.com");

    // Les inscriptions publiques sont toujours des comptes employés.

    auto *motDePasse =
        creerChamp("Entrez un mot de passe", true);

    auto *confirmation =
        creerChamp("Confirmez votre mot de passe", true);

    auto *boutonInscription =
        new QPushButton("Créer le compte");

    boutonInscription->setObjectName("primaryButton");

    auto *boutonRetour =
        new QPushButton("Retour à la connexion");

    boutonRetour->setObjectName("secondaryButton");

    layoutInscription->addWidget(titreInscription);
    layoutInscription->addWidget(sousTitreInscription);
    layoutInscription->addSpacing(12);

    ajouterChamp(layoutInscription, "Prénom", prenom);
    ajouterChamp(layoutInscription, "Nom", nom);
    ajouterChamp(layoutInscription, "Courriel", courriel);
    layoutInscription->addWidget(new QLabel("Rôle : Employé"));

    ajouterChamp(
        layoutInscription, "Mot de passe", motDePasse);

    ajouterChamp(
        layoutInscription,
        "Confirmer le mot de passe", confirmation);

    layoutInscription->addSpacing(10);
    layoutInscription->addWidget(boutonInscription);
    layoutInscription->addWidget(boutonRetour);

    layoutPageInscription->addStretch();
    layoutPageInscription->addWidget(
        carteInscription, 0, Qt::AlignHCenter);
    layoutPageInscription->addStretch();

    pages->addWidget(pageInscription);
    pages->setCurrentWidget(pageConnexion);

    // ======================================
    // APPARENCE
    // ======================================

    setStyleSheet(R"(
        QWidget#authRoot {
            background-color: #F3F6FB;
            font-family: Arial;
            font-size: 13px;
            color: #253247;
        }

        QFrame#topBar {
            background-color: #12366E;
            border-radius: 8px;
        }

        QLabel#brand {
            color: white;
            font-size: 22px;
            font-weight: bold;
        }

        QLabel#headerDescription {
            color: white;
            font-size: 15px;
        }

        QLabel#heroTitle {
            color: #153E7E;
            font-size: 44px;
            font-weight: bold;
        }

        QLabel#heroText {
            color: #52647B;
            font-size: 19px;
        }

        QFrame#authCard {
            background-color: white;
            border: 1px solid #DCE4F0;
            border-radius: 14px;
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

        QPushButton#secondaryButton:hover {
            background-color: #EAF1FB;
        }
    )");

    // ======================================
    // NAVIGATION
    // ======================================

    connect(
        boutonCreerCompte, &QPushButton::clicked,
        this, [=]() {
            pages->setCurrentWidget(pageInscription);
            prenom->setFocus();
        });

    connect(
        boutonRetour, &QPushButton::clicked,
        this, [=]() {
            pages->setCurrentWidget(pageConnexion);
            courrielConnexion->setFocus();
        });

    // ======================================
    // INSCRIPTION MYSQL
    // ======================================

    connect(
        boutonInscription, &QPushButton::clicked,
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
                QStringLiteral(
                    R"(^[^\s@]+@[^\s@]+\.[^\s@]+$)"));

            if (!formatEmail.match(email).hasMatch()) {
                QMessageBox::warning(
                    this, "Inscription",
                    "Adresse courriel invalide.");
                return;
            }

            if (mdp.size() < 8) {
                QMessageBox::warning(
                    this, "Inscription",
                    "Le mot de passe doit contenir "
                    "au moins 8 caractères.");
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

            if (!requete.prepare(
                "INSERT INTO utilisateurs "
                "(prenom, nom, courriel, "
                "mot_de_passe_hash, role) "
                "VALUES (?, ?, ?, ?, ?)")) {

                QMessageBox::warning(
                    this, "Inscription",
                    "Préparation SQL impossible :\n"
                    + requete.lastError().text());
                return;
            }

            requete.addBindValue(p);
            requete.addBindValue(n);
            requete.addBindValue(email);
            requete.addBindValue(nouveauHash(mdp));

            requete.addBindValue(QStringLiteral("employe"));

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

            pages->setCurrentWidget(pageConnexion);
            motDePasseConnexion->setFocus();
        });

    // ======================================
    // CONNEXION MYSQL ET TABLEAU DE BORD
    // ======================================

    connect(
        boutonConnexion, &QPushButton::clicked,
        this, [=]() {

            const QString email =
                courrielConnexion->text()
                    .trimmed().toLower();

            const QString mdp =
                motDePasseConnexion->text();

            if (email.isEmpty() || mdp.isEmpty()) {
                QMessageBox::warning(
                    this, "Connexion",
                    "Entrez votre courriel et "
                    "votre mot de passe.");
                return;
            }

            if (!baseDisponible(this)) {
                return;
            }

            QSqlQuery requete;

            // Recuperer aussi l'identifiant MySQL.
            if (!requete.prepare(
                "SELECT prenom, mot_de_passe_hash, "
                "actif, role, id, doit_changer_mdp "
                "FROM utilisateurs "
                "WHERE courriel = ? LIMIT 1")) {

                QMessageBox::critical(
                    this, "Connexion",
                    "Préparation SQL impossible : "
                    + requete.lastError().text());
                return;
            }

            requete.addBindValue(email);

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
                    mdp,
                    requete.value(1).toString())) {

                QMessageBox::warning(
                    this, "Connexion",
                    "Identifiants invalides "
                    "ou compte inactif.");
                return;
            }

            const QString prenomUtilisateur =
                requete.value(0).toString();

            const QString roleUtilisateur =
                requete.value(3).toString()
                    .trimmed().toLower();

            // Identifiant unique de l'utilisateur.
            const qlonglong idUtilisateur =
                requete.value(4).toLongLong();

            const bool changementObligatoire = requete.value(5).toBool();
            const QString ancienHash = requete.value(1).toString();
            requete.finish();

            if (roleUtilisateur != "gestionnaire" &&
                roleUtilisateur != "employe" &&
                roleUtilisateur != "administrateur") {

                QMessageBox::critical(
                    this, "Connexion",
                    "Le rôle de ce compte est invalide "
                    "dans MySQL.");
                return;
            }

            // Un mot de passe temporaire ne donne pas accès au tableau de bord.
            if (changementObligatoire) {
                QDialog dialogue(this);
                dialogue.setWindowTitle("Changement obligatoire du mot de passe");
                dialogue.setMinimumWidth(430);
                auto *form = new QFormLayout(&dialogue);
                auto *info = new QLabel(
                    "Votre mot de passe est temporaire. Choisissez un mot de passe "
                    "personnel avant de continuer (8 caractères minimum).");
                info->setWordWrap(true);
                form->addRow(info);

                auto *nouveau = new QLineEdit;
                auto *confirmer = new QLineEdit;
                nouveau->setEchoMode(QLineEdit::Password);
                confirmer->setEchoMode(QLineEdit::Password);
                form->addRow("Nouveau mot de passe :", nouveau);
                form->addRow("Confirmer le mot de passe :", confirmer);
                auto *boutons = new QDialogButtonBox(
                    QDialogButtonBox::Save | QDialogButtonBox::Cancel);
                boutons->button(QDialogButtonBox::Save)->setText("Enregistrer");
                boutons->button(QDialogButtonBox::Cancel)->setText("Annuler");
                form->addRow(boutons);
                connect(boutons, &QDialogButtonBox::rejected,
                        &dialogue, &QDialog::reject);
                connect(boutons, &QDialogButtonBox::accepted,
                        &dialogue, [&]() {
                    const QString secret = nouveau->text();
                    if (secret.size() < 8 || secret != confirmer->text()) {
                        QMessageBox::warning(&dialogue, "Validation",
                            "Utilisez au moins 8 caractères et confirmez le mot de passe.");
                        return;
                    }
                    if (secret == mdp) {
                        QMessageBox::warning(&dialogue, "Validation",
                            "Choisissez un mot de passe différent du mot de passe temporaire.");
                        return;
                    }
                    QSqlQuery maj;
                    if (!maj.prepare(
                        "UPDATE utilisateurs SET mot_de_passe_hash=?, doit_changer_mdp=0 "
                        "WHERE id=? AND actif=1 AND doit_changer_mdp=1 "
                        "AND BINARY mot_de_passe_hash=BINARY ? AND role=?")) {
                        QMessageBox::warning(&dialogue, "MySQL", maj.lastError().text());
                        return;
                    }
                    maj.addBindValue(nouveauHash(secret));
                    maj.addBindValue(idUtilisateur);
                    maj.addBindValue(ancienHash);
                    maj.addBindValue(roleUtilisateur);
                    if (!maj.exec() || maj.numRowsAffected() != 1) {
                        QMessageBox::warning(&dialogue, "Sécurité",
                            "Changement impossible. Reconnectez-vous ou contactez l'administrateur.");
                        return;
                    }
                    dialogue.accept();
                });
                const int resultat = dialogue.exec();
                motDePasseConnexion->clear();
                if (resultat == QDialog::Accepted) {
                    QMessageBox::information(this, "Mot de passe modifié",
                        "Connectez-vous maintenant avec votre nouveau mot de passe personnel.");
                }
                motDePasseConnexion->setFocus();
                return;
            }

            const QString roleAffiche =
                roleUtilisateur == "gestionnaire"
                    ? "Gestionnaire" : (roleUtilisateur == "administrateur" ? "Administrateur" : "Employé");

            QMessageBox::information(
                this, "Connexion",
                "Bienvenue " + prenomUtilisateur +
                " ! (" + roleAffiche + ")");

            auto *tableauDeBord = new DashboardWindow(
                prenomUtilisateur, roleUtilisateur);

            // Memoriser l'identifiant de connexion.
            tableauDeBord->setProperty(
                "utilisateurId",
                QVariant::fromValue(idUtilisateur));

            tableauDeBord->setAttribute(
                Qt::WA_DeleteOnClose);

            tableauDeBord->show();

            motDePasseConnexion->clear();
            this->close();
        });
}
