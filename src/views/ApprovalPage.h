#pragma once
#include <QWidget>
#include <QString>
class QTableWidget;
class QLabel;
class QPushButton;
class QCheckBox;

class ApprovalPage : public QWidget
{
public:
    explicit ApprovalPage(const QString &role, QWidget *parent=nullptr);
    void refresh(qlonglong userId);
private:
    bool sessionValide() const;
    void charger();
    void details();
    void decider(bool accepter);
    bool selection(qlonglong &feuille, qlonglong &projet) const;
    void erreur(const QString &texte);
    QString m_role;
    qlonglong m_userId=0;
    QTableWidget *m_table;
    QLabel *m_message;
    QPushButton *m_accepter;
    QPushButton *m_rejeter;
    QCheckBox *m_historique;
};
void afficherComparaisonHeures(QWidget *parent, qlonglong userId, const QString &role);
