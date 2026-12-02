---
id: desktop
title: CyInsights sous Windows
description: Analyser une capture, de son ouverture à un intervalle précis.
section: Guides
order: 10
sourceRevision: 8e9d618bab75
previous: welcome
next: install-desktop
kind: guide
---

Objectif : ouvrir une capture, mesurer un court ralentissement et choisir la prochaine source à examiner. Il vous faut l’[application Windows](doc:install-desktop) et un fichier `.utrace` ou `.cycapture` finalisé. Pour `.utrace`, ajoutez une installation Unreal compatible sous licence et attendez la préparation des lecteurs.

## Votre première analyse {#first-investigation}

```steps
{
  "items": [
    {
      "title": "Ouvrir la capture",
      "body": "Utilisez **File > Open capture** ou **Ctrl+O**. Choisissez le fichier finalisé et suivez la progression.",
      "result": "Un onglet de capture s’ouvre. **Session > Recorded sources** liste les sources reçues.",
      "troubleshooting": "Si la préparation native échoue, suivez [Ajouter Unreal](doc:install-desktop#register-unreal). Consultez les [formats acceptés](doc:opening-traces#formats) pour les autres captures."
    },
    {
      "title": "Mesurer un intervalle",
      "body": "Dans la [timeline](doc:timeline#navigate), repérez une frame lente. Glissez avec le bouton gauche de A à B sur la règle fine de mesure.",
      "result": "La règle affiche les bornes ordonnées et la durée. Les frames et les timings partagent la même vue.",
      "troubleshooting": "Utilisez Fit pour retrouver la capture. Le glissement droit déplace la vue ; la règle fine sélectionne l’intervalle."
    },
    {
      "title": "Examiner le coût suspect",
      "body": "Lisez les [frames](doc:frames#interpret-colors), puis les [durées de fonctions](doc:functions#investigate-one-function) ou les [sources GPU](doc:gpu-desktop#distinguish-sources).",
      "result": "Vous pouvez nommer une source, un intervalle et une unité pour l’observation. Une frame neutre ou une piste absente reste sans cause attribuée.",
      "troubleshooting": "Si une source manque, vérifiez la [couverture de la capture](doc:troubleshooting#missing-stats-network-memory) avant d’interpréter un panneau vide."
    },
    {
      "title": "Comparer avec un cas proche sans ralentissement",
      "body": "Choisissez un court intervalle équivalent ou utilisez [Capture comparison](doc:comparison#compare-fairly) pour une seconde capture.",
      "result": "Le constat indique les deux intervalles, les effectifs, les unités et les éléments qui étayent une cause probable.",
      "troubleshooting": "Des profils différents ou des fournisseurs absents peuvent empêcher la comparaison. Notez cette limite et réalisez une capture comparable."
    }
  ]
}
```

Utilisez les [compteurs](doc:counters), les [tâches](doc:tasks) ou les [activités](doc:activities) pour tester une hypothèse précise. Pour créer une capture, suivez [Enregistrer un jeu](doc:capture).


Les [captures CyInsightLib](doc:cytrace) s’ouvrent directement, sans préparation de lecteur Unreal.
