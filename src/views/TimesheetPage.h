#pragma once
#include <QWidget>
#include <QDate>
class QDateEdit;
class QTableWidget;
class QLabel;
class QPushButton;

class TimesheetPage : public QWidget
{
public:
    explicit TimesheetPage(const QString &role, QWidget *parent = nullptr);
    void refresh(qlonglong userId);
private:
    bool sessionValide() const;
    QDate semaine() const;
    qlonglong selection() const;
    void charger();
    void saisir(bool modification);
    void supprimer();
    void soumettre();
    void erreur(const QString &texte);
    QString m_role;
    qlonglong m_userId = 0;
    QDateEdit *m_date;
    QTableWidget *m_table;
    QLabel *m_statut;
    QLabel *m_total;
    QPushButton *m_ajouter;
    QPushButton *m_modifier;
    QPushButton *m_supprimer;
    QPushButton *m_soumettre;
};
