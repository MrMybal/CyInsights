---
id: operation-histogram-histogram
title: histogram
description: Étudier les scopes portant un nom exact ou les coûts des threads par frame. Renvoyer les quantiles et les échantillons les plus lents ; les classes de l’histogramme sont optionnelles. Les durées absentes ou inachevées restent indisponibles.
section: Référence / API développeur
parent: api-timing
previous: operation-hotspots-hotspots
next: operation-detect-issues-detect-issues
order: 105
kind: api
symbol: histogram
sourceRevision: 108e36e44471
---

Étudier les scopes portant un nom exact ou les coûts des threads par frame. Renvoyer les quantiles et les échantillons les plus lents ; les classes de l’histogramme sont optionnelles. Les durées absentes ou inachevées restent indisponibles.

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
    "source": {
      "type": "string",
      "enum": [
        "scopes",
        "frames"
      ],
      "default": "scopes"
    },
    "function": {
      "type": "string",
      "default": "",
      "maxLength": 4096
    },
    "track": {
      "type": "integer",
      "default": -1,
      "minimum": -1,
      "maximum": 2147483647
    },
    "rootsOnly": {
      "type": "boolean",
      "default": false
    },
    "domain": {
      "type": "integer",
      "default": 0,
      "minimum": 0,
      "maximum": 2
    },
    "metric": {
      "type": "string",
      "enum": [
        "active",
        "wait",
        "total"
      ],
      "default": "active"
    },
    "logDurations": {
      "type": "boolean",
      "default": true
    },
    "includeBins": {
      "type": "boolean",
      "default": false
    },
    "limit": {
      "type": "integer",
      "default": 20,
      "minimum": 1,
      "maximum": 128,
      "description": "Lignes de réponse uniquement ; l’analyse porte toujours sur tous les échantillons."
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
  }
}
```

## Signature {#signature}

```cpp
CyInsightsCli invoke histogram --pid PID --params-file parameters.json
```

## Paramètres {#parameters}

| Nom | Type | Valeur par défaut | Description |
| --- | --- | --- | --- |
| `start?` | `number` |  | Secondes relatives à la trace, borne incluse. |
| `end?` | `number` |  | Secondes relatives à la trace, borne exclue ; doit être supérieure à start. |
| `source?` | `string` | "scopes" | Voir le schéma d’entrée pour les contraintes et valeurs autorisées. |
| `function?` | `string` | "" | Voir le schéma d’entrée pour les contraintes et valeurs autorisées. |
| `track?` | `integer` | -1 | Voir le schéma d’entrée pour les contraintes et valeurs autorisées. |
| `rootsOnly?` | `boolean` | false | Voir le schéma d’entrée pour les contraintes et valeurs autorisées. |
| `domain?` | `integer` | 0 | Voir le schéma d’entrée pour les contraintes et valeurs autorisées. |
| `metric?` | `string` | "active" | Voir le schéma d’entrée pour les contraintes et valeurs autorisées. |
| `logDurations?` | `boolean` | true | Voir le schéma d’entrée pour les contraintes et valeurs autorisées. |
| `includeBins?` | `boolean` | false | Voir le schéma d’entrée pour les contraintes et valeurs autorisées. |
| `limit?` | `integer` | 20 | Lignes de réponse uniquement ; l’analyse porte toujours sur tous les échantillons. |

## Retour {#returns}

`JSON` — Résultat natif structuré. Les actions acceptées peuvent encore charger ; consultez get_state/capture_status. job_result fournit les sorties conservées des tâches explicites.

## Références {#references}

[set_range](doc:operation-set-range-set-range), [filter_function](doc:operation-filter-function-filter-function), [list_threads](doc:operation-list-threads-list-threads)
