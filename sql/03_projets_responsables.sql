-- Migration d'une base existante, après sauvegarde. Exécuter une seule fois.
-- Vérifier d'abord SHOW CREATE TABLE utilisateurs et projets.
USE lag_inc;
ALTER TABLE projets
    ADD COLUMN code VARCHAR(64) NULL,
    ADD COLUMN gestionnaire_id BIGINT UNSIGNED NULL,
    ADD COLUMN budget_heures DECIMAL(10,2) NOT NULL DEFAULT 0;
UPDATE projets SET code=CONCAT('PRJ-', id) WHERE code IS NULL;
ALTER TABLE projets MODIFY code VARCHAR(64) NOT NULL,
    ADD UNIQUE KEY uq_projets_code (code),
    ADD CONSTRAINT fk_projets_gestionnaire FOREIGN KEY (gestionnaire_id) REFERENCES utilisateurs(id) ON DELETE RESTRICT;
-- Les projets historiques ne sont pas attribués automatiquement.
-- L'administrateur doit ouvrir chaque projet et choisir le vrai gestionnaire.
SELECT id, code, nom, gestionnaire_id FROM projets ORDER BY id;
