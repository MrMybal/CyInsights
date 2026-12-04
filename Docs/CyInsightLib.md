# CyInsightLib : dépendance externe MIT

Les sources de la bibliothèque, son collecteur, son lecteur de fichiers, ses
tests, ses exemples et ses benchmarks sont maintenus dans le dépôt autonome
[MrMybal/CyInsightLib](https://github.com/MrMybal/CyInsightLib), sous MIT.
Ils ne sont pas versionnés dans CyInsights. La notice MIT est conservée dans
[LICENCES/CyInsightLib-MIT.txt](../LICENCES/CyInsightLib-MIT.txt).

L'import `.cytrace` de l'application et ses tests restent dans `App/` et `Tests/`
sous la licence de l'application. Ils utilisent les cibles CMake publiques de
la bibliothèque, sans ajouter de dépendance de CyInsightLib vers CyInsights.

## Configuration et compilation

[cmake/CyInsightLib.cmake](../cmake/CyInsightLib.cmake) utilise d'abord un package
`CyInsightLib 0.1.1` installé, s'il est disponible. Sinon, CMake récupère le dépôt
amont avec Git dans le répertoire de build, à la révision complète indiquée dans
ce fichier. La première configuration demande donc Git et un accès à GitHub.
Les configurations suivantes réutilisent cette copie.

La version épinglée lit les formats 1.0 et 1.1. L'import conserve les catégories
dynamiques, les pistes logiques, les temps suspendus et les diagnostics de portée.
Les portées d'une coroutine restent sur leur piste logique après une migration
de thread ; leurs durées sont marquées comme temps mural, suspension incluse.
Les deux modes locaux ci-dessous permettent de compiler hors réseau.

Pour un package installé, indiquer son préfixe et interdire le téléchargement :

```sh
cmake -S . -B build/local -DCMAKE_PREFIX_PATH=/chemin/installation \
  -DCYINSIGHTS_FETCH_CYINSIGHTLIB=OFF
```

Pour une copie locale des sources, utiliser la surcharge standard de CMake :

```sh
cmake -S . -B build/local \
  -DFETCHCONTENT_SOURCE_DIR_CYINSIGHTLIB=/chemin/CyInsightLib
```

Ces exemples utilisent la continuation du shell Unix. Sous PowerShell, placer
la commande sur une seule ligne. Le compilateur, les options de runtime et les
dépendances de l'application restent ceux décrits dans le README principal.

Le test d'import peut se construire seul sous Windows ou Linux :

```sh
cmake -S Tests/LibraryTrace -B build/trace-reader -G Ninja \
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=clang++
cmake --build build/trace-reader
ctest --test-dir build/trace-reader --output-on-failure
```

Sous Windows, utiliser une invite développeur et `clang-cl` ou `cl`.
La CI de ce dépôt vérifie cet import ; la CI de CyInsightLib construit et teste
la bibliothèque autonome.

La CI extrait la même révision que CMake, puis compile depuis cette copie locale.
Pour un dépôt amont public, le jeton par défaut de GitHub Actions suffit. Un miroir
privé peut utiliser le secret facultatif `CYINSIGHTLIB_READ_TOKEN`, limité à
**Contents: read** sur ce dépôt. Les identifiants ne sont pas conservés dans le checkout.
