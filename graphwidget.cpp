#include "graphwidget.h"      // J'inclus la déclaration de mon widget de dessin
#include <QPainter>           // J'utilise QPainter pour dessiner
#include <QPainterPath>       // J'utilise QPainterPath pour construire la courbe trait par trait
#include <QPen>               // J'utilise QPen pour choisir la couleur et l'épaisseur des traits
#include <QColor>             // J'utilise QColor pour des couleurs personnalisées (grille gris clair)
#include <QFont>              // J'utilise QFont pour réduire la taille du texte des graduations
#include <QRectF>             // J'utilise QRectF pour la zone de tracé et les zones de texte
#include <algorithm>          // J'utilise std::sort et std::swap
#include <cmath>              // J'utilise std::isfinite, std::isnan, std::pow, std::log10...
#include <limits>             // J'utilise std::numeric_limits pour créer un NaN

GraphWidget::GraphWidget(QWidget *parent)
    : QWidget(parent)         // J'appelle le constructeur de QWidget avec le parent
{
    setMinimumSize(360, 260);                                       // Je définis une taille minimale pour que la zone de dessin reste lisible
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding); // Je demande au layout de m'agrandir quand la fenêtre grandit
}

void GraphWidget::setParser(Parser *p_parser) {
    parser = p_parser;        // Je mémorise le pointeur vers le parser (il appartient à Widget, je ne le supprime pas)
}

void GraphWidget::effacerCourbe() {
    points.clear();           // Je vide la liste des points
    courbeValide = false;     // Je n'ai plus de courbe à dessiner
    yMin = -10.0;             // Je remets l'échelle y par défaut pour que les axes restent cohérents
    yMax = 10.0;
    update();                 // Je demande un rafraîchissement de l'affichage (Qt appellera paintEvent)
}

void GraphWidget::tracerCourbe(double p_xMin, double p_xMax) {
    if (p_xMax < p_xMin) std::swap(p_xMin, p_xMax);    // Je remets les bornes dans le bon ordre si besoin
    if (p_xMax - p_xMin <= 0.0) { p_xMin = -10.0; p_xMax = 10.0; } // J'évite un intervalle vide (division par zéro plus bas)
    xMin = p_xMin;                                     // Je mémorise la borne gauche
    xMax = p_xMax;                                     // Je mémorise la borne droite
    points.clear();                                    // J'efface les anciens points

    // Si je n'ai pas de parser ou qu'une erreur a été détectée, j'arrête le tracé
    if (!parser || parser->errorDetected()) {
        courbeValide = false;
        yMin = -10.0;
        yMax = 10.0;
        update();
        return;
    }

    const double nan = std::numeric_limits<double>::quiet_NaN(); // Je prépare un NaN qui servira à couper le trait
    const int nbPas = 500;                             // Je découpe l'intervalle en 500 morceaux (501 points) pour une courbe lisse
    const double pas = (xMax - xMin) / nbPas;          // Je calcule l'écart entre deux valeurs de x

    // J'évalue f(x) pour chaque valeur de x comprise entre xMin et xMax.
    // À chaque tour, Parser::evaluate() écrit la nouvelle valeur dans son x,
    // puis parcourt l'arbre : les NodeVar lisent cette valeur par référence.
    for (int i = 0; i <= nbPas; ++i) {
        double valX = xMin + i * pas;                  // Je calcule la valeur de x du point numéro i
        if (std::abs(valX) < pas * 1e-6) valX = 0.0;   // Je corrige l'erreur d'arrondi : je veux tomber pile sur x = 0 (ex : 1/x)
        try {
            double valY = parser->evaluate(valX);      // Je calcule y = f(x)
            if (std::isfinite(valY)) {
                points.append(QPointF(valX, valY));    // Le résultat est un vrai nombre : je garde le point
            } else {
                points.append(QPointF(valX, nan));     // Infini ou NaN (ex : (-1)^0.5) : je place un NaN pour couper le trait
            }
        } catch (...) {
            points.append(QPointF(valX, nan));         // Exception (division par zéro) : je coupe aussi le trait
        }
    }

    calculerEchelleY();       // J'adapte l'échelle verticale aux valeurs calculées
    courbeValide = true;      // J'ai une courbe à dessiner
    update();                 // Je déclenche paintEvent()
}

void GraphWidget::calculerEchelleY() {
    QVector<double> valeurs;                           // Je rassemble toutes les valeurs de y valides
    for (const QPointF &pt : points) {
        if (std::isfinite(pt.y())) valeurs.append(pt.y()); // J'ignore les NaN (points non définis)
    }
    if (valeurs.isEmpty()) {                           // Si la fonction n'est définie nulle part...
        yMin = -10.0;                                  // ...je garde l'échelle par défaut
        yMax = 10.0;
        return;
    }
    std::sort(valeurs.begin(), valeurs.end());         // Je trie les valeurs pour trouver min, max et percentiles

    const int n = static_cast<int>(valeurs.size());    // Je compte les valeurs
    double bas = valeurs.first();                      // Je prends la plus petite valeur
    double haut = valeurs.last();                      // Je prends la plus grande valeur
    const int iBas = static_cast<int>(0.02 * (n - 1)); // Je calcule l'indice du 2e percentile
    double basP = valeurs[iBas];                       // J'ignore les 2 % de valeurs les plus basses
    double hautP = valeurs[n - 1 - iBas];              // J'ignore autant de valeurs en haut (98e percentile, symétrique)

    // Près d'une asymptote (ex : 1/x près de 0), quelques valeurs sont énormes
    // et écraseraient toute la courbe. Si le min/max est beaucoup plus large
    // que l'intervalle des percentiles, j'utilise les percentiles.
    // (J'écris !(a <= b) pour que le cas "infini" choisisse aussi les percentiles.)
    if (!(haut - bas <= 3.0 * (hautP - basP))) {
        bas = basP;
        haut = hautP;
    }

    double etendue = haut - bas;                       // Je calcule la hauteur de l'intervalle choisi
    if (!std::isfinite(etendue)) {                     // Si les valeurs sont trop grandes pour un double...
        yMin = -10.0;                                  // ...je reviens à l'échelle par défaut
        yMax = 10.0;
        return;
    }
    if (etendue < 1e-9) {                              // Si la fonction est constante (ex : f(x) = 3)...
        double ecart = std::max(1.0, std::abs(haut) * 0.1); // ...j'ouvre un intervalle autour de la valeur
        bas -= ecart;
        haut += ecart;
        etendue = haut - bas;
    }
    yMin = bas - 0.1 * etendue;                        // J'ajoute une marge de 10 % en bas
    yMax = haut + 0.1 * etendue;                       // J'ajoute une marge de 10 % en haut
}

double GraphWidget::pasGraduation(double etendue) {
    if (!(etendue > 0.0) || !std::isfinite(etendue)) return 1.0; // Je me protège contre une étendue nulle ou infinie
    double brut = etendue / 6.0;                                 // Je vise environ 6 graduations
    double puissance = std::pow(10.0, std::floor(std::log10(brut))); // Je trouve la puissance de 10 juste en dessous
    double f = brut / puissance;                                 // J'obtiens un nombre entre 1 et 10
    double rond = (f < 1.5) ? 1.0 : (f < 3.5) ? 2.0 : (f < 7.5) ? 5.0 : 10.0; // Je l'arrondis à 1, 2, 5 ou 10
    return rond * puissance;                                     // Je renvoie un pas "propre" (ex : 0.5, 2, 50...)
}

void GraphWidget::paintEvent(QPaintEvent *) {
    QPainter painter(this);                            // Je crée le peintre qui dessine sur ce widget
    painter.setRenderHint(QPainter::Antialiasing);     // J'active l'anticrénelage pour des traits lisses
    painter.fillRect(rect(), Qt::white);               // Je remplis l'arrière-plan en blanc

    // Je réserve des marges pour écrire les graduations autour de la zone de tracé
    const double margeGauche = 50.0, margeDroite = 10.0, margeHaut = 10.0, margeBas = 22.0;
    const QRectF zone(margeGauche, margeHaut,
                      width() - margeGauche - margeDroite,
                      height() - margeHaut - margeBas); // Je définis le rectangle où je dessine la courbe
    if (zone.width() <= 0.0 || zone.height() <= 0.0) return; // Je ne dessine rien si le widget est trop petit

    // Je convertis les coordonnées mathématiques (valX, valY) en coordonnées pixels (px, py)
    auto toPixel = [&](double valX, double valY) -> QPointF {
        double px = zone.left() + (valX - xMin) / (xMax - xMin) * zone.width();
        // L'axe Y de l'écran étant inversé (0 en haut), je pars du bas de la zone et je remonte
        double py = zone.bottom() - (valY - yMin) / (yMax - yMin) * zone.height();
        return QPointF(px, py);
    };

    // Je prépare l'affichage du texte d'une graduation (j'évite d'afficher "-0" ou 1e-17)
    auto texteGraduation = [](double v, double pas) -> QString {
        if (std::abs(v) < pas * 1e-6) v = 0.0;
        return QString::number(v, 'g', 6);
    };

    QFont police = painter.font();                     // Je récupère la police actuelle
    police.setPointSize(8);                            // Je la réduis pour les graduations
    painter.setFont(police);

    // ---- Graduations verticales (valeurs de x) ----
    const double pasX = pasGraduation(xMax - xMin);    // Je choisis le pas des graduations en x
    int compteur = 0;                                  // Je limite le nombre de graduations par sécurité
    for (double k = std::ceil(xMin / pasX); k * pasX <= xMax + 1e-9 * pasX && compteur < 100; k += 1.0, ++compteur) {
        double gx = k * pasX;                          // Je calcule la valeur de la graduation
        double px = toPixel(gx, 0.0).x();              // Je calcule sa position horizontale en pixels
        painter.setPen(QPen(QColor(230, 230, 230), 1)); // Je dessine la grille en gris très clair
        painter.drawLine(QPointF(px, zone.top()), QPointF(px, zone.bottom()));
        painter.setPen(Qt::darkGray);                   // J'écris la valeur sous la zone de tracé
        painter.drawText(QRectF(px - 25.0, zone.bottom() + 2.0, 50.0, margeBas - 2.0),
                         Qt::AlignHCenter | Qt::AlignTop, texteGraduation(gx, pasX));
    }

    // ---- Graduations horizontales (valeurs de y) ----
    const double pasY = pasGraduation(yMax - yMin);    // Je choisis le pas des graduations en y
    compteur = 0;
    for (double k = std::ceil(yMin / pasY); k * pasY <= yMax + 1e-9 * pasY && compteur < 100; k += 1.0, ++compteur) {
        double gy = k * pasY;                          // Je calcule la valeur de la graduation
        double py = toPixel(0.0, gy).y();              // Je calcule sa position verticale en pixels
        painter.setPen(QPen(QColor(230, 230, 230), 1)); // Je dessine la ligne de grille
        painter.drawLine(QPointF(zone.left(), py), QPointF(zone.right(), py));
        painter.setPen(Qt::darkGray);                   // J'écris la valeur à gauche de la zone de tracé
        painter.drawText(QRectF(0.0, py - 8.0, margeGauche - 5.0, 16.0),
                         Qt::AlignRight | Qt::AlignVCenter, texteGraduation(gy, pasY));
    }

    // ---- Axes des abscisses (X) et des ordonnées (Y) ----
    painter.setPen(QPen(Qt::gray, 1.5));               // Je dessine les axes un peu plus foncés que la grille
    if (yMin <= 0.0 && 0.0 <= yMax) {                  // Je dessine l'axe X seulement si y = 0 est visible
        double py = toPixel(0.0, 0.0).y();
        painter.drawLine(QPointF(zone.left(), py), QPointF(zone.right(), py));
    }
    if (xMin <= 0.0 && 0.0 <= xMax) {                  // Je dessine l'axe Y seulement si x = 0 est visible
        double px = toPixel(0.0, 0.0).x();
        painter.drawLine(QPointF(px, zone.top()), QPointF(px, zone.bottom()));
    }
    painter.setPen(QPen(Qt::gray, 1));                 // Je dessine le cadre de la zone de tracé
    painter.drawRect(zone);

    if (!courbeValide || points.size() < 2) return;    // Je m'arrête s'il n'y a pas de courbe à dessiner

    // ---- Courbe y = f(x) ----
    painter.setClipRect(zone);                         // J'interdis de dessiner en dehors de la zone de tracé
    painter.setPen(QPen(Qt::blue, 2));                 // Je dessine la courbe en bleu, épaisseur 2

    // Je définis une bande un peu plus large que l'écran. Je coupe les segments
    // qui en sortent : ça évite d'envoyer des coordonnées énormes à QPainter.
    const double etendueY = yMax - yMin;
    const double bandeBas = yMin - etendueY;
    const double bandeHaut = yMax + etendueY;

    // Je calcule le point d'un segment [a, b] où y vaut yLimite (interpolation linéaire)
    auto couper = [](const QPointF &a, const QPointF &b, double yLimite) -> QPointF {
        double t = (yLimite - a.y()) / (b.y() - a.y());
        return QPointF(a.x() + t * (b.x() - a.x()), yLimite);
    };

    QPainterPath chemin;                               // Je construis la courbe dans un chemin
    bool traitEnCours = false;                         // J'indique si le dernier point dessiné est relié au suivant

    for (int i = 1; i < points.size(); ++i) {          // Je parcours les segments [point i-1, point i]
        const QPointF &p1 = points[i - 1];
        const QPointF &p2 = points[i];

        if (std::isnan(p1.y()) || std::isnan(p2.y())) { // Un des deux points n'est pas défini...
            traitEnCours = false;                       // ...je coupe le trait
            continue;
        }
        const double y1 = p1.y();
        const double y2 = p2.y();

        // Asymptote : le segment passe d'en dessous de la bande à au-dessus (ou l'inverse)
        // en un seul pas. Je ne le dessine pas, sinon j'aurais un faux trait vertical (ex : 1/x).
        bool asymptote = (y1 < bandeBas && y2 > bandeHaut) || (y1 > bandeHaut && y2 < bandeBas);
        // Segment entièrement au-dessus ou entièrement en dessous : il est invisible
        bool horsEcran = (y1 < bandeBas && y2 < bandeBas) || (y1 > bandeHaut && y2 > bandeHaut);
        if (asymptote || horsEcran) {
            traitEnCours = false;
            continue;
        }

        QPointF debut = p1;                            // Je pars du segment complet...
        QPointF fin = p2;
        if (y1 < bandeBas) debut = couper(p1, p2, bandeBas);        // ...et je coupe le début s'il sort de la bande
        else if (y1 > bandeHaut) debut = couper(p1, p2, bandeHaut);
        bool finCoupee = false;
        if (y2 < bandeBas) { fin = couper(p1, p2, bandeBas); finCoupee = true; }   // Je coupe la fin si elle sort
        else if (y2 > bandeHaut) { fin = couper(p1, p2, bandeHaut); finCoupee = true; }

        if (!traitEnCours) {
            chemin.moveTo(toPixel(debut.x(), debut.y())); // Je commence un nouveau morceau de courbe
        }
        chemin.lineTo(toPixel(fin.x(), fin.y()));      // Je relie jusqu'à la fin du segment
        traitEnCours = !finCoupee;                     // Si la fin a été coupée, le segment suivant repart d'ailleurs
    }

    painter.drawPath(chemin);                          // Je dessine toute la courbe d'un coup
}
