# Tests prévus — US-09 et US-10
Statut : non exécutés.
| Cas | Action | Résultat attendu |
| --- | --- | --- |
| AP-01 | Soumettre une feuille à un gestionnaire | Demande en attente ; détail des saisies accessible |
| AP-02 | Approuver la seule demande | Feuille approuvée et verrouillée |
| AP-03 | Approuver un des deux projets | Feuille encore soumise ; après le second accord, approuvée |
| AP-04 | Rejeter avec motif | Feuille rejetée, motif visible, saisies modifiables |
| AP-05 | Corriger puis resoumettre | Nouvelles demandes en attente |
| AP-06 | Autre gestionnaire, administrateur ou employé | Aucun pouvoir de décision hors périmètre ; administrateur en lecture seule |
| AP-07 | Deux sessions décident simultanément | Une seule décision acceptée pour chaque demande |
| AP-08 | Tâche estimée 10 h, 6 h approuvées, 3 h en attente | Réel 6 h, écart -4 h |
| AP-09 | Deux saisies approuvées pour une tâche | Estimation non dupliquée ; somme des heures réelles |
| AP-10 | Tentative de modification d'une feuille approuvée | Refus par le module de saisie |
