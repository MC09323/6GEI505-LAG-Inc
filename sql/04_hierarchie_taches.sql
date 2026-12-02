-- Migration à exécuter une seule fois après sauvegarde (base existante uniquement).
USE lag_inc;
ALTER TABLE taches ADD COLUMN parent_id BIGINT UNSIGNED NULL,
    ADD UNIQUE KEY uq_taches_projet_id (projet_id, id),
    ADD CONSTRAINT fk_taches_parent FOREIGN KEY (projet_id, parent_id)
        REFERENCES taches(projet_id, id) ON DELETE RESTRICT ON UPDATE RESTRICT;
-- Les tâches précédentes restent des tâches principales.
-- Le code vérifie également l'absence de cycles dans la hiérarchie.
