# Plan de validation finale — LAG Inc.

**Statut : à exécuter.** Aucun test fonctionnel Windows/MySQL n'est déclaré réussi.

## Mise en service

1. Cloner ou ouvrir la branche sprint-5-corrections dans CLion.
2. Utiliser une instance MySQL de test séparée des données réelles. Exécuter sql/01_schema.sql sur une base neuve. Sur une base existante, sauvegarder et examiner les types/colonnes avant les migrations 02 à 06.
3. Configurer Qt 6 Widgets/Sql et le pilote QMYSQL. Renseigner les variables d'environnement LAG_DB_USER et LAG_DB_PASSWORD dans la configuration CLion.
4. Compiler avec CMake puis exécuter ctest --test-dir build --output-on-failure (adapter build au dossier de compilation).
5. Créer quatre comptes fictifs : un administrateur, deux gestionnaires et un employé. Attribuer le premier rôle administrateur via MySQL conformément au README.

## Matrice de validation proposée (version du cahier à confirmer)

| Cas | Fonctionnalité | Vérification attendue |
| --- | --- | --- |
| V01 | Utilisateurs | Créer, modifier, désactiver et attribuer un rôle ; refuser la connexion d'un compte désactivé |
| V02 | Projets | Code unique, responsable, budget et dates cohérentes ; refuser la suppression d'un projet actif |
| V03 | Sous-tâches | Créer trois niveaux, changer le parent, refuser les cycles et les parents hors projet |
| V04 | Modèles | Dupliquer une structure indépendante et confirmer la suppression du modèle |
| V05 | Affectations | Attribuer une tâche à un employé actif ; refuser un compte inactif |
| V06 | Avancement | Passer une tâche par les trois statuts ; actualiser liste et Kanban |
| V07 | Saisie du temps | Saisir des heures avec date et notes ; refuser une tâche fermée |
| V08 | Feuille hebdomadaire | Total exact, navigation entre semaines, soumission |
| V09 | Approbation | Approuver, rejeter avec motif, corriger, resoumettre et refuser la modification d'une feuille approuvée |
| V10 | Suivi des heures | Vérifier le budget, l'estimation, le total approuvé et l'écart ; pas de double comptage des saisies |
| V11 | Accès | Deux gestionnaires distincts, employé limité à ses tâches, admin global ; vérifier aussi la révocation d'un compte |
| V12 | Persistance | Fermer puis relancer l'application, vérifier les données |
| V13 | Compatibilité | Compiler et démarrer sur Windows 11 ; vérifier la résolution des écrans |
| V14 | Performance | Mesurer les temps de réponse sur des données représentatives et comparer aux critères du cahier |
| V15 | Ergonomie | Faire valider les menus et le parcours de saisie par le client |

Scénarios détaillés : tests_modeles_projets.md, tests_feuilles_temps.md et tests_approbations_heures.md.

Pour chaque test, renseigner la date, le commit, le résultat observé, le statut (réussi/échoué) et une preuve réelle. Ne pas clôturer les Issues avant validation. Les choix concernant l'approbation administrateur, la validation par projet, l'inscription publique et la présence du mot de passe doivent être confirmés avec le client. Le code est une application de démonstration : le contrôle d'accès applicatif ne remplace pas des privilèges SQL distincts ni un service serveur sécurisé.
