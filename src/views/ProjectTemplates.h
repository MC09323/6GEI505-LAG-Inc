#pragma once
#include <QtGlobal>
class QWidget;

// Retourne true si un nouveau projet a été créé.
bool ouvrirModelesProjets(QWidget *parent, qlonglong utilisateurId, bool administrateur);
