#include "ApprovalPage.h"

#include <QAbstractItemView>
#include <QCheckBox>
#include <QDialog>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>
#include <QVariant>
#include <QStringList>

namespace {

bool autorise(qlonglong id, const QString &role)
{
    if (id <= 0 ||
        (role != "gestionnaire" &&
         role != "administrateur")) {
        return false;
    }

    QSqlQuery q;

    q.prepare(
        "SELECT id FROM utilisateurs "
        "WHERE id=? AND actif=1 AND role=?");

    q.addBindValue(id);
    q.addBindValue(role);

    return q.exec() && q.next();
}

QString libelle(const QString &s)
{
    if (s == "en_attente") return "En attente";
    if (s == "approuvee") return "Approuvée";
    if (s == "rejetee") return "Rejetée";
    if (s == "soumise") return "Soumise";

    return s;
}

QTableWidget *tableau(
    const QStringList &titres,
    QWidget *parent)
{
    auto *t = new QTableWidget(
        0, titres.size(), parent);

    t->setHorizontalHeaderLabels(titres);

    t->horizontalHeader()->setSectionResizeMode(
        QHeaderView::Stretch);

    t->setSelectionBehavior(
        QAbstractItemView::SelectRows);

    t->setSelectionMode(
        QAbstractItemView::SingleSelection);

    t->setEditTriggers(
        QAbstractItemView::NoEditTriggers);

    t->setAlternatingRowColors(true);

    return t;
}

void ligne(
    QTableWidget *t,
    const QStringList &valeurs)
{
    const int row = t->rowCount();

    t->insertRow(row);

    for (int i = 0; i < valeurs.size(); ++i) {
        t->setItem(
            row, i,
            new QTableWidgetItem(valeurs.at(i)));
    }
}

QString heures(double n)
{
    return QString::number(n, 'f', 2);
}

}

// ==========================================
// INTERFACE DES APPROBATIONS
// ==========================================

ApprovalPage::ApprovalPage(
    const QString &role,
    QWidget *parent)
    : QWidget(parent),
      m_role(role.trimmed().toLower())
{
    auto *layout = new QVBoxLayout(this);

    auto *titre = new QLabel(
        "Approbations des feuilles de temps");

    titre->setObjectName("sectionTitle");

    layout->addWidget(titre);

    auto *barre = new QHBoxLayout;

    m_historique = new QCheckBox(
        "Afficher les décisions et les feuilles clôturées");

    auto *actualiser = new QPushButton("Actualiser");

    barre->addWidget(m_historique);
    barre->addStretch();
    barre->addWidget(actualiser);

    layout->addLayout(barre);

    m_table = tableau({
        "Feuille ID",
        "Projet ID",
        "Employé",
        "Semaine du",
        "Projet",
        "Heures",
        "Décision",
        "Feuille",
        "Commentaire"
    }, this);

    m_table->setColumnHidden(0, true);
    m_table->setColumnHidden(1, true);

    layout->addWidget(m_table, 1);

    m_message = new QLabel;
    m_message->setWordWrap(true);

    layout->addWidget(m_message);

    auto *actions = new QHBoxLayout;

    auto *voir = new QPushButton("Voir les saisies");

    m_accepter = new QPushButton("Approuver");
    m_accepter->setObjectName("primaryButton");

    m_rejeter = new QPushButton("Rejeter");
    m_rejeter->setObjectName("dangerButton");

    actions->addWidget(voir);
    actions->addStretch();
    actions->addWidget(m_accepter);
    actions->addWidget(m_rejeter);

    layout->addLayout(actions);

    m_accepter->setVisible(
        m_role == "gestionnaire");

    m_rejeter->setVisible(
        m_role == "gestionnaire");

    m_accepter->setEnabled(false);
    m_rejeter->setEnabled(false);

    connect(
        actualiser,
        &QPushButton::clicked,
        this, [this] {
            charger();
        });

    connect(
        m_historique,
        &QCheckBox::toggled,
        this, [this](bool) {
            charger();
        });

    connect(
        voir,
        &QPushButton::clicked,
        this, [this] {
            details();
        });

    connect(
        m_table,
        &QTableWidget::cellDoubleClicked,
        this, [this](int, int) {
            details();
        });

    connect(
        m_accepter,
        &QPushButton::clicked,
        this, [this] {
            decider(true);
        });

    connect(
        m_rejeter,
        &QPushButton::clicked,
        this, [this] {
            decider(false);
        });

    connect(
        m_table,
        &QTableWidget::itemSelectionChanged,
        this, [this] {

            const int r = m_table->currentRow();

            const bool ok =
                m_role == "gestionnaire" &&
                r >= 0 &&
                m_table->item(r, 6) &&
                m_table->item(r, 7) &&
                m_table->item(r, 6)->text()
                    == "En attente" &&
                m_table->item(r, 7)->text()
                    == "Soumise";

            m_accepter->setEnabled(ok);
            m_rejeter->setEnabled(ok);
        });
}

// ==========================================
// VERIFICATION DE LA SESSION
// ==========================================

bool ApprovalPage::sessionValide() const
{
    return autorise(m_userId, m_role);
}

void ApprovalPage::erreur(const QString &texte)
{
    QMessageBox::warning(
        this, "Approbations", texte);
}

void ApprovalPage::refresh(qlonglong userId)
{
    m_userId = userId;
    charger();
}

bool ApprovalPage::selection(
    qlonglong &feuille,
    qlonglong &projet) const
{
    const int row = m_table->currentRow();

    if (row < 0 ||
        !m_table->item(row, 0) ||
        !m_table->item(row, 1)) {
        return false;
    }

    feuille =
        m_table->item(row, 0)->text().toLongLong();

    projet =
        m_table->item(row, 1)->text().toLongLong();

    return feuille > 0 && projet > 0;
}

// ==========================================
// CHARGEMENT DES DEMANDES
// ==========================================

void ApprovalPage::charger()
{
    m_table->setRowCount(0);

    m_accepter->setEnabled(false);
    m_rejeter->setEnabled(false);

    if (!sessionValide()) {

        m_message->setText(
            "Accès non autorisé.");

        return;
    }

    QString sql =
        "SELECT a.feuille_id,a.projet_id,"
        "CONCAT(u.prenom,' ',u.nom),"
        "f.semaine_debut,"
        "CONCAT(p.code,' — ',p.nom),"

        "CASE WHEN f.statut IN "
        "('soumise','approuvee') THEN "

        "(SELECT COALESCE(SUM(s.heures),0) "
        "FROM saisies_temps s "
        "JOIN taches t ON t.id=s.tache_id "
        "WHERE s.feuille_id=f.id "
        "AND t.projet_id=p.id) END,"

        "a.statut,f.statut,"
        "COALESCE(a.commentaire,'') "

        "FROM approbations_temps a "

        "JOIN feuilles_temps f "
        "ON f.id=a.feuille_id "

        "JOIN projets p "
        "ON p.id=a.projet_id "

        "JOIN utilisateurs u "
        "ON u.id=f.employe_id "

        "WHERE 1=1";

    if (m_role == "gestionnaire") {

        sql += " AND p.gestionnaire_id=?";
    }

    if (!m_historique->isChecked()) {

        sql +=
            " AND a.statut='en_attente' "
            "AND f.statut='soumise'";
    }

    sql +=
        " ORDER BY f.semaine_debut DESC,"
        "u.nom,p.code";

    QSqlQuery q;

    if (!q.prepare(sql)) {

        m_message->setText(
            q.lastError().text());

        return;
    }

    if (m_role == "gestionnaire")
        q.addBindValue(m_userId);

    if (!q.exec()) {

        m_message->setText(
            q.lastError().text());

        return;
    }

    while (q.next()) {

        QStringList valeurs;

        for (int i = 0; i < 9; ++i) {

            if (i == 5) {

                valeurs.append(
                    q.value(i).isNull()
                        ? QStringLiteral("—")
                        : heures(q.value(i).toDouble()));
            }

            else if (i == 6 || i == 7) {

                valeurs.append(
                    libelle(q.value(i).toString()));
            }

            else {

                valeurs.append(
                    q.value(i).toString());
            }
        }

        ligne(m_table, valeurs);
    }

    m_message->setText(
        QString("%1 demande(s) — %2")
            .arg(m_table->rowCount())
            .arg(
                m_role == "administrateur"
                    ? "Consultation globale"
                    : "Vos projets uniquement"));
}

// ==========================================
// CONSULTATION DES SAISIES
// ==========================================

void ApprovalPage::details()
{
    qlonglong feuille = 0;
    qlonglong projet = 0;

    if (!sessionValide() ||
        !selection(feuille, projet)) {

        erreur(
            "Sélectionnez une demande autorisée.");

        return;
    }

    QSqlQuery q;

    QString sql =
        "SELECT t.titre,s.date_travail,"
        "s.heures,s.notes "

        "FROM saisies_temps s "

        "JOIN taches t "
        "ON t.id=s.tache_id "

        "JOIN projets p "
        "ON p.id=t.projet_id "

        "JOIN approbations_temps a "
        "ON a.feuille_id=s.feuille_id "
        "AND a.projet_id=p.id "

        "JOIN feuilles_temps f "
        "ON f.id=a.feuille_id "

        "WHERE a.feuille_id=? "
        "AND a.projet_id=? "
        "AND f.statut IN "
        "('soumise','approuvee')";

    if (m_role == "gestionnaire") {

        sql += " AND p.gestionnaire_id=?";
    }

    sql += " ORDER BY s.date_travail,s.id";

    if (!q.prepare(sql)) {

        erreur(q.lastError().text());
        return;
    }

    q.addBindValue(feuille);
    q.addBindValue(projet);

    if (m_role == "gestionnaire")
        q.addBindValue(m_userId);

    if (!q.exec()) {

        erreur(q.lastError().text());
        return;
    }

    if (!q.next()) {

        erreur(
            "Aucune saisie disponible. "
            "Les corrections d'une feuille rejetée "
            "sont visibles après sa nouvelle soumission.");

        return;
    }

    QDialog dlg(this);

    dlg.setWindowTitle("Saisies du projet");
    dlg.resize(720, 400);

    auto *layout = new QVBoxLayout(&dlg);

    auto *t = tableau({
        "Tâche",
        "Date",
        "Heures",
        "Notes"
    }, &dlg);

    layout->addWidget(t);

    do {

        ligne(t, {
            q.value(0).toString(),
            q.value(1).toString(),
            heures(q.value(2).toDouble()),
            q.value(3).toString()
        });

    } while (q.next());

    q.finish();

    auto *fermer = new QPushButton("Fermer");

    layout->addWidget(fermer);

    connect(
        fermer,
        &QPushButton::clicked,
        &dlg,
        &QDialog::accept);

    dlg.exec();
}

// ==========================================
// APPROBATION OU REJET
// ==========================================

void ApprovalPage::decider(bool accepter)
{
    qlonglong feuille = 0;
    qlonglong projet = 0;

    if (m_role != "gestionnaire" ||
        !sessionValide() ||
        !selection(feuille, projet)) {

        erreur("Action non autorisée.");
        return;
    }

    QString commentaire;

    if (!accepter) {

        bool ok = false;

        commentaire =
            QInputDialog::getMultiLineText(
                this,
                "Rejeter la demande",
                "Motif obligatoire :",
                QString(),
                &ok).trimmed();

        if (!ok)
            return;

        if (commentaire.isEmpty() ||
            commentaire.size() > 1000) {

            erreur(
                "Indiquez un motif de "
                "1 à 1 000 caractères.");

            return;
        }
    }

    if (QMessageBox::question(
            this,
            "Confirmation",
            accepter
                ? "Approuver les heures de ce projet ?"
                : "Rejeter cette demande et retourner "
                  "la feuille à l'employé ?",
            QMessageBox::Yes | QMessageBox::No,
            QMessageBox::No)
            != QMessageBox::Yes) {

        return;
    }

    if (!sessionValide()) {

        erreur("Session non autorisée.");
        return;
    }

    QSqlDatabase db = QSqlDatabase::database();

    if (!db.transaction()) {

        erreur(db.lastError().text());
        return;
    }

    auto echec = [&](const QString &msg) {

        db.rollback();
        erreur(msg);
    };

    // Verrouillage de la feuille

    QSqlQuery f(db);

    f.prepare(
        "SELECT statut FROM feuilles_temps "
        "WHERE id=? FOR UPDATE");

    f.addBindValue(feuille);

    if (!f.exec() ||
        !f.next() ||
        f.value(0).toString() != "soumise") {

        echec(
            "Cette feuille n'est plus "
            "en attente de validation.");

        return;
    }

    f.finish();

    // Vérification du responsable du projet

    QSqlQuery p(db);

    p.prepare(
        "SELECT id FROM projets "
        "WHERE id=? AND gestionnaire_id=? "
        "FOR UPDATE");

    p.addBindValue(projet);
    p.addBindValue(m_userId);

    if (!p.exec() || !p.next()) {

        echec(
            "Ce projet ne vous appartient pas.");

        return;
    }

    p.finish();

    if (!sessionValide()) {

        echec("Session non autorisée.");
        return;
    }

    // Enregistrement de la décision

    QSqlQuery a(db);

    a.prepare(
        "UPDATE approbations_temps "
        "SET statut=?,decide_par=?,"
        "date_decision=CURRENT_TIMESTAMP,"
        "commentaire=? "
        "WHERE feuille_id=? "
        "AND projet_id=? "
        "AND statut='en_attente'");

    a.addBindValue(
        accepter ? "approuvee" : "rejetee");

    a.addBindValue(m_userId);
    a.addBindValue(commentaire);
    a.addBindValue(feuille);
    a.addBindValue(projet);

    if (!a.exec() ||
        a.numRowsAffected() != 1) {

        echec(
            "Demande déjà traitée ou introuvable. "
            + a.lastError().text());

        return;
    }

    a.finish();

    // Cas du rejet

    if (!accepter) {

        QSqlQuery maj(db);

        maj.prepare(
            "UPDATE feuilles_temps "
            "SET statut='rejetee',commentaire=? "
            "WHERE id=? AND statut='soumise'");

        maj.addBindValue(commentaire);
        maj.addBindValue(feuille);

        if (!maj.exec() ||
            maj.numRowsAffected() != 1) {

            echec(maj.lastError().text());
            return;
        }

        maj.finish();
    }

    // Cas de l'approbation

    else {

        QSqlQuery reste(db);

        reste.prepare(
            "SELECT COUNT(*) "
            "FROM approbations_temps "
            "WHERE feuille_id=? "
            "AND statut<>'approuvee'");

        reste.addBindValue(feuille);

        if (!reste.exec() || !reste.next()) {

            echec(reste.lastError().text());
            return;
        }

        const bool complet =
            reste.value(0).toInt() == 0;

        reste.finish();

        // Tous les projets doivent être approuvés

        if (complet) {

            QSqlQuery maj(db);

            maj.prepare(
                "UPDATE feuilles_temps "
                "SET statut='approuvee',"
                "commentaire=NULL "
                "WHERE id=? "
                "AND statut='soumise'");

            maj.addBindValue(feuille);

            if (!maj.exec() ||
                maj.numRowsAffected() != 1) {

                echec(maj.lastError().text());
                return;
            }

            maj.finish();
        }
    }

    if (!db.commit()) {

        echec(db.lastError().text());
        return;
    }

    charger();

    QMessageBox::information(
        this,
        "Approbations",
        accepter
            ? "Décision enregistrée. "
              "La feuille sera approuvée lorsque "
              "tous ses projets auront été validés."
            : "Feuille rejetée. "
              "L'employé peut la corriger "
              "et la soumettre de nouveau.");
}

// ==========================================
// COMPARAISON DES HEURES ESTIMEES ET REELLES
// ==========================================

void afficherComparaisonHeures(
    QWidget *parent,
    qlonglong userId,
    const QString &role)
{
    if (!autorise(userId, role)) {

        QMessageBox::warning(
            parent,
            "Heures",
            "Accès non autorisé.");

        return;
    }

    QDialog dlg(parent);

    dlg.setWindowTitle(
        "Heures estimées et réelles");

    dlg.resize(930, 650);

    auto *layout = new QVBoxLayout(&dlg);

    auto *note = new QLabel(
        "Heures réelles : uniquement les saisies "
        "des feuilles entièrement approuvées. "
        "Écart = réel − estimé. "
        "Les estimations des tâches sont additionnées "
        "sans multiplier les lignes de saisie.");

    note->setWordWrap(true);

    layout->addWidget(note);

    // Comparaison par projet

    layout->addWidget(new QLabel("Par projet"));

    auto *projets = tableau({
        "Code",
        "Projet",
        "Budget (h)",
        "Estimé (h)",
        "Réel (h)",
        "Écart (h)"
    }, &dlg);

    layout->addWidget(projets, 1);

    // Comparaison par tâche

    layout->addWidget(new QLabel("Par tâche"));

    auto *taches = tableau({
        "Projet",
        "Tâche",
        "Estimé (h)",
        "Réel (h)",
        "Écart (h)"
    }, &dlg);

    layout->addWidget(taches, 2);

    const QString filtre =
        role == "gestionnaire"
            ? " WHERE p.gestionnaire_id=?"
            : "";

    const QString reel =
        "(SELECT COALESCE(SUM(s.heures),0) "
        "FROM saisies_temps s "

        "JOIN feuilles_temps f "
        "ON f.id=s.feuille_id "

        "WHERE f.statut='approuvee' "
        "AND s.tache_id=t.id)";

    QSqlQuery q;

    const QString sqlP =
        "SELECT p.code,p.nom,p.budget_heures,"

        "COALESCE("
        "(SELECT SUM(t.heures_estimees) "
        "FROM taches t "
        "WHERE t.projet_id=p.id),0),"

        "(SELECT COALESCE(SUM(s.heures),0) "
        "FROM saisies_temps s "

        "JOIN feuilles_temps f "
        "ON f.id=s.feuille_id "

        "JOIN taches t "
        "ON t.id=s.tache_id "

        "WHERE f.statut='approuvee' "
        "AND t.projet_id=p.id) "

        "FROM projets p"
        + filtre +
        " ORDER BY p.code";

    q.prepare(sqlP);

    if (role == "gestionnaire")
        q.addBindValue(userId);

    if (!q.exec()) {

        QMessageBox::warning(
            parent,
            "Heures",
            q.lastError().text());

        return;
    }

    while (q.next()) {

        ligne(projets, {
            q.value(0).toString(),
            q.value(1).toString(),
            heures(q.value(2).toDouble()),
            heures(q.value(3).toDouble()),
            heures(q.value(4).toDouble()),
            heures(
                q.value(4).toDouble() -
                q.value(3).toDouble())
        });
    }

    q.finish();

    // Chargement des données par tâche

    q.prepare(
        "SELECT p.code,t.titre,t.heures_estimees,"
        + reel +
        " FROM taches t "
        "JOIN projets p ON p.id=t.projet_id"
        + filtre +
        " ORDER BY p.code,t.id");

    if (role == "gestionnaire")
        q.addBindValue(userId);

    if (!q.exec()) {

        QMessageBox::warning(
            parent,
            "Heures",
            q.lastError().text());

        return;
    }

    while (q.next()) {

        ligne(taches, {
            q.value(0).toString(),
            q.value(1).toString(),
            heures(q.value(2).toDouble()),
            heures(q.value(3).toDouble()),
            heures(
                q.value(3).toDouble() -
                q.value(2).toDouble())
        });
    }

    q.finish();

    auto *fermer = new QPushButton("Fermer");

    layout->addWidget(fermer);

    QObject::connect(
        fermer,
        &QPushButton::clicked,
        &dlg,
        &QDialog::accept);

    dlg.exec();
}