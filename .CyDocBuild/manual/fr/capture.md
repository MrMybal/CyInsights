---
id: capture
title: Enregistrer un jeu
description: Préparer le plugin, choisir les sources et enregistrer les données utiles.
section: Guides
order: 20
sourceRevision: 50c64d12f871
previous: welcome
next: unreal-plugin
kind: guide
---

Objectif : enregistrer une courte séquence de jeu et ouvrir un fichier finalisé pour l’analyser. Il vous faut le [plugin Unreal](doc:unreal-plugin) compilé pour votre moteur et votre plateforme, l’éditeur ou un client de développement accepté, et une cible joignable. Le port habituel du plugin est **41855**.

## Réaliser une première capture {#first-recording}

```steps
{
  "items": [
    {
      "title": "Se connecter à la cible",
      "body": "Lancez le jeu voulu. Dans **Session**, saisissez son adresse IPv4 locale et choisissez **Connect to device**.",
      "result": "Le plugin répond avec ses réglages et ses capacités.",
      "troubleshooting": "Sans réponse, consultez [la connexion et les captures à zéro octet](doc:troubleshooting#capture-stays-at-zero-bytes)."
    },
    {
      "title": "Choisir un profil léger",
      "body": "Gardez **Use plugin project defaults**, ou copiez ces réglages pour cette capture. Activez seulement les sources utiles à votre question. Voir [Profils](doc:profiles).",
      "result": "Les options choisies correspondent à l’analyse CPU/GPU ou aux activités recherchées.",
      "troubleshooting": "Les canaux supplémentaires exigent l’instrumentation du build ; cocher une option ne crée pas une source non prise en charge."
    },
    {
      "title": "Enregistrer puis arrêter",
      "body": "Choisissez **Start remote trace**, reproduisez la courte séquence, puis **Stop remote trace**.",
      "result": "Les octets reçus progressent pendant l’enregistrement ; l’arrêt finalise la capture avant l’analyse.",
      "troubleshooting": "Arrêtez une capture en échec avant de réessayer. Sur Quest, gardez la scène visible et le casque éveillé ; voir la [capture Unreal/Meta](doc:quest-capture)."
    },
    {
      "title": "Vérifier les données reçues",
      "body": "Ouvrez le fichier finalisé s’il ne s’est pas ouvert automatiquement. Consultez **Session > Recorded sources**, puis [Votre première analyse](doc:desktop#first-investigation).",
      "result": "Les sources et leur état de chargement permettent d’étudier la question choisie.",
      "troubleshooting": "Si un canal manque, adaptez le [profil](doc:profiles) et recommencez. Une ancienne capture ne peut pas recevoir les canaux absents."
    }
  ]
}
```

Pour les étapes matérielles détaillées du Quest, terminez la [préparation Unreal et Meta](doc:quest-capture) avant d’enregistrer. Le profilage détaillé et les images ajoutent un coût ; vérifiez les performances finales avec un profil léger.

## Si le jeu ne répond plus {#stalled-game}

Si le jeu se fige pendant un chargement ou sur un point d’arrêt, surveillez le nombre d’octets dans **Session**. CyInsights continue de recevoir les données en attendant la réponse du jeu. Relancez l’exécution ou réveillez le casque avant de démarrer une autre capture. Pendant l’enregistrement, 120 secondes sans réponse ni nouvelle donnée peuvent mettre fin à la session. En cas d’échec du transfert, la trace partielle est conservée.

Si le transfert final des tuiles Quest échoue, ouvrez le fichier `.cycapture` enregistré et consultez **Session > Recorded sources**. L’entrée `quest.ovr.tiles` indique `unavailable` et précise la cause. Vous pouvez toujours analyser la trace native.
