#include "DashboardWindow.h"
#include "AuthWindow.h"
#include "ProjectTemplates.h"
#include "TimesheetPage.h"
#include "ApprovalPage.h"
#include "../security/PasswordHash.h"
#include <QCheckBox>
#include <QRegularExpression>

#include <QAbstractItemView>
#include <QBrush>
#include <QColor>
#include <QComboBox>
#include <QDate>
#include <QDateEdit>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QList>
#include <QListWidget>
#include <QGroupBox>
#include <QHash>
#include <QSet>
#include <QVariantList>
#include <QMessageBox>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QStackedWidget>
#include <QStringList>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTextEdit>
#include <QTimer>
#include <QVariant>
#include <QVBoxLayout>

// ==========================================
// FONCTIONS UTILITAIRES
// ==========================================

namespace {

QString texteStatutProjet(const QString &s)
{
    if (s == "en_cours") {
        return "En cours";
    }

    if (s == "termine") {
        return "Terminé";
    }

    return "En attente";
}

QString texteStatutTache(const QString &s)
{
    if (s == "en_cours") {
        return "En cours";
    }

    if (s == "termine") {
        return "Terminé";
    }

    return "À faire";
}

QColor couleurTache(const QString &s)
{
    if (s == "en_cours") {
        return QColor("#FFF0CC");
    }

    if (s == "termine") {
        return QColor("#D9F2DB");
    }

    return QColor("#D7EEFF");
}

void preparerTable(QTableWidget *table,
                   const QStringList &entetes)
{
    table->setColumnCount(entetes.size());
    table->setHorizontalHeaderLabels(entetes);

    table->horizontalHeader()->setSectionResizeMode(
        QHeaderView::Stretch);

    table->verticalHeader()->setVisible(false);

    table->setEditTriggers(
        QAbstractItemView::NoEditTriggers);

    table->setSelectionBehavior(
        QAbstractItemView::SelectRows);

    table->setAlternatingRowColors(true);
}

}

// ==========================================
// CONSTRUCTEURS
// ==========================================

DashboardWindow::DashboardWindow(QWidget *parent)
    : DashboardWindow(
          QString(),
          QStringLiteral("employe"),
          parent)
{
}

DashboardWindow::DashboardWindow(
    const QString &prenomUtilisateur,
    const QString &roleUtilisateur,
    QWidget *parent)
    : QWidget(parent)
{
    const bool estAdministrateur = roleUtilisateur.trimmed().toLower() == "administrateur";
    const bool estGestionnaire = estAdministrateur || roleUtilisateur.trimmed().toLower() == "gestionnaire";

    setWindowTitle("LAG Inc. - Tableau de bord");
    resize(1200, 750);
    setMinimumSize(900, 600);
    setObjectName("dashboardRoot");

    // ======================================
    // STRUCTURE PRINCIPALE
    // ======================================

    auto *principal = new QHBoxLayout(this);

    principal->setContentsMargins(0, 0, 0, 0);
    principal->setSpacing(0);

    // ======================================
    // MENU A GAUCHE
    // ======================================

    auto *menu = new QFrame;
    menu->setObjectName("sidebar");
    menu->setFixedWidth(230);

    auto *layoutMenu = new QVBoxLayout(menu);

    layoutMenu->setContentsMargins(15, 25, 15, 20);
    layoutMenu->setSpacing(12);

    auto *logo = new QLabel("LAG Inc.");
    logo->setObjectName("logo");

    auto *sousTitre = new QLabel(
        "Gestion de projets et du temps");

    sousTitre->setObjectName("menuSubtitle");
    sousTitre->setWordWrap(true);

    layoutMenu->addWidget(logo);
    layoutMenu->addWidget(sousTitre);
    layoutMenu->addSpacing(35);

    auto *boutonAccueil =
        new QPushButton("Accueil");

    auto *boutonProjets =
        new QPushButton("Projets");

    auto *boutonTaches =
        new QPushButton("Tâches");

    auto *boutonTemps =
        new QPushButton("Feuilles de temps");

    auto *boutonApprobations =
        new QPushButton("Approbations");

    auto *boutonDeconnexion =
        new QPushButton("Déconnexion");

    auto *boutonUtilisateurs = new QPushButton("Utilisateurs");
    boutonUtilisateurs->setObjectName("menuButton");
    boutonUtilisateurs->setMinimumHeight(45);

    const QList<QPushButton *> boutons = {
        boutonAccueil,
        boutonProjets,
        boutonTaches,
        boutonTemps,
        boutonApprobations
    };

    for (auto *bouton : boutons) {
        bouton->setObjectName("menuButton");
        bouton->setMinimumHeight(45);
        layoutMenu->addWidget(bouton);
    }

    if (estAdministrateur) layoutMenu->insertWidget(layoutMenu->indexOf(boutonAccueil) + 1, boutonUtilisateurs);
    else { boutonUtilisateurs->setParent(menu); boutonUtilisateurs->hide(); }
    if (!estGestionnaire) {
        boutonProjets->setText("Mes projets");
        boutonTaches->setText("Mes tâches");
        boutonTemps->setText("Mes feuilles de temps");
        boutonApprobations->hide();
    }
    layoutMenu->addStretch();

    boutonDeconnexion->setObjectName("logoutButton");
    boutonDeconnexion->setMinimumHeight(45);

    layoutMenu->addWidget(boutonDeconnexion);

    // L’employé suit ses décisions dans Mes feuilles de temps.

    // ======================================
    // CONTENU PRINCIPAL
    // ======================================

    auto *contenu = new QFrame;

    contenu->setObjectName("mainContent");

    auto *layoutContenu =
        new QVBoxLayout(contenu);

    layoutContenu->setContentsMargins(
        35, 30, 35, 30);

    layoutContenu->setSpacing(20);

    auto *salutation = new QLabel(
        estAdministrateur ? "Bonjour, Administrateur" :
        (estGestionnaire ? "Bonjour, Gestionnaire" : "Bonjour, Employé"));

    salutation->setObjectName("roleGreeting");
    salutation->setAlignment(Qt::AlignRight);

    if (!prenomUtilisateur.trimmed().isEmpty()) {
        salutation->setToolTip(
            "Compte : " + prenomUtilisateur);
    }

    auto *titre = new QLabel("Tableau de bord");
    titre->setObjectName("pageTitle");

    auto *description = new QLabel(
        "Bienvenue dans votre espace de gestion LAG Inc.");

    description->setObjectName("description");

    layoutContenu->addWidget(salutation);
    layoutContenu->addWidget(titre);
    layoutContenu->addWidget(description);

    auto *pages = new QStackedWidget;

    // ======================================
    // IDENTIFIANT DE L'EMPLOYE CONNECTE
    // ======================================

    auto idConnecte = [this]() -> qlonglong {
        return property("utilisateurId").toLongLong();
    };
    // Vérifier le rôle enregistré dans MySQL, pas uniquement le menu affiché.
    auto sessionValide = [=]() -> bool {
        QSqlQuery q;
        q.prepare("SELECT COUNT(*) FROM utilisateurs WHERE id=? AND actif=1 AND role=?");
        q.addBindValue(idConnecte());
        q.addBindValue(roleUtilisateur.trimmed().toLower());
        return q.exec() && q.next() && q.value(0).toInt() == 1;
    };
    auto peutModifierProjet = [=](qlonglong id, bool suppression = false) -> bool {
        if (!estGestionnaire || !sessionValide() || id <= 0) return false;
        QSqlQuery q;
        QString sql = "SELECT COUNT(*) FROM projets WHERE id=?";
        if (!estAdministrateur) sql += " AND gestionnaire_id=?";
        if (suppression) sql += " AND statut <> 'en_cours'";
        if (!q.prepare(sql)) return false;
        q.addBindValue(id);
        if (!estAdministrateur) q.addBindValue(idConnecte());
        return q.exec() && q.next() && q.value(0).toInt() == 1;
    };
    auto refusModification = [this]() {
        QMessageBox::warning(this, "Accès refusé", "Ce projet est en lecture seule ou votre session n'est plus autorisée.");
    };

    // ======================================
    // PAGE ACCUEIL
    // ======================================

    auto *accueil = new QWidget;

    auto *layoutAccueil =
        new QVBoxLayout(accueil);

    layoutAccueil->setSpacing(10);

    auto *resume = new QLabel(
        estAdministrateur ? "Vue d'ensemble de LAG Inc." : estGestionnaire
            ? "Vue d'ensemble des projets"
            : "Vue d'ensemble de mes activités");

    resume->setObjectName("sectionTitle");
    layoutAccueil->addWidget(resume);

    auto *cartes = new QHBoxLayout;
    cartes->setSpacing(15);

    auto creerCarte = [](
        const QString &nom,
        const QString &type,
        QLabel *&valeur) {

        auto *carte = new QFrame;

        carte->setObjectName("statCard");
        carte->setProperty("typeCarte", type);

        auto *layout = new QVBoxLayout(carte);

        layout->setContentsMargins(
            20, 20, 20, 20);

        auto *libelle = new QLabel(nom);

        libelle->setObjectName("statLabel");
        libelle->setAlignment(Qt::AlignCenter);
        libelle->setWordWrap(true);

        valeur = new QLabel("—");

        valeur->setObjectName("statValue");
        valeur->setAlignment(Qt::AlignCenter);

        layout->addWidget(libelle);
        layout->addWidget(valeur);
        layout->addStretch();

        return carte;
    };

    QLabel *nombreProjets = nullptr;
    QLabel *nombreTaches = nullptr;
    QLabel *nombreHeures = nullptr;

    cartes->addWidget(creerCarte(
        estGestionnaire
            ? "Projets actifs"
            : "Mes projets",
        "projets",
        nombreProjets));

    cartes->addWidget(creerCarte(
        estGestionnaire
            ? "Tâches en cours"
            : "Mes tâches",
        "taches",
        nombreTaches));

    cartes->addWidget(creerCarte(
        "Heures cette semaine",
        "heures",
        nombreHeures));

    layoutAccueil->addLayout(cartes);

    auto *titreRecents = new QLabel(
        estGestionnaire
            ? "Projets récents"
            : "Mes activités récentes");

    titreRecents->setObjectName("sectionTitle");
    layoutAccueil->addWidget(titreRecents);

    auto *tableRecents = new QTableWidget;

    preparerTable(
        tableRecents,
        estGestionnaire
            ? QStringList{
                  "Code", "Nom", "Statut"
              }
            : QStringList{
                  "Projet", "Tâche", "Statut"
              });

    tableRecents->setMinimumHeight(160);
    tableRecents->verticalHeader()->setDefaultSectionSize(28);

    layoutAccueil->addWidget(tableRecents, 1);

    auto *messageAccueil = new QLabel;

    messageAccueil->setObjectName("description");
    messageAccueil->setWordWrap(true);

    layoutAccueil->addWidget(messageAccueil);
    if (estGestionnaire) {
        auto *comparaison = new QPushButton("Comparer les heures estimées et réelles");
        comparaison->setObjectName("secondaryButton");
        layoutAccueil->addWidget(comparaison);
        connect(comparaison, &QPushButton::clicked, this, [=]() { afficherComparaisonHeures(this, idConnecte(), roleUtilisateur.trimmed().toLower()); });
    }
    auto *resumeComptes = new QLabel;
    resumeComptes->setWordWrap(true);
    resumeComptes->setVisible(estAdministrateur);
    layoutAccueil->addWidget(resumeComptes);

    pages->addWidget(accueil);

    // ======================================
    // ACTUALISER L'ACCUEIL DEPUIS MYSQL
    // ======================================

    auto actualiserAccueil = [=]() {

        tableRecents->setRowCount(0);

        nombreProjets->setText("—");
        nombreTaches->setText("—");
        nombreHeures->setText("—");

        QSqlDatabase db = QSqlDatabase::database();

        if (!db.isValid() || !db.isOpen()) {

            messageAccueil->setText(
                "Connexion MySQL indisponible.");

            return;
        }

        if (!sessionValide()) { messageAccueil->setText("Session non autorisée. Reconnectez-vous."); resumeComptes->clear(); return; }
        if (estAdministrateur) {
            QSqlQuery comptes(db);
            if (comptes.exec("SELECT COUNT(*), COALESCE(SUM(actif = 1), 0), COALESCE(SUM(role = 'gestionnaire'), 0) FROM utilisateurs") && comptes.next()) {
                resumeComptes->setText(QString("Utilisateurs : %1 | Comptes actifs : %2 | Gestionnaires : %3")
                    .arg(comptes.value(0).toString(), comptes.value(1).toString(), comptes.value(2).toString()));
            } else resumeComptes->setText("Impossible de charger les comptes.");
        }

        // Total hebdomadaire : heures approuvées pour la gestion, heures saisies pour l’employé.
        QSqlQuery tempsSemaine(db);
        QString sqlTemps = "SELECT COALESCE(SUM(s.heures),0) FROM saisies_temps s JOIN feuilles_temps f ON f.id=s.feuille_id JOIN taches t ON t.id=s.tache_id JOIN projets p ON p.id=t.projet_id WHERE f.semaine_debut=?";
        if (estGestionnaire) sqlTemps += " AND f.statut='approuvee'";
        if (!estAdministrateur) sqlTemps += estGestionnaire ? " AND p.gestionnaire_id=?" : " AND f.employe_id=?";
        tempsSemaine.prepare(sqlTemps);
        const QDate aujourdHui = QDate::currentDate();
        tempsSemaine.addBindValue(aujourdHui.addDays(1-aujourdHui.dayOfWeek()));
        if (!estAdministrateur) tempsSemaine.addBindValue(idConnecte());
        if (tempsSemaine.exec() && tempsSemaine.next()) nombreHeures->setText(QString::number(tempsSemaine.value(0).toDouble(),'f',2));
        tempsSemaine.finish();

        // ACCUEIL DU GESTIONNAIRE

        if (estGestionnaire) {

            QSqlQuery compteur(db);

            if (compteur.prepare(QString("SELECT COUNT(*) FROM projets WHERE statut = 'en_cours'") + (estAdministrateur ? "" : " AND gestionnaire_id=?")) &&
                ([&]() { if (!estAdministrateur) compteur.addBindValue(idConnecte()); return compteur.exec(); })() &&
                compteur.next()) {

                nombreProjets->setText(
                    compteur.value(0).toString());
            }

            compteur.finish();

            QSqlQuery compteurTaches(db);

            if (compteurTaches.prepare(QString("SELECT COUNT(*) FROM taches t JOIN projets p ON p.id=t.projet_id WHERE t.statut = 'en_cours'") + (estAdministrateur ? "" : " AND p.gestionnaire_id=?")) &&
                ([&]() { if (!estAdministrateur) compteurTaches.addBindValue(idConnecte()); return compteurTaches.exec(); })() &&
                compteurTaches.next()) {

                nombreTaches->setText(
                    compteurTaches.value(0).toString());
            }

            compteurTaches.finish();

            QSqlQuery recents(db);

            if (!recents.prepare(QString("SELECT code, nom, statut FROM projets") + (estAdministrateur ? "" : " WHERE gestionnaire_id=?") + " ORDER BY id DESC LIMIT 5") ||
                !([&]() { if (!estAdministrateur) recents.addBindValue(idConnecte()); return recents.exec(); })()) {

                messageAccueil->setText(
                    "Erreur MySQL : "
                    + recents.lastError().text());

                return;
            }

            while (recents.next()) {

                int ligne = tableRecents->rowCount();

                tableRecents->insertRow(ligne);

                QString code = recents.value(0).toString();

                QString nom =
                    recents.value(1).toString();

                QString statut =
                    recents.value(2).toString();

                tableRecents->setItem(
                    ligne,
                    0,
                    new QTableWidgetItem(
                        code));

                tableRecents->setItem(
                    ligne,
                    1,
                    new QTableWidgetItem(nom));

                auto *cellule = new QTableWidgetItem(
                    texteStatutProjet(statut));

                if (statut == "en_cours") {

                    cellule->setBackground(
                        QBrush(QColor("#D9F2DB")));

                } else if (statut == "en_attente") {

                    cellule->setBackground(
                        QBrush(QColor("#FFF0CC")));
                }

                tableRecents->setItem(
                    ligne, 2, cellule);
            }

            recents.finish();

            messageAccueil->setText("Heures de la semaine : feuilles entièrement approuvées.");

            return;
        }

        // ACCUEIL DE L'EMPLOYE

        const qlonglong employeId = idConnecte();

        if (employeId <= 0) {

            messageAccueil->setText(
                "Identifiant de l'employé indisponible.");

            return;
        }

        QSqlQuery compteur(db);

        if (!compteur.prepare(
                "SELECT COUNT(DISTINCT projet_id), "
                "COUNT(*) "
                "FROM taches "
                "WHERE assigne_a = ?")) {

            messageAccueil->setText(
                compteur.lastError().text());

            return;
        }

        compteur.addBindValue(employeId);

        if (!compteur.exec() || !compteur.next()) {

            messageAccueil->setText(
                compteur.lastError().text());

            return;
        }

        nombreProjets->setText(
            compteur.value(0).toString());

        nombreTaches->setText(
            compteur.value(1).toString());

        compteur.finish();

        // ACTIVITES RECENTES DE L'EMPLOYE

        QSqlQuery recentes(db);

        if (!recentes.prepare(
                "SELECT p.nom, t.titre, t.statut "
                "FROM taches t "
                "JOIN projets p ON p.id = t.projet_id "
                "WHERE t.assigne_a = ? "
                "ORDER BY t.id DESC LIMIT 5")) {

            messageAccueil->setText(
                recentes.lastError().text());

            return;
        }

        recentes.addBindValue(employeId);

        if (!recentes.exec()) {

            messageAccueil->setText(
                recentes.lastError().text());

            return;
        }

        while (recentes.next()) {

            int ligne = tableRecents->rowCount();

            tableRecents->insertRow(ligne);

            tableRecents->setItem(
                ligne,
                0,
                new QTableWidgetItem(
                    recentes.value(0).toString()));

            tableRecents->setItem(
                ligne,
                1,
                new QTableWidgetItem(
                    recentes.value(1).toString()));

            QString statut =
                recentes.value(2).toString();

            auto *cellule = new QTableWidgetItem(
                texteStatutTache(statut));

            cellule->setBackground(
                QBrush(couleurTache(statut)));

            tableRecents->setItem(
                ligne, 2, cellule);
        }

        recentes.finish();

        messageAccueil->setText(
            "Ces projets et tâches sont associés "
            "à votre compte MySQL.");
    };

    // ======================================
    // PAGE PROJETS
    // ======================================

    auto *pageProjets = new QWidget;

    auto *layoutProjets =
        new QVBoxLayout(pageProjets);

    layoutProjets->setContentsMargins(
        0, 10, 0, 0);

    layoutProjets->setSpacing(18);

    auto *ligneProjets = new QHBoxLayout;

    auto *titreProjets = new QLabel(
        estGestionnaire
            ? "Liste des projets"
            : "Mes projets");

    titreProjets->setObjectName("sectionTitle");

    auto *boutonNouveau =
        new QPushButton("+ Nouveau projet");

    boutonNouveau->setObjectName("primaryButton");

    auto *boutonModifier =
        new QPushButton("Modifier");

    boutonModifier->setObjectName("secondaryButton");

    auto *boutonSupprimer =
        new QPushButton("Supprimer");

    boutonSupprimer->setObjectName("dangerButton");

    boutonModifier->setEnabled(false);
    boutonSupprimer->setEnabled(false);

    boutonNouveau->setVisible(estGestionnaire);
    boutonModifier->setVisible(estGestionnaire);
    boutonSupprimer->setVisible(estGestionnaire);

    ligneProjets->addWidget(titreProjets);
    ligneProjets->addStretch();

    ligneProjets->addWidget(boutonNouveau);
    ligneProjets->addWidget(boutonModifier);
    ligneProjets->addWidget(boutonSupprimer);
    auto *boutonModeles = new QPushButton("Modèles de projets");
    boutonModeles->setObjectName("secondaryButton");
    ligneProjets->addWidget(boutonModeles);
    boutonModeles->setVisible(estGestionnaire);

    layoutProjets->addLayout(ligneProjets);

    auto *tableProjets = new QTableWidget;

    preparerTable(
        tableProjets,
        {
            "ID",
            "Nom",
            "Description",
            "Début",
            "Fin",
            "Statut", "Code", "Responsable", "Budget (h)"
        });
    tableProjets->setColumnHidden(0, true);

    tableProjets->setSelectionMode(
        QAbstractItemView::SingleSelection);

    layoutProjets->addWidget(tableProjets);

    auto *messageProjets = new QLabel;

    messageProjets->setObjectName("description");
    messageProjets->setWordWrap(true);

    layoutProjets->addWidget(messageProjets);

    pages->addWidget(pageProjets);

    // ======================================
    // CHARGER LES PROJETS
    // ======================================

    auto chargerProjets = [=]() {

        tableProjets->setRowCount(0);
        if (!sessionValide()) { messageProjets->setText("Session non autorisée."); return; }

        QSqlDatabase db = QSqlDatabase::database();

        if (!db.isValid() || !db.isOpen()) {

            messageProjets->setText(
                "Connexion MySQL indisponible.");

            return;
        }

        QSqlQuery query(db);

        if (estGestionnaire) {

            if (!query.exec(
                    "SELECT p.id, p.nom, p.description, p.date_debut, p.date_fin, p.statut, p.code, "
                    "COALESCE(CONCAT(u.prenom, ' ', u.nom), 'Non attribué'), p.budget_heures "
                    "FROM projets p LEFT JOIN utilisateurs u ON u.id=p.gestionnaire_id ORDER BY p.id DESC")) {

                messageProjets->setText(
                    query.lastError().text());

                return;
            }

        } else {

            if (idConnecte() <= 0) {

                messageProjets->setText(
                    "Employé non identifié.");

                return;
            }

            if (!query.prepare(
                    "SELECT DISTINCT "
                    "p.id, p.nom, p.description, "
                    "p.date_debut, p.date_fin, p.statut, p.code, "
                    "COALESCE(CONCAT(u.prenom, ' ', u.nom), 'Non attribué'), p.budget_heures "
                    "FROM projets p LEFT JOIN utilisateurs u ON u.id=p.gestionnaire_id "
                    "JOIN taches t ON t.projet_id = p.id "
                    "WHERE t.assigne_a = ? "
                    "ORDER BY p.id DESC")) {

                messageProjets->setText(
                    query.lastError().text());

                return;
            }

            query.addBindValue(idConnecte());

            if (!query.exec()) {

                messageProjets->setText(
                    query.lastError().text());

                return;
            }
        }

        while (query.next()) {

            int ligne = tableProjets->rowCount();

            tableProjets->insertRow(ligne);

            for (int c = 0; c < 9; ++c) {

                tableProjets->setItem(
                    ligne,
                    c,
                    new QTableWidgetItem(
                        query.value(c).toString()));
            }
        }

        query.finish();

        messageProjets->setText(
            QString("%1 projet(s) affiché(s).")
                .arg(tableProjets->rowCount()));
    };

    // ======================================
    // SELECTION D'UN PROJET
    // ======================================

    connect(
        tableProjets,
        &QTableWidget::itemSelectionChanged,
        this,
        [=]() {

            const int ligne = tableProjets->currentRow();
            const qlonglong id = ligne >= 0 && tableProjets->item(ligne,0) ? tableProjets->item(ligne,0)->text().toLongLong() : 0;
            boutonModifier->setEnabled(peutModifierProjet(id));
            boutonSupprimer->setEnabled(peutModifierProjet(id, true));
        });

    // ======================================
    // CREER OU MODIFIER UN PROJET
    // ======================================

    connect(boutonModeles, &QPushButton::clicked, this, [=]() {
        if (!estGestionnaire || !sessionValide()) { refusModification(); return; }
        if (ouvrirModelesProjets(this, idConnecte(), estAdministrateur)) { chargerProjets(); actualiserAccueil(); }
    });

    auto ouvrirFormulaireProjet =
        [=](bool modification, qlonglong idProjet) {

        if (!estGestionnaire || !sessionValide() || (modification && !peutModifierProjet(idProjet))) {
            refusModification(); return;
        }

        QDialog dialogue(this);

        dialogue.setWindowTitle(
            modification
                ? "Modifier un projet"
                : "Créer un projet");

        dialogue.setMinimumWidth(450);

        auto *formulaire =
            new QFormLayout(&dialogue);

        formulaire->setSpacing(15);

        auto *champNom = new QLineEdit;

        champNom->setMaxLength(150);
        champNom->setPlaceholderText("Nom du projet");
        auto *champCode = new QLineEdit;
        champCode->setMaxLength(64);
        champCode->setPlaceholderText("Ex. PRJ-001");
        auto *budget = new QDoubleSpinBox;
        budget->setRange(0, 99999999.99); budget->setDecimals(2); budget->setSuffix(" h");
        auto *responsable = new QComboBox;
        responsable->addItem("Sélectionner un gestionnaire", QVariant());
        QSqlQuery responsables;
        if (!responsables.exec("SELECT id, CONCAT(prenom, ' ', nom) FROM utilisateurs WHERE role='gestionnaire' AND actif=1 ORDER BY nom, prenom")) { QMessageBox::warning(&dialogue, "MySQL", responsables.lastError().text()); return; }
        while (responsables.next()) responsable->addItem(responsables.value(1).toString(), responsables.value(0));
        if (!estAdministrateur) { responsable->setCurrentIndex(responsable->findData(idConnecte())); responsable->setEnabled(false); }

        auto *champDescription = new QTextEdit;

        champDescription->setMaximumHeight(100);

        auto *dateDebut = new QDateEdit;

        dateDebut->setCalendarPopup(true);
        dateDebut->setDisplayFormat("yyyy-MM-dd");
        dateDebut->setDate(QDate::currentDate());

        auto *dateFin = new QDateEdit;

        dateFin->setCalendarPopup(true);
        dateFin->setDisplayFormat("yyyy-MM-dd");

        dateFin->setDate(
            QDate::currentDate().addDays(7));

        auto *champStatut = new QComboBox;

        champStatut->addItem(
            "En attente", "en_attente");

        champStatut->addItem(
            "En cours", "en_cours");

        champStatut->addItem(
            "Terminé", "termine");

        // CHARGER LE PROJET A MODIFIER

        if (modification) {

            QSqlDatabase db = QSqlDatabase::database();

            QSqlQuery query(db);

            if (!query.prepare(
                    "SELECT nom, description, "
                    "date_debut, date_fin, statut, code, budget_heures, gestionnaire_id "
                    "FROM projets WHERE id = ?")) {

                QMessageBox::critical(
                    &dialogue,
                    "Erreur SQL",
                    query.lastError().text());

                return;
            }

            query.addBindValue(idProjet);

            if (!query.exec() || !query.next()) {

                QMessageBox::warning(
                    &dialogue,
                    "Projet",
                    "Projet introuvable.");

                return;
            }

            champNom->setText(
                query.value(0).toString());

            champDescription->setPlainText(
                query.value(1).toString());

            QDate debut =
                query.value(2).toDate();

            QDate fin =
                query.value(3).toDate();

            if (!debut.isValid()) {

                debut = QDate::fromString(
                    query.value(2).toString(),
                    "yyyy-MM-dd");
            }

            if (!fin.isValid()) {

                fin = QDate::fromString(
                    query.value(3).toString(),
                    "yyyy-MM-dd");
            }

            if (debut.isValid()) {
                dateDebut->setDate(debut);
            }

            if (fin.isValid()) {
                dateFin->setDate(fin);
            }

            int index = champStatut->findData(
                query.value(4).toString());

            if (index >= 0) {
                champStatut->setCurrentIndex(index);
            }

            champCode->setText(query.value(5).toString());
            budget->setValue(query.value(6).toDouble());
            responsable->setCurrentIndex(qMax(0, responsable->findData(query.value(7))));
            query.finish();
        }

        formulaire->addRow("Code unique :", champCode);
        formulaire->addRow("Gestionnaire responsable :", responsable);
        formulaire->addRow("Budget d’heures :", budget);
        formulaire->addRow(
            "Nom :", champNom);

        formulaire->addRow(
            "Description :", champDescription);

        formulaire->addRow(
            "Date de début :", dateDebut);

        formulaire->addRow(
            "Date de fin :", dateFin);

        formulaire->addRow(
            "Statut :", champStatut);

        auto *actions = new QDialogButtonBox(
            QDialogButtonBox::Save |
            QDialogButtonBox::Cancel);

        actions->button(QDialogButtonBox::Save)
            ->setText("Enregistrer");

        actions->button(QDialogButtonBox::Cancel)
            ->setText("Annuler");

        formulaire->addRow(actions);

        connect(
            actions,
            &QDialogButtonBox::rejected,
            &dialogue,
            &QDialog::reject);

        // ENREGISTREMENT DU PROJET

        connect(
            actions,
            &QDialogButtonBox::accepted,
            &dialogue,
            [&]() {

                QString nom =
                    champNom->text().trimmed();

                const QString code = champCode->text().trimmed();
                const qlonglong resp = estAdministrateur ? responsable->currentData().toLongLong() : idConnecte();
                if (!sessionValide() || (modification && !peutModifierProjet(idProjet))) { refusModification(); return; }
                QSqlQuery verifResponsable;
                verifResponsable.prepare("SELECT COUNT(*) FROM utilisateurs WHERE id=? AND role='gestionnaire' AND actif=1");
                verifResponsable.addBindValue(resp);
                if (nom.isEmpty() || code.isEmpty() || resp <= 0 || !verifResponsable.exec() || !verifResponsable.next() || verifResponsable.value(0).toInt()!=1 ||
                    dateFin->date() < dateDebut->date()) {

                    QMessageBox::warning(
                        &dialogue,
                        "Projet",
                        "Vérifiez le nom et les dates "
                        "du projet.");

                    return;
                }

                QSqlDatabase db =
                    QSqlDatabase::database();

                if (!db.isValid() || !db.isOpen()) {

                    QMessageBox::critical(
                        &dialogue,
                        "MySQL",
                        "Connexion MySQL indisponible.");

                    return;
                }

                QSqlQuery query(db);

                bool ok = false;

                if (modification) {

                    ok = query.prepare(
                        QString("UPDATE projets SET nom=?, description=?, date_debut=?, date_fin=?, statut=?, code=?, budget_heures=?, gestionnaire_id=? WHERE id=?") + (estAdministrateur ? "" : " AND gestionnaire_id=?"));

                } else {

                    ok = query.prepare(
                        "INSERT INTO projets "
                        "(nom, description, date_debut, date_fin, statut, code, budget_heures, gestionnaire_id) "
                        "VALUES (?, ?, ?, ?, ?, ?, ?, ?)");
                }

                if (!ok) {

                    QMessageBox::critical(
                        &dialogue,
                        "MySQL",
                        query.lastError().text());

                    return;
                }

                query.addBindValue(nom);

                query.addBindValue(
                    champDescription
                        ->toPlainText().trimmed());

                query.addBindValue(
                    dateDebut->date()
                        .toString("yyyy-MM-dd"));

                query.addBindValue(
                    dateFin->date()
                        .toString("yyyy-MM-dd"));

                query.addBindValue(champStatut->currentData());
                query.addBindValue(code); query.addBindValue(budget->value()); query.addBindValue(resp);
                if (modification) {
                    query.addBindValue(idProjet);
                    if (!estAdministrateur) query.addBindValue(idConnecte());
                }

                if (!query.exec()) {

                    QMessageBox::critical(
                        &dialogue,
                        "MySQL",
                        query.lastError().text());

                    return;
                }

                query.finish();

                dialogue.accept();
            });

        if (dialogue.exec() == QDialog::Accepted) {

            chargerProjets();
            actualiserAccueil();
        }
    };

    // ======================================
    // BOUTON NOUVEAU PROJET
    // ======================================

    connect(
        boutonNouveau,
        &QPushButton::clicked,
        this,
        [=]() {

            ouvrirFormulaireProjet(false, 0);
        });

    // ======================================
    // BOUTON MODIFIER PROJET
    // ======================================

    connect(
        boutonModifier,
        &QPushButton::clicked,
        this,
        [=]() {

            int ligne = tableProjets->currentRow();

            if (ligne < 0 ||
                !tableProjets->item(ligne, 0)) {
                return;
            }

            qlonglong id =
                tableProjets->item(ligne, 0)
                    ->text().toLongLong();

            ouvrirFormulaireProjet(true, id);
        });

    // ======================================
    // BOUTON SUPPRIMER PROJET
    // ======================================

    connect(
        boutonSupprimer,
        &QPushButton::clicked,
        this,
        [=]() {

            if (!estGestionnaire) {
                return;
            }

            int ligne = tableProjets->currentRow();

            if (ligne < 0 ||
                !tableProjets->item(ligne, 0)) {
                return;
            }

            qlonglong id =
                tableProjets->item(ligne, 0)
                    ->text().toLongLong();

            if (!peutModifierProjet(id, true)) { QMessageBox::warning(this, "Projet", "Projet actif ou accès non autorisé."); return; }
            QString nom =
                tableProjets->item(ligne, 1)->text();

            auto reponse = QMessageBox::question(
                this,
                "Supprimer un projet",
                QString(
                    "Supprimer le projet « %1 » ?").arg(nom),
                QMessageBox::Yes | QMessageBox::No,
                QMessageBox::No);

            if (reponse != QMessageBox::Yes) {
                return;
            }

            QSqlDatabase db =
                QSqlDatabase::database();

            QSqlQuery query(db);

            if (!peutModifierProjet(id, true)) { refusModification(); return; }
            if (!query.prepare(QString("DELETE FROM projets WHERE id=? AND statut <> 'en_cours'") + (estAdministrateur ? "" : " AND gestionnaire_id=?"))) {

                QMessageBox::critical(
                    this,
                    "MySQL",
                    query.lastError().text());

                return;
            }

            query.addBindValue(id);
            if (!estAdministrateur) query.addBindValue(idConnecte());

            if (!query.exec()) {

                QMessageBox::critical(
                    this,
                    "MySQL",
                    query.lastError().text());

                return;
            }

            query.finish();

            chargerProjets();
            actualiserAccueil();
        });

    // ======================================
    // PAGE TACHES
    // ======================================

    auto *pageTaches = new QWidget;

    auto *layoutTaches =
        new QVBoxLayout(pageTaches);

    layoutTaches->setContentsMargins(
        8, 10, 8, 8);

    layoutTaches->setSpacing(18);

    auto *titreTaches = new QLabel(
        estGestionnaire
            ? "Gestion des tâches"
            : "Mes tâches");

    titreTaches->setObjectName("sectionTitle");

    layoutTaches->addWidget(titreTaches);

    // SELECTION DU PROJET

    auto *ligneTaches = new QHBoxLayout;

    auto *choixProjet = new QComboBox;

    choixProjet->setMinimumHeight(38);

    ligneTaches->addWidget(
        choixProjet, 1);

    QPushButton *boutonAjouterTache = nullptr;

    if (estGestionnaire) {

        boutonAjouterTache =
            new QPushButton("+ Ajouter une tâche");

        boutonAjouterTache->setObjectName(
            "primaryButton");

        boutonAjouterTache->setMinimumHeight(42);

        boutonAjouterTache->setEnabled(false);

        ligneTaches->addWidget(
            boutonAjouterTache);
    }

    auto *boutonKanban = new QPushButton("Vue Kanban");
    boutonKanban->setCheckable(true);
    boutonKanban->setObjectName("secondaryButton");
    if (estGestionnaire) ligneTaches->addWidget(boutonKanban);
    else { boutonKanban->setParent(pageTaches); boutonKanban->hide(); }
    layoutTaches->addLayout(ligneTaches);

    auto *titreListe = new QLabel(
        estGestionnaire
            ? "Liste des tâches"
            : "Tâches qui me sont affectées");

    titreListe->setObjectName("sectionTitle");

    layoutTaches->addWidget(titreListe);

    // TABLEAU DES TACHES

    auto *tableTaches = new QTableWidget;

    preparerTable(
        tableTaches,
        estGestionnaire
            ? QStringList{
                  "Tâche",
                  "Responsable",
                  "Statut",
                  "Heures estimées",
                  "Actions"
              }
            : QStringList{
                  "Tâche",
                  "Projet",
                  "Statut",
                  "Heures estimées",
                  "Actions"
              });

    tableTaches->horizontalHeader()->setSectionResizeMode(
        4, QHeaderView::Fixed);

    tableTaches->setColumnWidth(
        4, estGestionnaire ? 205 : 90);

    layoutTaches->addWidget(tableTaches, 1);

    auto *tableauKanban = new QWidget(pageTaches);
    auto *colonnesKanban = new QHBoxLayout(tableauKanban);
    colonnesKanban->setContentsMargins(0, 0, 0, 0);
    QList<QListWidget *> listesKanban;
    QList<QGroupBox *> groupesKanban;
    const QStringList titresKanban{"À faire", "En cours", "Terminé"};
    const QStringList couleursKanban{"#E2EFFF", "#FFF0CC", "#D9F2DB"};
    for (int i = 0; i < 3; ++i) {
        auto *groupe = new QGroupBox(titresKanban.at(i));
        auto *layout = new QVBoxLayout(groupe);
        auto *liste = new QListWidget;
        liste->setWordWrap(true);
        liste->setSelectionMode(QAbstractItemView::SingleSelection);
        liste->setStyleSheet(QString("QListWidget { background: %1; border: 0; } QListWidget::item { background: white; margin: 5px; padding: 10px; border: 1px solid #DCE4F0; }").arg(couleursKanban.at(i)));
        layout->addWidget(liste);
        colonnesKanban->addWidget(groupe, 1);
        listesKanban.append(liste);
        groupesKanban.append(groupe);
    }
    layoutTaches->addWidget(tableauKanban, 1);
    tableauKanban->hide();
    connect(boutonKanban, &QPushButton::toggled, this, [=](bool actif) {
        tableTaches->setVisible(!actif);
        tableauKanban->setVisible(actif);
        boutonKanban->setText(actif ? "Vue Liste" : "Vue Kanban");
        titreListe->setText(actif ? "Avancement par statut" : "Liste des tâches");
    });

    auto *messageTaches = new QLabel;

    messageTaches->setObjectName("description");
    messageTaches->setWordWrap(true);

    layoutTaches->addWidget(messageTaches);

    pages->addWidget(pageTaches);

    // ======================================
    // CREER OU MODIFIER UNE TACHE
    // ======================================

    auto ouvrirFormulaireTache =
        [=](qlonglong idTache) -> bool {

        if (!estGestionnaire ||
            choixProjet->currentIndex() <= 0) {

            return false;
        }

        QSqlDatabase db = QSqlDatabase::database();

        if (!db.isValid() || !db.isOpen()) {

            QMessageBox::critical(
                this,
                "MySQL",
                "Connexion MySQL indisponible.");

            return false;
        }

        const bool modification =
            idTache > 0;

        const qlonglong projetId =
            choixProjet->currentData().toLongLong();
        if (!peutModifierProjet(projetId)) { refusModification(); return false; }

        QDialog dialogue(this);

        dialogue.setWindowTitle(
            modification
                ? "Modifier une tâche"
                : "Ajouter une tâche");

        dialogue.setMinimumWidth(480);

        auto *formulaire =
            new QFormLayout(&dialogue);

        formulaire->setSpacing(12);

        // NOM DE LA TACHE

        auto *champTitre = new QLineEdit;

        champTitre->setMaxLength(150);

        champTitre->setPlaceholderText(
            "Nom de la tâche");

        // DESCRIPTION

        auto *champDescription = new QTextEdit;

        champDescription->setMaximumHeight(90);

        champDescription->setPlaceholderText(
            "Description de la tâche");

        // TÂCHE PARENTE : uniquement les tâches du même projet.
        auto *choixParent = new QComboBox;
        choixParent->addItem("Aucune (tâche principale)", QVariant());
        QSqlQuery parents(db);
        if (!parents.prepare("SELECT id, titre FROM taches WHERE projet_id=? AND id<>? ORDER BY titre, id")) { QMessageBox::warning(&dialogue, "MySQL", parents.lastError().text()); return false; }
        parents.addBindValue(projetId); parents.addBindValue(idTache);
        if (!parents.exec()) { QMessageBox::warning(&dialogue, "MySQL", parents.lastError().text()); return false; }
        while (parents.next()) choixParent->addItem(QString("#%1 — %2").arg(parents.value(0).toString(), parents.value(1).toString()), parents.value(0));
        parents.finish();

        // EMPLOYE RESPONSABLE

        auto *choixEmploye = new QComboBox;

        choixEmploye->addItem(
            "Non attribuée", QVariant());

        QSqlQuery employes(db);

        if (!employes.exec(
                "SELECT id, prenom, nom "
                "FROM utilisateurs "
                "WHERE role = 'employe' "
                "AND actif = 1 "
                "ORDER BY prenom, nom")) {

            QMessageBox::critical(
                &dialogue,
                "MySQL",
                employes.lastError().text());

            return false;
        }

        while (employes.next()) {

            choixEmploye->addItem(
                employes.value(1).toString()
                + " "
                + employes.value(2).toString(),
                employes.value(0));
        }

        employes.finish();

        // STATUT

        auto *choixStatut = new QComboBox;

        choixStatut->addItem(
            "À faire", "a_faire");

        choixStatut->addItem(
            "En cours", "en_cours");

        choixStatut->addItem(
            "Terminé", "termine");

        // HEURES ESTIMEES

        auto *heures = new QDoubleSpinBox;

        heures->setRange(0.0, 9999.99);
        heures->setDecimals(2);
        heures->setSingleStep(0.5);
        heures->setSuffix(" h");
        heures->setValue(1.0);

        // DATE D'ECHEANCE

        auto *dateEcheance = new QDateEdit;

        dateEcheance->setCalendarPopup(true);

        dateEcheance->setDisplayFormat(
            "yyyy-MM-dd");

        dateEcheance->setDate(
            QDate::currentDate().addDays(7));

        // CHARGER UNE TACHE EXISTANTE

        if (modification) {

            QSqlQuery ancienne(db);

            if (!ancienne.prepare(
                    "SELECT titre, description, "
                    "assigne_a, statut, "
                    "heures_estimees, date_echeance, parent_id "
                    "FROM taches "
                    "WHERE id = ? AND projet_id = ?")) {

                QMessageBox::critical(
                    &dialogue,
                    "MySQL",
                    ancienne.lastError().text());

                return false;
            }

            ancienne.addBindValue(idTache);
            ancienne.addBindValue(projetId);

            if (!ancienne.exec() || !ancienne.next()) {

                QMessageBox::warning(
                    &dialogue,
                    "Tâche",
                    "Tâche introuvable.");

                return false;
            }

            champTitre->setText(
                ancienne.value(0).toString());

            champDescription->setPlainText(
                ancienne.value(1).toString());

            qlonglong idEmploye =
                ancienne.value(2).toLongLong();

            for (int i = 1;
                 i < choixEmploye->count();
                 ++i) {

                if (choixEmploye->itemData(i)
                        .toLongLong() == idEmploye) {

                    choixEmploye->setCurrentIndex(i);
                    break;
                }
            }

            int indexStatut =
                choixStatut->findData(
                    ancienne.value(3).toString());

            if (indexStatut >= 0) {

                choixStatut->setCurrentIndex(
                    indexStatut);
            }

            heures->setValue(
                ancienne.value(4).toDouble());

            QDate date =
                ancienne.value(5).toDate();

            if (!date.isValid()) {

                date = QDate::fromString(
                    ancienne.value(5).toString(),
                    "yyyy-MM-dd");
            }

            if (date.isValid()) {

                dateEcheance->setDate(date);
            }

            choixParent->setCurrentIndex(qMax(0, choixParent->findData(ancienne.value(6))));
            ancienne.finish();
        }

        // FORMULAIRE

        formulaire->addRow(
            "Nom de la tâche :", champTitre);
        formulaire->addRow("Tâche parente :", choixParent);

        formulaire->addRow(
            "Description :", champDescription);

        formulaire->addRow(
            "Employé responsable :", choixEmploye);

        formulaire->addRow(
            "Statut :", choixStatut);

        formulaire->addRow(
            "Heures estimées :", heures);

        formulaire->addRow(
            "Date d'échéance :", dateEcheance);

        // BOUTONS

        auto *actions = new QDialogButtonBox(
            QDialogButtonBox::Save |
            QDialogButtonBox::Cancel);

        actions->button(QDialogButtonBox::Save)
            ->setText("Enregistrer");

        actions->button(QDialogButtonBox::Cancel)
            ->setText("Annuler");

        formulaire->addRow(actions);

        connect(
            actions,
            &QDialogButtonBox::rejected,
            &dialogue,
            &QDialog::reject);

        // ENREGISTREMENT MYSQL

        connect(
            actions,
            &QDialogButtonBox::accepted,
            &dialogue,
            [&]() {

                if (!peutModifierProjet(projetId)) { refusModification(); return; }
                QString nom =
                    champTitre->text().trimmed();

                if (nom.isEmpty()) {

                    QMessageBox::warning(
                        &dialogue,
                        "Tâche",
                        "Veuillez saisir le nom "
                        "de la tâche.");

                    return;
                }

                // Sérialiser les modifications de hiérarchie d'un même projet.
                if (!db.transaction()) { QMessageBox::warning(&dialogue, "MySQL", db.lastError().text()); return; }
                auto annuler = [&]() { db.rollback(); };
                QSqlQuery verrou(db);
                if (!verrou.prepare("SELECT id FROM projets WHERE id=? FOR UPDATE")) { annuler(); QMessageBox::warning(&dialogue, "MySQL", verrou.lastError().text()); return; }
                verrou.addBindValue(projetId);
                if (!verrou.exec() || !verrou.next()) { annuler(); QMessageBox::warning(&dialogue, "Tâche", "Projet introuvable."); return; }
                verrou.finish();
                if (!peutModifierProjet(projetId)) { annuler(); refusModification(); return; }
                if (choixEmploye->currentIndex() > 0) {
                    QSqlQuery verification(db);
                    verification.prepare("SELECT id FROM utilisateurs WHERE id=? AND role='employe' AND actif=1 FOR UPDATE");
                    verification.addBindValue(choixEmploye->currentData());
                    if (!verification.exec() || !verification.next()) {
                        annuler(); QMessageBox::warning(&dialogue, "Tâche", "L'employé sélectionné n'est plus actif."); return;
                    }
                    verification.finish();
                }
                const qlonglong parentId = choixParent->currentData().toLongLong();
                QSet<qlonglong> visites;
                qlonglong courant = parentId;
                while (courant > 0) {
                    if (courant == idTache || visites.contains(courant)) {
                        annuler();
                        QMessageBox::warning(&dialogue, "Hiérarchie", "Cette sélection créerait une boucle dans les sous-tâches.");
                        return;
                    }
                    visites.insert(courant);
                    QSqlQuery ancetre(db);
                    if (!ancetre.prepare("SELECT parent_id FROM taches WHERE id=? AND projet_id=? FOR UPDATE")) { annuler(); QMessageBox::warning(&dialogue, "MySQL", ancetre.lastError().text()); return; }
                    ancetre.addBindValue(courant); ancetre.addBindValue(projetId);
                    if (!ancetre.exec() || !ancetre.next()) {
                        annuler(); QMessageBox::warning(&dialogue, "Hiérarchie", "Tâche parente absente ou hors du projet."); return;
                    }
                    courant = ancetre.value(0).toLongLong();
                }

                QSqlQuery query(db);
                bool ok = false;
                if (modification) {
                    ok = query.prepare(
                        "UPDATE taches SET "
                        "titre = ?, description = ?, "
                        "assigne_a = ?, statut = ?, "
                        "heures_estimees = ?, "
                        "date_echeance = ?, parent_id = ? "
                        "WHERE id = ? AND projet_id = ?");

                } else {

                    ok = query.prepare(
                        "INSERT INTO taches "
                        "(titre, description, assigne_a, "
                        "statut, heures_estimees, "
                        "date_echeance, parent_id, projet_id) "
                        "VALUES (?, ?, ?, ?, ?, ?, ?, ?)");
                }

                if (!ok) {
                    annuler();

                    QMessageBox::critical(
                        &dialogue,
                        "MySQL",
                        query.lastError().text());

                    return;
                }

                query.addBindValue(nom);

                query.addBindValue(
                    champDescription
                        ->toPlainText().trimmed());

                if (choixEmploye->currentIndex() > 0) {

                    query.addBindValue(
                        choixEmploye->currentData());

                } else {

                    query.addBindValue(QVariant());
                }

                query.addBindValue(
                    choixStatut->currentData());

                query.addBindValue(
                    heures->value());

                query.addBindValue(
                    dateEcheance->date()
                        .toString("yyyy-MM-dd"));

                query.addBindValue(parentId > 0 ? QVariant::fromValue(parentId) : QVariant());
                if (modification) {
                    query.addBindValue(idTache);
                }

                query.addBindValue(projetId);

                if (!query.exec()) {
                    annuler();

                    QMessageBox::critical(
                        &dialogue,
                        "MySQL",
                        query.lastError().text());

                    return;
                }

                query.finish();
                if (!db.commit()) { annuler(); QMessageBox::warning(&dialogue, "MySQL", db.lastError().text()); return; }
                dialogue.accept();
            });

        return dialogue.exec() == QDialog::Accepted;
    };

    // ======================================
    // CHARGER LES TACHES DEPUIS MYSQL
    // ======================================

    auto chargerListeTaches = [=]() {

        tableTaches->setRowCount(0);
        for (int i = 0; i < 3; ++i) { listesKanban.at(i)->clear(); groupesKanban.at(i)->setTitle(titresKanban.at(i) + " (0)"); }

        if (!sessionValide()) { messageTaches->setText("Session non autorisée."); if (boutonAjouterTache) boutonAjouterTache->setEnabled(false); return; }
        const bool projetChoisi =
            choixProjet->currentIndex() > 0;
        const qlonglong projetCourant = choixProjet->currentData().toLongLong();
        const bool modifiable = projetChoisi && peutModifierProjet(projetCourant);

        if (boutonAjouterTache) {

            boutonAjouterTache->setEnabled(
                modifiable);
        }

        // LE GESTIONNAIRE DOIT CHOISIR UN PROJET

        if (estGestionnaire && !projetChoisi) {

            messageTaches->setText(
                "Sélectionnez un projet "
                "pour gérer ses tâches.");

            return;
        }

        // IDENTIFIER L'EMPLOYE

        if (!estGestionnaire && idConnecte() <= 0) {

            messageTaches->setText(
                "Employé non identifié.");

            return;
        }

        QSqlDatabase db = QSqlDatabase::database();

        if (!db.isValid() || !db.isOpen()) {

            messageTaches->setText(
                "Connexion MySQL indisponible.");

            return;
        }

        QSqlQuery query(db);

        // REQUETE GESTIONNAIRE

        if (estGestionnaire) {

            if (!query.prepare(
                    "SELECT t.id, t.titre, "
                    "COALESCE(CONCAT(u.prenom, ' ', "
                    "u.nom), 'Non attribuée'), "
                    "t.statut, t.heures_estimees, t.parent_id "
                    "FROM taches t "
                    "LEFT JOIN utilisateurs u "
                    "ON u.id = t.assigne_a "
                    "WHERE t.projet_id = ? "
                    "ORDER BY t.id DESC")) {

                messageTaches->setText(
                    query.lastError().text());

                return;
            }

            query.addBindValue(
                choixProjet->currentData());

        } else {

            // REQUETE EMPLOYE
            // UNIQUEMENT SES PROPRES TACHES

            QString sql =
                "SELECT t.id, t.titre, "
                "p.nom, t.statut, t.heures_estimees, NULL "
                "FROM taches t "
                "JOIN projets p "
                "ON p.id = t.projet_id "
                "WHERE t.assigne_a = ? ";

            if (projetChoisi) {

                sql += "AND t.projet_id = ? ";
            }

            sql += "ORDER BY t.id DESC";

            if (!query.prepare(sql)) {

                messageTaches->setText(
                    query.lastError().text());

                return;
            }

            query.addBindValue(idConnecte());

            if (projetChoisi) {

                query.addBindValue(
                    choixProjet->currentData());
            }
        }

        if (!query.exec()) {

            messageTaches->setText(
                "Erreur MySQL : "
                + query.lastError().text());

            return;
        }

        // Construire la hiérarchie en mémoire, sans limite de profondeur fixée dans l'application.
        QList<QVariantList> donnees;
        QHash<qlonglong, int> indexParId;
        while (query.next()) {
            QVariantList ligne;
            for (int c = 0; c < 6; ++c) ligne.append(query.value(c));
            indexParId.insert(ligne.at(0).toLongLong(), donnees.size());
            donnees.append(ligne);
        }
        query.finish();
        QHash<qlonglong, QList<int>> enfants;
        QList<int> racines;
        for (int i = 0; i < donnees.size(); ++i) {
            const qlonglong parent = donnees.at(i).at(5).toLongLong();
            if (parent > 0 && indexParId.contains(parent)) enfants[parent].append(i);
            else racines.append(i);
        }
        QList<QPair<int,int>> ordre;
        QList<QPair<int,int>> pile;
        QSet<int> vus;
        auto parcourir = [&]() {
            while (!pile.isEmpty()) {
                const auto courant = pile.takeLast();
                if (vus.contains(courant.first)) continue;
                vus.insert(courant.first);
                ordre.append(courant);
                const auto suite = enfants.value(donnees.at(courant.first).at(0).toLongLong());
                for (int j = suite.size() - 1; j >= 0; --j) pile.append(qMakePair(suite.at(j), courant.second + 1));
            }
        };
        for (int i = racines.size() - 1; i >= 0; --i) pile.append(qMakePair(racines.at(i), 0));
        parcourir();
        // Défense contre une éventuelle donnée historique incohérente.
        for (int i = 0; i < donnees.size(); ++i) {
            if (!vus.contains(i)) { pile.append(qMakePair(i, 0)); parcourir(); }
        }

        for (const auto &element : ordre) {
            const auto &valeurs = donnees.at(element.first);
            const qlonglong idTache = valeurs.at(0).toLongLong();
            const int profondeur = element.second;
            const QString nomAffiche = QString(qMin(profondeur, 12) * 3, QChar(' ')) +
                (profondeur > 0 ? QString("↳ [%1] ").arg(profondeur) : QString()) + valeurs.at(1).toString();
            if (estGestionnaire) {
                const QString statutCarte = valeurs.at(3).toString();
                const int colonne = statutCarte == "termine" ? 2 : (statutCarte == "en_cours" ? 1 : 0);
                const QString carte = QString("%1\n%2\n%3 h").arg(nomAffiche, valeurs.at(2).toString(), QString::number(valeurs.at(4).toDouble(), 'f', 2));
                auto *item = new QListWidgetItem(carte, listesKanban.at(colonne));
                item->setData(Qt::UserRole, QVariant::fromValue(idTache));
                item->setToolTip("Double-cliquer pour modifier si vous êtes autorisé.");
            }

            const int ligne =
                tableTaches->rowCount();

            tableTaches->insertRow(ligne);
            tableTaches->setRowHeight(ligne, 42);

            // NOM DE LA TACHE

            tableTaches->setItem(
                ligne,
                0,
                new QTableWidgetItem(
                    nomAffiche));

            // RESPONSABLE OU PROJET

            tableTaches->setItem(
                ligne,
                1,
                new QTableWidgetItem(
                    valeurs.at(2).toString()));

            // STATUT

            QString statut =
                valeurs.at(3).toString();

            auto *celluleStatut =
                new QTableWidgetItem(
                    texteStatutTache(statut));

            celluleStatut->setBackground(
                QBrush(couleurTache(statut)));

            tableTaches->setItem(
                ligne, 2, celluleStatut);

            // HEURES

            tableTaches->setItem(
                ligne,
                3,
                new QTableWidgetItem(
                    QString::number(
                        valeurs.at(4).toDouble(),
                        'f', 2) + " h"));

            // ACTIONS

            auto *widgetActions =
                new QWidget(tableTaches);

            auto *ligneActions =
                new QHBoxLayout(widgetActions);

            ligneActions->setContentsMargins(
                2, 0, 2, 0);

            ligneActions->setSpacing(4);

            // ==================================
            // ACTIONS DU GESTIONNAIRE
            // ==================================

            if (estGestionnaire && modifiable) {

                auto *modifier =
                    new QPushButton("Modifier");

                auto *supprimer =
                    new QPushButton("Supprimer");

                modifier->setObjectName(
                    "secondaryButton");

                supprimer->setObjectName(
                    "dangerButton");

                modifier->setMinimumHeight(30);
                supprimer->setMinimumHeight(30);

                ligneActions->addWidget(modifier);
                ligneActions->addWidget(supprimer);

                // MODIFIER

                connect(
                    modifier,
                    &QPushButton::clicked,
                    this,
                    [=]() {

                        if (ouvrirFormulaireTache(
                                idTache)) {

                            QTimer::singleShot(
                                0,
                                this,
                                [=]() {

                                    boutonTaches->click();
                                    actualiserAccueil();
                                });
                        }
                    });

                // SUPPRIMER

                connect(
                    supprimer,
                    &QPushButton::clicked,
                    this,
                    [=]() {

                        if (!peutModifierProjet(projetCourant)) { refusModification(); return; }
                        auto reponse =
                            QMessageBox::question(
                                this,
                                "Supprimer une tâche",
                                "Voulez-vous vraiment "
                                "supprimer cette tâche ?",
                                QMessageBox::Yes |
                                QMessageBox::No,
                                QMessageBox::No);

                        if (reponse != QMessageBox::Yes) {
                            return;
                        }

                        QSqlDatabase bdd =
                            QSqlDatabase::database();

                        if (!peutModifierProjet(projetCourant)) { refusModification(); return; }
                        QSqlQuery enfants(bdd);
                        if (!enfants.prepare("SELECT COUNT(*) FROM taches WHERE projet_id=? AND parent_id=?")) { QMessageBox::warning(this, "MySQL", enfants.lastError().text()); return; }
                        enfants.addBindValue(projetCourant); enfants.addBindValue(idTache);
                        if (!enfants.exec() || !enfants.next() || enfants.value(0).toInt() > 0) { QMessageBox::warning(this, "Tâche", "Déplacez ou supprimez les sous-tâches avant de supprimer leur parent."); return; }
                        enfants.finish();
                        QSqlQuery suppression(bdd);

                        if (!suppression.prepare(
                                "DELETE FROM taches "
                                "WHERE id = ? "
                                "AND projet_id = ?")) {

                            QMessageBox::critical(
                                this,
                                "MySQL",
                                suppression.lastError().text());

                            return;
                        }

                        suppression.addBindValue(
                            idTache);

                        suppression.addBindValue(projetCourant);

                        if (!suppression.exec()) {

                            QMessageBox::critical(
                                this,
                                "MySQL",
                                suppression.lastError().text());

                            return;
                        }

                        suppression.finish();

                        QTimer::singleShot(
                            0,
                            this,
                            [=]() {

                                boutonTaches->click();
                                actualiserAccueil();
                            });
                    });

            } else if (estGestionnaire) {
                ligneActions->addWidget(new QLabel("Lecture seule"));
            } else {

                // ==================================
                // ACTION EMPLOYE : VOIR SA TACHE
                // ==================================

                auto *voir =
                    new QPushButton("Voir");

                voir->setObjectName(
                    "secondaryButton");

                voir->setMinimumHeight(30);

                ligneActions->addWidget(voir);

                connect(
                    voir,
                    &QPushButton::clicked,
                    this,
                    [=]() {

                        QSqlDatabase bdd =
                            QSqlDatabase::database();

                        if (!sessionValide()) { refusModification(); return; }
                        QSqlQuery detail(bdd);

                        if (!detail.prepare(
                                "SELECT p.nom, t.titre, "
                                "t.description, t.statut, "
                                "t.heures_estimees, "
                                "t.date_echeance "
                                "FROM taches t "
                                "JOIN projets p "
                                "ON p.id = t.projet_id "
                                "WHERE t.id = ? "
                                "AND t.assigne_a = ?")) {

                            QMessageBox::critical(
                                this,
                                "MySQL",
                                detail.lastError().text());

                            return;
                        }

                        detail.addBindValue(idTache);

                        detail.addBindValue(
                            idConnecte());

                        if (!detail.exec() ||
                            !detail.next()) {

                            QMessageBox::warning(
                                this,
                                "Tâche",
                                "Tâche introuvable.");

                            return;
                        }

                        QString informations =
                            "Projet : "
                            + detail.value(0).toString()
                            + "\nTâche : "
                            + detail.value(1).toString()
                            + "\nDescription : "
                            + detail.value(2).toString()
                            + "\nStatut : "
                            + texteStatutTache(
                                detail.value(3).toString())
                            + "\nHeures estimées : "
                            + QString::number(
                                detail.value(4).toDouble(),
                                'f', 2)
                            + " h\nÉchéance : "
                            + detail.value(5).toString();

                        detail.finish();

                        QMessageBox::information(
                            this,
                            "Détails de la tâche",
                            informations);
                    });
            }

            tableTaches->setCellWidget(
                ligne, 4, widgetActions);
        }

        for (int i = 0; i < 3; ++i) groupesKanban.at(i)->setTitle(QString("%1 (%2)").arg(titresKanban.at(i)).arg(listesKanban.at(i)->count()));
        messageTaches->setText(
            QString("%1 tâche(s) affichée(s).")
                .arg(tableTaches->rowCount()));
    };

    // ======================================
    // CHARGER LES PROJETS DANS TACHES
    // ======================================

    auto chargerChoixProjets = [=]() {

        if (!sessionValide()) {
            { QSignalBlocker bloc(choixProjet); choixProjet->clear(); }
            tableTaches->setRowCount(0);
            for (auto *liste : listesKanban) liste->clear();
            if (boutonAjouterTache) boutonAjouterTache->setEnabled(false);
            messageTaches->setText("Session non autorisée. Reconnectez-vous.");
            return;
        }
        QVariant ancienneSelection;

        if (choixProjet->currentIndex() > 0) {

            ancienneSelection =
                choixProjet->currentData();
        }

        QString erreur;

        {
            QSignalBlocker bloc(choixProjet);

            choixProjet->clear();

            choixProjet->addItem(
                estGestionnaire
                    ? "Sélectionner un projet"
                    : "Tous mes projets");

            QSqlDatabase db = QSqlDatabase::database();

            if (!db.isValid() || !db.isOpen()) {

                erreur = "Connexion MySQL indisponible.";

            } else {

                QSqlQuery query(db);

                if (estGestionnaire) {

                    if (!query.exec(
                            "SELECT id, nom "
                            "FROM projets "
                            "ORDER BY nom")) {

                        erreur =
                            query.lastError().text();
                    }

                } else if (idConnecte() <= 0) {

                    erreur = "Employé non identifié.";

                } else if (!query.prepare(
                               "SELECT DISTINCT "
                               "p.id, p.nom "
                               "FROM projets p "
                               "JOIN taches t "
                               "ON t.projet_id = p.id "
                               "WHERE t.assigne_a = ? "
                               "ORDER BY p.nom")) {

                    erreur =
                        query.lastError().text();

                } else {

                    query.addBindValue(idConnecte());

                    if (!query.exec()) {

                        erreur =
                            query.lastError().text();
                    }
                }

                if (erreur.isEmpty()) {

                    while (query.next()) {

                        choixProjet->addItem(
                            query.value(1).toString(),
                            query.value(0));
                    }
                }

                query.finish();
            }

            if (!ancienneSelection.isNull()) {

                int index =
                    choixProjet->findData(
                        ancienneSelection);

                if (index > 0) {

                    choixProjet->setCurrentIndex(index);
                }
            }
        }

        if (!erreur.isEmpty()) {

            tableTaches->setRowCount(0);
            for (auto *liste : listesKanban) liste->clear();
            if (boutonAjouterTache) boutonAjouterTache->setEnabled(false);

            messageTaches->setText(
                "Erreur MySQL : " + erreur);

            return;
        }

        chargerListeTaches();
    };

    // ======================================
    // CHANGEMENT DE PROJET
    // ======================================

    connect(
        choixProjet,
        &QComboBox::currentIndexChanged,
        this,
        [=](int) {

            chargerListeTaches();
        });

    // ======================================
    // AJOUTER UNE TACHE
    // ======================================

    for (auto *liste : listesKanban) {
        connect(liste, &QListWidget::itemDoubleClicked, this, [=](QListWidgetItem *item) {
            if (!item || !sessionValide()) return;
            const auto id = item->data(Qt::UserRole).toLongLong();
            if (!peutModifierProjet(choixProjet->currentData().toLongLong())) {
                QMessageBox::information(this, "Tâche — lecture seule", item->text());
                return;
            }
            if (ouvrirFormulaireTache(id)) { chargerListeTaches(); actualiserAccueil(); }
        });
    }
    if (boutonAjouterTache) {

        connect(
            boutonAjouterTache,
            &QPushButton::clicked,
            this,
            [=]() {

                if (ouvrirFormulaireTache(0)) {

                    chargerListeTaches();
                    actualiserAccueil();
                }
            });
    }

    // ======================================
    // FEUILLES DE TEMPS ET APPROBATIONS
    // ======================================

    auto *pageTemps = new TimesheetPage(roleUtilisateur);
    pages->addWidget(pageTemps);
    auto *pageApprobations = new ApprovalPage(roleUtilisateur);
    pages->addWidget(pageApprobations);

    // Module réservé à l'administrateur (US-01).
    if (estAdministrateur) {
        auto *pageUtilisateurs = new QWidget;
        auto *layoutUtilisateurs = new QVBoxLayout(pageUtilisateurs);
        auto *actions = new QHBoxLayout;
        auto *ajouter = new QPushButton("Ajouter un utilisateur");
        auto *modifier = new QPushButton("Modifier / désactiver");
        actions->addWidget(ajouter);
        actions->addWidget(modifier);
        actions->addStretch();
        layoutUtilisateurs->addLayout(actions);
        auto *table = new QTableWidget;
        preparerTable(table, QStringList{"ID", "Prénom", "Nom", "Courriel", "Rôle", "Actif"});
        table->setEditTriggers(QAbstractItemView::NoEditTriggers);
        table->setSelectionBehavior(QAbstractItemView::SelectRows);
        table->setSelectionMode(QAbstractItemView::SingleSelection);
        layoutUtilisateurs->addWidget(table);
        auto *etat = new QLabel;
        etat->setWordWrap(true);
        layoutUtilisateurs->addWidget(etat);
        const int indexUtilisateurs = pages->addWidget(pageUtilisateurs);

        // Revérifier le compte actif avant toute consultation ou mutation.
        auto adminAutorise = [=]() -> bool {
            QSqlQuery q;
            q.prepare("SELECT COUNT(*) FROM utilisateurs WHERE id = ? AND actif = 1 AND role = 'administrateur'");
            q.addBindValue(idConnecte());
            if (!q.exec() || !q.next() || q.value(0).toInt() != 1) {
                QMessageBox::warning(this, "Accès", "Accès administrateur non autorisé.");
                return false;
            }
            return true;
        };
        auto charger = [=]() {
            table->setRowCount(0);
            if (!adminAutorise()) return;
            QSqlQuery q;
            if (!q.exec("SELECT id, prenom, nom, courriel, role, actif FROM utilisateurs ORDER BY id")) {
                etat->setText(q.lastError().text());
                return;
            }
            while (q.next()) {
                int ligne = table->rowCount();
                table->insertRow(ligne);
                for (int i = 0; i < 6; ++i)
                    table->setItem(ligne, i, new QTableWidgetItem(i == 5 ? (q.value(i).toBool() ? "Oui" : "Non") : q.value(i).toString()));
            }
            etat->setText(QString("%1 utilisateur(s)").arg(table->rowCount()));
        };
        auto formulaire = [=](bool edition) {
            if (!adminAutorise()) return;
            qlonglong id = 0;
            if (edition) {
                const int ligne = table->currentRow();
                if (ligne < 0 || !table->item(ligne, 0)) {
                    QMessageBox::information(this, "Utilisateurs", "Sélectionnez un compte.");
                    return;
                }
                id = table->item(ligne, 0)->text().toLongLong();
                if (id == idConnecte()) {
                    QMessageBox::warning(this, "Utilisateurs", "La modification de votre propre compte est bloquée dans ce module.");
                    return;
                }
            }
            QDialog dialogue(this);
            dialogue.setWindowTitle(edition ? "Modifier un utilisateur" : "Ajouter un utilisateur");
            auto *form = new QFormLayout(&dialogue);
            auto *prenom = new QLineEdit;
            auto *nom = new QLineEdit;
            auto *email = new QLineEdit;
            auto *role = new QComboBox;
            role->addItem("Employé", "employe");
            role->addItem("Gestionnaire", "gestionnaire");
            role->addItem("Administrateur", "administrateur");
            auto *actif = new QCheckBox("Compte actif");
            actif->setChecked(true);
            auto *mdp = new QLineEdit;
            mdp->setEchoMode(QLineEdit::Password);
            prenom->setMaxLength(80);
            nom->setMaxLength(80);
            email->setMaxLength(254);
            form->addRow("Prénom", prenom);
            form->addRow("Nom", nom);
            form->addRow("Courriel", email);
            form->addRow("Rôle", role);
            form->addRow("État", actif);
            if (!edition) form->addRow("Mot de passe temporaire", mdp);
            else mdp->hide();
            if (edition) {
                QSqlQuery q;
                q.prepare("SELECT prenom, nom, courriel, role, actif FROM utilisateurs WHERE id = ?");
                q.addBindValue(id);
                if (!q.exec() || !q.next()) {
                    QMessageBox::warning(this, "Utilisateurs", "Compte introuvable.");
                    return;
                }
                prenom->setText(q.value(0).toString());
                nom->setText(q.value(1).toString());
                email->setText(q.value(2).toString());
                role->setCurrentIndex(role->findData(q.value(3).toString()));
                actif->setChecked(q.value(4).toBool());
            }
            auto *boutons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel);
            form->addRow(boutons);
            QObject::connect(boutons, &QDialogButtonBox::rejected, &dialogue, &QDialog::reject);
            QObject::connect(boutons, &QDialogButtonBox::accepted, &dialogue, [&, id, edition]() {
                const QString p = prenom->text().trimmed(), n = nom->text().trimmed(), e = email->text().trimmed().toLower();
                const QRegularExpression format(QStringLiteral(R"(^[^\s@]+@[^\s@]+\.[^\s@]+$)"));
                if (p.isEmpty() || n.isEmpty() || !format.match(e).hasMatch() || role->currentIndex() < 0 ||
                    (!edition && mdp->text().size() < 8)) {
                    QMessageBox::warning(&dialogue, "Validation", "Vérifiez les champs et le mot de passe (8 caractères minimum).");
                    return;
                }
                if (!adminAutorise()) return;
                QSqlQuery q;
                const bool ok = edition
                    ? q.prepare("UPDATE utilisateurs SET prenom=?, nom=?, courriel=?, role=?, actif=? WHERE id=? AND id<>?")
                    : q.prepare("INSERT INTO utilisateurs (prenom,nom,courriel,role,actif,mot_de_passe_hash,doit_changer_mdp) VALUES (?,?,?,?,?,?,1)");
                if (!ok) { QMessageBox::warning(&dialogue, "MySQL", q.lastError().text()); return; }
                q.addBindValue(p); q.addBindValue(n); q.addBindValue(e);
                q.addBindValue(role->currentData()); q.addBindValue(actif->isChecked());
                if (edition) { q.addBindValue(id); q.addBindValue(idConnecte()); }
                else q.addBindValue(LagAuth::nouveauHash(mdp->text()));
                if (!q.exec()) { QMessageBox::warning(&dialogue, "MySQL", q.lastError().text()); return; }
                dialogue.accept();
            });
            if (dialogue.exec() == QDialog::Accepted) { charger(); actualiserAccueil(); }
        };
        connect(ajouter, &QPushButton::clicked, this, [=]() { formulaire(false); });
        connect(modifier, &QPushButton::clicked, this, [=]() { formulaire(true); });

        auto *resetPassword = new QPushButton("Réinitialiser le mot de passe");
        resetPassword->setObjectName("secondaryButton");
        actions->insertWidget(2, resetPassword);

        connect(resetPassword, &QPushButton::clicked, this, [=]() {
            if (!adminAutorise()) return;
            const int ligne = table->currentRow();
            if (ligne < 0 || !table->item(ligne, 0) || !table->item(ligne, 3)) {
                QMessageBox::warning(this, "Utilisateurs", "Sélectionnez un utilisateur.");
                return;
            }
            const qlonglong id = table->item(ligne, 0)->text().toLongLong();
            if (id <= 0) return;

            QDialog dialogue(this);
            dialogue.setWindowTitle("Réinitialiser le mot de passe");
            dialogue.setMinimumWidth(450);
            auto *form = new QFormLayout(&dialogue);
            auto *admin = new QLineEdit;
            auto *mdp = new QLineEdit;
            auto *confirmation = new QLineEdit;
            admin->setEchoMode(QLineEdit::Password);
            mdp->setEchoMode(QLineEdit::Password);
            confirmation->setEchoMode(QLineEdit::Password);
            form->addRow("Compte sélectionné :", new QLabel(table->item(ligne, 3)->text()));
            form->addRow("Mot de passe administrateur :", admin);
            form->addRow("Mot de passe temporaire :", mdp);
            form->addRow("Confirmation :", confirmation);

            auto *boutons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel);
            boutons->button(QDialogButtonBox::Save)->setText("Réinitialiser");
            boutons->button(QDialogButtonBox::Cancel)->setText("Annuler");
            form->addRow(boutons);
            connect(boutons, &QDialogButtonBox::rejected, &dialogue, &QDialog::reject);
            connect(boutons, &QDialogButtonBox::accepted, &dialogue, [&]() {
                if (!adminAutorise()) return;
                if (mdp->text().size() < 8 || mdp->text() != confirmation->text()) {
                    QMessageBox::warning(&dialogue, "Validation", "Vérifiez la confirmation et utilisez au moins 8 caractères.");
                    return;
                }
                QSqlQuery verif;
                verif.prepare("SELECT mot_de_passe_hash FROM utilisateurs WHERE id=? AND actif=1 AND role='administrateur'");
                verif.addBindValue(idConnecte());
                if (!verif.exec() || !verif.next()) {
                    QMessageBox::warning(&dialogue, "Sécurité", "Administrateur non autorisé.");
                    return;
                }
                const QString hashAdmin = verif.value(0).toString();
                verif.finish();
                if (!LagAuth::verifierMotDePasse(admin->text(), hashAdmin)) {
                    QMessageBox::warning(&dialogue, "Sécurité", "Mot de passe administrateur incorrect.");
                    return;
                }
                QSqlQuery q;
                if (!q.prepare("UPDATE utilisateurs AS cible JOIN utilisateurs AS a ON a.id=? "
                               "SET cible.mot_de_passe_hash=?, cible.doit_changer_mdp=1 WHERE cible.id=? "
                               "AND a.actif=1 AND a.role='administrateur' AND a.doit_changer_mdp=0 AND BINARY a.mot_de_passe_hash=BINARY ?")) {
                    QMessageBox::warning(&dialogue, "MySQL", q.lastError().text());
                    return;
                }
                q.addBindValue(idConnecte());
                q.addBindValue(LagAuth::nouveauHash(mdp->text()));
                q.addBindValue(id);
                q.addBindValue(hashAdmin);
                if (!q.exec() || q.numRowsAffected() != 1) {
                    QMessageBox::warning(&dialogue, "Erreur", "Impossible de réinitialiser le mot de passe.");
                    return;
                }
                QMessageBox::information(&dialogue, "Succès", "Mot de passe temporaire enregistré. L’utilisateur devra choisir son mot de passe personnel à sa prochaine connexion.");
                dialogue.accept();
            });
            dialogue.exec();
        });

        connect(boutonUtilisateurs, &QPushButton::clicked, this, [=]() {
            pages->setCurrentIndex(indexUtilisateurs);
            titre->setText("Utilisateurs");
            charger();
        });
    }

    layoutContenu->addWidget(pages, 1);

    principal->addWidget(menu);
    principal->addWidget(contenu, 1);

    // ======================================
    // NAVIGATION
    // ======================================

    connect(
        boutonAccueil,
        &QPushButton::clicked,
        this,
        [=]() {

            pages->setCurrentIndex(0);

            titre->setText("Tableau de bord");

            actualiserAccueil();
        });

    connect(
        boutonProjets,
        &QPushButton::clicked,
        this,
        [=]() {

            pages->setCurrentIndex(1);

            titre->setText(estGestionnaire ? "Projets" : "Mes projets");

            chargerProjets();
        });

    connect(
        boutonTaches,
        &QPushButton::clicked,
        this,
        [=]() {

            pages->setCurrentIndex(2);

            titre->setText(estGestionnaire ? "Tâches" : "Mes tâches");

            chargerChoixProjets();
        });

    connect(
        boutonTemps,
        &QPushButton::clicked,
        this,
        [=]() {

            pages->setCurrentIndex(3);
            pageTemps->refresh(idConnecte());
            titre->setText(estGestionnaire ? "Feuilles de temps" : "Mes feuilles de temps");
        });

    // APPROBATIONS : gestionnaire et administrateur

    connect(
        boutonApprobations,
        &QPushButton::clicked,
        this,
        [=]() {

            if (!estGestionnaire || !sessionValide()) { refusModification(); return; }
            pages->setCurrentIndex(4);
            pageApprobations->refresh(idConnecte());
            titre->setText("Approbations");
        });

    // ======================================
    // DECONNEXION
    // ======================================

    connect(
        boutonDeconnexion,
        &QPushButton::clicked,
        this,
        [this]() {

            auto reponse = QMessageBox::question(
                this,
                "Déconnexion",
                "Voulez-vous vraiment "
                "vous déconnecter ?",
                QMessageBox::Yes |
                QMessageBox::No,
                QMessageBox::No);

            if (reponse != QMessageBox::Yes) {
                return;
            }

            auto *fenetreConnexion =
                new AuthWindow();

            fenetreConnexion->setAttribute(
                Qt::WA_DeleteOnClose);

            fenetreConnexion->show();

            this->close();
        });

    // ======================================
    // APPARENCE
    // ======================================

    setStyleSheet(R"(
        QWidget#dashboardRoot {
            background-color: #F3F6FB;
            font-family: Arial;
            font-size: 14px;
            color: #253247;
        }

        QFrame#sidebar {
            background-color: #12366E;
        }

        QLabel#logo {
            color: white;
            font-size: 28px;
            font-weight: bold;
        }

        QLabel#menuSubtitle {
            color: #D4E1F5;
            font-size: 12px;
        }

        QPushButton#menuButton {
            background-color: transparent;
            color: white;
            text-align: left;
            border: none;
            border-radius: 7px;
            padding-left: 15px;
        }

        QPushButton#menuButton:hover {
            background-color: #245AA2;
        }

        QPushButton#logoutButton {
            background-color: white;
            color: #12366E;
            border: none;
            border-radius: 7px;
            font-weight: bold;
        }

        QFrame#mainContent {
            background-color: #F3F6FB;
        }

        QLabel#roleGreeting {
            color: #153E7E;
            font-size: 15px;
            font-weight: bold;
            background-color: #E8EEF8;
            border-radius: 7px;
            padding: 9px 15px;
        }

        QLabel#pageTitle {
            font-size: 28px;
            font-weight: bold;
            color: #203A60;
        }

        QLabel#description {
            color: #657286;
        }

        QLabel#sectionTitle {
            font-size: 20px;
            font-weight: bold;
            color: #303846;
        }

        QFrame#statCard {
            background-color: white;
            border: 1px solid #DCE4F0;
            border-radius: 12px;
            min-height: 90px;
        }

        QFrame#statCard[typeCarte="projets"] {
            background-color: #E8F0FE;
            border: 1px solid #A8C6F2;
        }

        QFrame#statCard[typeCarte="taches"] {
            background-color: #EEF8ED;
            border: 1px solid #B8DDB8;
        }

        QFrame#statCard[typeCarte="heures"] {
            background-color: #FFF4E9;
            border: 1px solid #EFD1A9;
        }

        QLabel#statLabel {
            color: #657286;
            font-size: 15px;
        }

        QLabel#statValue {
            color: #153E7E;
            font-size: 21px;
            font-weight: bold;
        }

        QPushButton#primaryButton {
            background-color: #245AA2;
            color: white;
            border: none;
            border-radius: 7px;
            padding: 10px 18px;
            font-weight: bold;
        }

        QPushButton#primaryButton:hover {
            background-color: #12366E;
        }

        QPushButton#primaryButton:disabled {
            background-color: #A8BACF;
            color: #EDF2F8;
        }

        QPushButton#secondaryButton {
            background-color: #E8EEF8;
            color: #12366E;
            border: 1px solid #B9CAE2;
            border-radius: 7px;
            padding: 5px 8px;
            font-weight: bold;
        }

        QPushButton#dangerButton {
            background-color: #B43A3A;
            color: white;
            border: none;
            border-radius: 7px;
            padding: 5px 8px;
            font-weight: bold;
        }

        QPushButton#secondaryButton:disabled,
        QPushButton#dangerButton:disabled {
            background-color: #E7EAF0;
            color: #9AA5B5;
            border: 1px solid #D6DCE5;
        }

        QTableWidget {
            background-color: white;
            alternate-background-color: #F4F7FC;
            border: 1px solid #DCE4F0;
            border-radius: 8px;
            gridline-color: #E5EAF2;
        }

        QHeaderView::section {
            background-color: #E8EEF8;
            color: #203A60;
            font-weight: bold;
            padding: 10px;
            border: none;
        }
    )");

    // L'identifiant de l'employe est ajoute
    // par AuthWindow apres la construction.

    QTimer::singleShot(
        0,
        this,
        [=]() {

            actualiserAccueil();
        });
}
