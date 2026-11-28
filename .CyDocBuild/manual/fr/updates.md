---
id: updates
title: Mises à jour, préférences et notices
description: Versions stables, continuité de signature et données.
section: Référence / Aide
order: 20
parent: reference
sourceRevision: ce630a949dd5
previous: glossary
next:
kind: guide
---

Ouvrez **Help > Updates** sous Windows. Chaque installation ou copie portable utilise son moteur CyInstaller dans `_cyinstall/`. Stable reste le canal par défaut ; choisissez Beta explicitement pour les préversions. Les recherches automatiques suivent le calendrier du moteur et peuvent être désactivées.

La fenêtre présente les notes et Update/Later/Skip. Son ouverture laisse CyInsights utilisable. Une mise à jour acceptée demande la fermeture normale, sauvegarde les chemins des captures et la disposition, puis relance avec `--cy-updated-from`. Une capture ou analyse active empêche la fermeture. Startup/confirm détecte les démarrages échoués et propose le retour arrière. Les erreurs restent visibles.

## Mode GitHub {#github-mode}

Cette version utilise le dépôt GitHub configuré, HTTPS et SHA-256. Elle ne possède pas de signature d’éditeur Ed25519 et ne revendique pas de signature Windows Authenticode. Les assets de mise à jour doivent être accessibles sans authentification ; aucun jeton GitHub n’est inclus.

## Migrer une copie existante {#migration}

Les versions publiées jusqu’à Alpha 7 utilisent l’ancien updater : lancez le nouveau Setup hors ligne de confiance dans un dossier vide. Les réglages installés restent dans LocalAppData/CyInsights. Sauvegardez le profil avec les deux copies fermées, vérifiez la nouvelle copie, puis retirez éventuellement l’ancienne. La destination gérée par défaut reste inchangée ; choisissez un autre dossier vide si elle est occupée.

La préparation locale Alpha 8 utilise Ed25519. Une installation ayant adopté Ed25519 ou une autorité racine refuse une mise à jour ordinaire vers le mode GitHub. Fermez l’application et sauvegardez le profil. Désinstallez avec l’ancien moteur de confiance en conservant les données, puis lancez le nouveau Setup hors ligne et vérifiez le profil. Une seconde installation du même identifiant est refusée, même dans un autre dossier. Gardez l’ancien package de récupération de confiance. Ne remplacez pas les reçus et n’effacez pas les données silencieusement.

## Mises à jour portables {#portable-updates}

Extrayez le `*-portable.zip` complet, pas le `*-portable-payload.zip` destiné à l’updater. L’outil embarqué gère seulement cette copie, y compris après déplacement du dossier complet. Préférences, lecteurs, historique et journaux restent dans **Data/** adjacent, préservé pendant les mises à jour et retours arrière. Les autres copies et les réglages installés restent distincts.

Pour migrer un ancien ZIP non géré, extrayez la nouvelle archive séparément puis copiez explicitement Data sauvegardé avec les deux copies fermées. Une copie gérée endommagée demande une archive ou réparation de confiance ; ne fabriquez pas les métadonnées du moteur.

CyInsightOVR conserve les mises à jour Android stables avec contrôles SHA-256, variante, version et certificat. Gardez la clé APK existante. CyInsights/CyInsightOVR utilisent AGPL-3.0-or-later ; les notices des composants accompagnent la distribution. Voir [Dépannage](doc:troubleshooting).
