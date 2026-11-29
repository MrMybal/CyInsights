# CyInsights 0.2.2 Alpha 9

Correction de paquetage (29 novembre 2026) : le dossier proposé et les raccourcis portent le nom **CyInsights**, sans suffixe d’installateur. Le choix de l’emplacement reste disponible. Version et binaires applicatifs sont conservés ; les installations existantes ne sont pas déplacées. Voir la [migration](Updates.md).

**Windows x64 et Quest arm64 · ALPHA**

L’installation et les mises à jour Windows utilisent le moteur officiel
CyInstaller révision `410d520`, explicitement en mode GitHub : HTTPS et SHA-256,
sans signature d’éditeur Ed25519. Les distributions installée et portable
complète embarquent leur propre updater. Data reste local après déplacement,
mise à jour ou retour arrière. Réglages et captures sont préservés.

L’assistant, le CLI et MCP natifs utilisent CyMCPSDK 0.7.5. Le manuel illustré
CyDoc 0.2.0 fournit des tutoriels, parcours, dépannages et schémas révisés en
anglais et en français, en conservant les anciennes adresses.

## Téléchargements et migration

Utilisez le Setup hors ligne ou le `*-win-x64-portable.zip` complet. Le payload
portable est destiné à l’updater, pas à une première extraction. Le SDK et les
sources du plugin Unreal sont séparés. Les APK Quest Standard/Vulkan sont
recompilés avec un code Android augmenté et le certificat existant.

Les versions publiées jusqu’à Alpha 7 demandent un premier relais manuel.
Choisissez un dossier Setup vide ou une extraction portable distincte, en
conservant le profil installé ou Data explicitement sauvegardé. Une Alpha 8
locale ou une installation Ed25519/racine refuse une rétrogradation ordinaire
vers GitHub. Sauvegardez son profil, désinstallez avec son moteur de confiance
en conservant les données, puis installez le nouveau Setup et vérifiez le profil.
Gardez son package de récupération de confiance. Voir la [migration](Updates.md).

## Limites alpha

Les binaires Windows ne revendiquent pas de signature Authenticode. Le mode
GitHub repose sur le dépôt configuré et les assets HTTPS publics, sans signature
d’éditeur. Aucun package PC Linux n’existe. Les overlays Quest détaillés restent
expérimentaux et exigent une cible Development Vulkan compatible préparée.
Les journaux natifs complets, piles mémoire et sources absentes gardent leurs
limites. Le fonctionnement sur un vrai Quest nécessite une validation appareil.
Voir le [suivi des problèmes](https://github.com/MrMybal/CyInsights/issues).
