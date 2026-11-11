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

    role ENUM('employe', 'gestionnaire')
    NOT NULL DEFAULT 'employe',

    actif BOOLEAN NOT NULL DEFAULT TRUE,

    date_creation TIMESTAMP NOT NULL
    DEFAULT CURRENT_TIMESTAMP

    ) ENGINE=InnoDB;