-- Base existante : après sauvegarde et migrations précédentes.
USE lag_inc;

-- Modèles indépendants : instantané de la structure, sans données de temps ni affectations.
CREATE TABLE IF NOT EXISTS modeles_projets (
    id BIGINT UNSIGNED AUTO_INCREMENT PRIMARY KEY,
    nom VARCHAR(150) NOT NULL,
    cree_par BIGINT UNSIGNED NOT NULL,
    projet_origine VARCHAR(300) NOT NULL,
    description TEXT,
    budget_heures DECIMAL(10,2) NOT NULL DEFAULT 0,
    duree_jours INT UNSIGNED NOT NULL DEFAULT 0,
    nombre_taches INT UNSIGNED NOT NULL DEFAULT 0,
    structure_json JSON NOT NULL,
    date_creation TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    CONSTRAINT fk_modeles_createur FOREIGN KEY (cree_par) REFERENCES utilisateurs(id) ON DELETE RESTRICT,
    INDEX idx_modeles_createur (cree_par)
) ENGINE=InnoDB;
