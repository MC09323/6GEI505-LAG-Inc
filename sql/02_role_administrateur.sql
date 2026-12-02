-- À exécuter sur une base lag_inc existante après sauvegarde.
USE lag_inc;
ALTER TABLE utilisateurs MODIFY COLUMN role
    ENUM('employe','gestionnaire','administrateur') NOT NULL DEFAULT 'employe';
-- Initialiser le premier administrateur uniquement depuis MySQL Workbench,
-- avec un compte créé normalement dans l'application.
-- Remplacer le courriel par celui du compte dédié et retirer les commentaires.
-- UPDATE utilisateurs SET role = 'administrateur'
-- WHERE courriel = 'admin@example.invalid' AND actif = 1;
-- SELECT id, courriel, role, actif FROM utilisateurs;
