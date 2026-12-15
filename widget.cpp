#include "widget.h"           // J'inclus la déclaration de ma fenêtre
#include "ui_widget.h"        // J'inclus le fichier généré par uic à partir de widget.ui
#include <cmath>              // J'inclus cmath pour std::isfinite

Widget::Widget(QWidget *parent)
    : QWidget(parent)         // J'appelle le constructeur de QWidget avec le parent
    , ui(new Ui::Widget)      // Je crée l'objet qui contient tous les éléments de l'interface
{
    ui->setupUi(this);                          // Je construis l'interface dans cette fenêtre
    ui->graphWidget->setParser(&parser);        // Je relie mon widget graphique au parser pour qu'il puisse évaluer f(x)

    // Je permets aussi de lancer l'analyse avec la touche Entrée dans les deux champs de saisie
    connect(ui->expression, &QLineEdit::returnPressed, this, &Widget::on_analyse_clicked);
    connect(ui->lineX, &QLineEdit::returnPressed, this, &Widget::on_analyse_clicked);
}

Widget::~Widget()
{
    delete ui;                                  // Je libère l'interface (les widgets enfants sont détruits par Qt)
}

void Widget::on_analyse_clicked() {
    // ---- 1. Je construis l'arbre à partir de l'expression saisie ----
    if (!parser.parse(ui->expression->text())) {          // Si l'expression est incorrecte...
        ui->erreur->setText(parser.getErrorInfo());       // ...j'affiche le message d'erreur du parser
        ui->y->clear();                                   // ...je vide le résultat
        ui->graphWidget->effacerCourbe();                 // ...j'efface la courbe
        return;                                           // ...et j'arrête là
    }

    // ---- 2. Je trace la courbe dans tous les cas ----
    // Je trace AVANT le calcul ponctuel : ainsi, une erreur à un seul point
    // (ex : 1/x avec x = 0) n'empêche plus l'affichage de la courbe.
    ui->graphWidget->tracerCourbe(-10.0, 10.0);

    // ---- 3. Je calcule y = f(x) pour la valeur de x saisie ----
    QString texteX = ui->lineX->text().trimmed();         // Je récupère le texte de x sans les espaces autour
    texteX.replace(',', '.');                             // J'accepte la virgule française (0,5 -> 0.5)
    if (texteX.isEmpty()) {                               // Si aucun x n'est saisi, je ne calcule pas y
        ui->y->clear();
        ui->erreur->setText("pas d'erreur (saisir une valeur de x pour calculer y)");
        return;
    }
    bool ok = false;                                      // Je prépare l'indicateur de conversion
    double valX = texteX.toDouble(&ok);                   // Je convertis le texte en nombre
    if (!ok) {                                            // Si le texte n'est pas un nombre...
        ui->y->clear();                                   // ...je ne remplace plus silencieusement x par 0
        ui->erreur->setText("La valeur de x n'est pas un nombre valide : " + ui->lineX->text());
        return;
    }

    try {
        double valY = parser.evaluate(valX);              // J'évalue l'arbre avec x = valX
        if (std::isfinite(valY)) {                        // Si le résultat est un vrai nombre...
            ui->y->setText(QString::number(valY));        // ...je l'affiche
            ui->erreur->setText("pas d'erreur");
        } else {                                          // Sinon (NaN ou infini, ex : (-1)^0.5 ou 0^-1)...
            ui->y->setText("indéfini");
            ui->erreur->setText("f(x) n'est pas définie pour x = " + QString::number(valX));
        }
    } catch (const std::exception &e) {                   // Je rattrape la division par zéro levée par NodeOp
        ui->y->setText("indéfini");
        ui->erreur->setText(QString::fromUtf8(e.what()) + " pour x = " + QString::number(valX));
    }
}
