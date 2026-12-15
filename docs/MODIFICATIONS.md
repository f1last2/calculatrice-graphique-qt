# ProjetNoeud : calculatrice graphique (modifications)

## Ce que fait mon programme
Je saisis une fonction de x (ex : `x^2 - 2x - 3`). Je clique sur **Analyse** (ou j'appuie sur Entrée). Mon programme :
1. découpe la chaîne en tokens (`Parser::tokenize`) ;
2. construit un arbre syntaxique (`Parser::parseExpression` → `parseTerm` → `parseUnary` → `parsePower` → `parseFactor`) ;
3. calcule y = f(x) pour la valeur saisie dans le champ x ;
4. trace la courbe sur [-10, 10] dans le `GraphWidget`.

## Comment je traite la variable x
- **Détection** : dans `tokenize()`, quand je lis le caractère `x` ou `X`, je crée un token `Var` sans valeur.
- **Analyse** : dans `parseFactor()`, un token `Var` devient un `NodeVar` qui garde une **référence** vers l'attribut `x` du Parser.
- **Évaluation** : `Parser::evaluate(p_x)` écrit `p_x` dans `x`, puis calcule l'arbre. Chaque `NodeVar` lit la valeur courante par sa référence. Je construis donc l'arbre une seule fois, et je peux le calculer pour les 501 points de la courbe.

## Les limites que j'ai corrigées
| Avant | Maintenant |
|---|---|
| `-x^2` donnait `(-x)^2` | `-x^2` = `-(x^2)` (nouvelle règle `parseUnary` placée au-dessus de `^`) |
| `2^3^2` = 64 (associatif à gauche) | `2^3^2` = 512 (associatif à droite), et `2^-1` est accepté |
| `1/x` avec x vide ou x = 0 : aucune courbe | La courbe est toujours tracée ; seul y affiche « indéfini » |
| x vide ou texte invalide → remplacé par 0 sans prévenir | Message clair, conversion vérifiée avec `toDouble(&ok)` |
| Virgule française refusée | `2,5` et `0,5` sont acceptés (expression et champ x) |
| `.5` refusé | `.5` = 0.5 et `5.` = 5 |
| `2x` refusé | Multiplication implicite : `2x`, `3(x+1)`, `(x+1)(x-1)`, `x(x+1)` |
| y affichait « nan » ou « inf » | y affiche « indéfini » avec un message d'explication |
| Trait vertical parasite aux asymptotes (1/x) | Le trait est coupé, x = 0 est atteint exactement |
| Coordonnées énormes envoyées à QPainter | Les segments sont coupés à une bande autour de l'écran + `setClipRect` |
| Échelle y fixe [-10, 10] | Échelle automatique (min/max, ou percentiles près d'une asymptote) |
| Pas de graduations | Grille + valeurs sur les deux axes (pas de 1, 2 ou 5 × 10ⁿ) |
| Graphe dans un QWidget sans layout : coupé ou invisible | `GraphWidget` placé directement dans le layout, et il s'agrandit avec la fenêtre |
| `qDebug()` dans les destructeurs (console remplie) | Supprimés |
| `NodeParenthesis` jamais utilisé | Utilisé pour `( E )` |
| Messages d'erreur vagues | Messages précis (parenthèse manquante ou en trop, variable inconnue, expression incomplète…) |
| Copie possible des nœuds / du Parser (risque de double delete) | Copie interdite (`= delete`) |

## Grammaire finale
```
E := T { (+|-) T }
T := U { (*|/) U }
U := (+|-) U | P
P := F [ ^ U ]
F := nombre | x | ( E )
```

## Limites qui restent
- Il n'y a pas de fonctions (sin, cos, sqrt, ln…), seulement + - * / ^.
- L'intervalle en x est fixé à [-10, 10] dans `Widget::on_analyse_clicked`.
- Avec la multiplication implicite, `1/2x` est lu comme `(1/2)*x`, comme sur la plupart des calculatrices.
- Si j'ouvre `widget.ui` dans Qt Designer et que je l'enregistre, les commentaires XML disparaissent.

## Compilation
J'ouvre `ProjetNoeud.pro` dans Qt Creator (Qt 6), puis Compiler → Exécuter.
