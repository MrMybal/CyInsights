---
id: install-desktop
title: Installer et préparer les lecteurs natifs
description: Installateur Windows, archive portable et ajout explicite du moteur.
section: Guides
order: 1
parent: desktop
sourceRevision: 8fa39feef289
previous: desktop
next: opening-traces
kind: guide
---

Le produit PC cible Windows x64 ; les traces Android sont analysées sur PC. Les deux formats Windows incluent l’application, les outils auxiliaires, ce manuel hors ligne complet et les notices de licence.

## Choisir une édition {#choose-edition}

Utilisez l’EXE Setup hors ligne de confiance pour une installation par utilisateur gérée par CyInstaller. L’emplacement reste modifiable : choisissez un dossier vide où vous avez les droits nécessaires. La destination par défaut est `%LOCALAPPDATA%/Programs/CyInsights`. Fermez d’abord CyInsights et les outils de capture. Gardez `cyinstall.exe` et `cyinstall-ui.exe` avec l’application. Voir [Mises à jour](doc:updates) pour les canaux stable/Beta, la réparation et la migration de l’ancien installateur.

Pour le ZIP portable, extrayez toute l’archive dans un dossier accessible en écriture et lancez `CyInsightsApp.exe`. Gardez les outils fournis, `Documentation/`, les notices et `cyinsights-portable.txt`. Le ZIP portable CyInstaller complet contient son updater local. Utilisez **Help > Updates** après extraction ou déplacement du dossier complet ; `Data/` est préservé. Voir la [migration](doc:updates#migration) pour les anciennes copies et politiques de confiance.

## Données portables {#portable-data}

En présence de cyinsights-portable.txt, les préférences, la disposition des fenêtres, le cache des lecteurs natifs et les journaux utilisent le dossier Data/ adjacent. Déplacer le dossier complet conserve ces fichiers. Cette édition ne lit pas les préférences de l’édition installée. Les chemins et lecteurs Unreal restent liés à l’installation du moteur sur la machine ; le navigateur et le système peuvent conserver leurs propres données temporaires et préférences de lecture. Les captures originales restent distinctes des réglages et caches d’index.

## Ajouter Unreal {#register-unreal}
Dans **Session**, développez **Sources / Native analyzer**. Utilisez **Browse engine folder** pour choisir la racine du moteur ou son dossier `Engine`, ou saisissez le chemin puis **Add engine**. L’ajout est conservé et la préparation démarre automatiquement en arrière-plan. **Prepare native readers** relance la préparation du moteur choisi. Seuls les adaptateurs sont compilés. Une installation compatible UE 5.5–5.8 sous licence, ses en-têtes et bibliothèques et des outils C++ compatibles sont requis ; UE 5.8 demande MSVC 14.44.

Résultat attendu : le moteur choisi et la progression apparaissent dans Session. Une fois les lecteurs prêts, ouvrez une trace ou relancez **Analysis > Analyze native timing**. En cas d’échec, conservez le message exact et consultez le [dépannage des lecteurs](doc:troubleshooting#native-reader-preparation).

L'ajout est explicite, sans recherche automatique sur tout le disque. Si un lecteur manque ou est incompatible, ajouter le bon moteur et relancer Analysis > Analyze native timing après préparation. Un pont d'export reste disponible pour les fournisseurs compatibles. Les binaires Epic ne sont pas redistribués dans ce package.

Compatibilité des lecteurs et du plugin sont distinctes. Un SDK local incomplet peut bloquer la préparation même si le plugin couvre cette famille. Garder le .utrace original ; un index persistant est un cache. Un antivirus peut supprimer un exécutable compilé : vérifier fichier et rapport exacts si le lancement échoue.

Suite : [Plugin Unreal](doc:unreal-plugin) ou [Ouvrir une capture](doc:opening-traces).
