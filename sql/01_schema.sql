-- ==========================================
-- LAG Inc. - Gestion de projets et du temps
-- Base de données MySQL
-- ==========================================

-- Création de la base de données
CREATE DATABASE IF NOT EXISTS lag_inc
CHARACTER SET utf8mb4
COLLATE utf8mb4_unicode_ci;

USE lag_inc;

-- ==========================================
-- Table des utilisateurs
-- ==========================================

CREATE TABLE IF NOT EXISTS utilisateurs (

                                            id BIGINT UNSIGNED AUTO_INCREMENT PRIMARY KEY,

                                            prenom VARCHAR(80) NOT NULL,

    nom VARCHAR(80) NOT NULL,

    courriel VARCHAR(254) NOT NULL UNIQUE,

    mot_de_passe_hash VARCHAR(255) NOT NULL,

    role ENUM('employe', 'gestionnaire', 'administrateur')
    NOT NULL DEFAULT 'employe',

    actif BOOLEAN NOT NULL DEFAULT TRUE,

    date_creation TIMESTAMP NOT NULL
    DEFAULT CURRENT_TIMESTAMP

    ) ENGINE=InnoDB;

-- Tables nécessaires au code du sprint 4.
-- Installation neuve : ce script ne supprime aucune table ni donnée.
CREATE TABLE IF NOT EXISTS projets (
    id BIGINT UNSIGNED AUTO_INCREMENT PRIMARY KEY,
    nom VARCHAR(200) NOT NULL,
    code VARCHAR(64) NOT NULL UNIQUE,
    gestionnaire_id BIGINT UNSIGNED NULL,
    budget_heures DECIMAL(10,2) NOT NULL DEFAULT 0,
    description TEXT,
    date_debut DATE NOT NULL,
    date_fin DATE NOT NULL,
    statut ENUM('en_attente','en_cours','termine') NOT NULL DEFAULT 'en_attente',
    date_creation TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    date_modification TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
    CONSTRAINT fk_projets_gestionnaire FOREIGN KEY (gestionnaire_id) REFERENCES utilisateurs(id) ON DELETE RESTRICT
) ENGINE=InnoDB;

CREATE TABLE IF NOT EXISTS taches (
    id BIGINT UNSIGNED AUTO_INCREMENT PRIMARY KEY,
    projet_id BIGINT UNSIGNED NOT NULL,
    parent_id BIGINT UNSIGNED NULL,
    titre VARCHAR(200) NOT NULL,
    description TEXT,
    assigne_a BIGINT UNSIGNED NULL,
    statut ENUM('a_faire','en_cours','termine') NOT NULL DEFAULT 'a_faire',
    heures_estimees DECIMAL(8,2) NOT NULL DEFAULT 0,
    date_echeance DATE,
    date_creation TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    date_modification TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
    CONSTRAINT fk_taches_projet FOREIGN KEY (projet_id) REFERENCES projets(id) ON DELETE RESTRICT,
    CONSTRAINT fk_taches_employe FOREIGN KEY (assigne_a) REFERENCES utilisateurs(id) ON DELETE RESTRICT,
    UNIQUE KEY uq_taches_projet_id (projet_id, id),
    CONSTRAINT fk_taches_parent FOREIGN KEY (projet_id, parent_id) REFERENCES taches(projet_id, id) ON DELETE RESTRICT ON UPDATE RESTRICT,
    INDEX idx_taches_employe (assigne_a)
) ENGINE=InnoDB;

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
