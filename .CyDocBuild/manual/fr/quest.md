---
id: quest
title: CyInsightOVR sur Quest
description: Configurer l’application autonome, le HUD de statistiques et la carte de chaleur optionnelle.
section: Guides
order: 30
sourceRevision: b40b5127b178
previous: welcome
next: quest-setup
kind: guide
---

[Configurez l’application](doc:quest-setup), puis choisissez les [courbes et valeurs numériques](doc:quest-hud). Le [guide des dessins et triangles](doc:quest-counters) explique les débits et les limites de frame absentes. La [carte de chaleur superposée](doc:quest-heatmap) aide à repérer les régions coûteuses ; [enregistrez les tuiles et leurs images](doc:tile-recording) pour les examiner ensuite sous Windows.


## Choisir la préparation nécessaire {#choose-setup}

| Objectif | Prérequis | Résultat attendu |
| --- | --- | --- |
| Statistiques système ordinaires | APK Standard ou Vulkan ; ouvrir l’application pour démarrer son service | Métriques disponibles récentes dans Overview |
| Statistiques dans le jeu | Autorisation HUD Meta initiale et destinations HUD choisies | Courbe ou valeur choisie visible dans le jeu |
| Compteurs draw/triangles supplémentaires | APK Vulkan, cible Development Vulkan compatible, couche préparée et jeu rouvert | Débits récents ; les variantes par frame peuvent rester N/A en XR |
| Surimpression de tuiles | Données Meta détaillées compatibles et cible préparée | Coûts échantillonnés dans l’overlay distinct ; alignement approximatif |
| Analyse PC ultérieure | Capture finalisée contenant les sources demandées | Données disponibles chargées dans CyInsights sous Windows |

Commencez par l’[installation](doc:quest-setup), puis le [premier HUD](doc:quest-hud#first-hud). Les overlays de jeu détaillés exigent davantage de préparation que les statistiques système ordinaires.
