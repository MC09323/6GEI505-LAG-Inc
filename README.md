# LAG Inc. – 6GEI505

Application de gestion de projets et du temps, C++17, Qt 6 Widgets/Sql et MySQL.

## Démarrage (Windows / CLion)

1. Installer Qt 6 (Widgets, Sql et pilote QMYSQL compatible avec le compilateur), CMake et MySQL.
2. Pour une installation neuve, exécuter `sql/01_schema.sql` dans MySQL Workbench. Pour une base existante, sauvegarder les données et comparer la structure des tables : CREATE TABLE IF NOT EXISTS ne réalise pas de migration.
3. Configurer les variables d'environnement dans CLion (Run > Edit Configurations) : LAG_DB_USER et LAG_DB_PASSWORD, et si nécessaire LAG_DB_HOST (127.0.0.1), LAG_DB_PORT (3306), LAG_DB_NAME (lag_inc). Utiliser un compte MySQL dédié, avec les droits nécessaires sur cette base. Ne pas commiter les identifiants.
4. Recharger CMake, compiler et lancer LAG_Inc.

## État de développement

Cette branche intègre les travaux du sprint 4 et prépare leur validation. Les écrans de connexion, projets et tâches restent à tester sur Windows avec une vraie base MySQL. Le rôle administrateur, le contrôle de propriété des projets, la hiérarchie des tâches, les modèles, les feuilles de temps et l'approbation restent à compléter. La sélection du rôle gestionnaire à l'inscription doit être revue lors de l'intégration de l'administrateur.

Les rapports et maquettes antérieurs sont conservés dans docs/ et sprint_reports/.
