#ifndef PARSER_H              // Je protège l'en-tête contre une double inclusion
#define PARSER_H              // Je définis le symbole de garde

#include <QString>            // J'utilise QString pour la chaîne saisie et les messages d'erreur
#include <QList>              // J'utilise QList pour stocker la liste des tokens
#include "node.h"             // J'ai besoin des classes de nœuds pour construire l'arbre

// J'énumère tous les types de tokens (morceaux élémentaires) que je reconnais dans la chaîne.
// Var correspond à la variable x, Exp à l'opérateur ^, End marque la fin de l'expression.
enum class TokenType { Number, Var, Plus, Minus, Mult, Div, Exp, LParen, RParen, End };

// ============================================================================
// Je représente un token : un type + une valeur (utile seulement pour Number).
// Exemple : "3*x" donne les tokens  Number(3)  Mult  Var  End
// ============================================================================
class Token {
private:
    TokenType m_type;         // Je stocke le type du token
    double m_value;           // Je stocke la valeur numérique (0 si ce n'est pas un nombre)

public:
    explicit Token(TokenType type, double value = 0.0)
        : m_type(type), m_value(value) {}          // Je construis le token avec son type et sa valeur

    TokenType getType() const { return m_type; }   // Je renvoie le type du token
    double getValue() const { return m_value; }    // Je renvoie la valeur du token
};

// ============================================================================
// Mon Parser transforme une chaîne (ex : "2x^2 - 3") en arbre de nœuds,
// puis il sait calculer cet arbre pour n'importe quelle valeur de x.
//
// Étape 1 : tokenize()  -> je découpe la chaîne en tokens.
// Étape 2 : parseXXX()  -> je construis l'arbre par descente récursive avec cette grammaire :
//
//   E := T { (+|-) T }        expression : somme / différence de termes
//   T := U { (*|/) U }        terme      : produit / quotient
//   U := (+|-) U  |  P        signe unaire (placé AU-DESSUS de ^ : -x^2 = -(x^2))
//   P := F [ ^ U ]            puissance  (associative à droite : 2^3^2 = 2^(3^2))
//   F := nombre | x | ( E )   facteur    (les éléments de base)
//
// Plus une règle est basse dans la liste, plus son opérateur est prioritaire.
// ============================================================================
class Parser {
public:
    Parser() = default;                          // Je n'ai rien de spécial à faire à la construction
    ~Parser();                                   // Je libère l'arbre dans le destructeur
    Parser(const Parser &) = delete;             // J'interdis la copie : les NodeVar pointent vers MON x, une copie serait dangereuse
    Parser &operator=(const Parser &) = delete;  // J'interdis aussi l'affectation pour la même raison

    /**
     * @brief evaluate : je calcule la valeur de l'expression pour une valeur de x
     * @param p_x : la valeur de x à utiliser
     * @return la valeur y = f(x) (peut lever std::runtime_error en cas de division par zéro)
     */
    double evaluate(double p_x);

    /**
     * @brief parse : je découpe la chaîne en tokens puis je construis l'arbre (AST)
     * @param input : la chaîne de caractères saisie par l'utilisateur
     * @return true si l'expression est correcte, false sinon
     */
    bool parse(const QString &input);

    bool errorDetected() const { return detectError; } // J'indique si la dernière analyse a échoué
    QString getErrorInfo() const { return errorInfo; } // Je renvoie le message qui explique l'erreur

private:
    /**
     * @brief tokenize : analyse lexicale, je crée la liste des tokens
     * @param input : la chaîne de caractères
     * @return true si tous les caractères sont reconnus
     */
    bool tokenize(const QString &input);

    // J'ajoute un token à la liste, en insérant un '*' implicite quand il le faut (ex : 2x -> 2*x)
    void ajouterToken(TokenType type, double value = 0.0);

    Token currentToken() const { return tokens.first(); } // Je regarde le token courant sans le retirer
    void consumeToken() { tokens.pop_front(); }           // Je retire le token courant (je passe au suivant)

    Node *parseExpression(); // Je gère la règle E (+ et -)
    Node *parseTerm();       // Je gère la règle T (* et /)
    Node *parseUnary();      // Je gère la règle U (signe + ou - devant)
    Node *parsePower();      // Je gère la règle P (^)
    Node *parseFactor();     // Je gère la règle F (nombre, x, parenthèses)

    Node *root = nullptr;    // Je garde la racine de l'arbre syntaxique (AST)
    QList<Token> tokens;     // Je garde la liste des tokens à lire
    bool detectError = false;// Je passe à true dès que je détecte une erreur
    QString errorInfo;       // Je garde l'explication de l'erreur pour l'afficher
    double x = 0.0;          // Je garde la valeur courante de x, lue par tous les NodeVar via une référence
};

#endif // PARSER_H            // Je ferme la garde d'inclusion
