# Tests prévus — feuilles de temps (US-07 / US-08)

Statut : non exécutés. À vérifier dans CLion avec une base MySQL de test.

| Cas | Action | Résultat attendu |
| --- | --- | --- |
| FT-01 | Saisir 2,50 h et 1,75 h sur deux tâches affectées dans une semaine | Total 4,25 h, persistance après reconnexion |
| FT-02 | Saisir sur une tâche terminée ou non affectée | Tâche absente du sélecteur ou refus au moment de l'enregistrement |
| FT-03 | Changer de semaine | Saisies et total propres à la semaine sélectionnée |
| FT-04 | Modifier et supprimer une saisie en brouillon | Total recalculé |
| FT-05 | Dépasser 24 h sur une même date | Refus |
| FT-06 | Soumettre une feuille vide | Refus |
| FT-07 | Soumettre une feuille avec deux projets et deux gestionnaires | Deux demandes en attente, feuille verrouillée |
| FT-08 | Tenter de modifier ou supprimer une feuille soumise | Refus même si l'interface n'a pas été rafraîchie |
| FT-09 | Consulter avec un autre employé / gestionnaire | Pas de données hors de son périmètre |
| FT-10 | Consulter avec un administrateur | Vue globale, pas de modification des heures |
| FT-11 | Soumettre une feuille dont un projet n'a pas de gestionnaire actif | Refus et aucune demande partielle |
