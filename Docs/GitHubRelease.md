# Paquet Windows et sources des plugins

## Installation Windows et édition portable

Le Setup hors ligne `CyInsights-<version>-win-x64-setup.exe` est généré par CyInstaller.
Il propose `%LOCALAPPDATA%/Programs/CyInsights`, avec un emplacement personnalisé
possible. La destination doit être vide ; si elle est occupée, sauvegardez le
profil et suivez la désinstallation ancienne vérifiée avant Setup. Le profil
installé reste conservé sans déplacer les captures. Voir [la migration](Updates.md). Le ZIP
`CyInsights-<version>-win-x64-portable.zip` reste autonome, avec son marqueur
portable et son dossier Data, préservé par son propre moteur de mise à jour.

Le [guide CyInstaller](../Tools/CyInstaller/README.md) décrit la génération locale,
le mode GitHub sans clé, les assets et empreintes à publier ensemble, les canaux
et la transition depuis NSIS/portable. Aucun workflow n'est nécessaire au build
local. L'ancien Windows-x64-Update.zip et CyInsightsUpdater.exe sont retirés.

## Contenu du paquet

L'application inclut CyInsightsApp.exe, CyInsightsCli.exe, CyCaptureTool.exe,
le lecteur CyDoc hors ligne, les notices, les sources des lecteurs Unreal et les
contrats IA natifs. Le Setup ajoute lui-même son moteur et ses reçus ; le ZIP
portable complet les fournit avec des chemins relatifs. Aucun environnement Python n'est nécessaire à
l'exécution. Les paramètres et captures locaux sont exclus des paquets.

Un Unreal Insights installé séparément est nécessaire pour analyser un `.utrace`.
Dans **Session > Native analyzer**, coller le dossier racine d'un moteur Unreal
puis cliquer **Add engine**, ou utiliser **Browse engine folder**. Le sous-dossier
`Engine` est aussi accepté. L'application vérifie la version et retrouve
`UnrealInsights.exe`, mémorise les moteurs ajoutés et la sélection. La liste peut
contenir plusieurs moteurs ; **Remove selected engine** retire seulement une
entrée, sans supprimer le moteur. Elle ne consulte plus le registre ni l'inventaire
du Launcher et ne recherche pas d'autres installations voisines. Après une mise
à jour depuis la détection automatique, ajouter son moteur une fois manuellement.
Après cet ajout, elle prépare automatiquement les lecteurs de timings,
tâches et activités en arrière-plan, avec progression, journal et annulation.
Une capture ouverte pendant cette étape attend sa fin puis reprend automatiquement.
Il n'est plus nécessaire de lancer un script manuellement.

La préparation exige une installation Unreal licenciée UE 5.5–5.8 et les outils
C++/CMake Visual Studio ; UE 5.8 nécessite le toolset MSVC 14.44. Ces dépendances
ne sont pas installées automatiquement. Si elles manquent ou si la préparation
est annulée, le pont CSV reste disponible. Les lecteurs prêts sont conservés
dans `%LOCALAPPDATA%/CyInsights/NativeReaders`, par installation/version du moteur.
Une mise à jour des sources ou du moteur déclenche une nouvelle préparation.
Dans **Session > Registered Unreal engines**, on peut changer de moteur ou
relancer la préparation. Au démarrage, seule la liste locale enregistrée est
chargée et le moteur sélectionné est réutilisé. Les métadonnées d'une capture
peuvent choisir une version correspondante uniquement dans cette liste.

Pour un diagnostic ou une installation manuelle facultative :

```powershell
powershell -File Tools/InstallNativeReaders.ps1 -Engine "C:/Example/UE_5.8/Engine"
```

Donner le dossier `Engine` de l'installation licenciée correspondante. Le script compile uniquement nos trois
adaptateurs ; il ne recompile pas Unreal et ne copie pas ses DLL. Les sources
sont fournies dans la release ; les exécutables liés aux outils Unreal se
construisent localement selon [le périmètre des licences](Licensing.md).

Le chat CyMCPSDK, le CLI et MCP sont natifs et inclus. **AI Inspector > Assistant** configure le fournisseur ; **Connection** fournit les parametres MCP. Aucun runtime Python ou wheel n’est necessaire. L’archive AI-SDK fournit le meme CLI autonome ; les contrats et notices sont inclus. Voir [integration](AiIntegration.md).

Le second ZIP contient les plugins Unreal en sources. Copier `Plugins/CyInsights`
dans le dossier `Plugins` du projet puis le compiler avec l'engine licencié.
Voir [compatibilité Unreal](UnrealCompatibility.md) et les licences des composants.
L'archive des sources correspondant au tag fournit le reste du projet et ses
instructions de compilation, y compris le collecteur Windows facultatif.

## Préparer une release

Définir la version dans `VERSION.json`, puis construire l'application depuis le
commit voulu. Le tag doit correspondre à cette version et aux binaires compilés :

```powershell
$Version = 'v' + (Get-Content VERSION.json -Raw | ConvertFrom-Json).version
python Tools/package_release.py --binaries bin/Release `
  --output build/GitHubRelease --version $Version `
  --cyinstaller build/packaging-tools/CyInstaller/cyinstall.exe
```

Le script sélectionne les sources suivies par Git et les trois exécutables de
l'application, vérifie les archives et produit `SHA256SUMS.txt`. Il n'inclut ni
les PDB, traces, paramètres locaux, runtimes virtuels, ni les adaptateurs Unreal
compilés. Les binaires gardent un nom de PDB relatif à la place du chemin du poste
de compilation. Le manifest du ZIP indique le commit et les empreintes des fichiers.
Les binaires de cette preview ne sont pas signés. La préparation automatique
ne rend pas l'analyseur indépendant d'une installation Unreal.

Les mises à jour Windows utilisent Stable par défaut ; Beta propose aussi les
préversions. Quest conserve la sélection des versions stables. Les releases alpha
restent marquées comme prereleases. Voir
[la préparation des paquets et le fonctionnement des mises à jour](Updates.md).

## GitHub release descriptions

Write release descriptions in English. Read Markdown explicitly as UTF-8,
for example `Path(notes_path).read_text(encoding="utf-8")`, and send JSON as
UTF-8. Do not rely on the Windows default code page. After updating a release,
read it back through the GitHub API and verify that its body matches the
expected text exactly.
