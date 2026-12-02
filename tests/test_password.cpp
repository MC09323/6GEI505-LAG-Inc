#include "../src/security/PasswordHash.h"
#include <QCoreApplication>
#include <QDebug>

int main(int argc,char **argv)
{
    QCoreApplication app(argc,argv);
    const QString mot = QStringLiteral("TestLAG-2026!");
    const QString a = LagAuth::nouveauHash(mot);
    const QString b = LagAuth::nouveauHash(mot);
    if (a == b || !LagAuth::verifierMotDePasse(mot,a) ||
        LagAuth::verifierMotDePasse(QStringLiteral("incorrect"),a) ||
        LagAuth::verifierMotDePasse(mot,QStringLiteral("invalide")) ||
        LagAuth::verifierMotDePasse(mot,a.left(25))) {
        qCritical() << "Echec des tests du hachage";
        return 1;
    }
    qInfo() << "Hachage : verification, rejet et sels distincts OK";
    return 0;
}
