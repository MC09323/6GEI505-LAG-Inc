-- Base existante : après sauvegarde et migrations précédentes.
USE lag_inc;

-- US-07/08 : une feuille hebdomadaire par employé.
CREATE TABLE IF NOT EXISTS feuilles_temps (
    id BIGINT UNSIGNED AUTO_INCREMENT PRIMARY KEY,
    employe_id BIGINT UNSIGNED NOT NULL,
    semaine_debut DATE NOT NULL,
    statut ENUM('brouillon','soumise','approuvee','rejetee') NOT NULL DEFAULT 'brouillon',
    commentaire TEXT NULL,
    date_soumission DATETIME NULL,
    date_creation TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    UNIQUE KEY uq_feuille_semaine (employe_id,semaine_debut),
    CONSTRAINT fk_feuille_employe FOREIGN KEY (employe_id) REFERENCES utilisateurs(id) ON DELETE RESTRICT
) ENGINE=InnoDB;

CREATE TABLE IF NOT EXISTS saisies_temps (
    id BIGINT UNSIGNED AUTO_INCREMENT PRIMARY KEY,
    feuille_id BIGINT UNSIGNED NOT NULL,
    tache_id BIGINT UNSIGNED NOT NULL,
    date_travail DATE NOT NULL,
    heures DECIMAL(5,2) NOT NULL,
    notes VARCHAR(1000),
    CONSTRAINT chk_saisie_heures CHECK (heures > 0 AND heures <= 24),
    CONSTRAINT fk_saisie_feuille FOREIGN KEY (feuille_id) REFERENCES feuilles_temps(id) ON DELETE RESTRICT,
    CONSTRAINT fk_saisie_tache FOREIGN KEY (tache_id) REFERENCES taches(id) ON DELETE RESTRICT,
    INDEX idx_saisie_jour (feuille_id,date_travail)
) ENGINE=InnoDB;

-- Validation par projet : le statut global sera calculé par le module US-09.
CREATE TABLE IF NOT EXISTS approbations_temps (
    feuille_id BIGINT UNSIGNED NOT NULL,
    projet_id BIGINT UNSIGNED NOT NULL,
    statut ENUM('en_attente','approuvee','rejetee') NOT NULL DEFAULT 'en_attente',
    decide_par BIGINT UNSIGNED NULL,
    date_decision DATETIME NULL,
    commentaire TEXT NULL,
    PRIMARY KEY (feuille_id,projet_id),
    CONSTRAINT fk_app_feuille FOREIGN KEY (feuille_id) REFERENCES feuilles_temps(id) ON DELETE RESTRICT,
    CONSTRAINT fk_app_projet FOREIGN KEY (projet_id) REFERENCES projets(id) ON DELETE RESTRICT,
    CONSTRAINT fk_app_decideur FOREIGN KEY (decide_par) REFERENCES utilisateurs(id) ON DELETE RESTRICT
) ENGINE=InnoDB;
