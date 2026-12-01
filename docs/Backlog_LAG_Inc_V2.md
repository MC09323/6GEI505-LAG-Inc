# Mise à jour des maquettes – Intégration des trois rôles

**Sprint proposé :** 5  
**Priorité :** High  
**Statut proposé :** À valider  
**Responsables proposés :** Moussa Camara et Amadou Founey Diallo

## Description de l’issue GitHub
Après une nouvelle analyse du cahier des charges, nous avons constaté que le rôle Administrateur et certaines fonctionnalités n’étaient pas entièrement représentés dans les maquettes initiales. La version 2.0 clarifie les responsabilités et les droits d’accès des trois rôles : Administrateur, Gestionnaire et Employé.

## Critères d’acceptation
- [ ] Faire valider les trois menus et le tableau de bord de chaque rôle.
- [ ] Vérifier la gestion des utilisateurs : création, modification, désactivation et attribution des rôles.
- [ ] Vérifier les droits : le gestionnaire modifie ses projets et consulte les autres ; l’employé voit seulement ses tâches assignées.
- [ ] Vérifier les projets, modèles, tâches hiérarchiques et la vue Kanban.
- [ ] Vérifier la saisie des heures, les totaux hebdomadaires et le circuit d’approbation avec verrouillage.
- [ ] Confirmer avec le client si l’administrateur peut exceptionnellement approuver les feuilles de temps.
- [ ] Vérifier le dépôt de la version 2.0 et conserver la version initiale.

## Livrables
- `Maquettes_LAG_Inc_V2.drawio` : 23 pages éditables dans diagrams.net.
- `Maquettes_LAG_Inc_V2.pdf` : aperçu des 23 écrans disponible séparément, non encore déposé dans le dépôt.

## Traçabilité – cahier des charges du 26 octobre 2026
| Exigence | Pages de la maquette |
| --- | --- |
| US-01 Utilisateurs et rôles | 2, 3, 6, 7 |
| US-02 Projets | 8, 9, 20 |
| US-03 Hiérarchie des tâches | 11, 13, 21 |
| US-04 Modèles | 10 |
| US-05 Affectations | 11, 13, 15, 17 |
| US-06 Avancement | 4, 11, 12, 21 |
| US-07 Saisie du temps | 16, 17 |
| US-08 Feuilles hebdomadaires | 16, 18, 22 |
| US-09 Approbations | 16, 19, 23 |
| US-10 Estimé / réel | 4 |
| US-11 Contrôle des accès | 1–23 |

## Message de présentation au professeur
Après une nouvelle analyse de notre cahier des charges, nous avons constaté que le rôle Administrateur et certaines fonctionnalités n’étaient pas entièrement représentés dans nos maquettes initiales. Nous proposons donc une version 2.0 qui clarifie les responsabilités des trois types d’utilisateurs et complète les écrans selon les exigences du client. La version initiale sera conservée pour assurer la traçabilité de l’évolution du projet.

## Notes de conception
- Données fictives : les écrans illustrent des situations de démonstration, et non des données réelles de MySQL.
- L’inscription publique avec le rôle Employé par défaut est une proposition de conception. Le cahier impose la gestion des comptes et des rôles, mais ne prescrit pas ce parcours d’inscription.
- Le cahier prévoit un accès complet pour l’administrateur et attribue l’approbation des feuilles au gestionnaire. La validation exceptionnelle par l’administrateur reste à clarifier.
- Ces maquettes ne constituent ni une implémentation C++ ni une preuve de tests fonctionnels réussis. Les dates, responsables et priorités du sprint sont à valider par l’équipe.
