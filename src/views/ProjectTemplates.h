#pragma once

#include <QtGlobal>

class QWidget;

bool ouvrirModelesProjets(
    QWidget *parent,
    qlonglong utilisateurId,
    bool administrateur);