---
id: ai
title: AI Inspector, MCP et SDK
description: Outils locaux, clients externes, droits et preuves ciblées.
section: Référence / API développeur
order: 0
parent: developer-api
sourceRevision: 0421b3b113d1
previous: developer-api
next: api-session
kind: guide
---

AI Inspector permet d’exécuter les outils d’analyse natifs et de consulter les constats. Ouvrez **Tools**, choisissez une opération, vérifiez ses paramètres, puis lancez-la. Préparer le formulaire n’exécute pas l’outil. Les outils natifs ne demandent ni modèle externe, ni Python, ni client MCP.

**Mise à jour d’un script de capture Quest** — Retirez `meta_gpu.adb_path` des appels à [capture_start](doc:operation-capture-start-capture-start). Sélectionnez l’exécutable ADB dans CyInsights ou laissez l’application le détecter. Vous pouvez toujours préciser l’appareil cible et le paquet.

## Connexion externe {#external-connection}
1. Ouvrez **AI Inspector > Connection** et activez le pont local MCP/SDK.
2. Copiez la configuration dans votre client MCP. CyInsightsCli natif est déjà fourni : aucun téléchargement d’environnement ni installation Python.
3. Free est le profil par défaut : copiez l’URL HTTP et connectez-vous sans jeton. Toutes les opérations exposées sont autorisées, avec validation des arguments. Local contrôlé, Jeton seul et Protégé restent disponibles.
4. Recopiez le PID/document après redémarrage ou changement de document. Ne publiez pas les jetons du fichier de connexion HTTP privé.

## Profils d’accès locaux {#access-profiles}

| Profil | Jeton HTTP | Opérations |
| --- | --- | --- |
| Free (défaut) | Aucun | Toutes les opérations exposées |
| Local contrôlé | Aucun | Droits de contrôle/capture |
| Jeton seul | Requis | Toutes les opérations exposées |
| Protégé | Requis | Droits de contrôle/capture |

Choisissez le profil dans **Connection**. HTTP écoute sur `127.0.0.1` ; Free
nécessite uniquement l’adresse affichée. Changer le profil redémarre le serveur
actif : recopiez sa nouvelle URL. Les configurations sans choix explicite migrent
vers Free ; les profils déjà choisis sont conservés. Un réglage explicite invalide
utilise Protégé sans réécrire le fichier original. La validation et les conditions
techniques restent actives. Les droits du terminal du fournisseur restent distincts.

## Découverte locale {#local-discovery}

Lorsque le pont est actif, `GET /.well-known/cymcp` sur son serveur HTTP publie
uniquement `CyInsights`, la version du serveur MCP `0.8.0`, le protocole `mcp`,
le chemin `/mcp` et `requiresToken` selon le profil actif. L’annonce est publique,
même en Protégé, sans identifiants, catalogue d’outils ni données de trace. Elle
n’est pas mise en cache. Les contrôles Origin/Host et l’authentification des appels
MCP restent appliqués.

CyMCPHub analyse les ports locaux et identifie le serveur avec `probe_local_mcp` ;
CyInsights ne scanne aucun port. Free/Local contrôlé sont actifs, Protégé/Jeton seul
sont identifiés comme nécessitant une authentification. `/mcp` utilise un handler
distinct ; `/v1` conserve les droits SDK et l’authentification de son profil.
Désactiver le pont ferme le serveur. Après un changement de profil, recopiez
sa nouvelle adresse.

Un client Hub compatible avec cette découverte est nécessaire pour identifier
les serveurs protégés. Mettre ce serveur à jour ne met pas à jour le Hub installé
séparément.

## Assistant intégré {#integrated-assistant}
Ouvrez **Assistant > Connexion et options**, détectez les fournisseurs/services locaux, choisissez explicitement un fournisseur et un modèle, puis connectez-vous. Le panneau CyMCPSDK affiche le Markdown progressif, les outils et erreurs, permet l’annulation et les pièces jointes compatibles. Utilisez une variable d’environnement ou une clé en mémoire. L’historique restauré ne renvoie aucun tour. Aucun poids de modèle n’est fourni ; Codex, Ollama, LM Studio, llama.cpp et les API compatibles conservent leur authentification et leurs capacités.

Les 39 opérations métier et neuf utilitaires de tâches/ressources partagent un registre typé. Découverte compacte, stockage temporaire sur disque, TTL/cache, abonnements, mesures sans contenu et fenêtre de contexte API se règlent séparément. Les réglages de transport/stockage demandent un redémarrage ; reconnectez pour les conversations. L’historique complet reste sauvegardé lorsque la fenêtre API est réduite. Les agents natifs gèrent leur contexte. Aucun résumé automatique n’est appelé.

Utilisez job_start/job_status/job_result pour conserver les résultats, job_list avec offset/limit et job_cancel pour annuler. Les références SDK expirent ; les résultats durables restent disponibles jusqu’à suppression explicite. Suivez firstUri/nextUri du manifeste pour lire tout un gros résultat. Une expiration ne rejoue aucune action. job_import copie un ancien rapport JSON avec le contrôle activé ; les anciens environnements et bases sont préservés.

Les serveurs MCP distants optionnels demandent une liste explicite d’outils autorisés et une variable de jeton. Aucun n’est contacté par défaut. HTTPS est requis hors boucle locale. La [référence CLI et API native](doc:developer-api) présente les opérations publiques.

## Montrer les résultats dans l’interface {#show-evidence}

Utilisez Free/Jeton seul, ou activez **Allow AI application control** dans un
profil contrôlé, pour autoriser les actions natives :
sélectionner et cadrer un intervalle (`set_range`), mettre une fonction exacte en
évidence (`filter_function`), ouvrir son histogramme (`show_histogram`), afficher
un panneau (`focus_view`), épingler un compteur enregistré (`pin_counter`) ou
publier un constat (`publish_finding`). Essayez : « Trouve les frames les plus
lentes, montre-moi l’intervalle et affiche les compteurs utiles. »

L’analyse en lecture seule reste disponible sans contrôle. Dans Local contrôlé
et Protégé, l’enregistrement nécessite le droit de capture distinct. L’accès
passe par les opérations déclarées et les sources enregistrées : l’assistant ne
contrôle pas chaque bouton, ne parcourt pas librement les fichiers et n’inspecte
pas automatiquement toutes les images et heatmaps. Les canaux absents restent
indisponibles. Vérifiez les capacités avant de conclure.

Le Code Mode optionnel permet à l’agent d’enchaîner les API d’analyse dans
l’application et de retourner les preuves choisies. Il exige une compilation
avec Code Mode et l’option `codeMode` activée. Aucun processus JavaScript externe
n’est utilisé. Les commandes gardent leurs permissions ; l’annulation ne défait
pas une action terminée et n’arrête pas un enregistrement.

Les clients compacts appellent `cy_tools_search` avec `view:"categories"` pour
lister les catégories et leurs nombres de fonctions, puis cherchent dans
`category:"timing"`. Chargez le schéma utile avec `cy_tools_describe` et appelez
des noms comme `timing.hotspots` ou `app.get_state`. La CLI directe conserve
les noms tels que `get_state`.

Ajoutez `grep:{text:"Work",limit:10,context_lines:1}` à `cy_tools_call` pour
filtrer nativement le résultat. Poursuivez avec son URI conservé et son curseur
suivant via `cy_resources_grep`, en gardant le même filtre. Lire la page suivante
ne rejoue jamais la commande. Si l’index documentaire est activé,
`view:"documentation"` liste le guide et le manuel. Seules les entrées marquées
lisibles sont accessibles avec `cy_resources_read` ; un lien seul ne télécharge
aucun document.

Codex app-server et les API reçoivent les outils dynamiques. Les fournisseurs
CLI qui exigent MCP natif utilisent leur configuration et la connexion générée
du pont. Saisissez `mcp_config_file` ou `mcp_servers` selon l’adaptateur dans
**Native MCP settings JSON**, ou configurez directement la CLI externe, puis
reconnectez-vous.

## Examiner une analyse {#compact-workflow}
Sélectionnez un court intervalle suspect avant de lancer un outil. Dans **Method**, suivez les étapes proposées et vérifiez le formulaire de paramètres obtenu. Comparez l’intervalle, les unités et la source d’un constat avec les [frames](doc:frames) ou les [données GPU](doc:gpu-desktop). Une cause probable reste une hypothèse.

Un fournisseur peut continuer à charger après l’acceptation d’une demande ; consultez la progression et la disponibilité affichées. Annulez le chargement si nécessaire. Arrêter une analyse n’arrête pas une capture distante : utilisez **Stop remote trace** pour cet enregistrement. Aucun rapport ne récupère les canaux absents de la capture.

## Investigation ciblée {#analysis-flow}

Les résumés orientent l’étude ; les événements individuels étayent un constat.

```diagram
{
  "type": "flow",
  "title": "Investigation ciblée",
  "nodes": [
    {
      "id": "n0",
      "label": "Vérifier sources/unités",
      "x": 0,
      "y": 0
    },
    {
      "id": "n1",
      "label": "Repérer les frames lentes",
      "x": 310,
      "y": 0
    },
    {
      "id": "n2",
      "label": "Choisir une courte zone",
      "x": 310,
      "y": 140
    },
    {
      "id": "n3",
      "label": "Examiner un domaine",
      "x": 0,
      "y": 140
    },
    {
      "id": "n4",
      "label": "Comparer un bon cas",
      "x": 0,
      "y": 280
    },
    {
      "id": "n5",
      "label": "Preuves + limites",
      "x": 310,
      "y": 280
    }
  ],
  "edges": [
    {
      "to": "n1",
      "from": "n0"
    },
    {
      "to": "n2",
      "from": "n1"
    },
    {
      "to": "n3",
      "from": "n2"
    },
    {
      "to": "n4",
      "from": "n3"
    },
    {
      "to": "n5",
      "from": "n4"
    }
  ],
  "description": "Suivez les flèches dans l’ordre ; vérifiez les sources et la finalisation avant d’interpréter les données. Ce schéma ne contient aucune mesure de votre capture."
}
```
