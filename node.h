#ifndef NODE_H                 // Je protège l'en-tête contre une double inclusion
#define NODE_H                 // Je définis le symbole de garde pour la suite de la compilation

#include <stdexcept>           // J'inclus stdexcept pour lever std::runtime_error (division par zéro)
#include <cmath>               // J'inclus cmath pour utiliser std::pow (opérateur puissance ^)

// J'énumère les opérateurs que mon arbre sait calculer.
// Plus et Minus servent à la fois pour les opérations binaires (a+b, a-b)
// et pour les signes unaires (+a, -a) dans NodeSign.
enum Operators { Plus, Minus, Mult, Div, Exp };

// ============================================================================
// Je définis la classe de base abstraite de mon arbre syntaxique (AST).
// Chaque nœud de l'arbre sait se calculer lui-même grâce à evaluate().
// Exemple : "2*x+1" devient l'arbre :
//     (+)
//      |-- (*)
//      |    |-- 2
//      |    |-- x
//      |-- 1
// ============================================================================
class Node {
public:
    Node() {}                                   // Je n'ai rien à initialiser dans la classe de base
    virtual ~Node() {}                          // Je rends le destructeur virtuel pour que "delete" appelle le bon destructeur de la classe fille
    Node(const Node &) = delete;                // J'interdis la copie : un nœud possède ses enfants, une copie provoquerait un double delete
    Node &operator=(const Node &) = delete;     // J'interdis aussi l'affectation pour la même raison
    virtual double evaluate() = 0;              // Je déclare la méthode virtuelle pure : chaque classe fille calcule sa propre valeur
};

// ============================================================================
// Je représente une constante numérique (ex : 3, 2.5, .5).
// C'est une feuille de l'arbre : elle n'a pas d'enfant.
// ============================================================================
class NodeNum : public Node {
public:
    NodeNum(double p_value) : value(p_value) {} // Je mémorise la valeur lue par le tokenizer
    double evaluate() override { return value; } // Je renvoie simplement la valeur, elle ne dépend pas de x
private:
    double value;                               // Je stocke la valeur de la constante
};

// ============================================================================
// Je représente la variable x. C'est aussi une feuille de l'arbre.
//
// Comment j'évalue x :
//  - Le Parser possède un attribut "double x".
//  - Quand je crée un NodeVar, je lui donne une RÉFÉRENCE vers ce x
//    (et pas une copie de sa valeur).
//  - Avant chaque calcul, Parser::evaluate(valeur) écrit la valeur dans x.
//  - Quand l'arbre est parcouru, NodeVar::evaluate() lit x_ref, donc il lit
//    automatiquement la valeur courante de x.
// Grâce à ça, je construis l'arbre une seule fois et je peux le calculer
// pour 501 valeurs de x différentes (tracé de la courbe) sans le reconstruire.
// ============================================================================
class NodeVar : public Node {
public:
    NodeVar(const double &p_x) : x_ref(p_x) {}   // Je lie la référence au x du Parser (lien fait une fois pour toutes)
    double evaluate() override { return x_ref; } // Je lis la valeur actuelle de x au moment du calcul
private:
    const double &x_ref;                         // Je garde une référence constante : je lis x mais je ne le modifie jamais
};

// ============================================================================
// Je représente une opération binaire : gauche (op) droite.
// Ce nœud a deux enfants, qui sont eux-mêmes des sous-arbres.
// ============================================================================
class NodeOp : public Node {
public:
    NodeOp(Operators p_op, Node *p_left, Node *p_right)
        : op(p_op), left(p_left), right(p_right) {} // Je mémorise l'opérateur et mes deux sous-arbres
    ~NodeOp() override { delete left; delete right; } // Je libère mes deux enfants, ce qui détruit tout l'arbre en cascade

    double evaluate() override {
        switch (op) {                                               // Je choisis le calcul selon l'opérateur
        case Plus:  return left->evaluate() + right->evaluate();    // J'additionne les deux sous-arbres
        case Minus: return left->evaluate() - right->evaluate();    // Je soustrais le sous-arbre droit du gauche
        case Mult:  return left->evaluate() * right->evaluate();    // Je multiplie les deux sous-arbres
        case Div: {
            double diviseur = right->evaluate();                    // Je calcule d'abord le diviseur
            if (diviseur == 0.0)                                    // Je refuse la division par zéro
                throw std::runtime_error("Division par zero");      // Je lève une exception, rattrapée par Widget et GraphWidget
            return left->evaluate() / diviseur;                     // Sinon je fais la division normalement
        }
        case Exp:   return std::pow(left->evaluate(), right->evaluate()); // Je calcule gauche^droite (peut donner NaN, ex : (-8)^0.5)
        }
        return 0.0;                                                 // Je ne devrais jamais arriver ici (tous les cas sont traités)
    }

private:
    Operators op;                 // Je stocke l'opérateur de ce nœud
    Node *left;                   // Je stocke le sous-arbre gauche
    Node *right;                  // Je stocke le sous-arbre droit
};

// ============================================================================
// Je représente une expression entre parenthèses : ( enfant ).
// Mathématiquement, les parenthèses ne changent pas la valeur, elles changent
// seulement la forme de l'arbre (c'est le parser qui gère la priorité).
// Je garde ce nœud pour que l'arbre corresponde exactement à ce qui a été écrit.
// ============================================================================
class NodeParenthesis : public Node {
public:
    NodeParenthesis(Node *p_child) : child(p_child) {}       // Je mémorise l'expression contenue entre les parenthèses
    ~NodeParenthesis() override { delete child; }            // Je libère mon unique enfant
    double evaluate() override { return child->evaluate(); } // Je renvoie la valeur de l'expression intérieure
private:
    Node *child;                                             // Je stocke le sous-arbre entre parenthèses
};

// ============================================================================
// Je représente un signe unaire : +enfant ou -enfant (ex : -x, -(x+1), 2^-1).
// ============================================================================
class NodeSign : public Node {
public:
    NodeSign(Operators p_op, Node *p_child) : op(p_op), child(p_child) {} // Je mémorise le signe et le sous-arbre
    ~NodeSign() override { delete child; }                                // Je libère mon unique enfant
    double evaluate() override {
        double value = child->evaluate();                     // Je calcule d'abord la valeur de l'enfant
        return (op == Operators::Minus) ? -value : value;     // Je change le signe si c'est un moins, sinon je la laisse
    }
private:
    Operators op;                 // Je stocke le signe (Plus ou Minus)
    Node *child;                  // Je stocke le sous-arbre auquel s'applique le signe
};

#endif // NODE_H               // Je ferme la garde d'inclusion
