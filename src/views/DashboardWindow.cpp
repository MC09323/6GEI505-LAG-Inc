
#include "DashboardWindow.h"
#include "AuthWindow.h"

#include <QAbstractItemView>
#include <QBrush>
#include <QColor>
#include <QComboBox>
#include <QDate>
#include <QDateEdit>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QStringList>
#include <QStackedWidget>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTextEdit>
#include <QVBoxLayout>

// Constructeur de compatibilite
DashboardWindow::DashboardWindow(QWidget *parent)
    : DashboardWindow(QString(), QStringLiteral("employe"), parent)
{
}

// Constructeur avec le role de l'utilisateur
DashboardWindow::DashboardWindow(
    const QString &prenomUtilisateur,
    const QString &roleUtilisateur,
    QWidget *parent)
    : QWidget(parent)
{
    const bool estGestionnaire =
        roleUtilisateur.trimmed().toLower() == "gestionnaire";

    setWindowTitle("LAG Inc. - Tableau de bord");
    resize(1200, 750);
    setMinimumSize(900, 600);
    setObjectName("dashboardRoot");

    // STRUCTURE PRINCIPALE
    auto *principal = new QHBoxLayout(this);
    principal->setContentsMargins(0, 0, 0, 0);
    principal->setSpacing(0);

    // MENU A GAUCHE
    auto *menu = new QFrame;
    menu->setObjectName("sidebar");
    menu->setFixedWidth(230);

    auto *layoutMenu = new QVBoxLayout(menu);
    layoutMenu->setContentsMargins(15, 25, 15, 20);
    layoutMenu->setSpacing(12);

    auto *logo = new QLabel("LAG Inc.");
    logo->setObjectName("logo");

    auto *sousTitre =
        new QLabel("Gestion de projets et du temps");
    sousTitre->setObjectName("menuSubtitle");
    sousTitre->setWordWrap(true);

    layoutMenu->addWidget(logo);
    layoutMenu->addWidget(sousTitre);
    layoutMenu->addSpacing(35);

    auto *boutonAccueil = new QPushButton("Accueil");
    auto *boutonProjets = new QPushButton("Projets");
    auto *boutonTaches = new QPushButton("Tâches");
    auto *boutonTemps = new QPushButton("Feuilles de temps");
    auto *boutonApprobations = new QPushButton("Approbations");
    auto *boutonDeconnexion = new QPushButton("Déconnexion");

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

    layoutMenu->addStretch();

    // BOUTON DECONNEXION ACTIVE
    boutonDeconnexion->setObjectName("logoutButton");
    boutonDeconnexion->setMinimumHeight(45);
    boutonDeconnexion->setEnabled(true);
    layoutMenu->addWidget(boutonDeconnexion);

    // Approbations seulement pour le gestionnaire
    boutonApprobations->setVisible(estGestionnaire);

    // CONTENU PRINCIPAL
    auto *contenu = new QFrame;
    contenu->setObjectName("mainContent");

    auto *layoutContenu = new QVBoxLayout(contenu);
    layoutContenu->setContentsMargins(35, 30, 35, 30);
    layoutContenu->setSpacing(20);

    auto *titre = new QLabel("Tableau de bord");
    titre->setObjectName("pageTitle");

    auto *description = new QLabel(
        "Bienvenue dans votre espace de gestion LAG Inc.");
    description->setObjectName("description");

    // AFFICHER LE ROLE
    auto *salutation = new QLabel(
        QString("Bonjour, %1")
            .arg(estGestionnaire ? "Gestionnaire" : "Employé"));

    salutation->setObjectName("roleGreeting");
    salutation->setAlignment(Qt::AlignRight);

    if (!prenomUtilisateur.trimmed().isEmpty()) {
        salutation->setToolTip(
            "Compte : " + prenomUtilisateur);
    }

    layoutContenu->addWidget(salutation);
    layoutContenu->addWidget(titre);
    layoutContenu->addWidget(description);

    auto *pages = new QStackedWidget;

    // ========================================
    // PAGE ACCUEIL
    // ========================================

    auto *accueil = new QWidget;
    auto *layoutAccueil = new QVBoxLayout(accueil);
    layoutAccueil->setSpacing(22);

    auto *resume = new QLabel(
        estGestionnaire
            ? "Vue d'ensemble des projets"
            : "Vue d'ensemble de mes activités");

    resume->setObjectName("sectionTitle");
    layoutAccueil->addWidget(resume);

    // CARTES STATISTIQUES
    auto *cartes = new QHBoxLayout;
    cartes->setSpacing(15);

    auto creerCarte = [](
        const QString &nom,
        const QString &valeur,
        const QString &couleur,
        QLabel *&etiquetteValeur) {

        auto *carte = new QFrame;
        carte->setObjectName("statCard");
        carte->setProperty("typeCarte", couleur);

        auto *layout = new QVBoxLayout(carte);
        layout->setContentsMargins(20, 20, 20, 20);
        layout->setSpacing(10);

        auto *titreCarte = new QLabel(nom);
        titreCarte->setObjectName("statLabel");
        titreCarte->setAlignment(Qt::AlignCenter);
        titreCarte->setWordWrap(true);

        etiquetteValeur = new QLabel(valeur);
        etiquetteValeur->setObjectName("statValue");
        etiquetteValeur->setAlignment(Qt::AlignCenter);

        layout->addWidget(titreCarte);
        layout->addWidget(etiquetteValeur);
        layout->addStretch();

        return carte;
    };

    QLabel *nombreProjets = nullptr;
    QLabel *nombreTaches = nullptr;
    QLabel *nombreHeures = nullptr;

    cartes->addWidget(creerCarte(
        estGestionnaire ? "Projets actifs" : "Mes projets",
        "—", "projets", nombreProjets));

    cartes->addWidget(creerCarte(
        estGestionnaire ? "Tâches en cours" : "Mes tâches",
        "—", "taches", nombreTaches));

    cartes->addWidget(creerCarte(
        "Heures cette semaine",
        "—", "heures", nombreHeures));

    layoutAccueil->addLayout(cartes);

    // PROJETS OU ACTIVITES RECENTES
    auto *titreRecents = new QLabel(
        estGestionnaire
            ? "Projets récents"
            : "Mes activités récentes");

    titreRecents->setObjectName("sectionTitle");
    layoutAccueil->addWidget(titreRecents);

    auto *tableRecents = new QTableWidget;
    tableRecents->setColumnCount(3);

    tableRecents->setHorizontalHeaderLabels(
        estGestionnaire
            ? QStringList{"Code", "Nom", "Statut"}
            : QStringList{"Projet", "Tâche", "Statut"});

    tableRecents->horizontalHeader()->setSectionResizeMode(
        QHeaderView::Stretch);

    tableRecents->verticalHeader()->setVisible(false);

    tableRecents->setEditTriggers(
        QAbstractItemView::NoEditTriggers);

    tableRecents->setSelectionBehavior(
        QAbstractItemView::SelectRows);

    tableRecents->setAlternatingRowColors(true);
    tableRecents->setMaximumHeight(245);

    layoutAccueil->addWidget(tableRecents);

    auto *messageAccueil = new QLabel;
    messageAccueil->setObjectName("description");
    messageAccueil->setWordWrap(true);

    layoutAccueil->addWidget(messageAccueil);
    layoutAccueil->addStretch();

    pages->addWidget(accueil);

    // ========================================
    // ACTUALISER L'ACCUEIL DEPUIS MYSQL
    // ========================================

    auto actualiserAccueil = [=]() {

        tableRecents->setRowCount(0);

        // Tables de taches et de temps non disponibles
        nombreTaches->setText("—");
        nombreHeures->setText("—");

        // TABLEAU DE BORD EMPLOYE
        if (!estGestionnaire) {

            nombreProjets->setText("—");

            messageAccueil->setText(
                "Les informations personnelles apparaîtront "
                "après la liaison des projets, tâches et heures "
                "à chaque employé.");

            return;
        }

        // TABLEAU DE BORD GESTIONNAIRE
        QSqlDatabase db = QSqlDatabase::database();

        if (!db.isValid() || !db.isOpen()) {

            nombreProjets->setText("—");

            messageAccueil->setText(
                "Connexion MySQL indisponible.");

            return;
        }

        // COMPTER LES PROJETS ACTIFS
        QSqlQuery compteur(db);

        if (!compteur.exec(
                "SELECT COUNT(*) FROM projets "
                "WHERE statut = 'en_cours'") ||
            !compteur.next()) {

            nombreProjets->setText("—");

            messageAccueil->setText(
                "Erreur MySQL : "
                + compteur.lastError().text());

            return;
        }

        nombreProjets->setText(
            compteur.value(0).toString());

        compteur.finish();

        // CHARGER LES PROJETS RECENTS
        QSqlQuery recents(db);

        if (!recents.exec(
                "SELECT id, nom, statut FROM projets "
                "ORDER BY id DESC LIMIT 5")) {

            messageAccueil->setText(
                "Erreur MySQL : "
                + recents.lastError().text());

            return;
        }

        while (recents.next()) {

            const int ligne = tableRecents->rowCount();
            tableRecents->insertRow(ligne);

            const qlonglong id =
                recents.value(0).toLongLong();

            const QString statut =
                recents.value(2).toString();

            QString statutAffiche = "En attente";

            if (statut == "en_cours") {
                statutAffiche = "En cours";
            } else if (statut == "termine") {
                statutAffiche = "Terminé";
            }

            tableRecents->setItem(
                ligne,
                0,
                new QTableWidgetItem(
                    QString("PRJ-%1")
                        .arg(id, 3, 10, QChar('0'))));

            tableRecents->setItem(
                ligne,
                1,
                new QTableWidgetItem(
                    recents.value(1).toString()));

            auto *celluleStatut =
                new QTableWidgetItem(statutAffiche);

            if (statut == "en_cours") {

                celluleStatut->setBackground(
                    QBrush(QColor("#D9F2DB")));

            } else if (statut == "en_attente") {

                celluleStatut->setBackground(
                    QBrush(QColor("#FFF0CC")));
            }

            tableRecents->setItem(
                ligne, 2, celluleStatut);
        }

        messageAccueil->setText(
            "Tâches et heures : en attente "
            "des tables MySQL correspondantes.");
    };

    // ========================================
    // PAGE PROJETS
    // ========================================

    auto *pageProjets = new QWidget;

    auto *layoutProjets =
        new QVBoxLayout(pageProjets);

    layoutProjets->setContentsMargins(0, 10, 0, 0);
    layoutProjets->setSpacing(18);

    auto *ligneProjets = new QHBoxLayout;

    auto *titreProjets =
        new QLabel("Liste des projets");

    titreProjets->setObjectName("sectionTitle");

    auto *boutonNouveau =
        new QPushButton("+ Nouveau projet");

    boutonNouveau->setObjectName("primaryButton");
    boutonNouveau->setMinimumHeight(42);

    auto *boutonModifier = new QPushButton("Modifier");
    boutonModifier->setObjectName("secondaryButton");
    boutonModifier->setMinimumHeight(42);
    boutonModifier->setEnabled(false);

    auto *boutonSupprimer = new QPushButton("Supprimer");
    boutonSupprimer->setObjectName("dangerButton");
    boutonSupprimer->setMinimumHeight(42);
    boutonSupprimer->setEnabled(false);

    // Gestionnaire seulement
    boutonNouveau->setVisible(estGestionnaire);
    boutonModifier->setVisible(estGestionnaire);
    boutonSupprimer->setVisible(estGestionnaire);

    ligneProjets->addWidget(titreProjets);
    ligneProjets->addStretch();
    ligneProjets->addWidget(boutonNouveau);
    ligneProjets->addWidget(boutonModifier);
    ligneProjets->addWidget(boutonSupprimer);

    layoutProjets->addLayout(ligneProjets);

    // TABLEAU DES PROJETS
    auto *tableProjets = new QTableWidget;
    tableProjets->setColumnCount(6);

    tableProjets->setHorizontalHeaderLabels({
        "ID", "Nom", "Description",
        "Début", "Fin", "Statut"
    });

    tableProjets->horizontalHeader()->setSectionResizeMode(
        QHeaderView::Stretch);

    tableProjets->setSelectionBehavior(
        QAbstractItemView::SelectRows);

    tableProjets->setSelectionMode(
        QAbstractItemView::SingleSelection);

    tableProjets->setEditTriggers(
        QAbstractItemView::NoEditTriggers);

    tableProjets->setAlternatingRowColors(true);
    tableProjets->verticalHeader()->setVisible(false);

    layoutProjets->addWidget(tableProjets);

    auto *messageProjets = new QLabel;
    messageProjets->setObjectName("description");
    messageProjets->setWordWrap(true);

    layoutProjets->addWidget(messageProjets);

    pages->addWidget(pageProjets);

    // ========================================
    // CHARGER LES PROJETS DE MYSQL
    // ========================================

    auto chargerProjets = [=]() {

        tableProjets->setRowCount(0);

        if (!estGestionnaire) {

            messageProjets->setText(
                "La liste de vos projets sera disponible "
                "après l'association employé-projet.");

            return;
        }

        QSqlDatabase db = QSqlDatabase::database();

        if (!db.isValid() || !db.isOpen()) {

            messageProjets->setText(
                "Connexion MySQL indisponible. "
                "Vérifiez la connexion dans main.cpp.");

            return;
        }

        QSqlQuery query(db);

        if (!query.exec(
                "SELECT id, nom, description, "
                "date_debut, date_fin, statut "
                "FROM projets ORDER BY id DESC")) {

            messageProjets->setText(
                "Erreur MySQL : "
                + query.lastError().text());

            return;
        }

        while (query.next()) {

            int ligne = tableProjets->rowCount();
            tableProjets->insertRow(ligne);

            for (int colonne = 0;
                 colonne < 6; ++colonne) {

                QString valeur =
                    query.value(colonne).toString();

                auto *cellule =
                    new QTableWidgetItem(valeur);

                tableProjets->setItem(
                    ligne, colonne, cellule);
            }
        }

        messageProjets->setText(
            QString("%1 projet(s) enregistré(s).")
                .arg(tableProjets->rowCount()));
    };

    // ACTIVER LES BOUTONS APRES SELECTION
    connect(
        tableProjets,
        &QTableWidget::itemSelectionChanged,
        this,
        [=]() {

            bool selection =
                estGestionnaire &&
                tableProjets->selectionModel()
                    ->hasSelection();

            boutonModifier->setEnabled(selection);
            boutonSupprimer->setEnabled(selection);
        });

    // ========================================
    // FORMULAIRE CREER / MODIFIER
    // ========================================

    auto ouvrirFormulaire =
        [=](bool modification, qlonglong idProjet) {

        if (!estGestionnaire) {
            return;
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

        // NOM
        auto *champNom = new QLineEdit;
        champNom->setPlaceholderText("Nom du projet");
        champNom->setMaxLength(150);

        // DESCRIPTION
        auto *champDescription = new QTextEdit;
        champDescription->setPlaceholderText(
            "Description du projet");
        champDescription->setMaximumHeight(100);

        // DATE DE DEBUT
        auto *dateDebut = new QDateEdit;
        dateDebut->setCalendarPopup(true);
        dateDebut->setDisplayFormat("yyyy-MM-dd");
        dateDebut->setDate(QDate::currentDate());

        // DATE DE FIN
        auto *dateFin = new QDateEdit;
        dateFin->setCalendarPopup(true);
        dateFin->setDisplayFormat("yyyy-MM-dd");

        dateFin->setDate(
            QDate::currentDate().addDays(7));

        // STATUT
        auto *champStatut = new QComboBox;

        champStatut->addItem(
            "En attente", "en_attente");

        champStatut->addItem(
            "En cours", "en_cours");

        champStatut->addItem(
            "Terminé", "termine");

        // REMPLIR POUR MODIFICATION
        if (modification) {

            int ligne = tableProjets->currentRow();

            if (ligne < 0 ||
                !tableProjets->item(ligne, 1)) {
                return;
            }

            champNom->setText(
                tableProjets->item(ligne, 1)->text());

            champDescription->setPlainText(
                tableProjets->item(ligne, 2)->text());

            QDate debut = QDate::fromString(
                tableProjets->item(ligne, 3)->text(),
                "yyyy-MM-dd");

            QDate fin = QDate::fromString(
                tableProjets->item(ligne, 4)->text(),
                "yyyy-MM-dd");

            if (debut.isValid()) {
                dateDebut->setDate(debut);
            }

            if (fin.isValid()) {
                dateFin->setDate(fin);
            }

            int indexStatut = champStatut->findData(
                tableProjets->item(ligne, 5)->text());

            if (indexStatut >= 0) {
                champStatut->setCurrentIndex(indexStatut);
            }
        }

        formulaire->addRow("Nom :", champNom);

        formulaire->addRow(
            "Description :", champDescription);

        formulaire->addRow(
            "Date de début :", dateDebut);

        formulaire->addRow(
            "Date de fin :", dateFin);

        formulaire->addRow(
            "Statut :", champStatut);

        // BOUTONS ENREGISTRER / ANNULER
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

                QString nom =
                    champNom->text().trimmed();

                QString desc =
                    champDescription
                        ->toPlainText().trimmed();

                if (nom.isEmpty()) {

                    QMessageBox::warning(
                        &dialogue,
                        "Erreur",
                        "Veuillez saisir le nom du projet.");

                    return;
                }

                if (dateFin->date() < dateDebut->date()) {

                    QMessageBox::warning(
                        &dialogue,
                        "Erreur",
                        "La date de fin doit être "
                        "postérieure ou égale à "
                        "la date de début.");

                    return;
                }

                QSqlDatabase db =
                    QSqlDatabase::database();

                if (!db.isValid() || !db.isOpen()) {

                    QMessageBox::critical(
                        &dialogue,
                        "Erreur MySQL",
                        "La connexion MySQL "
                        "n'est pas ouverte.");

                    return;
                }

                QSqlQuery query(db);
                bool prepareOk = false;

                if (modification) {

                    prepareOk = query.prepare(
                        "UPDATE projets SET "
                        "nom = ?, description = ?, "
                        "date_debut = ?, date_fin = ?, "
                        "statut = ? WHERE id = ?");

                } else {

                    prepareOk = query.prepare(
                        "INSERT INTO projets "
                        "(nom, description, "
                        "date_debut, date_fin, statut) "
                        "VALUES (?, ?, ?, ?, ?)");
                }

                if (!prepareOk) {

                    QMessageBox::critical(
                        &dialogue,
                        "Erreur SQL",
                        "Préparation impossible :\n"
                        + query.lastError().text());

                    return;
                }

                query.addBindValue(nom);
                query.addBindValue(desc);

                query.addBindValue(
                    dateDebut->date()
                        .toString("yyyy-MM-dd"));

                query.addBindValue(
                    dateFin->date()
                        .toString("yyyy-MM-dd"));

                query.addBindValue(
                    champStatut->currentData().toString());

                if (modification) {
                    query.addBindValue(idProjet);
                }

                if (!query.exec()) {

                    QMessageBox::critical(
                        &dialogue,
                        "Erreur MySQL",
                        query.lastError().text());

                    return;
                }

                QMessageBox::information(
                    &dialogue,
                    "Succès",
                    modification
                        ? "Projet modifié avec succès !"
                        : "Projet enregistré avec succès !");

                dialogue.accept();
            });

        if (dialogue.exec() == QDialog::Accepted) {

            chargerProjets();
            actualiserAccueil();
        }
    };

    // ========================================
    // BOUTON NOUVEAU PROJET
    // ========================================

    connect(
        boutonNouveau,
        &QPushButton::clicked,
        this,
        [=]() {
            ouvrirFormulaire(false, 0);
        });

    // ========================================
    // BOUTON MODIFIER
    // ========================================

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

            bool ok = false;

            qlonglong id =
                tableProjets->item(ligne, 0)
                    ->text().toLongLong(&ok);

            if (!ok) {
                return;
            }

            ouvrirFormulaire(true, id);
        });

    // ========================================
    // BOUTON SUPPRIMER
    // ========================================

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

            bool ok = false;

            qlonglong id =
                tableProjets->item(ligne, 0)
                    ->text().toLongLong(&ok);

            if (!ok) {
                return;
            }

            QString nom =
                tableProjets->item(ligne, 1)->text();

            auto reponse = QMessageBox::question(
                this,
                "Confirmer la suppression",
                QString(
                    "Voulez-vous vraiment supprimer "
                    "le projet « %1 » ?").arg(nom),
                QMessageBox::Yes | QMessageBox::No,
                QMessageBox::No);

            if (reponse != QMessageBox::Yes) {
                return;
            }

            QSqlDatabase db =
                QSqlDatabase::database();

            if (!db.isValid() || !db.isOpen()) {

                QMessageBox::critical(
                    this,
                    "Erreur MySQL",
                    "La connexion MySQL n'est pas ouverte.");

                return;
            }

            QSqlQuery query(db);

            if (!query.prepare(
                "DELETE FROM projets WHERE id = ?")) {

                QMessageBox::critical(
                    this,
                    "Erreur SQL",
                    query.lastError().text());

                return;
            }

            query.addBindValue(id);

            if (!query.exec()) {

                QMessageBox::critical(
                    this,
                    "Erreur MySQL",
                    query.lastError().text());

                return;
            }

            QMessageBox::information(
                this,
                "Succès",
                "Projet supprimé avec succès !");

            chargerProjets();
            actualiserAccueil();
        });

    // ========================================
    // AUTRES PAGES
    // ========================================

    auto creerPage = [](const QString &texte) {

        auto *page = new QWidget;
        auto *layout = new QVBoxLayout(page);

        auto *message = new QLabel(texte);
        message->setObjectName("sectionTitle");
        message->setAlignment(Qt::AlignCenter);

        layout->addWidget(message);

        return page;
    };

    pages->addWidget(
        creerPage("Gestion des tâches"));

    pages->addWidget(
        creerPage("Gestion des feuilles de temps"));

    pages->addWidget(
        creerPage("Approbation des feuilles de temps"));

    layoutContenu->addWidget(pages, 1);

    principal->addWidget(menu);
    principal->addWidget(contenu, 1);

    // ========================================
    // NAVIGATION
    // ========================================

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
            titre->setText("Projets");
            chargerProjets();
        });

    connect(
        boutonTaches,
        &QPushButton::clicked,
        this,
        [=]() {

            pages->setCurrentIndex(2);
            titre->setText("Tâches");
        });

    connect(
        boutonTemps,
        &QPushButton::clicked,
        this,
        [=]() {

            pages->setCurrentIndex(3);
            titre->setText("Feuilles de temps");
        });

    connect(
        boutonApprobations,
        &QPushButton::clicked,
        this,
        [=]() {

            pages->setCurrentIndex(4);
            titre->setText("Approbations");
        });

    // CHARGER LES STATISTIQUES AU DEMARRAGE
    actualiserAccueil();

    // ========================================
    // DECONNEXION FONCTIONNELLE
    // ========================================

    connect(
        boutonDeconnexion,
        &QPushButton::clicked,
        this,
        [this]() {

            auto reponse = QMessageBox::question(
                this,
                "Déconnexion",
                "Voulez-vous vraiment vous déconnecter ?",
                QMessageBox::Yes | QMessageBox::No,
                QMessageBox::No);

            if (reponse != QMessageBox::Yes) {
                return;
            }

            // Revenir a la fenetre de connexion
            auto *fenetreConnexion = new AuthWindow();

            fenetreConnexion->setAttribute(
                Qt::WA_DeleteOnClose);

            fenetreConnexion->show();

            // Fermer le tableau de bord
            this->close();
        });

    // ========================================
    // APPARENCE
    // ========================================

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
            min-height: 130px;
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

        QPushButton#secondaryButton {
            background-color: #E8EEF8;
            color: #12366E;
            border: 1px solid #B9CAE2;
            border-radius: 7px;
            padding: 10px 14px;
            font-weight: bold;
        }

        QPushButton#dangerButton {
            background-color: #B43A3A;
            color: white;
            border: none;
            border-radius: 7px;
            padding: 10px 14px;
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
}
