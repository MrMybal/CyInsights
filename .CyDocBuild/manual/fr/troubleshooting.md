---
id: troubleshooting
title: Dépannage
description: Vérifier séparément connexion, source et rendu.
section: Référence / Aide
order: 21
parent: reference
sourceRevision: 6cf907086b6f
previous: reference
next: shortcuts
kind: guide
---

Partez du symptôme visible. Pour un signalement, indiquez le message exact, la version, la cible, l’état du fournisseur et quelques étapes de reproduction.

- [Capture à zéro octet](doc:troubleshooting#capture-stays-at-zero-bytes)
- [Quest bloqué ou aucun HUD](doc:troubleshooting#quest-is-stuck-or-no-hud)
- [Graphe draw/triangle absent](doc:troubleshooting#no-draw-triangle-graph)
- [Une barre GPU ou aucune tuile](doc:troubleshooting#one-gpu-bar-or-no-tiles)
- [Stats/réseau/mémoire absents](doc:troubleshooting#missing-stats-network-memory)
- [Image noire ou grille décalée](doc:troubleshooting#black-image-or-misaligned-grid)
- [Antivirus ou mise à jour en échec](doc:troubleshooting#antivirus-update-failure)
- [Les lecteurs natifs ne se préparent pas](doc:troubleshooting#native-reader-preparation)
- [L’aide hors ligne est vide ou perd les notes](doc:troubleshooting#offline-help)

## Capture à zéro octet {#capture-stays-at-zero-bytes}

**Vérification.** Vérifiez la cible, le build, l’IP et le port **41855**. Lisez **Session / Messages** et le journal du jeu. Un jeu visible ne prouve pas que son service de capture répond.

**Solution.** Arrêtez la capture en échec, connectez-vous à la bonne cible Editor/développement et réessayez brièvement. Voir [Connexion](doc:unreal-plugin#connect).

**Résultat attendu.** Le plugin annonce ses capacités, les octets reçus progressent et l’arrêt finalise un fichier.

## Quest bloqué ou aucun HUD {#quest-is-stuck-or-no-hud}

**Vérification.** Vérifiez que la scène voulue est visible et le casque éveillé. ADB hors ligne, un écran de chargement et un HUD absent ont des causes différentes. Consultez **Connection** dans CyInsightOVR.

**Solution.** Démarrez son service GPU s’il est arrêté. Résolvez le message de droits/préparation, choisissez les destinations voulues puis **Start / Apply HUD**. Voir [Installation Quest](doc:quest-setup).

**Résultat attendu.** La source s’actualise et la courbe ou valeur choisie apparaît dans le jeu. Une commande acceptée ne suffit pas.

## Graphe draw/triangle absent {#no-draw-triangle-graph}

**Vérification.** Vérifiez **HUD graph/value**, au-delà d’Overview seul, l’APK Vulkan, la cible Development Vulkan exacte, la connexion de la couche, l’âge des valeurs et les erreurs de publication.

**Solution.** Préparez la cible compatible, puis fermez et rouvrez-la complètement après la préparation ou la mise à jour de couche. Commencez par les débits. Voir [Compteurs draw](doc:quest-counters#rate-versus-frame).

**Résultat attendu.** Des valeurs récentes draw/s ou triangles/s arrivent à la destination choisie. Les valeurs par frame peuvent rester N/A en XR sans frontière de présentation.

## Une barre GPU ou aucune tuile {#one-gpu-bar-or-no-tiles}

**Vérification.** Identifiez la source enregistrée : scopes natifs, métriques Meta et étapes détaillées sont distincts. Vérifiez les événements reçus et la préparation avant le contexte GPU du jeu.

**Solution.** Pour une nouvelle capture détaillée, terminez la [préparation Quest](doc:quest-capture), rouvrez le jeu si nécessaire et enregistrez brièvement. Une ancienne trace ne gagne pas de scopes enfants absents.

**Résultat attendu.** La nouvelle capture contient les étapes ou tuiles demandées avec la cible et l’horloge actuelles ; sinon, conservez le résultat grossier comme donnée disponible.

## Stats/réseau/mémoire absents {#missing-stats-network-memory}

**Vérification.** Vérifiez le [profil](doc:profiles), l’instrumentation compilée, les canaux reçus, le lecteur et son chargement. Un compteur déclaré peut ne contenir aucune valeur.

**Solution.** Chargez une fois le fournisseur utile. Si le canal n’a pas été enregistré, activez l’instrumentation compatible avant une nouvelle capture. Voir les limites de chaque source dans [Activités](doc:activities).

**Résultat attendu.** Le chargement aboutit et le fournisseur affiche de vraies valeurs sur l’intervalle choisi. Les données absentes restent indisponibles. Les journaux natifs et piles mémoire complètes gardent leurs limites.

## Image noire ou grille décalée {#black-image-or-misaligned-grid}

**Vérification.** Examinez les pixels sauvegardés, la cible au premier plan, les instants image/tuile et les dimensions de surface. Le consentement de partage ne prouve pas la réception de l’image du jeu.

**Solution.** Revenez à la scène voulue, vérifiez la source d’image et faites un court [enregistrement tuiles/images](doc:tile-recording). Réglez la surimpression approximative séparément des statistiques.

**Résultat attendu.** L’image sauvegardée contient la scène et son décalage temporel est visible. Gardez les images noires signalées ; l’association ne prouve pas un œil, un mesh ou une frame exacte.

## Antivirus ou mise à jour en échec {#antivirus-update-failure}

**Vérification.** Conservez l’erreur ou détection exacte, le chemin, la version et l’identité du package. Sous Windows géré, vérifiez le moteur, son interface et l’erreur de version signée. Sous Android, vérifiez la continuité de clé.

**Solution.** Utilisez le Setup de confiance correspondant ou CyInstaller Repair pour une copie gérée endommagée ; sauvegardez les réglages. Le portable utilise un ZIP complet. Ne désactivez pas la protection et ne fabriquez pas de reçus. Voir [Mises à jour](doc:updates).

**Résultat attendu.** L’application démarre depuis la copie voulue et rouvre les captures existantes. Si la signature, l’empreinte ou la clé reste invalide, conservez l’erreur et arrêtez cette mise à jour.

## Les lecteurs natifs ne se préparent pas {#native-reader-preparation}

**Vérification.** Vérifiez la racine du moteur enregistré, les en-têtes et bibliothèques UE 5.5–5.8 sous licence et les outils Visual Studio C++/CMake compatibles. UE 5.8 demande MSVC 14.44. Lisez le message de préparation.

**Solution.** Choisissez le bon moteur et relancez **Prepare native readers** après correction des prérequis. Utilisez un pont d’export disponible si adapté ; voir [Ajouter Unreal](doc:install-desktop#register-unreal).

**Résultat attendu.** La préparation aboutit et l’analyse native charge les timings réels. Gardez le .utrace original ; son index est un cache.

## L’aide hors ligne est vide ou perd les notes {#offline-help}

**Vérification.** Vérifiez que Documentation.html et tout le dossier DocData proviennent du même export. Les préférences locales dépendent de la politique de stockage des fichiers du navigateur.

**Solution.** Restaurez tout le dossier Documentation et ouvrez directement Documentation.html, ou utilisez Help/F1. Autorisez les scripts locaux dans le navigateur choisi. Exportez Mon espace avant d’effacer le stockage ou de changer de navigateur.

**Résultat attendu.** Les deux langues, liens internes, recherches et images fonctionnent sans connexion. Les notes locales restent propres à ce navigateur et ce profil.


## Sources et affichages Quest {#quest-architecture}

Composants complémentaires, avec prérequis et preuves distincts.

```diagram
{
  "type": "flow",
  "title": "Sources et affichages Quest",
  "nodes": [
    {
      "id": "n0",
      "label": "Unreal : trace native",
      "x": 0,
      "y": 0
    },
    {
      "id": "n1",
      "label": "OVR : service local",
      "x": 310,
      "y": 140
    },
    {
      "id": "n2",
      "label": "Couche de jeu optionnelle",
      "x": 0,
      "y": 280
    },
    {
      "id": "n3",
      "label": "Sources GPU Meta",
      "x": 0,
      "y": 140
    },
    {
      "id": "n4",
      "label": "HUD / overlay de tuiles",
      "x": 310,
      "y": 280
    },
    {
      "id": "n5",
      "label": "PC : capture/analyse",
      "x": 310,
      "y": 0
    }
  ],
  "edges": [
    {
      "to": "n5",
      "from": "n0"
    },
    {
      "to": "n1",
      "from": "n3"
    },
    {
      "to": "n4",
      "from": "n1"
    },
    {
      "to": "n4",
      "from": "n2"
    }
  ],
  "description": "La trace Unreal alimente l’analyse PC. Le service local reçoit les données GPU Meta ; la couche de jeu optionnelle ajoute ses données aux affichages compatibles. Ces voies ont des prérequis distincts."
}
```
