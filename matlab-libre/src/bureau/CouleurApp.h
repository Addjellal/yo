// CouleurApp.h — « uicolorpicker » : un petit bouton qui montre la couleur, et
// le nuancier qu'il déplie. CoucheApp.cpp le crée et l'écoute.
#pragma once

#include <QFrame>
#include <QPixmap>

#include "WidgetsApp.h"

// Le nuancier : des couleurs toutes faites, un dégradé de la teinte choisie, et
// la bande des teintes.
class NuancierApp : public QFrame {
    Q_OBJECT
public:
    explicit NuancierApp(QWidget* parent);
    void poser(const QColor& couleur);
    // Il va se montrer : le clavier part de la couleur toute faite d'à présent.
    void deplie();
    QColor couleur() const;

    // Où cliquer (pour les tests aussi).
    static int nombre();
    static QColor couleurDe(int rang);
    static QRect caseDe(int rang);
    static QRect degrade();
    static QRect teintes();

signals:
    // FINI : le choix est fait, le nuancier se replie.
    void choisie(const QColor& couleur, bool fini);

protected:
    void paintEvent(QPaintEvent*) override;
    void mousePressEvent(QMouseEvent* e) override;
    void mouseMoveEvent(QMouseEvent* e) override;
    void mouseReleaseEvent(QMouseEvent* e) override;
    void keyPressEvent(QKeyEvent* e) override;
    // Tab va des couleurs au dégradé, puis aux teintes.
    bool focusNextPrevChild(bool suivant) override;
    // Replié pendant un glissé, il ne tient plus rien.
    void hideEvent(QHideEvent*) override { tenue_ = Aucune; }

private:
    enum Zone { Cases, Degrade, Teintes, Aucune };
    void suivre(const QPoint& ou);
    // Teinte, saturation et clarté, de 0 à 1 : la teinte d'un gris se garde.
    double t_ = 0, s_ = 1, v_ = 1;
    Zone tenue_ = Aucune;   // sous la souris
    Zone zone_ = Cases;     // sous le clavier
    int rang_ = 0;
};

class CouleurApp : public WidgetPeint {
    Q_OBJECT
public:
    explicit CouleurApp(QWidget* parent);
    NuancierApp* nuancier() const { return nuancier_; }
    QColor couleur() const;

signals:
    void choisie(const std::vector<double>& triplet);

protected:
    void surChangement() override;
    void paintEvent(QPaintEvent*) override;
    void mousePressEvent(QMouseEvent* e) override;
    void keyPressEvent(QKeyEvent* e) override;
    void hideEvent(QHideEvent*) override { nuancier_->hide(); }

private:
    void deplier();
    NuancierApp* nuancier_;
    // La dernière Value reçue : une autre propriété qui change ne défait pas la
    // couleur qu'on compose.
    std::vector<double> recue_;
    QPixmap icone_;   // une image donnée par le programme
};
