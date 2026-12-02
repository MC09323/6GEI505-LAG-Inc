#pragma once

#include <QString>
#include <QStringList>
#include <QByteArray>
#include <QCryptographicHash>
#include <QRandomGenerator>

namespace LagAuth {

// ==========================================
// HACHAGE DU MOT DE PASSE
// ==========================================

inline QString hacherMotDePasse(
    const QString &motDePasse,
    const QByteArray &sel)
{
    QByteArray valeur = sel + motDePasse.toUtf8();

    for (int i = 0; i < 120000; ++i) {

        valeur = QCryptographicHash::hash(
            valeur,
            QCryptographicHash::Sha256);
    }

    return QStringLiteral("sha256-120000$")
           + QString::fromLatin1(sel.toHex())
           + QStringLiteral("$")
           + QString::fromLatin1(valeur.toHex());
}

// ==========================================
// GENERATION D'UN NOUVEAU HASH
// ==========================================

inline QString nouveauHash(
    const QString &motDePasse)
{
    QByteArray sel(16, '\0');

    for (int i = 0; i < sel.size(); ++i) {

        sel[i] = static_cast<char>(
            QRandomGenerator::system()->generate()
            & 0xff);
    }

    return hacherMotDePasse(motDePasse, sel);
}

// ==========================================
// VERIFICATION DU MOT DE PASSE
// ==========================================

inline bool verifierMotDePasse(
    const QString &motDePasse,
    const QString &stocke)
{
    const QStringList parties = stocke.split('$');

    if (parties.size() != 3 ||
        parties[0] != QStringLiteral("sha256-120000")) {

        return false;
    }

    const QByteArray sel =
        QByteArray::fromHex(parties[1].toLatin1());

    if (sel.size() != 16) {

        return false;
    }

    const QByteArray attendu =
        hacherMotDePasse(motDePasse, sel).toUtf8();

    const QByteArray obtenu = stocke.toUtf8();

    if (attendu.size() != obtenu.size()) {

        return false;
    }

    unsigned char difference = 0;

    for (int i = 0; i < attendu.size(); ++i) {

        difference |= static_cast<unsigned char>(
            attendu[i] ^ obtenu[i]);
    }

    return difference == 0;
}

}