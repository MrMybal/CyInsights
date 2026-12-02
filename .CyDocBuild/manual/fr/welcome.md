---
id: welcome
title: Commencer ici
description: Choisir un parcours et utiliser ce guide hors ligne.
section: Guides
order: 0
sourceRevision: e8bd2e40dee7
previous:
next: desktop
kind: guide
---

CyInsights aide à comprendre où passe le temps d’une frame applicative ou Unreal enregistrée. Utilisez l’application Windows pour les timelines CPU/GPU, les compteurs, les tâches et les activités. CyInsightOVR fournit les statistiques Quest et des surimpressions de développement optionnelles. Le plugin Unreal enregistre les données du jeu.

## Choisir un parcours {#choose-your-workflow}

| Vous voulez… | Commencer par | Poursuivre avec |
| --- | --- | --- |
| Analyser une première capture | [Première analyse](doc:desktop#first-investigation) | [Timeline](doc:timeline) → [Frames](doc:frames) → [Fonctions](doc:functions) |
| Enregistrer le jeu | [Première capture](doc:capture#first-recording) | [Plugin](doc:unreal-plugin) et [profils](doc:profiles) |
| Afficher les statistiques Quest | [Installation Quest](doc:quest-setup) | [Courbes du HUD](doc:quest-hud), puis [compteurs draw](doc:quest-counters) optionnels |
| Examiner les données GPU détaillées | [Sources GPU](doc:gpu-desktop#distinguish-sources) | [Capture Quest](doc:quest-capture) ou collecteur Windows optionnel |
| Résoudre un problème de données ou d’affichage | [Dépannage](doc:troubleshooting) | Suivre la vérification, la solution et le résultat du symptôme |

## Utiliser ce manuel {#use-this-manual}
La recherche en haut retrouve les pages, les exemples et les signatures de l’API publique. Ses filtres de contenu et de langage de code précisent les résultats ; effacez-les pour élargir la recherche. Un résultat peut ouvrir directement la section correspondante. **Ctrl+K** ouvre la recherche globale. Dépliez une rubrique pour accéder à ses sous-pages. Survolez un titre, ou sélectionnez-le avec Tab, pour lire son libellé complet et sa description. English / Français change la langue du manuel indépendamment de l’application.

Les liens internes ouvrent la page ou la section concernée. Les boutons de retour et d’avance du navigateur retrouvent les pages visitées ; le lecteur conserve les positions de lecture et de la barre latérale. Un lien de section ouvre cette section. Précédent/Suivant en bas de page suit le parcours conseillé, indépendamment de cet historique. **Mon espace** conserve les favoris et notes localement dans ce navigateur ; exportez-les avant de changer de navigateur ou d’effacer son stockage. Le menu des thèmes propose des présentations claires, sombres et à fort contraste.

Les commandes d’image permettent de zoomer, de déplacer ou d’agrandir une image dans cette fenêtre. Échap la réduit. Les schémas proposent aussi un bouton d’agrandissement et une explication textuelle dépliable. Les commandes sont disponibles au clavier et sur écran tactile. Les captures d’écran présentent des exemples enregistrés ; les schémas expliquent les parcours et ne mesurent pas votre capture.

Le dossier **Documentation/** complet accompagne l’application. Ouvrez directement **Documentation.html**, ou utilisez **Help > User manual / F1** sous Windows et **Help** sur Quest. La lecture ne demande ni compte, ni serveur, ni connexion. L’anglais et le français proposent le même manuel complet.


## De la capture à l’analyse {#capture-flow}

Schéma de parcours. Seules les sources enregistrées sont analysables.

```diagram
{
  "type": "flow",
  "title": "De la capture à l’analyse",
  "nodes": [
    {
      "id": "n0",
      "label": "Choisir les sources",
      "x": 0,
      "y": 0
    },
    {
      "id": "n1",
      "label": "Enregistrer la cible",
      "x": 310,
      "y": 0
    },
    {
      "id": "n2",
      "label": "Arrêter et finaliser",
      "x": 310,
      "y": 140
    },
    {
      "id": "n3",
      "label": "Ouvrir le conteneur",
      "x": 0,
      "y": 140
    },
    {
      "id": "n4",
      "label": "Charger les fournisseurs",
      "x": 0,
      "y": 280
    },
    {
      "id": "n5",
      "label": "Sélectionner et examiner",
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


[Ouvrir un enregistrement CyInsightLib .cytrace](doc:cytrace#open) sans analyseur Unreal.
