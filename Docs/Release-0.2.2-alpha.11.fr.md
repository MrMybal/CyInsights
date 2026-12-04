# CyInsights 0.2.2 Alpha 11

**Windows x64 et Quest arm64 · ALPHA**

## CyTrace 1.1 et code de scripts

- Utiliser le lecteur MIT autonome CyInsightLib **0.1.1** pour les formats de trace 1.0 et 1.1.
- Garder chaque coroutine/fibre sur une piste logique lorsque son exécution reprend sur un autre thread.
- Conserver catégories des sites dynamiques et emplacements source. Les noms de pistes et fonctions de coroutines portent **[wall time]** : leur durée inclut la suspension et ne mesure pas un temps d'exécution CPU.
- Consulter portées de coroutines, exécutions de pistes, temps suspendus et diagnostics de portée/piste dans **Trace journal**. Pour une exécution de piste, la suspension décrit la pause qui précède cette exécution.
- Ouvrir les diagnostics sans site source, conserver code/message/nombre signalé et sélectionner automatiquement la première erreur de portée/piste.
- Continuer à ouvrir les traces 1.0, compteurs exacts, logs structurés et zones GPU chronométrées par l'appelant.

## Installation et mises à jour

Le Setup Windows, l'édition portable et les payloads de mise à jour reconstruits
portent la version **0.2.2-alpha.11**. Les copies Alpha 10 gérées peuvent évoluer
depuis **Help > Updates** avec le canal **Beta**. Stable continue d'exclure les
préversions. Profils installés, Data portable, emplacements d'installation et
préférences de mise à jour sont conservés.

CyInstaller **0.1.1** conserve le mode de confiance GitHub HTTPS/SHA-256 existant.
Les binaires Windows ne revendiquent pas de signature Authenticode. Le manuel
complet anglais/français utilise CyDoc **0.2.0** et explique pistes logiques et
temps suspendus.

Les APK Quest Standard et Vulkan expérimental sont reconstruits avec le code de
version Android **9** et le certificat existant. Cette version n'ajoute pas de
nouvelle fonction de profilage Quest.

## Limites

Les temps GPU viennent de l'application qui enregistre ; aucun SDK de requêtes
graphiques n'est ajouté. Les horloges GPU non alignées restent identifiées. Les
durées murales de coroutines ne représentent pas une occupation CPU. Un `.utrace`
Unreal demande toujours l'analyseur installé sous licence et ses lecteurs natifs.
Aucun paquet desktop Linux/macOS n'est fourni ; l'exécution sur un casque Quest
physique reste non vérifiée pour cette version. Les copies anciennes root ou
non gérées conservent leur [procédure de migration documentée](Updates.md).

[Téléchargements](https://github.com/MrMybal/CyInsights/releases/tag/v0.2.2-alpha.11) ·
[Problèmes](https://github.com/MrMybal/CyInsights/issues)
