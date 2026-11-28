---
id: operation-cancel-loading-cancel-loading
title: cancel_loading
description: Annuler le chargement d’un fournisseur sans modifier la capture d’origine. Cette action n’arrête pas un enregistrement et n’annule pas les commandes d’interface ; suivre get_state.
section: Référence / API développeur
parent: api-session
previous: operation-focus-view-focus-view
next: operation-get-analysis-guide-get-analysis-guide
order: 105
kind: api
symbol: cancel_loading
sourceRevision: 108e36e44471
---

Annuler le chargement d’un fournisseur sans modifier la capture d’origine. Cette action n’arrête pas un enregistrement et n’annule pas les commandes d’interface ; suivre get_state.

## Contrat d’appel {#call-contract}

Appelez CyInsightsCli invoke OPERATION --pid PID --json JSON, le registre de l’assistant ou MCP natif. Le résultat contient les données de l’application. Utilisez job_start/job_result pour les résultats durables ; une action acceptée peut encore être en cours.

Permissions : `appControl`

## Entrée de l’opération {#operation-input}

```json
{
  "type": "object",
  "properties": {
    "provider": {
      "type": "string",
      "enum": [
        "counters",
        "activities",
        "tasks",
        "comparison"
      ]
    }
  },
  "required": [
    "provider"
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
    },
    "accepted": {
      "type": "boolean",
      "description": "Action acceptée ; cela ne signifie pas qu’elle est terminée."
    },
    "completion": {
      "type": "string",
      "description": "Consulter les champs indiqués de get_state ou capture_status."
    }
  }
}
```

## Signature {#signature}

```cpp
CyInsightsCli invoke cancel_loading --pid PID --params-file parameters.json
```

## Paramètres {#parameters}

| Nom | Type | Valeur par défaut | Description |
| --- | --- | --- | --- |
| `provider` | `string` |  | Voir le schéma d’entrée pour les contraintes et valeurs autorisées. |

## Retour {#returns}

`JSON` — Résultat natif structuré. Les actions acceptées peuvent encore charger ; consultez get_state/capture_status. job_result fournit les sorties conservées des tâches explicites.

## Références {#references}

[get_state](doc:operation-get-state-get-state), [open_trace](doc:operation-open-trace-open-trace), [get_capabilities](doc:operation-get-capabilities-get-capabilities)
