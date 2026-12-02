# CyInsights 0.2.2 Alpha 10

**Windows x64 et Quest arm64 · ALPHA**

## Enregistrements CyInsightLib

- Ouvrir directement les `.cytrace` avec File > Open capture, sans analyseur Unreal.
- Importer les portées CPU, zones GPU fournies par l'appelant, images et compteurs numériques exacts dans les vues natives.
- Consulter marques, noms de threads, logs avec niveau/catégorie et données personnalisées versionnées dans **Trace journal**.
- Conserver les données de types inconnus, pertes déclarées et diagnostics de capture incomplète.
- Utiliser le lecteur [CyInsightLib](https://github.com/MrMybal/CyInsightLib) MIT maintenu séparément ; l'application reste AGPL.

## Installation et mises à jour

Le Setup Windows, l'édition portable et les payloads de mise à jour reconstruits
portent la version 0.2.2-alpha.10. Une installation Alpha 9 gérée peut évoluer
depuis **Help > Updates** avec le canal **Beta** ; Stable continue d'exclure les
préversions. Profils, Data portable, emplacements personnalisés et préférences
de mise à jour sont conservés. L'association de fichiers facultative inclut `.cytrace`.

CyInstaller 0.1.1 est le moteur déjà distribué dans les paquets Alpha 9 corrigés ;
les références des sources correspondent maintenant à ce moteur publié. Le mode
de confiance reste GitHub HTTPS/SHA-256. Les binaires Windows ne revendiquent
pas de signature Authenticode.

Le manuel CyDoc **0.2.0** contient le parcours `.cytrace` complet en anglais/français.
Les APK Quest Standard et Vulkan expérimental utilisent le code de version
Android **8**, avec le certificat existant. Cette version n'ajoute pas de
nouvelle fonction de profilage Quest.

## Limites et migration

Un `.utrace` Unreal demande toujours l'analyseur installé sous licence et ses
lecteurs natifs. Les temps GPU `.cytrace` sont fournis par l'application qui
enregistre ; aucun SDK de requêtes graphiques n'est ajouté. Les temps GPU non
alignés restent identifiés. Le journal `.cytrace` n'implique pas une lecture
complète des providers de logs/mémoire Unreal. Aucun paquet desktop Linux/macOS
n'est fourni. Le comportement Quest demande une validation sur appareil.
Les copies anciennes Ed25519/root ou non gérées conservent leur
[procédure de migration](Updates.md).

[Téléchargements](https://github.com/MrMybal/CyInsights/releases/tag/v0.2.2-alpha.10) ·
[Problèmes](https://github.com/MrMybal/CyInsights/issues)
