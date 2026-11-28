---
id: counters
title: Compteurs et statistiques par frame
description: Charger les sources et lire courbes ou tables par frame.
section: Guides
order: 7
parent: timeline
sourceRevision: 45a0adbf0ac6
previous: timeline
next: comparison
kind: guide
---

Counters et Frame stats exposent des sources distinctes. Déclarer un compteur prouve nom/type, pas la capture d'échantillons. Charger les valeurs à la demande, filtrer par recherche/disponibilité puis examiner ou épingler les séries utiles.

Les snapshots légers du plugin comprennent observations GameThread/RenderThread/RHI/GPU, intervalle et slots/capacité UObject. L'agrégation Stats optionnelle collecte les groupes actifs configurés, par exemple Game, UObjects et GPU. L'activer avant la capture. Le plugin ne recrée pas les groupes absents du build et n'exécute pas toutes les commandes HUD stat.

Frame stats offre courbes synchronisées et tables par frame. Vérifier unité, disponibilité, frame source et instant d'observation avant de limiter l'intervalle. Les frames absentes restent absentes ; un scalaire GPU/RT retardé ne prouve pas l'identité de la frame GPU.

Une jauge (mémoire utilisée, occupation) n'est pas un cumul d'octets/événements. De grands entiers dépassent la précision flottante ; le SDK conserve leur forme exacte quand disponible. Les classes visuelles réduisent les données sans créer de mesures. Une interface à 20 Hz ne transforme pas une source Meta de 1 Hz en mesures à 20 Hz.

Voir [Profils](doc:profiles), [Activités](doc:activities) et [Compteurs Quest](doc:quest-counters).


## Lire une courbe {#read-a-curve}

L’axe horizontal représente le temps ; l’axe vertical utilise l’unité de la métrique choisie. Un pic en octets, millisecondes ou pourcentage répond à une question différente. Vérifiez la légende et la cadence de la source avant de comparer les courbes. Une interruption indique une valeur inutilisable ou absente ; la relier ne créerait aucune mesure. Utilisez le tableau pour lire les valeurs exactes et le même intervalle pour comparer avec les frames.


## Investigation ciblée {#analysis-flow}

Résumés d’abord ; les événements appuient un constat.

```diagram
{
  "type": "flow",
  "title": "Investigation ciblée",
  "nodes": [
    {
      "id": "n0",
      "label": "Vérifier sources/unités",
      "x": 0,
      "y": 0
    },
    {
      "id": "n1",
      "label": "Repérer les frames lentes",
      "x": 310,
      "y": 0
    },
    {
      "id": "n2",
      "label": "Choisir une courte zone",
      "x": 310,
      "y": 140
    },
    {
      "id": "n3",
      "label": "Examiner un domaine",
      "x": 0,
      "y": 140
    },
    {
      "id": "n4",
      "label": "Comparer un bon cas",
      "x": 0,
      "y": 280
    },
    {
      "id": "n5",
      "label": "Preuves + limites",
      "x": 310,
      "y": 280
    }
  ],
  "edges": [
    {
      "to": "n1",
      "from": "n0"
    },
    {
      "to": "n2",
      "from": "n1"
    },
    {
      "to": "n3",
      "from": "n2"
    },
    {
      "to": "n4",
      "from": "n3"
    },
    {
      "to": "n5",
      "from": "n4"
    }
  ],
  "description": "Suivez les flèches dans l’ordre ; vérifiez les sources et la finalisation avant d’interpréter les données. Ce schéma ne contient aucune mesure de votre capture."
}
```
