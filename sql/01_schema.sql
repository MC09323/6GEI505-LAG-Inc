-- ==========================================
-- LAG Inc. - Gestion de projets et du temps
-- Projet final - 6GEI505
-- Base de données MySQL
-- ==========================================

CREATE DATABASE IF NOT EXISTS lag_inc
CHARACTER SET utf8mb4
COLLATE utf8mb4_unicode_ci;

USE lag_inc;

-- ==========================================
-- 1. TABLE DES UTILISATEURS
-- ==========================================

CREATE TABLE IF NOT EXISTS utilisateurs (
                                            id BIGINT UNSIGNED AUTO_INCREMENT PRIMARY KEY,
                                            prenom VARCHAR(80) NOT NULL,
    nom VARCHAR(80) NOT NULL,
    courriel VARCHAR(254) NOT NULL UNIQUE,
    mot_de_passe_hash VARCHAR(255) NOT NULL,

    role ENUM(
                 'employe',
                 'gestionnaire',
                 'administrateur'
             ) NOT NULL DEFAULT 'employe',

    actif BOOLEAN NOT NULL DEFAULT TRUE,

    doit_changer_mdp TINYINT(1) NOT NULL DEFAULT 0,

    date_creation TIMESTAMP NOT NULL
    DEFAULT CURRENT_TIMESTAMP

    ) ENGINE=InnoDB;

-- ==========================================
-- 2. TABLE DES PROJETS
-- ==========================================

CREATE TABLE IF NOT EXISTS projets (
                                       id BIGINT UNSIGNED AUTO_INCREMENT PRIMARY KEY,
                                       nom VARCHAR(200) NOT NULL,
    code VARCHAR(64) NOT NULL UNIQUE,
    gestionnaire_id BIGINT UNSIGNED NULL,
    budget_heures DECIMAL(10,2) NOT NULL DEFAULT 0,
    description TEXT,
    date_debut DATE NOT NULL,
    date_fin DATE NOT NULL,

    statut ENUM(
                   'en_attente',
                   'en_cours',
                   'termine'
               ) NOT NULL DEFAULT 'en_attente',

    date_creation TIMESTAMP NOT NULL
    DEFAULT CURRENT_TIMESTAMP,

    date_modification TIMESTAMP NOT NULL
    DEFAULT CURRENT_TIMESTAMP
    ON UPDATE CURRENT_TIMESTAMP,

    CONSTRAINT fk_projets_gestionnaire
    FOREIGN KEY (gestionnaire_id)
    REFERENCES utilisateurs(id)
    ON DELETE RESTRICT

    ) ENGINE=InnoDB;

-- ==========================================
-- 3. TABLE DES TACHES ET SOUS-TACHES
-- ==========================================

CREATE TABLE IF NOT EXISTS taches (
                                      id BIGINT UNSIGNED AUTO_INCREMENT PRIMARY KEY,
                                      projet_id BIGINT UNSIGNED NOT NULL,
                                      parent_id BIGINT UNSIGNED NULL,
                                      titre VARCHAR(200) NOT NULL,
    description TEXT,
    assigne_a BIGINT UNSIGNED NULL,

    statut ENUM(
                   'a_faire',
                   'en_cours',
                   'termine'
               ) NOT NULL DEFAULT 'a_faire',

    heures_estimees DECIMAL(8,2) NOT NULL DEFAULT 0,
    date_echeance DATE,

    date_creation TIMESTAMP NOT NULL
    DEFAULT CURRENT_TIMESTAMP,

    date_modification TIMESTAMP NOT NULL
    DEFAULT CURRENT_TIMESTAMP
    ON UPDATE CURRENT_TIMESTAMP,

    CONSTRAINT fk_taches_projet
    FOREIGN KEY (projet_id)
    REFERENCES projets(id)
    ON DELETE RESTRICT,

    CONSTRAINT fk_taches_employe
    FOREIGN KEY (assigne_a)
    REFERENCES utilisateurs(id)
    ON DELETE RESTRICT,

    UNIQUE KEY uq_taches_projet_id (projet_id, id),

    CONSTRAINT fk_taches_parent
    FOREIGN KEY (projet_id, parent_id)
    REFERENCES taches(projet_id, id)
    ON DELETE RESTRICT
    ON UPDATE RESTRICT,

    INDEX idx_taches_employe (assigne_a)

    ) ENGINE=InnoDB;

-- ==========================================
-- 4. TABLE DES MODELES DE PROJETS
-- ==========================================

-- Conservation de la structure du projet
-- sans les affectations ni les heures reelles.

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

    date_creation TIMESTAMP NOT NULL
    DEFAULT CURRENT_TIMESTAMP,

    CONSTRAINT fk_modeles_createur
    FOREIGN KEY (cree_par)
    REFERENCES utilisateurs(id)
    ON DELETE RESTRICT,

    INDEX idx_modeles_createur (cree_par)

    ) ENGINE=InnoDB;

-- ==========================================
-- 5. TABLE DES FEUILLES DE TEMPS
-- ==========================================

-- Une feuille hebdomadaire par employe.

CREATE TABLE IF NOT EXISTS feuilles_temps (
                                              id BIGINT UNSIGNED AUTO_INCREMENT PRIMARY KEY,
                                              employe_id BIGINT UNSIGNED NOT NULL,
                                              semaine_debut DATE NOT NULL,

                                              statut ENUM(
                                              'brouillon',
                                              'soumise',
                                              'approuvee',
                                              'rejetee'
) NOT NULL DEFAULT 'brouillon',

    commentaire TEXT NULL,
    date_soumission DATETIME NULL,

    date_creation TIMESTAMP NOT NULL
    DEFAULT CURRENT_TIMESTAMP,

    UNIQUE KEY uq_feuille_semaine (
                                      employe_id,
                                      semaine_debut
                                  ),

    CONSTRAINT fk_feuille_employe
    FOREIGN KEY (employe_id)
    REFERENCES utilisateurs(id)
    ON DELETE RESTRICT

    ) ENGINE=InnoDB;

-- ==========================================
-- 6. TABLE DES SAISIES DE TEMPS
-- ==========================================

CREATE TABLE IF NOT EXISTS saisies_temps (
                                             id BIGINT UNSIGNED AUTO_INCREMENT PRIMARY KEY,
                                             feuille_id BIGINT UNSIGNED NOT NULL,
                                             tache_id BIGINT UNSIGNED NOT NULL,
                                             date_travail DATE NOT NULL,
                                             heures DECIMAL(5,2) NOT NULL,
    notes VARCHAR(1000),

    CONSTRAINT chk_saisie_heures
    CHECK (heures > 0 AND heures <= 24),

    CONSTRAINT fk_saisie_feuille
    FOREIGN KEY (feuille_id)
    REFERENCES feuilles_temps(id)
    ON DELETE RESTRICT,

    CONSTRAINT fk_saisie_tache
    FOREIGN KEY (tache_id)
    REFERENCES taches(id)
    ON DELETE RESTRICT,

    INDEX idx_saisie_jour (
                              feuille_id,
                              date_travail
                          )

    ) ENGINE=InnoDB;

-- ==========================================
-- 7. TABLE DES APPROBATIONS
-- ==========================================

-- Validation des feuilles de temps par projet.

CREATE TABLE IF NOT EXISTS approbations_temps (
                                                  feuille_id BIGINT UNSIGNED NOT NULL,
                                                  projet_id BIGINT UNSIGNED NOT NULL,

                                                  statut ENUM(
                                                  'en_attente',
                                                  'approuvee',
                                                  'rejetee'
) NOT NULL DEFAULT 'en_attente',

    decide_par BIGINT UNSIGNED NULL,
    date_decision DATETIME NULL,
    commentaire TEXT NULL,

    PRIMARY KEY (
                    feuille_id,
                    projet_id
                ),

    CONSTRAINT fk_app_feuille
    FOREIGN KEY (feuille_id)
    REFERENCES feuilles_temps(id)
    ON DELETE RESTRICT,

    CONSTRAINT fk_app_projet
    FOREIGN KEY (projet_id)
    REFERENCES projets(id)
    ON DELETE RESTRICT,

    CONSTRAINT fk_app_decideur
    FOREIGN KEY (decide_par)
    REFERENCES utilisateurs(id)
    ON DELETE RESTRICT

    ) ENGINE=InnoDB;

-- ==========================================
-- FIN DU SCRIPT
-- ==========================================