# Tests prévus — US-04 : modèles de projets

Statut : à exécuter sur Windows avec MySQL. Aucun résultat de test n'est déclaré.

| Cas | Action | Résultat attendu |
| --- | --- | --- |
| CT-MOD-01 | Enregistrer un projet contenant trois niveaux de sous-tâches | Modèle enregistré avec sa structure et ses estimations |
| CT-MOD-02 | Dupliquer avec un nouveau code | Nouveau projet indépendant, nouveaux identifiants, parents correctement remappés |
| CT-MOD-03 | Réutiliser un code existant | Échec sans projet ni tâche partiellement créés |
| CT-MOD-04 | Modifier le projet d'origine après sauvegarde | Le modèle reste inchangé |
| CT-MOD-05 | Vérifier les affectations, statuts, dates et heures | Aucune affectation ou heure réelle copiée, statuts à faire, échéances décalées |
| CT-MOD-06 | Annuler puis confirmer la suppression | Modèle conservé puis supprimé ; projets existants intacts |
| CT-MOD-07 | Ouvrir avec un autre gestionnaire puis un employé | Pas d'accès aux modèles d'autrui, aucun menu pour l'employé |
| CT-MOD-08 | Ouvrir avec un administrateur | Tous les modèles consultables et gérables |
