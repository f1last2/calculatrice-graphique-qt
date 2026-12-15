#include "widget.h"           // J'inclus ma fenêtre principale

#include <QApplication>       // J'inclus QApplication, obligatoire pour une application avec interface graphique

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);   // Je crée l'objet application (gestion des événements, options de la ligne de commande)
    Widget w;                     // Je crée ma fenêtre principale
    w.show();                     // J'affiche la fenêtre à l'écran
    return QApplication::exec();  // Je lance la boucle d'événements ; elle tourne jusqu'à la fermeture de la fenêtre
}
