---
id: operation-set-range-set-range
title: set_range
description: Sélectionner un intervalle partagé par les vues d’analyse natives et, si demandé, afficher Timing.
section: Référence / API développeur
parent: api-timing
previous: api-timing
next: operation-filter-function-filter-function
order: 100
kind: api
symbol: set_range
sourceRevision: 108e36e44471
---

Sélectionner un intervalle partagé par les vues d’analyse natives et, si demandé, afficher Timing.

## Contrat d’appel {#call-contract}

Appelez CyInsightsCli invoke OPERATION --pid PID --json JSON, le registre de l’assistant ou MCP natif. Le résultat contient les données de l’application. Utilisez job_start/job_result pour les résultats durables ; une action acceptée peut encore être en cours.

Permissions : `appControl`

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
    "focus": {
      "type": "boolean",
      "default": true
    }
  },
  "required": [
    "start",
    "end"
  ],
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
CyInsightsCli invoke set_range --pid PID --params-file parameters.json
```

## Paramètres {#parameters}

| Nom | Type | Valeur par défaut | Description |
| --- | --- | --- | --- |
| `start` | `number` |  | Secondes relatives à la trace, borne incluse. |
| `end` | `number` |  | Secondes relatives à la trace, borne exclue ; doit être supérieure à start. |
| `focus?` | `boolean` | true | Voir le schéma d’entrée pour les contraintes et valeurs autorisées. |

## Retour {#returns}

`JSON` — Résultat natif structuré. Les actions acceptées peuvent encore charger ; consultez get_state/capture_status. job_result fournit les sorties conservées des tâches explicites.

## Références {#references}

[filter_function](doc:operation-filter-function-filter-function), [list_threads](doc:operation-list-threads-list-threads), [list_functions](doc:operation-list-functions-list-functions)
