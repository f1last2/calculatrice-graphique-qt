#ifndef WIDGET_H              // Je protège l'en-tête contre une double inclusion
#define WIDGET_H              // Je définis le symbole de garde

#include <QWidget>            // Ma fenêtre principale hérite de QWidget
#include "parser.h"           // J'ai besoin du Parser comme attribut

QT_BEGIN_NAMESPACE            // J'ouvre l'espace de noms de Qt (macro fournie par Qt)
namespace Ui {
class Widget;                 // Je déclare la classe générée par uic à partir de widget.ui
}
QT_END_NAMESPACE              // Je ferme l'espace de noms de Qt

// Je définis la fenêtre principale : saisie de l'expression, de x, affichage de y et du graphe
class Widget : public QWidget
{
    Q_OBJECT                  // J'active le système de signaux/slots de Qt (traité par moc)

public:
    explicit Widget(QWidget *parent = nullptr); // Je construis la fenêtre (explicit évite les conversions implicites)
    ~Widget() override;                         // Je libère l'interface dans le destructeur

private slots:
    // Je garde ce slot : Qt le connecte automatiquement au clic sur le bouton "analyse"
    // grâce à son nom (on_<nomDuWidget>_<signal>), via connectSlotsByName dans setupUi
    void on_analyse_clicked();

private:
    Ui::Widget *ui;           // Je garde le pointeur vers les éléments graphiques créés depuis widget.ui
    Parser parser;            // Je garde une instance unique du parser, partagée entre le calcul de y et le graphique
};
#endif // WIDGET_H            // Je ferme la garde d'inclusion
