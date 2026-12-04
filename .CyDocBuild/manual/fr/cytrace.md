---
id: cytrace
title: Captures CyInsightLib
description: Ouvrir temps, compteurs et logs .cytrace sans Unreal.
section: Guides
order: 4
parent: desktop
sourceRevision: 09d32e19df03
previous: opening-traces
next: timeline
kind: guide
---

## Ouvrir un enregistrement CyInsightLib {#open}

Utilisez File > Open capture ou Ctrl+O et sélectionnez un `.cytrace` finalisé.
Il s'ouvre directement sans enregistrer de moteur Unreal ni compiler ses
lecteurs natifs. L'application construit son index paginé en arrière-plan ;
progression et annulation restent disponibles. Le fichier original n'est pas modifié.

Portées CPU, zones GPU calibrées et marques d'image partagent la timeline. Les
compteurs et valeurs suivies gardent leurs types numériques. Utilisez les vues
de timing, images, compteurs et durées de fonctions pour les données du fichier.
Les identifiants d'image viennent de l'application qui enregistre ; aucune frame
Unreal n'est déduite automatiquement.

Les captures au format **1.1** de CyInsightLib **0.1.1** contiennent aussi les
catégories des sites dynamiques et les pistes logiques des coroutines/fibres.
Une coroutine garde la même piste lorsqu'elle reprend sur un autre thread.
Les noms de sa piste et de ses fonctions portent **[wall time]** : cette durée
inclut les suspensions et ne mesure pas un temps d'exécution CPU.
Les enregistrements au format 1.0 restent pris en charge.

## Consulter les messages et données personnalisées {#journal}

**Trace journal** s'ouvre pour ce format. Réactivez-le depuis le menu des vues
s'il est masqué. Les lignes montrent temps, thread, niveau/type, catégorie/nom
et message. Sélectionnez une ligne pour lire identité du type, version, encodage,
schéma et octets du contenu. Double-cliquez un événement d'horloge CPU pour le
situer sur la timeline. Un type inconnu conserve son contenu ; ni schéma ni
données du message ne sont exécutés.

Les zones GPU non calibrées restent marquées **GPU clock** dans le journal ;
elles ne sont pas placées sur une timeline CPU inventée. L'état de clôture et
de pertes reste visible ; un pied de capture absent n'est pas présenté comme
une absence mesurée de pertes.

Le journal liste aussi les portées de coroutines, les exécutions de pistes et
les erreurs de portée/piste. Sélectionnez une portée pour lire sa durée murale
et son temps suspendu. Pour une exécution de piste, la suspension décrit la pause
**avant** cette exécution. Une suspension indisponible reste indiquée comme telle.
Les lignes conservent le thread émetteur, la piste logique, la catégorie dynamique
et l'emplacement source lorsqu'ils sont fournis. La première erreur de portée/piste
est sélectionnée automatiquement ; son code, son message et le nombre signalé
restent visibles, même pour un diagnostic sans site source.

## Produire vos propres traces {#record}

Utilisez la bibliothèque MIT séparée [CyInsightLib](https://github.com/MrMybal/CyInsightLib)
dans vos applications et bibliothèques C++. Son [guide d'intégration GitHub](https://github.com/MrMybal/CyInsightLib/blob/main/docs/Integration.md)
explique le runtime partagé, la session pilotée par l'application et les modes
trace à la compilation. L'exemple produit portées CPU, compteurs, logs et données
GPU synthétiques. La bibliothèque reçoit les temps GPU de l'appelant ; elle
ne fournit pas de requêtes graphiques.

## En cas d'échec d'ouverture {#limits}

Vérifiez qu'il s'agit d'un `.cytrace` CyInsightLib, sans renommer un `.utrace`
ou un journal arbitraire. Finalisez l'enregistrement et réessayez. Une trace
tronquée ou un chunk corrompu peut produire un avertissement/une erreur d'import ;
conservez ce diagnostic et la source. Une source absente ou non prise en charge
reste absente. Ce journal n'ajoute pas le décodage général des providers de
logs/mémoire Unreal.
