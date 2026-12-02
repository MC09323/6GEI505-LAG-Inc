#include "TimesheetPage.h"
#include <QAbstractItemView>
#include <QComboBox>
#include <QDateEdit>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTextEdit>
#include <QVariant>
#include <QList>
#include <QStringList>
#include <QVBoxLayout>
#include <QtMath>

namespace {

QDate lundi(QDate date)
{
    return date.addDays(1 - date.dayOfWeek());
}

bool modifiable(const QString &statut)
{
    return statut == "brouillon" || statut == "rejetee";
}

QString libelle(const QString &statut)
{
    if (statut == "soumise") return "Soumise";
    if (statut == "approuvee") return "Approuvée";
    if (statut == "rejetee") return "Rejetée";

    return "Brouillon";
}

QString libelleDecision(const QString &statut)
{
    if (statut == "approuvee") return "Approuvée";
    if (statut == "rejetee") return "Rejetée";
    if (statut == "en_attente") return "En attente";

    return "Non soumise";
}

}

TimesheetPage::TimesheetPage(const QString &role, QWidget *parent)
    : QWidget(parent), m_role(role.trimmed().toLower())
{
    auto *layout = new QVBoxLayout(this);

    auto *titre = new QLabel(
        m_role == "employe"
            ? "Mes feuilles de temps"
            : "Consultation des feuilles de temps");

    titre->setObjectName("sectionTitle");
    layout->addWidget(titre);

    auto *barre = new QHBoxLayout;

    auto *precedente = new QPushButton("Semaine précédente");
    auto *suivante = new QPushButton("Semaine suivante");

    m_date = new QDateEdit(lundi(QDate::currentDate()));
    m_date->setDisplayFormat("yyyy-MM-dd");
    m_date->setCalendarPopup(true);

    auto *actualiser = new QPushButton("Actualiser");

    barre->addWidget(precedente);
    barre->addWidget(new QLabel("Semaine du"));
    barre->addWidget(m_date);
    barre->addWidget(suivante);
    barre->addStretch();
    barre->addWidget(actualiser);

    layout->addLayout(barre);

    m_statut = new QLabel;
    m_statut->setWordWrap(true);
    layout->addWidget(m_statut);

    m_table = new QTableWidget(0, 8);

    m_table->setHorizontalHeaderLabels({
        "ID", "Employé", "Projet", "Tâche",
        "Date", "Heures", "Notes", "Statut"
    });

    m_table->setColumnHidden(0, true);

    if (m_role == "employe")
        m_table->setColumnHidden(1, true);

    m_table->horizontalHeader()->setSectionResizeMode(
        QHeaderView::Stretch);

    m_table->setSelectionBehavior(
        QAbstractItemView::SelectRows);

    m_table->setSelectionMode(
        QAbstractItemView::SingleSelection);

    m_table->setEditTriggers(
        QAbstractItemView::NoEditTriggers);

    m_table->setAlternatingRowColors(true);

    layout->addWidget(m_table, 1);

    m_total = new QLabel("Total : 0,00 h");
    layout->addWidget(m_total);

    auto *actions = new QHBoxLayout;

    m_ajouter = new QPushButton("+ Saisir des heures");
    m_modifier = new QPushButton("Modifier");
    m_supprimer = new QPushButton("Supprimer");
    m_soumettre = new QPushButton("Soumettre la feuille");

    m_ajouter->setObjectName("primaryButton");
    m_soumettre->setObjectName("primaryButton");
    m_supprimer->setObjectName("dangerButton");

    actions->addWidget(m_ajouter);
    actions->addWidget(m_modifier);
    actions->addWidget(m_supprimer);
    actions->addStretch();
    actions->addWidget(m_soumettre);

    layout->addLayout(actions);

    for (auto *b : {
        m_ajouter, m_modifier, m_supprimer, m_soumettre
    }) {
        b->setVisible(m_role == "employe");
        b->setEnabled(false);
    }

    connect(precedente, &QPushButton::clicked, this, [this] {
        m_date->setDate(semaine().addDays(-7));
    });

    connect(suivante, &QPushButton::clicked, this, [this] {
        m_date->setDate(semaine().addDays(7));
    });

    connect(m_date, &QDateEdit::dateChanged,
            this, [this](const QDate &) {
        charger();
    });

    connect(actualiser, &QPushButton::clicked, this, [this] {
        charger();
    });

    connect(m_ajouter, &QPushButton::clicked, this, [this] {
        saisir(false);
    });

    connect(m_modifier, &QPushButton::clicked, this, [this] {
        saisir(true);
    });

    connect(m_supprimer, &QPushButton::clicked, this, [this] {
        supprimer();
    });

    connect(m_soumettre, &QPushButton::clicked, this, [this] {
        soumettre();
    });
}

void TimesheetPage::refresh(qlonglong userId)
{
    m_userId = userId;
    charger();
}

QDate TimesheetPage::semaine() const
{
    return lundi(m_date->date());
}

void TimesheetPage::erreur(const QString &texte)
{
    QMessageBox::warning(this, "Feuille de temps", texte);
}

bool TimesheetPage::sessionValide() const
{
    if (m_userId <= 0 ||
        (m_role != "employe" &&
         m_role != "gestionnaire" &&
         m_role != "administrateur")) {
        return false;
    }

    QSqlQuery q;

    q.prepare(
        "SELECT id FROM utilisateurs "
        "WHERE id=? AND actif=1 AND role=?");

    q.addBindValue(m_userId);
    q.addBindValue(m_role);

    return q.exec() && q.next();
}

qlonglong TimesheetPage::selection() const
{
    const int row = m_table->currentRow();

    return row >= 0 && m_table->item(row, 0)
        ? m_table->item(row, 0)->text().toLongLong()
        : 0;
}

// ==========================================
// CHARGEMENT DES FEUILLES DE TEMPS
// ==========================================

void TimesheetPage::charger()
{
    const QDate debut = semaine();

    {
        QSignalBlocker bloc(m_date);
        m_date->setDate(debut);
    }

    m_table->setRowCount(0);
    m_total->setText("Total : 0,00 h");

    for (auto *b : {
        m_ajouter, m_modifier, m_supprimer, m_soumettre
    }) {
        b->setEnabled(false);
    }

    if (!sessionValide()) {
        m_statut->setText(
            "Session non autorisée ou connexion MySQL indisponible.");
        return;
    }

    const bool employe = m_role == "employe";

    QString statut = "brouillon";
    QString commentaire;

    if (employe) {
        QSqlQuery f;

        f.prepare(
            "SELECT statut, commentaire FROM feuilles_temps "
            "WHERE employe_id=? AND semaine_debut=?");

        f.addBindValue(m_userId);
        f.addBindValue(debut);

        if (!f.exec()) {
            m_statut->setText(f.lastError().text());
            return;
        }

        if (f.next()) {
            statut = f.value(0).toString();
            commentaire = f.value(1).toString();
        }
    }

    QSqlQuery q;

    QString sql =
        "SELECT s.id, CONCAT(u.prenom,' ',u.nom), "
        "p.code, t.titre, s.date_travail, s.heures, "
        "s.notes, f.statut, a.statut "
        "FROM saisies_temps s "
        "JOIN feuilles_temps f ON f.id=s.feuille_id "
        "JOIN utilisateurs u ON u.id=f.employe_id "
        "JOIN taches t ON t.id=s.tache_id "
        "JOIN projets p ON p.id=t.projet_id "
        "LEFT JOIN approbations_temps a "
        "ON a.feuille_id=f.id AND a.projet_id=p.id "
        "WHERE f.semaine_debut=?";

    if (employe) {
        sql += " AND f.employe_id=?";
    }
    else if (m_role == "gestionnaire") {
        sql +=
            " AND p.gestionnaire_id=? "
            "AND f.statut IN ('soumise','approuvee') "
            "AND a.projet_id IS NOT NULL";
    }

    sql += " ORDER BY s.date_travail, u.nom, s.id";

    if (!q.prepare(sql)) {
        m_statut->setText(q.lastError().text());
        return;
    }

    q.addBindValue(debut);

    if (m_role != "administrateur")
        q.addBindValue(m_userId);

    if (!q.exec()) {
        m_statut->setText(q.lastError().text());
        return;
    }

    qlonglong centiemes = 0;

    while (q.next()) {
        const int row = m_table->rowCount();

        m_table->insertRow(row);

        centiemes += qRound64(q.value(5).toDouble() * 100);

        for (int i = 0; i < 8; ++i) {

            QString texte = q.value(i).toString();

            if (i == 5) {
                texte = QString::number(
                    q.value(i).toDouble(), 'f', 2);
            }

            if (i == 7) {
                texte =
                    libelle(q.value(7).toString()) +
                    " / " +
                    libelleDecision(q.value(8).toString());
            }

            m_table->setItem(
                row, i, new QTableWidgetItem(texte));
        }
    }

    m_total->setText(
        QString("Total de la sélection hebdomadaire : %1 h")
            .arg(centiemes / 100.0, 0, 'f', 2));

    if (employe) {

        m_statut->setText(
            QString("Du %1 au %2 — %3")
                .arg(
                    debut.toString(Qt::ISODate),
                    debut.addDays(6).toString(Qt::ISODate),
                    libelle(statut))
            + (commentaire.isEmpty()
                ? QString()
                : QString(" — %1").arg(commentaire)));

        const bool editable = modifiable(statut);

        m_ajouter->setEnabled(editable);

        m_modifier->setEnabled(
            editable && m_table->rowCount() > 0);

        m_supprimer->setEnabled(
            editable && m_table->rowCount() > 0);

        m_soumettre->setEnabled(
            editable && m_table->rowCount() > 0);
    }
    else {
        m_statut->setText(
            m_role == "administrateur"
                ? "Toutes les saisies — consultation"
                : "Saisies soumises ou approuvées de vos projets — consultation");
    }
}

// ==========================================
// SAISIE ET MODIFICATION DES HEURES
// ==========================================

void TimesheetPage::saisir(bool modification)
{
    if (m_role != "employe" || !sessionValide()) {
        erreur("Accès non autorisé.");
        return;
    }

    const auto debut = semaine();
    const qlonglong id = modification ? selection() : 0;

    if (modification && id <= 0) {
        erreur("Sélectionnez une saisie.");
        return;
    }

    QDialog dlg(this);

    dlg.setWindowTitle(
        modification
            ? "Modifier une saisie"
            : "Saisir des heures");

    auto *form = new QFormLayout(&dlg);

    auto *tache = new QComboBox;

    tache->addItem(
        "Sélectionner une tâche", QVariant());

    QSqlQuery choix;

    choix.prepare(
        "SELECT t.id,p.code,t.titre "
        "FROM taches t "
        "JOIN projets p ON p.id=t.projet_id "
        "WHERE t.assigne_a=? "
        "AND t.statut<>'termine' "
        "AND p.statut<>'termine' "
        "ORDER BY p.code,t.titre");

    choix.addBindValue(m_userId);

    if (!choix.exec()) {
        erreur(choix.lastError().text());
        return;
    }

    while (choix.next()) {
        tache->addItem(
            choix.value(1).toString() +
            " — " +
            choix.value(2).toString(),
            choix.value(0));
    }

    choix.finish();

    auto *date = new QDateEdit(debut);

    date->setCalendarPopup(true);
    date->setDisplayFormat("yyyy-MM-dd");
    date->setDateRange(debut, debut.addDays(6));

    auto *heures = new QDoubleSpinBox;

    heures->setDecimals(2);
    heures->setRange(0.01, 24);
    heures->setSingleStep(0.25);
    heures->setValue(1);
    heures->setSuffix(" h");

    auto *notes = new QTextEdit;

    notes->setMaximumHeight(100);
    notes->setPlaceholderText(
        "Décrivez brièvement le travail effectué");

    if (modification) {

        QSqlQuery q;

        q.prepare(
            "SELECT s.tache_id,s.date_travail,s.heures,s.notes "
            "FROM saisies_temps s "
            "JOIN feuilles_temps f ON f.id=s.feuille_id "
            "WHERE s.id=? AND f.employe_id=? "
            "AND f.semaine_debut=? "
            "AND f.statut IN ('brouillon','rejetee')");

        q.addBindValue(id);
        q.addBindValue(m_userId);
        q.addBindValue(debut);

        if (!q.exec() || !q.next()) {
            erreur("Saisie non modifiable.");
            return;
        }

        const int index = tache->findData(q.value(0));

        if (index <= 0) {
            erreur(
                "La tâche d'origine est fermée ou n'est plus "
                "affectée à votre compte. Vous pouvez supprimer "
                "la saisie si nécessaire.");
            return;
        }

        tache->setCurrentIndex(index);
        date->setDate(q.value(1).toDate());
        heures->setValue(q.value(2).toDouble());
        notes->setPlainText(q.value(3).toString());
    }

    form->addRow("Projet / tâche :", tache);
    form->addRow("Date :", date);
    form->addRow("Heures :", heures);
    form->addRow("Note obligatoire :", notes);

    auto *boutons = new QDialogButtonBox(
        QDialogButtonBox::Save |
        QDialogButtonBox::Cancel);

    form->addRow(boutons);

    connect(boutons, &QDialogButtonBox::rejected,
            &dlg, &QDialog::reject);

    connect(boutons, &QDialogButtonBox::accepted,
            &dlg, [&] {

        const qlonglong tacheId =
            tache->currentData().toLongLong();

        const qlonglong valeur =
            qRound64(heures->value() * 100);

        const QString note =
            notes->toPlainText().trimmed();

        if (note.isEmpty() || note.size() > 1000) {

            QMessageBox::warning(
                &dlg, "Validation",
                "Décrivez le travail effectué "
                "(1 à 1 000 caractères).");

            notes->setFocus();
            return;
        }

        if (tacheId <= 0 ||
            valeur <= 0 ||
            valeur > 2400 ||
            date->date() < debut ||
            date->date() > debut.addDays(6)) {

            erreur("Vérifiez la tâche, la date et les heures.");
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

        QSqlQuery creation(db);

        creation.prepare(
            "INSERT INTO feuilles_temps "
            "(employe_id,semaine_debut) VALUES (?,?) "
            "ON DUPLICATE KEY UPDATE id=id");

        creation.addBindValue(m_userId);
        creation.addBindValue(debut);

        if (!creation.exec()) {
            echec(creation.lastError().text());
            return;
        }

        creation.finish();

        QSqlQuery f(db);

        f.prepare(
            "SELECT id,statut FROM feuilles_temps "
            "WHERE employe_id=? AND semaine_debut=? "
            "FOR UPDATE");

        f.addBindValue(m_userId);
        f.addBindValue(debut);

        if (!f.exec() ||
            !f.next() ||
            !modifiable(f.value(1).toString())) {

            echec("Cette feuille est verrouillée.");
            return;
        }

        const qlonglong feuille =
            f.value(0).toLongLong();

        f.finish();

        QSqlQuery v(db);

        v.prepare(
            "SELECT t.id FROM taches t "
            "JOIN projets p ON p.id=t.projet_id "
            "WHERE t.id=? AND t.assigne_a=? "
            "AND t.statut<>'termine' "
            "AND p.statut<>'termine' FOR UPDATE");

        v.addBindValue(tacheId);
        v.addBindValue(m_userId);

        if (!v.exec() || !v.next()) {
            echec("Tâche fermée ou non affectée à votre compte.");
            return;
        }

        v.finish();

        QSqlQuery total(db);

        total.prepare(
            "SELECT COALESCE(SUM(heures),0) "
            "FROM saisies_temps "
            "WHERE feuille_id=? "
            "AND date_travail=? AND id<>?");

        total.addBindValue(feuille);
        total.addBindValue(date->date());
        total.addBindValue(id);

        if (!total.exec() || !total.next()) {
            echec(total.lastError().text());
            return;
        }

        if (qRound64(total.value(0).toDouble() * 100)
                + valeur > 2400) {

            echec(
                "Le total quotidien ne peut pas dépasser 24 heures.");
            return;
        }

        total.finish();

        QSqlQuery q(db);

        q.prepare(
            modification
                ? "UPDATE saisies_temps "
                  "SET tache_id=?,date_travail=?,heures=?,notes=? "
                  "WHERE feuille_id=? AND id=?"
                : "INSERT INTO saisies_temps "
                  "(tache_id,date_travail,heures,notes,feuille_id) "
                  "VALUES (?,?,?,?,?)");

        q.addBindValue(tacheId);
        q.addBindValue(date->date());

        q.addBindValue(
            QString::number(valeur / 100.0, 'f', 2));

        q.addBindValue(note);
        q.addBindValue(feuille);

        if (modification)
            q.addBindValue(id);

        if (!q.exec()) {
            echec(q.lastError().text());
            return;
        }

        q.finish();

        if (!db.commit()) {
            echec(db.lastError().text());
            return;
        }

        dlg.accept();
    });

    if (dlg.exec() == QDialog::Accepted)
        charger();
}

// ==========================================
// SUPPRESSION D'UNE SAISIE
// ==========================================

void TimesheetPage::supprimer()
{
    if (m_role != "employe" || !sessionValide())
        return;

    const qlonglong id = selection();

    if (id <= 0) {
        erreur("Sélectionnez une saisie.");
        return;
    }

    if (QMessageBox::question(
            this,
            "Confirmer",
            "Supprimer cette saisie ?",
            QMessageBox::Yes | QMessageBox::No,
            QMessageBox::No) != QMessageBox::Yes) {

        return;
    }

    if (!sessionValide())
        return;

    QSqlDatabase db = QSqlDatabase::database();

    if (!db.transaction()) {
        erreur(db.lastError().text());
        return;
    }

    auto echec = [&](const QString &msg) {
        db.rollback();
        erreur(msg);
    };

    QSqlQuery f(db);

    f.prepare(
        "SELECT id,statut FROM feuilles_temps "
        "WHERE employe_id=? AND semaine_debut=? "
        "FOR UPDATE");

    f.addBindValue(m_userId);
    f.addBindValue(semaine());

    if (!f.exec() ||
        !f.next() ||
        !modifiable(f.value(1).toString())) {

        echec("Cette feuille est verrouillée.");
        return;
    }

    const auto feuille = f.value(0).toLongLong();

    f.finish();

    QSqlQuery q(db);

    q.prepare(
        "DELETE FROM saisies_temps "
        "WHERE id=? AND feuille_id=?");

    q.addBindValue(id);
    q.addBindValue(feuille);

    if (!q.exec() || q.numRowsAffected() != 1) {
        echec("Suppression impossible : " + q.lastError().text());
        return;
    }

    q.finish();

    if (!db.commit()) {
        echec(db.lastError().text());
        return;
    }

    charger();
}

// ==========================================
// SOUMISSION POUR APPROBATION
// ==========================================

void TimesheetPage::soumettre()
{
    if (m_role != "employe" || !sessionValide())
        return;

    if (QMessageBox::question(
            this,
            "Soumettre",
            "Soumettre cette semaine pour approbation ? "
            "Les saisies ne seront plus modifiables "
            "pendant la validation.",
            QMessageBox::Yes | QMessageBox::No,
            QMessageBox::No) != QMessageBox::Yes) {

        return;
    }

    if (!sessionValide())
        return;

    QSqlDatabase db = QSqlDatabase::database();

    if (!db.transaction()) {
        erreur(db.lastError().text());
        return;
    }

    auto echec = [&](const QString &msg) {
        db.rollback();
        erreur(msg);
    };

    QSqlQuery f(db);

    f.prepare(
        "SELECT id,statut FROM feuilles_temps "
        "WHERE employe_id=? AND semaine_debut=? "
        "FOR UPDATE");

    f.addBindValue(m_userId);
    f.addBindValue(semaine());

    if (!f.exec() ||
        !f.next() ||
        !modifiable(f.value(1).toString())) {

        echec("Feuille introuvable ou verrouillée.");
        return;
    }

    const auto feuille = f.value(0).toLongLong();

    f.finish();

    QSqlQuery t(db);

    t.prepare(
        "SELECT DISTINCT p.id, COALESCE(u.id,0) "
        "FROM saisies_temps s "
        "JOIN taches t ON t.id=s.tache_id "
        "JOIN projets p ON p.id=t.projet_id "
        "LEFT JOIN utilisateurs u "
        "ON u.id=p.gestionnaire_id "
        "AND u.actif=1 AND u.role='gestionnaire' "
        "WHERE s.feuille_id=?");

    t.addBindValue(feuille);

    if (!t.exec()) {
        echec(t.lastError().text());
        return;
    }

    QList<qlonglong> projets;

    while (t.next()) {

        if (t.value(1).toLongLong() <= 0) {

            t.finish();

            echec(
                "Un projet de cette feuille n'a pas de "
                "gestionnaire actif. Contactez l'administrateur.");

            return;
        }

        projets.append(t.value(0).toLongLong());
    }

    t.finish();

    if (projets.isEmpty()) {
        echec("Une feuille vide ne peut pas être soumise.");
        return;
    }

    QSqlQuery reset(db);

    reset.prepare(
        "DELETE FROM approbations_temps "
        "WHERE feuille_id=?");

    reset.addBindValue(feuille);

    if (!reset.exec()) {
        echec(reset.lastError().text());
        return;
    }

    reset.finish();

    for (const auto projet : projets) {

        QSqlQuery a(db);

        a.prepare(
            "INSERT INTO approbations_temps "
            "(feuille_id,projet_id) VALUES (?,?)");

        a.addBindValue(feuille);
        a.addBindValue(projet);

        if (!a.exec()) {
            echec(a.lastError().text());
            return;
        }
    }

    QSqlQuery q(db);

    q.prepare(
        "UPDATE feuilles_temps "
        "SET statut='soumise', "
        "date_soumission=CURRENT_TIMESTAMP, "
        "commentaire=NULL WHERE id=?");

    q.addBindValue(feuille);

    if (!q.exec()) {
        echec(q.lastError().text());
        return;
    }

    q.finish();

    if (!db.commit()) {
        echec(db.lastError().text());
        return;
    }

    charger();

    QMessageBox::information(
        this,
        "Feuille de temps",
        "Feuille soumise pour approbation.");
}