# LAG Inc. – 6GEI505

Application de gestion de projets et du temps, C++17, Qt 6 Widgets/Sql et MySQL.

## Démarrage (Windows / CLion)

1. Installer Qt 6 (Widgets, Sql et pilote QMYSQL compatible avec le compilateur), CMake et MySQL.
2. Pour une installation neuve, exécuter `sql/01_schema.sql` dans MySQL Workbench. Pour une base existante, sauvegarder les données et comparer la structure des tables : CREATE TABLE IF NOT EXISTS ne réalise pas de migration.
3. Configurer les variables d'environnement dans CLion (Run > Edit Configurations) : LAG_DB_USER et LAG_DB_PASSWORD, et si nécessaire LAG_DB_HOST (127.0.0.1), LAG_DB_PORT (3306), LAG_DB_NAME (lag_inc). Utiliser un compte MySQL dédié, avec les droits nécessaires sur cette base. Ne pas commiter les identifiants.
4. Recharger CMake, compiler et lancer LAG_Inc.

## État de développement

Cette branche intègre les travaux du sprint 4 et prépare leur validation. Les écrans de connexion, projets et tâches restent à tester sur Windows avec une vraie base MySQL. Le rôle administrateur et la gestion des comptes sont ajoutés, mais restent à tester. Le contrôle de propriété des projets et les champs code, responsable et budget ont été ajoutés et restent à tester. La hiérarchie des tâches, les modèles, les feuilles de temps et l'approbation restent à compléter. L'inscription publique crée uniquement un compte Employé.

Les rapports et maquettes antérieurs sont conservés dans docs/ et sprint_reports/.

## Initialisation de l'administrateur (US-01)

Sur une base existante, sauvegarder puis exécuter `sql/02_role_administrateur.sql`. Sur une installation neuve, le schéma 01 contient déjà les trois rôles. Créer un compte dédié depuis l'écran d'inscription et, dans MySQL Workbench, attribuer le rôle administrateur à ce seul compte en adaptant la requête commentée du script 02. Ne pas publier son mot de passe. Se reconnecter pour voir le menu Utilisateurs. Tester création, modification, désactivation et refus d'accès des comptes employés. La gestion des sessions déjà ouvertes après un changement de rôle reste à renforcer ; ne pas utiliser cette version comme système de sécurité de production.

## Migration des projets (US-02, US-11)

Sur une base antérieure, effectuer une sauvegarde puis appliquer `sql/03_projets_responsables.sql` une seule fois après le script 02 (vérifier les types réels des clés avant les ALTER TABLE). Ne pas lancer ce script sur une installation neuve : le schéma 01 contient les champs. Les projets existants restent sans responsable jusqu'à ce que l'administrateur les attribue. Le statut « en_cours » correspond à un projet actif. Les gestionnaires modifient leurs projets et leurs tâches ; les autres projets sont consultables en lecture seule. Le responsable d'un nouveau projet est automatiquement le gestionnaire connecté, ou choisi par l'administrateur. Tester avec deux gestionnaires, un administrateur et un employé. Cette séparation dans l'application ne constitue pas une isolation de sécurité MySQL pour un utilisateur disposant directement du compte SQL partagé.
