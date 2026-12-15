#include "parser.h"   // J'inclus la déclaration de ma classe Parser (et des nœuds via node.h)

Parser::~Parser() {
    delete root;      // Je libère tout l'arbre : chaque nœud détruit ses enfants en cascade
    root = nullptr;   // Je remets le pointeur à nullptr par sécurité
}

// ============================================================================
// ÉTAPE 1 : ANALYSE LEXICALE (tokenize)
// Je lis la chaîne caractère par caractère, de gauche à droite, avec l'indice m_pos.
// Pour chaque caractère, je décide de quel token il s'agit.
//
// Exemple complet avec "2x^2 - 3" :
//   '2'  -> c'est un chiffre : je lis tout le nombre -> Number(2)
//   'x'  -> c'est la variable : je crée Var. Comme le token d'avant est un
//           nombre, j'insère d'abord un '*' implicite -> Mult, Var
//   '^'  -> Exp
//   '2'  -> Number(2)
//   ' '  -> espace ignoré
//   '-'  -> Minus
//   '3'  -> Number(3)
//   fin  -> End
// Résultat : Number(2) Mult Var Exp Number(2) Minus Number(3) End
// ============================================================================
bool Parser::tokenize(const QString &input) {
    qsizetype m_pos = 0;                                  // Je commence la lecture au premier caractère
    while (m_pos < input.length()) {                      // Je continue tant que je n'ai pas lu toute la chaîne
        const QChar current = input[m_pos];               // Je récupère le caractère courant

        if (current.isSpace()) {                          // Si c'est un espace...
            m_pos++;                                      // ...je l'ignore et je passe au suivant

        } else if (current.isDigit() || current == '.' || current == ',') {
            // Je lis un nombre réel. J'accepte le point ET la virgule comme
            // séparateur décimal (2.5 ou 2,5), et un nombre peut commencer
            // par le séparateur (.5 = 0.5).
            qsizetype start = m_pos;                      // Je retiens où commence le nombre
            bool hasDot = false;                          // Je retiens si j'ai déjà vu un séparateur décimal
            bool hasDigit = false;                        // Je retiens si j'ai vu au moins un chiffre
            while (m_pos < input.length() &&
                   (input[m_pos].isDigit() || input[m_pos] == '.' || input[m_pos] == ',')) {
                if (input[m_pos] == '.' || input[m_pos] == ',') { // Si le caractère est un séparateur...
                    if (hasDot) {                                 // ...et que j'en ai déjà vu un, le nombre est faux (ex : 1.2.3)
                        detectError = true;
                        errorInfo = "Nombre mal formé (deux séparateurs décimaux) : "
                                    + input.mid(start, m_pos - start + 1);
                        return false;                             // J'arrête tout de suite l'analyse
                    }
                    hasDot = true;                                // Je note que j'ai vu le séparateur
                } else {
                    hasDigit = true;                              // Je note que j'ai vu un chiffre
                }
                m_pos++;                                          // Je passe au caractère suivant du nombre
            }
            QString texte = input.mid(start, m_pos - start);      // Je récupère le texte complet du nombre
            if (!hasDigit) {                                      // Un point tout seul n'est pas un nombre
                detectError = true;
                errorInfo = "Nombre mal formé : séparateur décimal sans chiffre";
                return false;
            }
            texte.replace(',', '.');                              // Je remplace la virgule par un point pour toDouble()
            if (texte.startsWith('.')) texte.prepend('0');        // Je transforme ".5" en "0.5"
            if (texte.endsWith('.')) texte.append('0');           // Je transforme "5." en "5.0"
            bool ok = false;                                      // Je prépare l'indicateur de réussite de la conversion
            double val = texte.toDouble(&ok);                     // Je convertis le texte en double
            if (!ok) {                                            // Si la conversion échoue (chiffre non latin par exemple)...
                detectError = true;
                errorInfo = "Nombre réel mal formé : " + texte;   // ...je mémorise l'erreur
                return false;
            }
            ajouterToken(TokenType::Number, val);                 // J'ajoute le token nombre avec sa valeur

        } else {
            m_pos++;                                              // Je consomme le caractère (un seul caractère par token ici)
            switch (current.toLatin1()) {                         // Je compare le caractère aux symboles connus
            // ---- DÉTECTION DE LA VARIABLE x ----
            // Quand je lis le caractère 'x' (ou 'X'), je ne mets PAS de valeur
            // dans le token : je crée seulement un token de type Var.
            // La valeur de x ne sera connue qu'au moment du calcul (evaluate).
            case 'x':
            case 'X': ajouterToken(TokenType::Var); break;
            case '+': ajouterToken(TokenType::Plus); break;       // Je reconnais l'addition (ou le signe +)
            case '-': ajouterToken(TokenType::Minus); break;      // Je reconnais la soustraction (ou le signe -)
            case '*': ajouterToken(TokenType::Mult); break;       // Je reconnais la multiplication
            case '/': ajouterToken(TokenType::Div); break;        // Je reconnais la division
            case '^': ajouterToken(TokenType::Exp); break;        // Je reconnais la puissance
            case '(': ajouterToken(TokenType::LParen); break;     // Je reconnais la parenthèse ouvrante
            case ')': ajouterToken(TokenType::RParen); break;     // Je reconnais la parenthèse fermante
            default: {                                            // Tout autre caractère est refusé
                detectError = true;
                if (current.isLetter()) {                         // Je donne un message plus clair pour une lettre
                    errorInfo = "Variable inconnue : " + QString(current)
                                + " (seule la variable x est autorisée)";
                } else {
                    errorInfo = "Caractère inconnu : " + QString(current)
                                + " (position " + QString::number(m_pos) + ")";
                }
                return false;                                     // J'arrête l'analyse
            }
            }
        }
    }
    tokens.emplace_back(TokenType::End);                          // J'ajoute le token de fin pour savoir où s'arrêter
    return true;                                                  // Tous les caractères ont été reconnus
}

// ============================================================================
// J'ajoute un token en gérant la multiplication implicite.
// Si le token précédent "termine une valeur" (nombre, x ou ')') et que le
// nouveau token "commence une valeur" (x, '(' ou un nombre après x / ')'),
// alors j'insère un '*' entre les deux.
// Exemples : 2x -> 2*x    3(x+1) -> 3*(x+1)    (x+1)(x-1) -> (x+1)*(x-1)    x2 -> x*2
// Je n'insère pas de '*' entre deux nombres : "2 3" reste une erreur.
// ============================================================================
void Parser::ajouterToken(TokenType type, double value) {
    if (!tokens.isEmpty()) {                                       // Je regarde le token précédent s'il existe
        TokenType precedent = tokens.last().getType();             // Je récupère le type du dernier token ajouté
        bool precedentFinitValeur = (precedent == TokenType::Number ||
                                     precedent == TokenType::Var ||
                                     precedent == TokenType::RParen);   // Je vérifie si le précédent termine une valeur
        bool courantCommenceValeur = (type == TokenType::Var ||
                                      type == TokenType::LParen ||
                                      (type == TokenType::Number && precedent != TokenType::Number)); // Je vérifie si le nouveau commence une valeur
        if (precedentFinitValeur && courantCommenceValeur) {
            tokens.emplace_back(TokenType::Mult);                  // J'insère le '*' implicite
        }
    }
    tokens.emplace_back(type, value);                              // J'ajoute enfin le token demandé
}

// ============================================================================
// ÉTAPE 2 : ANALYSE SYNTAXIQUE (construction de l'arbre)
// ============================================================================
bool Parser::parse(const QString &input) {
    delete root;                    // Je supprime l'ancien arbre pour ne pas garder une ancienne fonction
    root = nullptr;                 // Je remets la racine à vide

    tokens.clear();                 // Je vide l'ancienne liste de tokens
    detectError = false;            // Je repars sans erreur
    errorInfo.clear();              // J'efface l'ancien message d'erreur

    if (input.trimmed().isEmpty()) { // Je refuse une expression vide (ou seulement des espaces)
        detectError = true;
        errorInfo = "Expression vide : saisir une fonction de x";
        return false;
    }

    if (!tokenize(input)) return false;    // Je découpe la chaîne ; en cas d'erreur, le message est déjà rempli

    root = parseExpression();              // Je construis l'arbre à partir de la règle de plus haut niveau (E)
    if (detectError || root == nullptr) {  // Si une règle a détecté une erreur...
        delete root;                       // ...je libère ce qui aurait pu être construit
        root = nullptr;
        detectError = true;
        return false;
    }
    if (currentToken().getType() != TokenType::End) { // S'il reste des tokens après une expression complète...
        delete root;                                  // ...l'expression est mal écrite, je jette l'arbre
        root = nullptr;
        detectError = true;
        if (currentToken().getType() == TokenType::RParen)
            errorInfo = "Parenthèse ) en trop";                       // Cas : "x+1)"
        else
            errorInfo = "Erreur en fin d'expression : deux nombres se suivent sans opérateur"; // Cas : "2 3"
        return false;
    }
    tokens.clear();                // Je n'ai plus besoin des tokens, l'arbre contient tout
    return true;                   // L'expression est correcte, l'arbre est prêt à être évalué
}

Node *Parser::parseExpression() {
    // E := T { (+|-) T }
    Node *left = parseTerm();                       // Je lis le premier terme
    if (!left) return nullptr;                      // Si le terme est faux, je remonte l'erreur

    while (currentToken().getType() == TokenType::Plus ||
           currentToken().getType() == TokenType::Minus) {           // Tant que je vois un + ou un -...
        Operators op = (currentToken().getType() == TokenType::Plus) ? Operators::Plus
                                                                     : Operators::Minus; // Je retiens lequel
        consumeToken();                             // Je consomme l'opérateur
        Node *right = parseTerm();                  // Je lis le terme suivant
        if (!right) {                               // En cas d'erreur...
            delete left;                            // ...je libère ce que j'ai déjà construit
            return nullptr;
        }
        left = new NodeOp(op, left, right);         // Je combine : l'ancien résultat devient l'enfant gauche (associativité à gauche : 1-2-3 = (1-2)-3)
    }
    return left;                                    // Je renvoie le sous-arbre de l'expression
}

Node *Parser::parseTerm() {
    // T := U { (*|/) U }
    Node *left = parseUnary();                      // Je lis le premier élément (qui peut avoir un signe)
    if (!left) return nullptr;                      // Je remonte l'erreur si besoin

    while (currentToken().getType() == TokenType::Mult ||
           currentToken().getType() == TokenType::Div) {             // Tant que je vois un * ou un /...
        Operators op = (currentToken().getType() == TokenType::Mult) ? Operators::Mult
                                                                     : Operators::Div; // Je retiens lequel
        consumeToken();                             // Je consomme l'opérateur
        Node *right = parseUnary();                 // Je lis l'élément suivant (2*-3 est donc accepté)
        if (!right) {
            delete left;                            // Je libère la partie gauche en cas d'erreur
            return nullptr;
        }
        left = new NodeOp(op, left, right);         // Je combine de gauche à droite : 8/4/2 = (8/4)/2
    }
    return left;
}

Node *Parser::parseUnary() {
    // U := (+|-) U | P
    // Je place le signe AU-DESSUS de la puissance pour respecter la convention
    // mathématique : -x^2 = -(x^2) et pas (-x)^2.
    if (currentToken().getType() == TokenType::Plus ||
        currentToken().getType() == TokenType::Minus) {              // Si je vois un signe devant...
        Operators op = (currentToken().getType() == TokenType::Plus) ? Operators::Plus
                                                                     : Operators::Minus; // Je retiens le signe
        consumeToken();                             // Je consomme le signe
        Node *child = parseUnary();                 // Je lis ce qui suit (récursif : --x est accepté)
        if (!child) return nullptr;                 // Je remonte l'erreur
        return new NodeSign(op, child);             // J'applique le signe à tout ce qui suit, puissance comprise
    }
    return parsePower();                            // Sans signe, je passe directement à la puissance
}

Node *Parser::parsePower() {
    // P := F [ ^ U ]
    Node *base = parseFactor();                     // Je lis la base de la puissance
    if (!base) return nullptr;                      // Je remonte l'erreur

    if (currentToken().getType() == TokenType::Exp) { // Si la base est suivie de ^...
        consumeToken();                             // ...je consomme le ^
        // Je lis l'exposant avec parseUnary() (et pas parseFactor()) :
        //  - l'appel récursif rend ^ associatif à droite : 2^3^2 = 2^(3^2) = 512
        //  - l'exposant peut être négatif : 2^-1 = 0.5
        Node *exposant = parseUnary();
        if (!exposant) {
            delete base;                            // Je libère la base en cas d'erreur dans l'exposant
            return nullptr;
        }
        return new NodeOp(Operators::Exp, base, exposant); // Je crée le nœud puissance
    }
    return base;                                    // Pas de ^ : je renvoie seulement la base
}

Node *Parser::parseFactor() {
    TokenType type = currentToken().getType();      // Je regarde le token courant une seule fois

    // F := nombre
    if (type == TokenType::Number) {
        double v = currentToken().getValue();       // Je récupère la valeur du nombre
        consumeToken();                             // Je consomme le token
        return new NodeNum(v);                      // Je crée une feuille constante
    }

    // F := x
    // ---- ANALYSE DE LA VARIABLE x ----
    // Quand je rencontre le token Var, je crée un NodeVar en lui passant
    // l'attribut x du Parser PAR RÉFÉRENCE. Le nœud ne contient donc pas un
    // nombre fixe : il "regarde" la variable x du Parser. Ainsi, quand
    // evaluate(p_x) modifie x, tous les NodeVar de l'arbre voient la nouvelle valeur.
    if (type == TokenType::Var) {
        consumeToken();                             // Je consomme le token x
        return new NodeVar(x);                      // Je crée une feuille liée au x du Parser
    }

    // F := ( E )
    if (type == TokenType::LParen) {
        consumeToken();                             // Je consomme '('
        Node *child = parseExpression();            // Je lis l'expression complète entre les parenthèses
        if (!child) return nullptr;                 // Je remonte l'erreur
        if (currentToken().getType() != TokenType::RParen) { // Je vérifie qu'il y a bien la ')' fermante
            detectError = true;
            errorInfo = "Parenthèse ) manquante";
            delete child;                           // Je libère l'expression intérieure
            return nullptr;
        }
        consumeToken();                             // Je consomme ')'
        return new NodeParenthesis(child);          // J'enveloppe l'expression dans un nœud parenthèse
    }

    // Si j'arrive ici, aucun facteur valide n'a été trouvé : je donne un message précis
    detectError = true;
    if (type == TokenType::End)
        errorInfo = "Expression incomplète : il manque un nombre, x ou une parenthèse à la fin";
    else if (type == TokenType::RParen)
        errorInfo = "Parenthèse ) inattendue : il manque quelque chose avant elle";
    else
        errorInfo = "Opérateur mal placé : il manque un nombre ou x avant *, / ou ^";
    return nullptr;
}

// ============================================================================
// ÉVALUATION : comment je calcule f(x)
//  1. J'écris la valeur demandée dans mon attribut x.
//  2. J'appelle evaluate() sur la racine : chaque nœud appelle evaluate()
//     sur ses enfants (parcours récursif de l'arbre, du bas vers le haut).
//  3. Les NodeVar lisent x par leur référence, donc ils renvoient p_x.
// Exemple avec 2x^2 - 3 et x = 4 :
//   NodeVar -> 4 ; 4^2 = 16 ; 2*16 = 32 ; 32 - 3 = 29
// ============================================================================
double Parser::evaluate(double p_x) {
    x = p_x;                                        // Je mets à jour x : tous les NodeVar verront cette valeur
    return (root ? root->evaluate() : 0.0);         // Je calcule l'arbre (ou je renvoie 0 s'il n'y a pas d'arbre valide)
}
