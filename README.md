# Calculatrice graphique

Application Qt qui lit une fonction de `x`, calcule sa valeur en un point et trace sa courbe. L'analyse de l'expression est écrite à la main, **sans bibliothèque de calcul**.

Projet réalisé en L3 Informatique PSM à l'Université Marie et Louis Pasteur (Montbéliard), en 2026.

## Sommaire

- [Fonctionnalités](#fonctionnalités)
- [Utilisation](#utilisation)
- [Fonctionnement](#fonctionnement)
- [Organisation du code](#organisation-du-code)
- [Compiler et lancer](#compiler-et-lancer)
- [Limites connues](#limites-connues)
- [Auteur](#auteur)

## Fonctionnalités

- Opérations `+`, `-`, `*`, `/`, `^` et parenthèses
- Multiplication implicite : `2x`, `3(x+1)`, `(x+1)(x-1)`
- Point ou virgule pour les nombres décimaux
- Messages d'erreur précis (parenthèse manquante, variable inconnue…)
- Courbe tracée sur [-10, 10], avec grille, graduations et échelle verticale automatique
- Asymptotes sans faux trait vertical, par exemple pour `1/x`

## Utilisation

1. Saisir une expression, par exemple `x^2 - 2x - 3`.
2. Saisir une valeur de `x`.
3. Cliquer sur **Analyse** ou appuyer sur Entrée.

| Expression | Comment elle est lue |
|---|---|
| `-x^2` | `-(x^2)` |
| `2^3^2` | `2^(3^2)` = 512 |
| `2^-1` | 0,5 |
| `1/2x` | `(1/2) * x` |

## Fonctionnement

```mermaid
flowchart LR
    A["Texte saisi"] --> B["Tokens"]
    B --> C["Arbre syntaxique"]
    C --> D["Valeur de y"]
    C --> E["Courbe (501 points)"]
```

### 1. Découper

`tokenize()` transforme `2x + 1` en tokens : nombre, `*` implicite, variable, `+`, nombre.

### 2. Construire l'arbre

Le parser utilise la **descente récursive** : une fonction par règle de la grammaire.

```text
E := T { (+|-) T }
T := U { (*|/) U }
U := (+|-) U | P
P := F [ ^ U ]
F := nombre | x | ( E )
```

Pour `2x + 1`, on obtient :

```text
      (+)
     /   \
   (*)    1
   / \
  2   x
```

### 3. Calculer

Chaque nœud sait se calculer avec `evaluate()`. Le nœud `x` garde une référence vers la valeur courante : l'arbre est construit une seule fois, puis calculé pour les 501 points de la courbe.

## Organisation du code

| Fichier | Rôle |
|---|---|
| `parser.h/.cpp` | Découpage en tokens et construction de l'arbre |
| `node.h/.cpp` | Les types de nœuds : nombre, variable, opération, signe, parenthèses |
| `graphwidget.h/.cpp` | Calcul des points, échelle et dessin de la courbe |
| `widget.h/.cpp/.ui` | La fenêtre principale |
| [`docs/MODIFICATIONS.md`](docs/MODIFICATIONS.md) | L'historique des améliorations |

## Compiler et lancer

Prérequis : Qt 6 (module Widgets) et un compilateur C++17.

1. Ouvrir `ProjetNoeud.pro` dans Qt Creator.
2. Choisir un kit Qt 6.
3. Lancer avec `Ctrl+R`.

## Limites connues

- Pas de fonctions comme `sin`, `cos`, `sqrt` ou `ln`.
- L'intervalle de tracé [-10, 10] n'est pas modifiable dans l'interface.

## Auteur

Siruise AKODJINLOSSI, étudiant en L3 Informatique PSM.
