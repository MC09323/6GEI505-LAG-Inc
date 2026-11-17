
#ifndef DASHBOARDWINDOW_H
#define DASHBOARDWINDOW_H

#include <QWidget>
#include <QString>

class DashboardWindow : public QWidget
{
public:
    explicit DashboardWindow(QWidget *parent = nullptr);

    DashboardWindow(const QString &prenomUtilisateur,
                    const QString &roleUtilisateur,
                    QWidget *parent = nullptr);
};

#endif
