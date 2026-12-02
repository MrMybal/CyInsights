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
`CyInsightLib 0.1.0` installé, s'il est disponible. Sinon, CMake récupère le dépôt
amont avec Git dans le répertoire de build, à la révision complète indiquée dans
ce fichier. La première configuration demande donc Git et un accès à GitHub.
Les configurations suivantes réutilisent cette copie.

Le dépôt amont est privé à la date de cette séparation : le téléchargement
demande donc un accès Git autorisé. Les deux modes locaux ci-dessous permettent
de compiler sans authentification réseau pendant la configuration.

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

Pour la CI CyInsights, créer le secret Actions `CYINSIGHTLIB_READ_TOKEN` avec
un accès **Contents: read** au seul dépôt privé CyInsightLib. Le workflow utilise
ce secret pour extraire la même révision que CMake, puis compile depuis cette
copie locale. Il n'enregistre pas les identifiants dans le checkout. Si le dépôt
devient public, le jeton par défaut de GitHub Actions suffit.
