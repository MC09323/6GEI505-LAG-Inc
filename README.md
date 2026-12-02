# LAG Inc. - Gestion de projets et du temps

## Projet final - 6GEI505

Université du Québec à Chicoutimi (UQAC)

### Membres de l'équipe

- Moussa Camara
- Amadou Founey Diallo

## 1. Présentation du projet

LAG Inc. est une application de gestion de projets, de tâches et
du temps de travail.

Elle permet aux administrateurs, aux gestionnaires et aux
employés de collaborer dans un environnement commun.

## 2. Technologies utilisées

- C++17
- Qt 6 Widgets
- MySQL
- QMYSQL / QODBC
- CMake
- CLion
- Git et GitHub

## 3. Fonctionnalités principales

### Administrateur

- Gestion des utilisateurs.
- Création et modification des comptes.
- Activation et désactivation des comptes.
- Attribution des rôles.
- Réinitialisation des mots de passe.
- Gestion de l'ensemble des projets.
- Gestion des tâches et sous-tâches.
- Consultation des feuilles de temps.
- Approbation des heures.
- Consultation des statistiques.

### Gestionnaire

- Création et gestion de ses projets.
- Consultation des autres projets.
- Création des tâches et sous-tâches.
- Affectation des tâches aux employés.
- Suivi des tâches avec la vue Kanban.
- Création et utilisation des modèles de projets.
- Approbation ou rejet des feuilles de temps.
- Comparaison des heures estimées et réelles.

### Employé

- Consultation de ses projets.
- Consultation des tâches qui lui sont affectées.
- Saisie des heures de travail.
- Modification des saisies non verrouillées.
- Soumission des feuilles de temps.
- Consultation des décisions d'approbation.

## 4. Sécurité

L'application intègre les mécanismes suivants :

- Authentification par courriel et mot de passe.
- Stockage des mots de passe sous forme hachée.
- Contrôle des accès selon les rôles.
- Vérification des comptes actifs.
- Utilisation de requêtes SQL préparées.
- Réinitialisation par un administrateur autorisé.
- Confirmation du mot de passe administrateur.
- Changement obligatoire du mot de passe temporaire.
- Verrouillage des feuilles de temps approuvées.

Lors d'une réinitialisation, l'administrateur attribue un
mot de passe temporaire à l'utilisateur.

À sa prochaine connexion, l'utilisateur doit choisir un
nouveau mot de passe personnel avant d'accéder à son espace.

## 5. Base de données

La base de données MySQL comprend sept tables :

- utilisateurs
- projets
- taches
- modeles_projets
- feuilles_temps
- saisies_temps
- approbations_temps

Les relations entre les tables sont assurées par des clés
primaires et des clés étrangères.

## 6. Structure du projet

```text
LAG-Inc/
|-- sql/
|   |-- 01_schema.sql
|   |-- 02_role_administrateur.sql
|   |-- 03_projets_responsables.sql
|   |-- 04_hierarchie_taches.sql
|   |-- 05_modeles_projets.sql
|   |-- 06_feuilles_temps.sql
|   |-- 07_mots_de_passe_temporaires.sql
|-- src/
|   |-- security/
|   |   |-- PasswordHash.h
|   |-- views/
|   |   |-- AuthWindow.cpp
|   |   |-- AuthWindow.h
|   |   |-- DashboardWindow.cpp
|   |   |-- DashboardWindow.h
|   |   |-- ProjectTemplates.cpp
|   |   |-- ProjectTemplates.h
|   |   |-- TimesheetPage.cpp
|   |   |-- TimesheetPage.h
|   |   |-- ApprovalPage.cpp
|   |   |-- ApprovalPage.h
|   |-- main.cpp
|-- tests/
|-- CMakeLists.txt
|-- README.md
```

## 7. Installation

### Prérequis

- Qt 6 avec les modules Widgets et SQL.
- Compilateur compatible C++17.
- CMake.
- Serveur MySQL.
- Pilote QMYSQL ou QODBC.
- MySQL Connector/ODBC 64 bits si QODBC est utilisé.

### Nouvelle base de données

Exécuter le fichier suivant dans MySQL :

```text
sql/01_schema.sql
```

Ce script crée la base lag_inc et les tables nécessaires.

### Base de données existante

Effectuer une sauvegarde avant toute migration.

Appliquer uniquement les migrations nécessaires à la
structure existante.

Pour ajouter la gestion des mots de passe temporaires :

```text
sql/07_mots_de_passe_temporaires.sql
```

Sélectionner la bonne base avant d'exécuter la migration.

## 8. Configuration dans CLion

Ouvrir le projet à partir du fichier CMakeLists.txt.

Accéder à :

Run > Edit Configurations > Environment variables

### Configuration avec QODBC

```ini
LAG_DB_DRIVER=QODBC
LAG_DB_DSN=LAG_Inc
LAG_DB_NAME=lag_inc
```

Le DSN doit être configuré dans Windows avec les paramètres
de connexion MySQL appropriés.

Ajouter également le dossier bin de Qt à la variable PATH.

Pour utiliser QMYSQL, configurer les variables de connexion :

```ini
LAG_DB_DRIVER=QMYSQL
LAG_DB_HOST=127.0.0.1
LAG_DB_PORT=3306
LAG_DB_NAME=lag_inc
LAG_DB_USER=utilisateur_mysql
LAG_DB_PASSWORD=mot_de_passe_mysql
```

Ne jamais publier les véritables identifiants de connexion
dans le dépôt GitHub.

## 9. Initialisation de l'administrateur

Créer un premier compte depuis l'interface d'inscription.

Depuis une session MySQL autorisée, attribuer le rôle
administrateur à ce compte.

```sql
UPDATE utilisateurs
SET role = 'administrateur'
WHERE courriel = 'admin@laginc.com'
AND actif = 1;
```

Adapter le courriel au compte réellement créé.

Cette opération doit être effectuée uniquement lors de
l'initialisation autorisée de l'application.

## 10. Lancement

1. Ouvrir le projet dans CLion.
2. Recharger la configuration CMake.
3. Sélectionner la cible LAG_Inc.
4. Compiler le projet.
5. Exécuter l'application.
6. Se connecter avec un compte valide.

## 11. Tests fonctionnels

Tests réalisés le 2 décembre 2026 :

| Fonctionnalité | Résultat |
|---|---|
| Compilation et lancement | Réussi |
| Connexion MySQL | Réussi |
| Connexion administrateur | Réussi |
| Connexion gestionnaire | Réussi |
| Connexion employé | Réussi |
| Affichage des projets récents | Réussi |
| Réinitialisation du mot de passe | Réussi |
| Changement obligatoire du mot de passe | Réussi |
| Création de projets | Réussi |
| Création de tâches | Réussi |
| Création de sous-tâches | Réussi |
| Affectation des employés | Réussi |
| Vue Kanban | Réussi |
| Saisie des heures | Réussi |
| Soumission des feuilles de temps | Réussi |
| Approbation des heures | Réussi |
| Verrouillage des feuilles approuvées | Réussi |
| Comparaison des heures | Réussi |
| Création des modèles | Réussi |
| Duplication des projets | Réussi |
| Indépendance des projets dupliqués | Réussi |

## 12. Scénario de validation

Deux projets ont été utilisés pour vérifier la duplication :

- PRJ-006 : Développement du portail étudiant UQAC.
- PRJ-007 : Développement du portail enseignant UQAC.

| Indicateur | PRJ-006 | PRJ-007 |
|---|---:|---:|
| Budget | 120 h | 120 h |
| Heures estimées | 40 h | 20 h |
| Heures réelles | 5 h | 0 h |

Les résultats confirment que les tâches sont dupliquées
sans transférer les heures travaillées.

Les modifications du nouveau projet n'affectent pas
le projet original.

## 13. Limites et vérifications restantes

- Tester une installation sur un autre ordinateur.
- Vérifier le refus du mot de passe temporaire après
  son remplacement.
- Améliorer éventuellement la gestion des sessions ouvertes.
- Éviter le double comptage des estimations entre les
  tâches principales et leurs sous-tâches.
- Vérifier l'ensemble des cas limites de sécurité.

## 14. Conclusion

LAG Inc. permet de centraliser la gestion des projets,
des tâches, des utilisateurs et des heures de travail.

L'application dispose de trois espaces adaptés aux rôles
des utilisateurs et prend en charge le processus allant
de la création d'un projet à l'approbation des heures.

Projet universitaire - UQAC - Automne 2026.
