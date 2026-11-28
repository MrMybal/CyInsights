---
id: functions
title: Fonctions, appels et histogrammes
description: Noms exacts, distributions des durées et exemples.
section: Guides
order: 6
parent: timeline
sourceRevision: 13417fdf5461
previous: frames
next: comparison
kind: guide
---

Timers donne effectifs et durées agrégées. L'inclusif comprend les enfants ; l'exclusif retire leurs intervalles connus. L'exclusif calculé dépend de l'imbrication enregistrée. Additionner tous les inclusifs ne donne pas la durée de frame.

## Examiner une fonction {#investigate-one-function}

```steps
{
  "items": [
    {
      "title": "Choisir la population",
      "body": "Sélectionnez un court intervalle suspect, puis double-cliquez sur un scope ou utilisez son filtre de nom exact.",
      "result": "L’intervalle et le nom exact de fonction identifient la population.",
      "troubleshooting": "Si rien ne correspond, vérifiez le nom, la disponibilité du fournisseur et l’intervalle actif."
    },
    {
      "title": "Ouvrir l’histogramme",
      "body": "Faites un clic droit sur le scope puis **Histogram of this function**.",
      "result": "Le panneau affiche l’effectif, les classes de durées et les percentiles disponibles.",
      "troubleshooting": "Sans fournisseur de timings ou sans occurrence dans l’intervalle, il n’y a pas de distribution."
    },
    {
      "title": "Examiner les exemples",
      "body": "Choisissez une classe de durées et retrouvez les événements proposés sur la timeline.",
      "result": "Vous reliez une occurrence coûteuse à son imbrication et au contexte de frame enregistrés.",
      "troubleshooting": "Une vue agrégée peut demander de zoomer sur les scopes individuels."
    },
    {
      "title": "Comparer les intervalles",
      "body": "Changez l’intervalle, vérifiez les bornes et le filtre du panneau puis comparez la distribution.",
      "result": "La même fonction est comparée avec des intervalles et des effectifs explicites.",
      "troubleshooting": "Double-cliquez sur le fond vide pour retirer un filtre exact involontaire."
    }
  ]
}
```

Un histogramme de durées décrit des occurrences, pas une courbe temporelle. Une moyenne basse peut cacher quelques appels coûteux. Les percentiles portent sur la population choisie et sont instables avec peu d'appels. Les relations d'appel dépendent de la source/imbrication ; une vue agrégée peut demander de zoomer.

Double-cliquer le fond vide retire le filtre exact. Voir [Comparaison](doc:comparison) entre captures et [Tâches](doc:tasks) pour l'attente en file.


## Vrai histogramme de fonction {#histogram}

Vue réelle : distribution d’une fonction dans un intervalle. Les valeurs appartiennent à cette trace d’exemple.

```image
{"id": "histogram", "src": "assets/cyinsights-function-histogram.png", "alt": "Vrai histogramme de fonction", "controls": "minimal"}
```
