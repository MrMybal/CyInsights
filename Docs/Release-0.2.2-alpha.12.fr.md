# CyInsights 0.2.2 Alpha 12

**Windows x64 et Quest arm64 · ALPHA**

## Outils IA natifs, disponibles à la demande

- Intégration de **CyMCPSDK 0.8.0** : découverte des 48 fonctions par catégorie et chargement des seuls schémas utiles.
- **Code Mode embarqué activé par défaut** : `cy_tools_execute` enchaîne les API dans l’application et retourne les preuves choisies, sans Node.js, shell ni processus JavaScript auxiliaire.
- **Index documentaire activé par défaut** : le guide IA et le manuel CyDoc sont découvrables sans charger leur contenu au démarrage. Les documents enregistrés sont lus uniquement à la demande.
- Grep natif des résultats avec contexte borné et pagination. Les pages suivantes lisent le résultat conservé sans rejouer la commande.
- Conservation des désactivations explicites, des compilations sans Code Mode, des profils d’accès, de la validation, de l’annulation et de la propriété des ressources. CyInsight reste facultatif et partage la session de l’application sans enregistrer arguments, scripts, liens ou résultats.

## Installation et mises à jour

Le Setup Windows, l’édition portable et les paquets de mise à jour sont compilés
localement en **0.2.2-alpha.12**. Les installations gérées Alpha 11 passent par
**Help > Updates**, avec **Beta** sélectionné. Stable exclut toujours les
préversions. CyInstaller 0.1.1 conserve son mode GitHub HTTPS/SHA-256, sans
revendiquer de signature Windows Authenticode. Les profils, Data portable et
chemins d’installation suivent les règles existantes du moteur de mise à jour.

Les APK Quest Standard et Vulkan expérimental portent le code Android **10** et
le certificat existant. Cette version n’ajoute pas d’API de profilage Quest.
Le manuel anglais/français est régénéré avec les nouvelles capacités IA.

## Vérification

Compilation et tests locaux, sans GitHub Actions ni workflow. Voir
[l’intégration et les options](AiIntegration.md) et
[le rapport SDK](CyMcp080Validation.md). Les vérifications Linux et Android
concernent la passerelle portable ; l’interface de bureau reste Windows.
Le chat est testé avec des fixtures locales de protocole, sans inférence payante.

[Téléchargements](https://github.com/MrMybal/CyInsights/releases/tag/v0.2.2-alpha.12) ·
[Problèmes](https://github.com/MrMybal/CyInsights/issues)
