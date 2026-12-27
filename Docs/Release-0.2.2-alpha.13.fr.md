# CyInsights 0.2.2 Alpha 13

**Windows x64 et Quest arm64 · ALPHA** · [English](Release-0.2.2-alpha.13.md)

## Captures à distance

La réception de la trace continue si le jeu se fige temporairement. Si le jeu
s’arrête sur un point d’arrêt, reprenez l’exécution et surveillez le nombre
d’octets dans **Session**. CyInsights affiche le temps d’attente. Une perte de
contact prolongée peut encore laisser une trace partielle.

Si le transfert des tuiles Quest échoue à la finalisation, ouvrez le fichier
`.cycapture` enregistré. La trace native reste disponible. Consultez
**Session > Recorded sources** pour savoir pourquoi la source `quest.ovr.tiles`
est indisponible.

## Interface et automatisation

- La fermeture d’une capture libère son cache temporaire. Après une interruption, le prochain démarrage supprime les caches abandonnés et préserve ceux des autres instances actives.
- L’interface utilise **CyUI 1.3.0**. CyInsights tente de rétablir le rendu après une perte du périphérique graphique et signale les erreurs d’affichage en gardant les captures ouvertes.
- Le lecteur JSON refuse les entrées qui dépassent 256 niveaux d’imbrication.
- **Scripts à adapter** — Omettez `meta_gpu.adb_path` dans `capture_start` ou laissez ce champ vide. Un chemin renseigné entraîne l’erreur `InvalidParameters`. Sélectionnez ADB dans les options de capture de l’application ou utilisez la détection automatique.

## Installation et mise à jour

- **Depuis l’Alpha 12 sous Windows**, terminez les captures et analyses en cours, ouvrez **Help > Updates**, sélectionnez **Beta** puis **Update**. Le dossier d’installation et le profil sont conservés. Chaque copie portable garde son dossier `Data/`. Le canal Stable exclut cette préversion.
- **Première installation** — Téléchargez le [Setup hors ligne](https://github.com/MrMybal/CyInsights/releases/download/v0.2.2-alpha.13/CyInsights-0.2.2-alpha.13-win-x64-setup.exe) ou extrayez le [ZIP portable complet](https://github.com/MrMybal/CyInsights/releases/download/v0.2.2-alpha.13/CyInsights-0.2.2-alpha.13-win-x64-portable.zip). CyInstaller 0.1.1 utilise GitHub en HTTPS et SHA-256. Les binaires Windows ne portent pas de signature Authenticode.
- **Quest** — Installez l’APK [Standard](https://github.com/MrMybal/CyInsights/releases/download/v0.2.2-alpha.13/CyInsights-v0.2.2-alpha.13-Quest-Standard-arm64.apk) ou [Vulkan expérimental](https://github.com/MrMybal/CyInsights/releases/download/v0.2.2-alpha.13/CyInsights-v0.2.2-alpha.13-Quest-Vulkan-arm64.apk) par-dessus la variante correspondante. Les deux utilisent le code de version **11** et le certificat existant. Le casque propose uniquement les versions stables en mise à jour automatique.
- **Projets Unreal** — Recompilez les sources du plugin avec votre moteur sous licence pour intégrer les changements côté jeu. Les tests de capture à distance utilisent un jeu simulé. Le comportement sur casque reste à vérifier sur matériel.

[Téléchargements](https://github.com/MrMybal/CyInsights/releases/tag/v0.2.2-alpha.13) · [Guide de migration](Updates.md) · [Signaler un problème](https://github.com/MrMybal/CyInsights/issues)
