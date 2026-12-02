#include "ProjectTemplates.h"

#include <QAbstractItemView>
#include <QComboBox>
#include <QDate>
#include <QDateEdit>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHash>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QList>
#include <QMessageBox>
#include <QPushButton>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVariant>
#include <QStringList>
#include <QVBoxLayout>

namespace {

bool autorise(qlonglong id, bool admin)
{
    QSqlQuery q;

    q.prepare(
        "SELECT COUNT(*) FROM utilisateurs "
        "WHERE id=? AND actif=1 AND role=?");

    q.addBindValue(id);

    q.addBindValue(
        admin ? "administrateur" : "gestionnaire");

    return q.exec() &&
           q.next() &&
           q.value(0).toInt() == 1;
}

void erreur(QWidget *parent, const QString &message)
{
    QMessageBox::warning(
        parent, "Modèles de projets", message);
}

QDate lireDate(const QVariant &v)
{
    const QDate date = v.toDate();

    return date.isValid()
        ? date
        : QDate::fromString(v.toString(), Qt::ISODate);
}

}

// ==========================================
// INTERFACE DES MODELES DE PROJETS
// ==========================================

bool ouvrirModelesProjets(
    QWidget *parent,
    qlonglong utilisateurId,
    bool administrateur)
{
    if (!autorise(utilisateurId, administrateur)) {
        erreur(parent, "Accès non autorisé.");
        return false;
    }

    QSqlDatabase db = QSqlDatabase::database();

    if (!db.isValid() || !db.isOpen()) {
        erreur(parent, "Connexion MySQL indisponible.");
        return false;
    }

    QDialog dialogue(parent);

    dialogue.setWindowTitle("Modèles de projets");
    dialogue.resize(850, 500);

    auto *layout = new QVBoxLayout(&dialogue);

    auto *titre = new QLabel("Gestion des modèles de projets");

    titre->setObjectName("sectionTitle");

    layout->addWidget(titre);

    auto *info = new QLabel(
        "Enregistrez la structure d'un projet, puis "
        "réutilisez-la pour créer un projet indépendant.");

    info->setWordWrap(true);

    layout->addWidget(info);

    auto *source = new QComboBox;

    source->addItem(
        "Sélectionner un projet source", QVariant());

    auto *sauver = new QPushButton(
        "Enregistrer comme modèle");

    sauver->setObjectName("primaryButton");

    auto *ligne = new QHBoxLayout;

    ligne->addWidget(source, 1);
    ligne->addWidget(sauver);

    layout->addLayout(ligne);

    auto *table = new QTableWidget(0, 5);

    table->setHorizontalHeaderLabels({
        "ID",
        "Modèle",
        "Projet d'origine",
        "Tâches",
        "Budget (h)"
    });

    table->setColumnHidden(0, true);

    table->horizontalHeader()->setSectionResizeMode(
        QHeaderView::Stretch);

    table->setSelectionBehavior(
        QAbstractItemView::SelectRows);

    table->setSelectionMode(
        QAbstractItemView::SingleSelection);

    table->setEditTriggers(
        QAbstractItemView::NoEditTriggers);

    table->setAlternatingRowColors(true);

    layout->addWidget(table, 1);

    auto *dupliquer = new QPushButton(
        "Créer un projet à partir du modèle");

    auto *supprimer = new QPushButton(
        "Supprimer le modèle");

    auto *fermer = new QPushButton("Fermer");

    dupliquer->setObjectName("primaryButton");
    supprimer->setObjectName("dangerButton");

    auto *actions = new QHBoxLayout;

    actions->addWidget(dupliquer);
    actions->addWidget(supprimer);
    actions->addStretch();
    actions->addWidget(fermer);

    layout->addLayout(actions);

    bool projetCree = false;

    // Vérification des droits d'accès

    auto verifier = [&]() {

        if (autorise(utilisateurId, administrateur))
            return true;

        erreur(
            &dialogue,
            "Session non autorisée. Reconnectez-vous.");

        return false;
    };

    // ==========================================
    // CHARGEMENT DES PROJETS ET DES MODELES
    // ==========================================

    auto charger = [&]() {

        table->setRowCount(0);

        source->clear();

        source->addItem(
            "Sélectionner un projet source",
            QVariant());

        if (!verifier())
            return;

        QSqlQuery p(db);

        p.prepare(
            QString(
                "SELECT id, code, nom FROM projets")
            + (administrateur
                ? ""
                : " WHERE gestionnaire_id=?")
            + " ORDER BY nom");

        if (!administrateur)
            p.addBindValue(utilisateurId);

        if (!p.exec()) {
            erreur(&dialogue, p.lastError().text());
            return;
        }

        while (p.next()) {

            source->addItem(
                p.value(1).toString()
                + " — "
                + p.value(2).toString(),
                p.value(0));
        }

        p.finish();

        QSqlQuery q(db);

        q.prepare(
            QString(
                "SELECT id, nom, projet_origine, "
                "nombre_taches, budget_heures "
                "FROM modeles_projets")
            + (administrateur
                ? ""
                : " WHERE cree_par=?")
            + " ORDER BY nom, id");

        if (!administrateur)
            q.addBindValue(utilisateurId);

        if (!q.exec()) {
            erreur(&dialogue, q.lastError().text());
            return;
        }

        while (q.next()) {

            const int row = table->rowCount();

            table->insertRow(row);

            for (int i = 0; i < 5; ++i) {

                table->setItem(
                    row, i,
                    new QTableWidgetItem(
                        q.value(i).toString()));
            }
        }
    };

    auto selection = [&]() -> qlonglong {

        const int row = table->currentRow();

        return row >= 0 && table->item(row, 0)
            ? table->item(row, 0)->text().toLongLong()
            : 0;
    };

    QObject::connect(
        fermer,
        &QPushButton::clicked,
        &dialogue,
        &QDialog::accept);

    // ==========================================
    // ENREGISTRER UN PROJET COMME MODELE
    // ==========================================

    QObject::connect(
        sauver,
        &QPushButton::clicked,
        &dialogue,
        [&]() {

        if (!verifier())
            return;

        const qlonglong id =
            source->currentData().toLongLong();

        if (id <= 0) {
            erreur(
                &dialogue,
                "Sélectionnez un projet source.");
            return;
        }

        bool ok = false;

        const QString nom = QInputDialog::getText(
            &dialogue,
            "Nouveau modèle",
            "Nom du modèle :",
            QLineEdit::Normal,
            QString(),
            &ok).trimmed();

        if (!ok)
            return;

        if (nom.isEmpty() || nom.size() > 150) {

            erreur(
                &dialogue,
                "Le nom doit contenir de 1 à 150 caractères.");

            return;
        }

        if (!verifier())
            return;

        if (!db.transaction()) {
            erreur(&dialogue, db.lastError().text());
            return;
        }

        auto echec = [&](const QString &msg) {
            db.rollback();
            erreur(&dialogue, msg);
        };

        QSqlQuery p(db);

        p.prepare(
            QString(
                "SELECT code, nom, description, "
                "budget_heures, date_debut, date_fin "
                "FROM projets WHERE id=?")
            + (administrateur
                ? ""
                : " AND gestionnaire_id=?")
            + " FOR UPDATE");

        p.addBindValue(id);

        if (!administrateur)
            p.addBindValue(utilisateurId);

        if (!p.exec() || !p.next()) {

            echec("Projet introuvable ou non autorisé.");

            return;
        }

        const QString origine =
            p.value(0).toString()
            + " — "
            + p.value(1).toString();

        const QString description =
            p.value(2).toString();

        const QVariant budget = p.value(3);

        const QDate debut = lireDate(p.value(4));
        const QDate fin = lireDate(p.value(5));

        p.finish();

        if (!debut.isValid() ||
            !fin.isValid() ||
            fin < debut) {

            echec("Dates du projet source invalides.");

            return;
        }

        // Enregistrement des tâches au format JSON

        QJsonArray taches;

        QSqlQuery t(db);

        t.prepare(
            "SELECT id, parent_id, titre, description, "
            "heures_estimees, date_echeance "
            "FROM taches WHERE projet_id=? ORDER BY id");

        t.addBindValue(id);

        if (!t.exec()) {
            echec(t.lastError().text());
            return;
        }

        while (t.next()) {

            QJsonObject item;

            item.insert(
                "id",
                t.value(0).toString());

            item.insert(
                "parent",
                t.value(1).isNull()
                    ? QString()
                    : t.value(1).toString());

            item.insert(
                "titre",
                t.value(2).toString());

            item.insert(
                "description",
                t.value(3).toString());

            item.insert(
                "heures",
                t.value(4).toString());

            const QDate echeance =
                lireDate(t.value(5));

            if (echeance.isValid()) {

                item.insert(
                    "decalage",
                    static_cast<int>(
                        debut.daysTo(echeance)));
            }

            taches.append(item);
        }

        t.finish();

        QSqlQuery insert(db);

        // Compatible avec MySQL et QODBC

        insert.prepare(
            "INSERT INTO modeles_projets "
            "(nom, cree_par, projet_origine, description, "
            "budget_heures, duree_jours, nombre_taches, "
            "structure_json) "
            "VALUES (?,?,?,?,?,?,?,CONVERT(? USING utf8mb4))");

        insert.addBindValue(nom);
        insert.addBindValue(utilisateurId);
        insert.addBindValue(origine);
        insert.addBindValue(description);
        insert.addBindValue(budget);
        insert.addBindValue(debut.daysTo(fin));
        insert.addBindValue(taches.size());

        insert.addBindValue(
            QString::fromUtf8(
                QJsonDocument(taches).toJson(
                    QJsonDocument::Compact)));

        if (!insert.exec()) {
            echec(insert.lastError().text());
            return;
        }

        insert.finish();

        if (!db.commit()) {
            echec(db.lastError().text());
            return;
        }

        charger();

        QMessageBox::information(
            &dialogue,
            "Modèles",
            "Modèle enregistré avec succès.\n\n"
            "Les affectations et les heures réelles "
            "ne sont pas copiées.");
    });

    // ==========================================
    // DUPLICATION D'UN MODELE
    // ==========================================

    QObject::connect(
        dupliquer,
        &QPushButton::clicked,
        &dialogue,
        [&]() {

        if (!verifier())
            return;

        const qlonglong id = selection();

        if (id <= 0) {
            erreur(&dialogue, "Sélectionnez un modèle.");
            return;
        }

        QSqlQuery q(db);

        q.prepare(
            QString(
                "SELECT nom, description, budget_heures, "
                "duree_jours, structure_json "
                "FROM modeles_projets WHERE id=?")
            + (administrateur
                ? ""
                : " AND cree_par=?"));

        q.addBindValue(id);

        if (!administrateur)
            q.addBindValue(utilisateurId);

        if (!q.exec() || !q.next()) {

            erreur(
                &dialogue,
                "Modèle introuvable ou non autorisé.");

            return;
        }

        const QString nomModele =
            q.value(0).toString();

        const QString descriptionModele =
            q.value(1).toString();

        const double budgetModele =
            q.value(2).toDouble();

        const int duree =
            q.value(3).toInt();

        const auto structure =
            q.value(4).toString().toUtf8();

        q.finish();

        // Lecture de la structure JSON

        QJsonParseError parse;

        const auto document =
            QJsonDocument::fromJson(
                structure, &parse);

        if (parse.error != QJsonParseError::NoError ||
            !document.isArray()) {

            erreur(
                &dialogue,
                "Structure du modèle invalide.");

            return;
        }

        const auto taches = document.array();

        QHash<QString, QJsonObject> objets;

        QHash<QString, QList<QString>> enfants;

        QList<QString> file;

        // Reconstruction de la hiérarchie

        for (const auto &valeur : taches) {

            const QJsonObject o =
                valeur.toObject();

            const QString ancien =
                o.value("id").toString();

            const QString par =
                o.value("parent").toString();

            if (ancien.isEmpty() ||
                objets.contains(ancien) ||
                ancien == par ||
                o.value("titre").toString()
                    .trimmed().isEmpty()) {

                erreur(
                    &dialogue,
                    "Hiérarchie du modèle invalide.");

                return;
            }

            objets.insert(ancien, o);

            if (par.isEmpty())
                file.append(ancien);
            else
                enfants[par].append(ancien);
        }

        QList<QString> ordre;

        for (qsizetype i = 0; i < file.size(); ++i) {

            const QString courant = file.at(i);

            ordre.append(courant);

            const auto suite = enfants.value(courant);

            for (const auto &enfant : suite)
                file.append(enfant);
        }

        if (ordre.size() != objets.size()) {

            erreur(
                &dialogue,
                "Le modèle contient une boucle "
                "ou un parent manquant.");

            return;
        }

        // ==========================================
        // FORMULAIRE DU NOUVEAU PROJET
        // ==========================================

        QDialog formulaire(&dialogue);

        formulaire.setWindowTitle(
            "Nouveau projet depuis un modèle");

        formulaire.resize(550, 420);

        auto *form = new QFormLayout(&formulaire);

        auto *code = new QLineEdit;

        code->setMaxLength(64);

        code->setPlaceholderText(
            "Exemple : PRJ-006");

        auto *nom = new QLineEdit(nomModele);

        nom->setMaxLength(150);

        auto *desc = new QLineEdit(
            descriptionModele);

        auto *budget = new QDoubleSpinBox;

        budget->setRange(0, 99999999.99);
        budget->setDecimals(2);
        budget->setValue(budgetModele);
        budget->setSuffix(" h");

        auto *debut = new QDateEdit(
            QDate::currentDate());

        debut->setCalendarPopup(true);
        debut->setDisplayFormat("yyyy-MM-dd");

        auto *fin = new QDateEdit(
            QDate::currentDate().addDays(
                qMax(0, duree)));

        fin->setCalendarPopup(true);
        fin->setDisplayFormat("yyyy-MM-dd");

        auto *responsable = new QComboBox;

        responsable->addItem(
            "Sélectionner un gestionnaire",
            QVariant());

        QSqlQuery g(db);

        if (!g.exec(
            "SELECT id, CONCAT(prenom, ' ', nom) "
            "FROM utilisateurs "
            "WHERE role='gestionnaire' AND actif=1 "
            "ORDER BY nom, prenom")) {

            erreur(
                &dialogue,
                g.lastError().text());

            return;
        }

        while (g.next()) {

            responsable->addItem(
                g.value(1).toString(),
                g.value(0));
        }

        g.finish();

        // Le gestionnaire devient responsable
        // de son propre projet.

        if (!administrateur) {

            responsable->setCurrentIndex(
                responsable->findData(utilisateurId));

            responsable->setEnabled(false);
        }

        form->addRow("Code unique :", code);
        form->addRow("Nom :", nom);
        form->addRow("Description :", desc);
        form->addRow("Gestionnaire :", responsable);
        form->addRow("Budget :", budget);
        form->addRow("Début :", debut);
        form->addRow("Fin :", fin);

        auto *note = new QLabel(
            "Les tâches seront recréées avec le statut "
            "À faire, sans employé affecté. "
            "Les échéances seront décalées selon "
            "la nouvelle date de début.");

        note->setWordWrap(true);

        form->addRow(note);

        auto *boutons = new QDialogButtonBox(
            QDialogButtonBox::Save |
            QDialogButtonBox::Cancel);

        form->addRow(boutons);

        QObject::connect(
            boutons,
            &QDialogButtonBox::rejected,
            &formulaire,
            &QDialog::reject);

        QObject::connect(
            boutons,
            &QDialogButtonBox::accepted,
            &formulaire,
            [&]() {

            if (!verifier())
                return;

            const qlonglong resp =
                administrateur
                    ? responsable->currentData().toLongLong()
                    : utilisateurId;

            if (code->text().trimmed().isEmpty() ||
                nom->text().trimmed().isEmpty() ||
                resp <= 0 ||
                fin->date() < debut->date()) {

                erreur(
                    &formulaire,
                    "Vérifiez le code, le nom, "
                    "le responsable et les dates.");

                return;
            }

            if (!db.transaction()) {

                erreur(
                    &formulaire,
                    db.lastError().text());

                return;
            }

            auto echec = [&](const QString &msg) {
                db.rollback();
                erreur(&formulaire, msg);
            };

            // Vérification du gestionnaire

            QSqlQuery verif(db);

            verif.prepare(
                "SELECT id FROM utilisateurs "
                "WHERE id=? AND role='gestionnaire' "
                "AND actif=1 FOR UPDATE");

            verif.addBindValue(resp);

            if (!verif.exec() || !verif.next()) {

                echec(
                    "Gestionnaire responsable non valide.");

                return;
            }

            verif.finish();

            // Vérification du modèle

            QSqlQuery modele(db);

            modele.prepare(
                QString(
                    "SELECT structure_json "
                    "FROM modeles_projets WHERE id=?")
                + (administrateur
                    ? ""
                    : " AND cree_par=?")
                + " FOR UPDATE");

            modele.addBindValue(id);

            if (!administrateur)
                modele.addBindValue(utilisateurId);

            if (!modele.exec() ||
                !modele.next() ||
                modele.value(0).toString().toUtf8()
                    != structure) {

                echec(
                    "Modèle supprimé ou modifié. "
                    "Rouvrez le formulaire.");

                return;
            }

            modele.finish();

            // Création du nouveau projet

            QSqlQuery p(db);

            p.prepare(
                "INSERT INTO projets "
                "(nom, description, date_debut, date_fin, "
                "statut, code, budget_heures, gestionnaire_id) "
                "VALUES (?,?,?,?,'en_attente',?,?,?)");

            p.addBindValue(nom->text().trimmed());
            p.addBindValue(desc->text());
            p.addBindValue(debut->date());
            p.addBindValue(fin->date());
            p.addBindValue(code->text().trimmed());
            p.addBindValue(budget->value());
            p.addBindValue(resp);

            if (!p.exec()) {
                echec(p.lastError().text());
                return;
            }

            p.finish();

            QSqlQuery idProjet(db);

            if (!idProjet.exec(
                    "SELECT LAST_INSERT_ID()") ||
                !idProjet.next()) {

                echec(
                    "Impossible de récupérer "
                    "le nouvel identifiant.");

                return;
            }

            const qlonglong nouveauProjet =
                idProjet.value(0).toLongLong();

            idProjet.finish();

            if (nouveauProjet <= 0) {

                echec(
                    "Identifiant du nouveau projet absent.");

                return;
            }

            // ==========================================
            // DUPLICATION DES TACHES ET SOUS-TACHES
            // ==========================================

            QHash<QString, qlonglong> nouveauxIds;

            for (const QString &ancien : ordre) {

                const auto o = objets.value(ancien);

                const QString par =
                    o.value("parent").toString();

                if (!par.isEmpty() &&
                    !nouveauxIds.contains(par)) {

                    echec("Parent du modèle absent.");

                    return;
                }

                QSqlQuery t(db);

                t.prepare(
                    "INSERT INTO taches "
                    "(projet_id, parent_id, titre, "
                    "description, assigne_a, statut, "
                    "heures_estimees, date_echeance) "
                    "VALUES (?,?,?,?,NULL,'a_faire',?,?)");

                t.addBindValue(nouveauProjet);

                t.addBindValue(
                    par.isEmpty()
                        ? QVariant()
                        : QVariant::fromValue(
                            nouveauxIds.value(par)));

                t.addBindValue(
                    o.value("titre").toString());

                t.addBindValue(
                    o.value("description").toString());

                t.addBindValue(
                    o.value("heures").toString());

                const QDate date =
                    o.contains("decalage")
                        ? debut->date().addDays(
                            o.value("decalage").toInt())
                        : QDate();

                t.addBindValue(
                    date.isValid()
                        ? QVariant(date)
                        : QVariant());

                if (!t.exec()) {

                    echec(t.lastError().text());

                    return;
                }

                t.finish();

                QSqlQuery idTache(db);

                if (!idTache.exec(
                        "SELECT LAST_INSERT_ID()") ||
                    !idTache.next()) {

                    echec(
                        "Impossible de récupérer "
                        "l'identifiant de la tâche.");

                    return;
                }

                const qlonglong nouveauId =
                    idTache.value(0).toLongLong();

                idTache.finish();

                if (nouveauId <= 0) {

                    echec("Identifiant de tâche absent.");

                    return;
                }

                nouveauxIds.insert(
                    ancien, nouveauId);
            }

            // Validation de la transaction

            if (!db.commit()) {

                echec(db.lastError().text());

                return;
            }

            projetCree = true;

            formulaire.accept();
        });

        if (formulaire.exec() == QDialog::Accepted) {

            charger();

            QMessageBox::information(
                &dialogue,
                "Modèles",
                "Nouveau projet indépendant "
                "créé avec succès.");
        }
    });

    // ==========================================
    // SUPPRESSION D'UN MODELE
    // ==========================================

    QObject::connect(
        supprimer,
        &QPushButton::clicked,
        &dialogue,
        [&]() {

        if (!verifier())
            return;

        const qlonglong id = selection();

        if (id <= 0) {

            erreur(
                &dialogue,
                "Sélectionnez un modèle.");

            return;
        }

        if (QMessageBox::question(
                &dialogue,
                "Confirmer la suppression",
                "Supprimer définitivement ce modèle ?\n\n"
                "Les projets déjà créés "
                "ne seront pas modifiés.",
                QMessageBox::Yes | QMessageBox::No,
                QMessageBox::No)
                != QMessageBox::Yes) {

            return;
        }

        if (!verifier())
            return;

        QSqlQuery q(db);

        q.prepare(
            QString(
                "DELETE FROM modeles_projets WHERE id=?")
            + (administrateur
                ? ""
                : " AND cree_par=?"));

        q.addBindValue(id);

        if (!administrateur)
            q.addBindValue(utilisateurId);

        if (!q.exec()) {

            erreur(
                &dialogue,
                q.lastError().text());

            return;
        }

        if (q.numRowsAffected() != 1) {

            erreur(
                &dialogue,
                "Modèle introuvable ou non autorisé.");

            charger();

            return;
        }

        charger();

        QMessageBox::information(
            &dialogue,
            "Modèles",
            "Modèle supprimé avec succès.");
    });

    charger();

    dialogue.exec();

    return projetCree;
}