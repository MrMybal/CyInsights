---
id: operation-query-counters-query-counters
title: query_counters
description: Calculer des résumés sur toutes les observations de l’intervalle, avec des classes temporelles et des pages d’échantillons optionnelles. Les entiers restent des chaînes exactes ; les moyennes sont flottantes. Les valeurs absentes ne sont pas prolongées.
section: Référence / API développeur
parent: api-counters
previous: operation-load-counters-load-counters
next: operation-query-frame-stats-query-frame-stats
order: 102
kind: api
symbol: query_counters
sourceRevision: 108e36e44471
---

Calculer des résumés sur toutes les observations de l’intervalle, avec des classes temporelles et des pages d’échantillons optionnelles. Les entiers restent des chaînes exactes ; les moyennes sont flottantes. Les valeurs absentes ne sont pas prolongées.

## Contrat d’appel {#call-contract}

Appelez CyInsightsCli invoke OPERATION --pid PID --json JSON, le registre de l’assistant ou MCP natif. Le résultat contient les données de l’application. Utilisez job_start/job_result pour les résultats durables ; une action acceptée peut encore être en cours.

Permissions : Lecture seule ; aucune permission supplémentaire pour cette opération.

## Entrée de l’opération {#operation-input}

```json
{
  "type": "object",
  "properties": {
    "start": {
      "type": "number",
      "description": "Secondes relatives à la trace, borne incluse."
    },
    "end": {
      "type": "number",
      "description": "Secondes relatives à la trace, borne exclue ; doit être supérieure à start."
    },
    "offset": {
      "type": "integer",
      "default": 0,
      "minimum": 0,
      "maximum": 9007199254740991
    },
    "limit": {
      "type": "integer",
      "default": 20,
      "minimum": 1,
      "maximum": 128,
      "description": "Lignes de réponse uniquement ; l’analyse porte toujours sur tous les échantillons."
    },
    "search": {
      "type": "string",
      "default": "",
      "maxLength": 4096
    },
    "group": {
      "type": "string",
      "default": "",
      "maxLength": 512
    },
    "metaOnly": {
      "type": "boolean",
      "default": false
    },
    "counter": {
      "type": "integer",
      "default": -1,
      "minimum": -1,
      "maximum": 2147483647
    },
    "bins": {
      "type": "integer",
      "default": 0,
      "minimum": 0,
      "maximum": 128,
      "description": "Classes temporelles optionnelles ; 0 omet la courbe."
    },
    "includeSamples": {
      "type": "boolean",
      "default": false
    },
    "sampleOffset": {
      "type": "integer",
      "default": 0,
      "minimum": 0,
      "maximum": 9007199254740991
    },
    "counterRevision": {
      "type": "string",
      "pattern": "^[0-9]+$",
      "description": "Révision optionnelle fournie par list_counters ; elle permet de refuser un indice périmé après rechargement du fournisseur."
    }
  },
  "required": [],
  "additionalProperties": false
}
```

## Sortie de l’opération {#operation-output}

```json
{
  "type": "object",
  "additionalProperties": true,
  "properties": {
    "generation": {
      "type": "string",
      "description": "Génération de trace propre au document ; les annotations périmées sont refusées."
    },
    "range": {
      "type": "object",
      "properties": {
        "start": {
          "type": "number"
        },
        "end": {
          "type": "number"
        },
        "unit": {
          "type": "string",
          "enum": [
            "seconds"
          ]
        }
      }
    },
    "rows": {
      "type": "array",
      "items": {
        "type": "object",
        "additionalProperties": true
      },
      "description": "Nombre de lignes de réponse borné. Les agrégats et matched portent sur toute la population demandée."
    },
    "matched": {
      "type": "string",
      "description": "Nombre uint64 décimal exact, pas une valeur flottante."
    },
    "offset": {
      "type": "string",
      "description": "Décalage de réponse décimal exact."
    },
    "hasMore": {
      "type": "boolean"
    },
    "provenance": {
      "type": "string",
      "description": "Source mesurée, analyse dérivée ou heuristique ; une donnée absente ne vaut jamais zéro."
    }
  },
  "description": "Chaque ligne précise unité et type. Les int64 sont des chaînes décimales exactes, les doubles des nombres JSON et les absences null. La moyenne est une approximation flottante. Les frames sélectionnées gardent l’identité d’observation ou d’exécution de la source."
}
```

## Signature {#signature}

```cpp
CyInsightsCli invoke query_counters --pid PID --params-file parameters.json
```

## Paramètres {#parameters}

| Nom | Type | Valeur par défaut | Description |
| --- | --- | --- | --- |
| `start?` | `number` |  | Secondes relatives à la trace, borne incluse. |
| `end?` | `number` |  | Secondes relatives à la trace, borne exclue ; doit être supérieure à start. |
| `offset?` | `integer` | 0 | Voir le schéma d’entrée pour les contraintes et valeurs autorisées. |
| `limit?` | `integer` | 20 | Lignes de réponse uniquement ; l’analyse porte toujours sur tous les échantillons. |
| `search?` | `string` | "" | Voir le schéma d’entrée pour les contraintes et valeurs autorisées. |
| `group?` | `string` | "" | Voir le schéma d’entrée pour les contraintes et valeurs autorisées. |
| `metaOnly?` | `boolean` | false | Voir le schéma d’entrée pour les contraintes et valeurs autorisées. |
| `counter?` | `integer` | -1 | Voir le schéma d’entrée pour les contraintes et valeurs autorisées. |
| `bins?` | `integer` | 0 | Classes temporelles optionnelles ; 0 omet la courbe. |
| `includeSamples?` | `boolean` | false | Voir le schéma d’entrée pour les contraintes et valeurs autorisées. |
| `sampleOffset?` | `integer` | 0 | Voir le schéma d’entrée pour les contraintes et valeurs autorisées. |
| `counterRevision?` | `string` |  | Révision optionnelle fournie par list_counters ; elle permet de refuser un indice périmé après rechargement du fournisseur. |

## Retour {#returns}

`JSON` — Résultat natif structuré. Les actions acceptées peuvent encore charger ; consultez get_state/capture_status. job_result fournit les sorties conservées des tâches explicites.

## Références {#references}

[list_counters](doc:operation-list-counters-list-counters), [load_counters](doc:operation-load-counters-load-counters), [query_frame_stats](doc:operation-query-frame-stats-query-frame-stats)
