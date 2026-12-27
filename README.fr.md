<table width="100%">
  <tr>
    <td width="300" align="left" valign="top">
      <a href="https://mrmybal.github.io/CyInsights/?lang=fr">Présentation</a><br>
      <a href="https://mrmybal.github.io/CyInsights/Documentation.html#/fr/welcome">Manuel</a><br>
      <a href="https://github.com/MrMybal/CyInsights/releases/download/v0.2.2-alpha.13/CyInsights-v0.2.2-alpha.13-Documentation.zip">Manuel hors ligne (EN/FR)</a><br>
      <a href="https://github.com/MrMybal/CyInsights">GitHub</a><br><br>
      <sub>README</sub><br>
      <a href="README.md">English</a> · <a href="README.fr.md">Français</a>
    </td>
    <td width="400" align="center" valign="middle">
      <a href="https://mrmybal.github.io/CyInsights/?lang=fr"><img src="Assets/Branding/cyinsights-logo-ui-v1.png" alt="CyInsights" width="128"></a>
    </td>
    <td width="300" align="right" valign="top">
      <p><sub>Licence de l’application</sub><br><a href="LICENSE"><strong>AGPL-3.0-or-later</strong></a></p>
      <p><sub>Version</sub><br><a href="Docs/Release-0.2.2-alpha.13.fr.md"><strong>0.2.2-alpha.13</strong></a><br><strong>ALPHA</strong></p>
      <p><a href="https://github.com/MrMybal/CyInsights/releases/tag/v0.2.2-alpha.13"><strong>Télécharger</strong></a><br><sub>Windows x64 · Quest arm64</sub></p>
    </td>
  </tr>
</table>

<h1 align="center">CyInsights</h1>

Un profileur natif pour les développeurs et artistes techniques sous Unreal
Engine. Explorez les traces CPU/GPU, les statistiques par frame et les activités
réseau, stockage et mémoire enregistrées sur une même timeline. L’application
autonome **CyInsightOVR** ajoute des métriques GPU dans le Quest et un profilage
optionnel des jeux de développement.

[CyInsightLib](https://github.com/MrMybal/CyInsightLib) fournit aussi une bibliothèque C++17
indépendante sous MIT : macros de suivi, lecture en direct et traces `.cytrace`
extensibles, sans dépendance Unreal. Elle se construit et s'installe seule.
Ses sources sont maintenues dans ce dépôt séparé ; CyInsights l'utilise comme
[dépendance externe](Docs/CyInsightLib.md). CyInsights ouvre directement les `.cytrace` : temps CPU/GPU, compteurs et journal de logs/événements personnalisés, sans analyseur Unreal pour ce format.

> **ALPHA · 0.2.2-alpha.13**
>
> L’Alpha 13 continue de recevoir les données si le jeu se fige et conserve la trace
> native si le transfert des tuiles Quest échoue. Fermer une capture libère son cache
> temporaire. Certaines fonctions matérielles restent expérimentales.
> [Nouveautés et limites](Docs/Release-0.2.2-alpha.13.fr.md) · [Signaler un problème](https://github.com/MrMybal/CyInsights/issues)

[![Timeline CPU/GPU de CyInsights avec frames synchronisées et étapes GPU Quest enregistrées](Docs/Images/cyinsights-timeline.png)](Docs/Images/cyinsights-timeline.png)

## À propos de CyInsights

Ouvrez un `.cytrace`, un `.utrace` ou un `.cycapture`, repérez une frame lente et mesurez un
intervalle. Suivez les événements CPU/GPU imbriqués entre les threads,
double-cliquez sur une fonction pour filtrer son nom exact, ou ouvrez son
histogramme de durées depuis le menu contextuel. Timers, appelants/appelés,
compteurs, tâches et comparaisons A/B aident à préciser l’analyse. Plusieurs
traces peuvent rester ouvertes et être déplacées dans des fenêtres distinctes.

[![Histogramme d’une fonction sur l’intervalle sélectionné dans la timeline de CyInsights](Docs/Images/cyinsights-function-histogram.png)](Docs/Images/cyinsights-function-histogram.png)

Le plugin Unreal optionnel enregistre des statistiques par frame configurables
et permet les captures de développement à distance. Les événements GPU natifs
d’Unreal constituent la première source de détail. Les captures Quest prises en
charge peuvent inclure les étapes matérielles GPU Meta ; le collecteur Windows
optionnel ajoute des commandes, ressources et timestamps GPU. Les mesures,
relations reconstruites et données indisponibles restent distinguées.

[![Collecteur GPU Windows optionnel avec timeline des passes et dépendances de ressources reconstruites](Docs/Images/cyinsights-gpu-passes.png)](Docs/Images/cyinsights-gpu-passes.png)

CyInsightOVR s’exécute dans le casque et démarre son propre service GPU. Il propose
des courbes de compteurs système, des graphiques et valeurs de HUD configurables,
ainsi que des heatmaps de tuiles et compteurs de draw calls/triangles optionnels
pour les cibles Vulkan Development compatibles et préparées. Les overlays Vulkan
personnalisés ne fonctionnent pas universellement sur les jeux commerciaux non modifiés.

## Fonctionnalités

- **Analyse continue** : frames synchronisées, déplacement/zoom, règle de mesure
  d’intervalle, statistiques sur la sélection, distributions et plages A/B indépendantes.
- **Activités enregistrées** : compteurs Unreal, statistiques par frame, tâches,
  paquets réseau, opérations sur les fichiers, chargement et mémoire selon la capture.
- **Données GPU** : événements natifs, étapes matérielles Meta Quest optionnelles,
  relecture des tuiles/images et inspection optionnelle des commandes Windows.
- **Navigation réactive** : préparation en arrière-plan, index persistants sur disque,
  progression et annulation visibles ; cinq thèmes natifs et deux densités de contrôles.
- **Capture configurable** : réglages de base, groupes de statistiques et détail GPU
  optionnels ; lectures de textures/buffers désactivées par défaut. Les traces entrantes
  sont analysées après l’arrêt de l’enregistrement.
- **Analyse locale et intégration IA** : outils natifs d’AI Inspector et méthode
  d’analyse guidée, assistant intégré, CLI et MCP avec 48 opérations partagées
  (39 opérations métier et neuf utilitaires de tâches et ressources). Free est le profil local par défaut ; les profils contrôlés ou avec jeton restent disponibles.
- **Manuel illustré hors ligne** : CyDoc 0.2.0, guides complets en anglais et en
  français, recherche par section, parcours de lecture, schémas agrandissables,
  captures et références des API publiques. Utilisez **Help > User manual** / **F1**
  sur Windows ou **Help** dans CyInsightOVR. Commencez par la [première analyse](https://mrmybal.github.io/CyInsights/Documentation.html#/fr/desktop/first-investigation)
  ou la [première capture](https://mrmybal.github.io/CyInsights/Documentation.html#/fr/capture/first-recording).
- **Mises à jour Windows gérées** : CyInstaller fournit les versions GitHub/HTTPS/SHA-256, sa
  fenêtre native et le retour arrière. Stable reste le défaut ; Beta est explicite.
  Quest conserve les mises à jour APK stables. [Installation et migration](Tools/CyInstaller/README.md).

---

## Installation

### Application Windows

**Depuis l’Alpha 12**, terminez toute capture ou analyse, ouvrez **Help > Updates**
et sélectionnez **Beta**. Choisissez **Update** pour conserver le dossier et les réglages
actuels. Pour une première installation, utilisez le Setup ou le ZIP portable complet.

Setup propose `%LOCALAPPDATA%/Programs/CyInsights` et laisse choisir un autre dossier. Les installations existantes restent à leur emplacement. Voir [le changement de dossier et les destinations occupées](Docs/Updates.md).

1. Choisissez l’[installateur Windows (.exe)](https://github.com/MrMybal/CyInsights/releases/download/v0.2.2-alpha.13/CyInsights-0.2.2-alpha.13-win-x64-setup.exe)
   ou l’[édition portable (.zip)](https://github.com/MrMybal/CyInsights/releases/download/v0.2.2-alpha.13/CyInsights-0.2.2-alpha.13-win-x64-portable.zip).
2. Lancez Setup pour une installation utilisateur avec des raccourcis dans le
   menu Démarrer, ou extrayez **toute l’archive portable** et lancez
   `CyInsightsApp.exe`. L’édition portable conserve ses réglages, disposition,
   journaux et caches dans son dossier `Data/` adjacent. Gardez la documentation
   complète, les outils et les notices de licence.
3. Utilisez **Open capture**. Pour analyser un `.utrace`, ajoutez votre installation
   Unreal licenciée dans **Session > Native analyzer > Add engine** avec son dossier racine.

Les lecteurs natifs de timings/tâches/activités se préparent automatiquement en
arrière-plan et restent en cache par moteur. Cette préparation nécessite un
UE 5.5–5.8 compatible et licencié ainsi que les outils C++/CMake Visual Studio ;
UE 5.8 nécessite MSVC 14.44. Elle compile nos adaptateurs, sans recompiler Unreal.
Le pont CSV des timings reste disponible si la préparation native ne peut pas
aboutir. Aucun binaire Unreal n’est livré. Consultez le
[guide de premier lancement et de packaging](Docs/GitHubRelease.md).

Les [empreintes des éditions Windows](https://github.com/MrMybal/CyInsights/releases/download/v0.2.2-alpha.13/SHA256SUMS.txt)
couvrent tous les paquets de la release. Le manifeste de release indique le
commit source exact.

La version publiée de l’application de bureau cible **Windows x64**. Aucun paquet
de bureau Linux/macOS n’est fourni.

### Quest : CyInsightOVR

1. Installez **un seul** APK Android arm64 :
   [Standard](https://github.com/MrMybal/CyInsights/releases/download/v0.2.2-alpha.13/CyInsights-v0.2.2-alpha.13-Quest-Standard-arm64.apk)
   ou [Vulkan — heatmap et compteurs de draw calls expérimentaux](https://github.com/MrMybal/CyInsights/releases/download/v0.2.2-alpha.13/CyInsights-v0.2.2-alpha.13-Quest-Vulkan-arm64.apk).
2. Ouvrez **CyInsightOVR** depuis la bibliothèque du Quest / **Sources inconnues**.
   Son service GPU démarre depuis l’application, y compris après un redémarrage du casque.
3. Configurez les métriques et **Display & HUD**. Les commandes du HUD Meta et les
   couches Vulkan externes nécessitent une autorisation développeur accordée une fois ;
   le [paquet Quest complet](https://github.com/MrMybal/CyInsights/releases/download/v0.2.2-alpha.13/CyInsights-v0.2.2-alpha.13-Quest-arm64.zip)
   contient l’installateur optionnel et ses instructions.

L’utilisation ordinaire des compteurs système ne nécessite ni Unreal ni un
programme auxiliaire actif sur PC. Les compteurs Vulkan personnalisés et les
heatmaps nécessitent la variante Vulkan et une cible débogable compatible,
préparée pour sa couche. Le
[manuel de configuration Quest](https://mrmybal.github.io/CyInsights/Documentation.html#/fr/quest-setup)
explique l’autorisation, la réouverture de la cible et les limites du firmware.

### Plugin Unreal et SDK IA optionnels

- [Sources du plugin Unreal](https://github.com/MrMybal/CyInsights/releases/download/v0.2.2-alpha.13/CyInsights-v0.2.2-alpha.13-Unreal-Plugins-Source.zip) :
  copiez `Plugins/CyInsights` dans le dossier `Plugins` de votre projet et compilez
  avec votre moteur licencié. Les sources ciblent **UE 4.27 et 5.0–5.8** ; consultez
  la [matrice de compatibilité](Docs/UnrealCompatibility.md) pour les validations
  réellement effectuées. Les configurations autorisées sont Editor et les clients
  Debug, DebugGame et Development ; Shipping, Test et Server sont exclus.
  Configurez **Project Settings > Plugins > CyInsights**.
- **Assistant, CLI et MCP natifs** : CyMCPSDK 0.7.5 est compilé dans l’application. Ouvrez **AI Inspector > Assistant** pour les fournisseurs et modèles locaux ou **Connection** pour MCP externe. CyInsightsCli est fourni ; aucune installation Python. Les 39 opérations métier et neuf utilitaires de tâches et ressources partagent les droits natifs. Voir le [guide d’intégration native](Docs/AiIntegration.md).

Utilisez la [release alpha versionnée](https://github.com/MrMybal/CyInsights/releases/tag/v0.2.2-alpha.13)
pour les téléchargements et empreintes. Les alphas figurent sur la
[liste complète des releases](https://github.com/MrMybal/CyInsights/releases).

## Analyser et montrer les résultats avec l’assistant

Ouvrez **AI Inspector > Assistant**, détectez un fournisseur ou service local,
choisissez un modèle et connectez-vous. Votre authentification existante est
utilisée ; aucun poids de modèle n’est fourni. Les réponses arrivent progressivement,
avec annulation, conversations sauvegardées et pièces jointes compatibles.

Le profil local **Free**, choisi par défaut, permet à l’assistant de sélectionner
et cadrer un intervalle, mettre une fonction en évidence, ouvrir son histogramme,
afficher des panneaux et épingler des compteurs sans confirmation supplémentaire.
Local contrôlé, Jeton seul et Protégé restent disponibles dans **Connection**.
Les profils contrôlés gardent les droits de contrôle et de capture distincts.
La validation et la disponibilité des données restent applicables ; l’accès utilise
les opérations déclarées, sans contrôle arbitraire du bureau ou des fichiers.

Pour une IA externe, activez le pont dans **Connection**, puis copiez la
configuration MCP native, ou utilisez l’URL HTTP locale affichée, sans jeton en
Free. Les configurations sans choix explicite migrent vers Free ; les profils
explicitement choisis sont conservés. La CLI incluse fonctionne aussi dans un terminal :

```powershell
.\CyInsightsCli.exe list
.\CyInsightsCli.exe describe histogram
.\CyInsightsCli.exe invoke get_state --pid 1234 --document 0
```

Le [guide d’intégration](Docs/AiIntegration.md) décrit les 48 opérations, les droits,
l’analyse CSV sans interface, les tâches durables et les réglages de transport.

## Sources, compilation et bibliothèques nécessaires

<details>
<summary>Compiler l’application Windows et les composants optionnels</summary>

Utilisez Windows x64, Visual Studio 2022 avec les outils de développement C++ de
bureau, CMake 3.24+, Ninja, Python 3.11+ et Node.js 22+ avec npm. L’application
native utilise C++20. Les sources de l’application et du SDK sont figées dans le
dépôt ; aucun dépôt CyGPUInspector séparé n’est nécessaire. HTTP demande les
fichiers de développement libcurl avec TLS. Sous Windows, utilisez libcurl
statique compilé avec MSVC /MT et Schannel (8.23.0 testé), puis définissez
`CURL_ROOT` sur son dossier d’installation. Cette dépendance HTTP est liée
statiquement dans l’application distribuée.

CMake demande aussi Git et un accès réseau à la première configuration pour
récupérer la révision figée de CyInsightLib sous MIT. Un package installé ou une
copie locale permet de [compiler hors ligne](Docs/CyInsightLib.md).

```powershell
git clone https://github.com/MrMybal/CyInsights.git
cd CyInsights
python Tools/prepare_dependencies.py
npm --prefix .CyDocBuild ci --omit=peer --ignore-scripts
$env:CURL_ROOT = "C:/Dev/libcurl-static"
./build.cmd Release
```

Lancez `bin/Release/CyInsightsApp.exe`. Node.js/npm compilent le manuel pendant la
compilation du logiciel ; le lecteur installé n’en a pas besoin. Conservez son
export complet `Documentation/Documentation.html` et `Documentation/DocData/`.

Pour utiliser CMake directement, ouvrez une invite développeur Visual Studio x64 :

```powershell
cmake -S . -B build/Local -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/Local --target CyInsightsApp CyCaptureTool CyComponentTests
ctest --test-dir build/Local --output-on-failure
```

`./build.cmd Release --compile-only` compile sans lier/lancer l’interface ;
`./build.cmd Release --tests-only` exécute les tests des composants natifs.
`CYINSIGHTS_VS` permet de choisir une installation Visual Studio. Les tests Quest
optionnels avec un runtime simulé nécessitent les en-têtes OpenXR via
`UE_OPENXR_INCLUDE_DIR` ou `CYINSIGHTS_OPENXR_INCLUDE`.

CyUI 1.3.0 fournit Core, Canvas, Plots, Timeline, Nodes, Inspector, Images et
Diagnostics sur ordinateur ; Quest utilise un sous-ensemble réduit. Les
dépendances audio, Gallery, navigateur et éditeur de code sont exclues. Consultez
l’[intégration modulaire](Docs/CyUIMigration.md).

- **APK Quest** : `python Quest/CyInsightOVR/build.py` utilise Android SDK 34,
  build-tools 35.0.1, NDK 27.2 et Android Studio JBR. Consultez le
  [guide de compilation et de signature Quest](Quest/CyInsightOVR/README.md#build-and-install).
- **Collecteur GPU Windows** : optionnel, compilé séparément avec
  [Tools/WindowsCollector](Tools/WindowsCollector/README.md). Le runtime ReShade
  externe compatible avec les add-ons se configure séparément. Nos modules et
  notre collecteur ne lancent pas l’application CyGPUInspector.
- **Documentation** : `python Tools/build_docs.py` ; consultez le
  [guide de génération documentaire](.CyDocBuild/README.md).
- **Vitrine** : `python Tools/build_site.py` ; consultez [Site/README.md](Site/README.md).
- **Distribution** : consultez le [packaging des releases](Docs/GitHubRelease.md)
  et le [comportement des mises à jour](Docs/Updates.md).
- **Formats Windows** : produisez l’installateur Setup pour l’utilisateur courant
  et le ZIP portable avec son propre dossier `Data/` grâce au
  [guide du packaging Windows](Tools/WindowsInstaller/README.md).

</details>

---

## Licence

**L’application CyInsights utilise [AGPL-3.0-or-later](LICENSE).** Notre plugin
Unreal, nos adaptateurs de lecture natifs, le collecteur Windows et le Core/API
partagé dans le processus ont leurs propres licences **MIT**. Elles ne remplacent
ni la licence de l’application ni les conditions d’Epic. Consultez le
[périmètre des licences](Docs/Licensing.md).

### Bibliothèques et prérequis externes

| Bibliothèque · sources | Licence · texte | Utilisation / périmètre |
| --- | --- | --- |
| [Dear ImGui](https://github.com/ocornut/imgui) | [MIT et notices intégrées](LICENCES/DearImGui/LICENSE.txt) | Interface native ordinateur et Quest ; snapshot 1.93 WIP figé. |
| [CyUI 1.3.0](https://github.com/MrMybal/CyUI) | [MIT — texte inclus](LICENCES/CyUI-MIT.txt) · [licence de la révision amont](https://github.com/MrMybal/CyUI/blob/5a6254d8a162e560662e85d24043883ef0c1f895/LICENSE) | Modules d’interface natifs sélectionnés. |
| [CyDoc 0.2.0](https://github.com/MrMybal/CyDoc/tree/9837f815cdaa67e3206f68e15d04f4700f040dbf) | [MIT](LICENCES/CyDoc-MIT.txt) | Lecteur HTML hors ligne et compilateur utilisé à la génération ; seul le module média image est inclus. |
| [Composants CyGPUInspector](https://github.com/MrMybal/CyGPUInspector) | [Analyse : AGPL-3.0-or-later](ThirdParty/CyGPUInspector/LICENSE) · [Core : MIT](ThirdParty/CyGPUInspector/CyGPUInspectorCore/LICENSE) | Analyse/session intégrées et code IPC/format partagé ; aucune application séparée nécessaire. |
| [SDK ReShade](https://github.com/crosire/reshade) | [BSD-3-Clause](LICENCES/ReShade-SDK/LICENSE.md) · [ImGui de l’overlay : MIT](LICENCES/DearImGui-ReShade/LICENSE.txt) | En-têtes du collecteur Windows optionnel. La DLL du runtime externe n’est pas incluse ; ses [notices distinctes](LICENCES/ReShade/LICENSE-ReShade.txt) s’appliquent. |
| [CyMCPSDK 0.7.5](https://github.com/MrMybal/CyMCPSDK) | [MIT](LICENCES/CyMCPSDK-MIT.txt) · [notices](LICENCES/CyMCPSDK-ThirdParty.md) | Assistant natif, registre typé partagé, CLI et MCP. |
| [libcurl](https://curl.se/libcurl/) | [Licence curl](LICENCES/libcurl/COPYING) | Transport HTTP(S) ; liaison statique et TLS système Schannel sous Windows. |
| [CPython](https://github.com/python/cpython) | [PSF et licences des composants](LICENCES/Python-Build.txt) | Interpréteur externe de compilation/documentation ; aucun environnement Python dans l’application. |
| [OpenXR](https://github.com/KhronosGroup/OpenXR-SDK) | [Apache-2.0](LICENCES/OpenXR.txt) | Prérequis d’intégration Quest/native ; les en-têtes du moteur/SDK sont fournis séparément. |
| [Unreal Engine](https://www.unrealengine.com/) | [Conditions Epic et périmètre d’intégration](Docs/Licensing.md#unreal-engine) | Prérequis externe licencié pour le plugin et les lecteurs natifs ; aucun code source, bibliothèque ou binaire Epic n’est livré. |
| [CyInstaller 0.1.0](https://github.com/MrMybal/CyInstaller) | [MIT](LICENCES/CyInstaller-MIT.txt) | Setup Windows, vérification GitHub/HTTPS/SHA-256, mise à jour native et retour arrière. |

Le compilateur du manuel utilise marked, PrismJS et esbuild pendant la génération,
avec leurs notices conservées dans la documentation exportée. Les outils de
compilation et SDK de plateforme gardent leurs conditions respectives. Ce tableau
indexe les principaux composants ; conservez l’[inventaire complet](THIRD-PARTY-CyGPUInspector.md),
`LICENCES/`, les notices des dépendances du lecteur ainsi que les sources et scripts
de compilation correspondants livrés avec les distributions. Aucune affiliation
avec Epic, Meta ou ReShade n’est sous-entendue.

## Références et liens

- [Manuel en français](https://mrmybal.github.io/CyInsights/Documentation.html#/fr/welcome) · [English manual](https://mrmybal.github.io/CyInsights/Documentation.html#/en/welcome).
- [Dépannage](https://mrmybal.github.io/CyInsights/Documentation.html#/fr/troubleshooting). Hors ligne : ouvrez `Documentation/Documentation.html` avec tout son dossier `DocData/` ; les instructions IA restent dans le fichier séparé `Documentation/DocAI.md`.
- [Présentation du logiciel](https://mrmybal.github.io/CyInsights/?lang=fr) · [Website in English](https://mrmybal.github.io/CyInsights/).
- [Dépôt des sources](https://github.com/MrMybal/CyInsights) · [Releases](https://github.com/MrMybal/CyInsights/releases) · [Suivi des problèmes](https://github.com/MrMybal/CyInsights/issues).
- [Application Quest](Quest/CyInsightOVR/README.md) · [Plugin Unreal](Plugins/CyInsights/README.md) · [MCP/SDK](AI/README.md).

Les copies Windows installées et portables utilisent leur updater `_cyinstall`. Le mode GitHub n’a pas de signature d’éditeur Ed25519. [Migration et données conservées](Docs/Updates.md).
