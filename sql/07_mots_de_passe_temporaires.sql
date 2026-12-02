-- ==========================================
-- LAG Inc.
-- Migration des mots de passe temporaires
-- ==========================================

-- Selectionner la base existante avant execution.
-- Effectuer une sauvegarde au prealable.

SET @colonne_existe = (
    SELECT COUNT(*)
    FROM INFORMATION_SCHEMA.COLUMNS
    WHERE TABLE_SCHEMA = DATABASE()
      AND TABLE_NAME = 'utilisateurs'
      AND COLUMN_NAME = 'doit_changer_mdp'
);

SET @requete = IF(
    @colonne_existe = 0,
    'ALTER TABLE utilisateurs ADD COLUMN doit_changer_mdp TINYINT(1) NOT NULL DEFAULT 0',
    'SELECT ''Migration deja appliquee'' AS resultat'
);

PREPARE migration FROM @requete;
EXECUTE migration;
DEALLOCATE PREPARE migration;