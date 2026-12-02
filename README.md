# LAG Inc. – 6GEI505

Application de gestion de projets et du temps, C++17, Qt 6 Widgets/Sql et MySQL.

## Démarrage (Windows / CLion)

1. Installer Qt 6 (Widgets, Sql et pilote QMYSQL ou QODBC compatible avec le compilateur), CMake et MySQL.
2. Pour une installation neuve, exécuter `sql/01_schema.sql` dans MySQL Workbench. Pour une base existante, sauvegarder les données et comparer la structure des tables : CREATE TABLE IF NOT EXISTS ne réalise pas de migration.
3. Configurer les variables d'environnement dans CLion (Run > Edit Configurations) : LAG_DB_USER et LAG_DB_PASSWORD, et si nécessaire LAG_DB_HOST (127.0.0.1), LAG_DB_PORT (3306), LAG_DB_NAME (lag_inc). Utiliser un compte MySQL dédié, avec les droits nécessaires sur cette base. Ne pas commiter les identifiants.
4. Recharger CMake, compiler et lancer LAG_Inc.

## État de développement

Cette branche intègre les travaux du sprint 4 et prépare leur validation. Les écrans de connexion, projets et tâches restent à tester sur Windows avec une vraie base MySQL. Le rôle administrateur et la gestion des comptes sont ajoutés, mais restent à tester. Le contrôle de propriété des projets et les champs code, responsable et budget ont été ajoutés et restent à tester. La hiérarchie des tâches et la vue Kanban sont ajoutées et restent à tester. Les modèles de projets sont ajoutés et restent à tester. Les feuilles de temps (saisie, consultation et soumission) sont ajoutées et restent à tester. Le traitement des approbations et les indicateurs estimé/réel sont ajoutés et restent à tester. L'inscription publique crée uniquement un compte Employé.

Les rapports et maquettes antérieurs sont conservés dans docs/ et sprint_reports/.

## Initialisation de l'administrateur (US-01)

Sur une base existante, sauvegarder puis exécuter `sql/02_role_administrateur.sql`. Sur une installation neuve, le schéma 01 contient déjà les trois rôles. Créer un compte dédié depuis l'écran d'inscription et, dans MySQL Workbench, attribuer le rôle administrateur à ce seul compte en adaptant la requête commentée du script 02. Ne pas publier son mot de passe. Se reconnecter pour voir le menu Utilisateurs. Tester création, modification, désactivation et refus d'accès des comptes employés. La gestion des sessions déjà ouvertes après un changement de rôle reste à renforcer ; ne pas utiliser cette version comme système de sécurité de production.

## Migration des projets (US-02, US-11)

Sur une base antérieure, effectuer une sauvegarde puis appliquer `sql/03_projets_responsables.sql` une seule fois après le script 02 (vérifier les types réels des clés avant les ALTER TABLE). Ne pas lancer ce script sur une installation neuve : le schéma 01 contient les champs. Les projets existants restent sans responsable jusqu'à ce que l'administrateur les attribue. Le statut « en_cours » correspond à un projet actif. Les gestionnaires modifient leurs projets et leurs tâches ; les autres projets sont consultables en lecture seule. Le responsable d'un nouveau projet est automatiquement le gestionnaire connecté, ou choisi par l'administrateur. Tester avec deux gestionnaires, un administrateur et un employé. Cette séparation dans l'application ne constitue pas une isolation de sécurité MySQL pour un utilisateur disposant directement du compte SQL partagé.

## Sous-tâches et Kanban (US-03, US-06)

Sur une base existante, sauvegarder puis appliquer `sql/04_hierarchie_taches.sql` après les migrations précédentes. Sur une installation neuve, le script 01 suffit. Dans Tâches, sélectionner un projet puis créer ou modifier une tâche en choisissant sa tâche parente (ou aucune). Le parent doit appartenir au même projet ; les boucles sont refusées par l'application, et la suppression d'une tâche ayant des enfants est bloquée. La liste indique la profondeur de chaque sous-tâche. Le bouton Vue Kanban affiche les trois statuts et leurs compteurs. Le double-clic ouvre la modification pour un utilisateur autorisé ; pas de glisser-déposer. Les employés ne voient toujours que leurs tâches affectées. Tests à réaliser : trois niveaux ou plus, changement de parent, tentative de boucle, parent d'un autre projet, suppression d'un parent, changement de statut, lecture seule d'un autre gestionnaire.

## Modèles de projets (US-04)

Sur une base existante, appliquer `sql/05_modeles_projets.sql` après sauvegarde et les migrations précédentes. Une installation neuve utilise uniquement le script 01. Dans Projets > Modèles de projets, sélectionner un projet autorisé, enregistrer un modèle, puis sélectionner ce modèle et créer un nouveau projet avec un code unique. La copie préserve la hiérarchie et les estimations, décale les échéances et remet les tâches à faire, sans affectation ni saisie de temps. Le modèle est indépendant du projet d'origine. Le gestionnaire voit ses modèles ; l'administrateur peut tous les consulter et gérer. La suppression exige une confirmation et ne supprime aucun projet. Vérifier les doublons de code, l'indépendance de la copie, les sous-tâches, les accès et la suppression annulée/confirmée. Les tests Windows/MySQL restent à réaliser.

## Feuilles de temps (US-07, US-08)

Pour une base existante, sauvegarder puis exécuter `sql/06_feuilles_temps.sql` après les migrations précédentes. Sur une base neuve, exécuter seulement le schéma 01. L'employé sélectionne une semaine (lundi à dimanche), une tâche ouverte qui lui est affectée, une date, une durée positive et éventuellement des notes. Le total quotidien est limité à 24 h. Le total hebdomadaire est calculé depuis MySQL. Les brouillons et feuilles rejetées sont modifiables ; les feuilles soumises ou approuvées ne le sont pas. La soumission crée une demande en attente par projet et remet les décisions à zéro lors d'une nouvelle soumission. Le gestionnaire consulte uniquement les saisies soumises de ses projets ; l'administrateur a une vue globale en lecture seule. La décision d'approbation est gérée dans le module Approbations. Les tâches possédant des saisies ne peuvent pas être supprimées (clé étrangère). Tester avec des données fictives avant toute utilisation réelle.

## Approbations et suivi des heures (US-09, US-10)

Aucune nouvelle migration : le script 06 fournit les tables nécessaires. Le gestionnaire traite seulement les demandes de ses projets. L'administrateur consulte toutes les demandes, sans pouvoir décider à la place du gestionnaire (choix de conception à confirmer avec le client). Une feuille est approuvée uniquement après accord de tous les projets ; un rejet avec motif retourne la feuille complète à l'employé. La nouvelle soumission réinitialise les décisions. Les feuilles soumises et approuvées restent verrouillées par l'application. Les décisions et changements de statut sont transactionnels. Le tableau de bord affiche les heures hebdomadaires saisies pour l'employé, approuvées pour la gestion, et un bouton de comparaison estimé/réel par projet et tâche (seules les feuilles entièrement approuvées sont comptabilisées). Les heures des tâches parentes et enfants sont additionnées : éviter les estimations redondantes. L'écart vaut réel moins estimé. Tester avec deux gestionnaires et une feuille multi-projets, notamment refus, correction, resoumission et verrouillage. Les tests Windows/MySQL restent à exécuter.

## Validation avant intégration

Compiler avec `cmake -S . -B build` puis `cmake --build build --config Debug` (utiliser le kit Qt de CLion ou préciser CMAKE_PREFIX_PATH si nécessaire). Lancer `ctest --test-dir build -C Debug --output-on-failure`. Le test automatisé password_hash vérifie le module de hachage existant, pas les parcours de l'application. Les tests manuels sont répertoriés dans docs/plan_validation_finale.md. Ne pas exécuter les migrations 02–06 sur une base neuve qui utilise déjà le schéma 01. Aucune fusion dans main avant validation de l'équipe.

## Connexion MySQL par ODBC sous Windows

Si Qt ne fournit pas QMYSQL, utiliser le pilote Qt QODBC et MySQL Connector/ODBC 64 bits. Configurer LAG_DB_DRIVER=QODBC et LAG_DB_DSN=LAG_Inc (ou le nom réel du DSN 64 bits). Si le DSN possède déjà ses paramètres de connexion, ne pas définir LAG_DB_USER ni LAG_DB_PASSWORD : le mode QODBC utilise directement le DSN. Sinon, renseigner les deux variables localement, jamais dans Git. En PowerShell, retirer les anciennes valeurs de session avec `Remove-Item Env:LAG_DB_USER, Env:LAG_DB_PASSWORD -ErrorAction SilentlyContinue`. Sans LAG_DB_NAME explicite, le DSN détermine la base ; avec LAG_DB_NAME, l'application sélectionne la base indiquée après connexion. Le mode QMYSQL reste disponible par défaut. Tester ODBC, les transactions, les dates et la duplication sur une base séparée avant de modifier les données existantes. Les identifiants des copies sont récupérés par SELECT LAST_INSERT_ID() sur la même connexion MySQL, y compris en mode ODBC.
