#ifndef GRAPHWIDGET_H         // Je protège l'en-tête contre une double inclusion
#define GRAPHWIDGET_H         // Je définis le symbole de garde

#include <QWidget>            // Mon widget de dessin hérite de QWidget
#include <QVector>            // J'utilise QVector pour stocker les points de la courbe
#include <QPointF>            // J'utilise QPointF pour un couple (x, y) en nombres réels
#include "parser.h"           // J'ai besoin du Parser pour calculer f(x)

// Je crée une classe GraphWidget pour dessiner la courbe y = f(x) dans un widget Qt
class GraphWidget : public QWidget
{
    Q_OBJECT                  // J'active le système de signaux/slots de Qt (traité par moc)
public:
    explicit GraphWidget(QWidget *parent = nullptr);           // Je construis le widget
    void setParser(Parser *p_parser);                          // Je relie le widget au parser afin d'évaluer f(x)
    void tracerCourbe(double p_xMin = -10.0, double p_xMax = 10.0); // Je calcule les points entre p_xMin et p_xMax et je demande le redessin
    void effacerCourbe();                                      // J'efface la courbe affichée (expression fausse)

protected:
    void paintEvent(QPaintEvent *event) override;              // Je redéfinis paintEvent pour tout dessiner avec QPainter

private:
    void calculerEchelleY();                  // J'adapte yMin et yMax aux valeurs de la courbe (échelle automatique)
    static double pasGraduation(double etendue); // Je choisis un pas "rond" (1, 2, 5 x 10^n) pour les graduations

    Parser *parser = nullptr;  // Je garde un pointeur vers le parser de l'application (il ne m'appartient pas)
    QVector<QPointF> points;   // Je garde la liste des couples (x, y) calculés (y = NaN si f n'est pas définie)
    bool courbeValide = false; // J'indique si je dois dessiner la courbe
    double xMin = -10.0;       // Je garde la borne minimale en x
    double xMax = 10.0;        // Je garde la borne maximale en x
    double yMin = -10.0;       // Je garde la borne minimale en y (recalculée à chaque tracé)
    double yMax = 10.0;        // Je garde la borne maximale en y (recalculée à chaque tracé)
};

#endif // GRAPHWIDGET_H       // Je ferme la garde d'inclusion
