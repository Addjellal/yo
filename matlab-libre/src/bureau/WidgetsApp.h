// WidgetsApp.h — les widgets d'une fenêtre d'application que Qt n'a pas
// tels que MATLAB les dessine : curseur gradué, interrupteur, cadran,
// voyant, panneau, groupe d'onglets, champ à flèches, boîte de message.
//
// Ils montrent un Controle (Graphique.h) et disent ce que fait
// l'utilisateur ; CoucheApp.cpp les crée, les règle et les écoute.
#pragma once

#include <QAbstractSpinBox>
#include <QFrame>
#include <QWidget>

#include "matlibre/Graphique.h"

class QTabBar;

// Une police d'application : sa taille compte en pixels.
QFont policeApp(const matlibre::Controle& c);
// Une couleur de MATLAB, DEFAUT si elle est vide ou « none ».
QColor couleurApp(const std::string& hex, const QColor& defaut);

// Ce qui se peint soi-même à partir de son Controle.
class WidgetPeint : public QWidget {
    Q_OBJECT
public:
    using QWidget::QWidget;
    void montrer(const matlibre::Controle& c) {
        c_ = c;
        surChangement();
        update();
    }

protected:
    virtual void surChangement() {}
    matlibre::Controle c_;
};

// uislider : la piste, le pouce, les graduations et leurs textes. Le widget
// déborde de la Position de MATLAB, qui est celle de la piste seule : MARGE
// de chaque côté, GRADUATIONS sous elle (à droite, s'il est vertical).
class CurseurApp : public WidgetPeint {
    Q_OBJECT
public:
    static constexpr int MARGE = 12, GRADUATIONS = 34;
    explicit CurseurApp(QWidget* parent) : WidgetPeint(parent) {
        setFocusPolicy(Qt::StrongFocus);
    }
    bool tenu() const { return tenu_; }
    double valeur() const { return valeur_; }
    // Le point de la piste où se tient la valeur V (pour les tests aussi).
    QPointF point(double v) const;

signals:
    void change(double valeur, bool enCours);

protected:
    void surChangement() override;
    void paintEvent(QPaintEvent*) override;
    void mousePressEvent(QMouseEvent* e) override;
    void mouseMoveEvent(QMouseEvent* e) override;
    void mouseReleaseEvent(QMouseEvent* e) override;
    void keyPressEvent(QKeyEvent* e) override;

private:
    bool vertical() const { return c_.app.orientation == "vertical"; }
    double valeurSous(const QPointF& p) const;
    double valeur_ = 0;
    bool tenu_ = false;
};

// uiswitch : le corps et ses deux textes, de part et d'autre.
class InterrupteurApp : public WidgetPeint {
    Q_OBJECT
public:
    explicit InterrupteurApp(QWidget* parent) : WidgetPeint(parent) {
        setFocusPolicy(Qt::StrongFocus);
    }
    // La place des textes autour du corps, qui est la Position de MATLAB.
    static QMargins debord(const matlibre::Controle& c);

signals:
    void bascule(int rang);

protected:
    void paintEvent(QPaintEvent*) override;
    void mouseReleaseEvent(QMouseEvent* e) override;
    void keyPressEvent(QKeyEvent* e) override;

private:
    void basculer();
};

// uigauge, sous ses quatre formes.
class CadranApp : public WidgetPeint {
    Q_OBJECT
public:
    using WidgetPeint::WidgetPeint;

protected:
    void paintEvent(QPaintEvent*) override;

private:
    void peindreDroit(QPainter& p);
    void peindreRond(QPainter& p);
};

// uilamp.
class VoyantApp : public WidgetPeint {
    Q_OBJECT
public:
    using WidgetPeint::WidgetPeint;

protected:
    void paintEvent(QPaintEvent*) override;
};

// uipanel et uibuttongroup d'une application : un trait, un titre.
class PanneauApp : public WidgetPeint {
    Q_OBJECT
public:
    using WidgetPeint::WidgetPeint;

protected:
    void paintEvent(QPaintEvent*) override;
};

// uitabgroup : la barre et le cadre ; les pages sont ses enfants.
class OngletsApp : public WidgetPeint {
    Q_OBJECT
public:
    explicit OngletsApp(QWidget* parent);
    // Les onglets, dans l'ordre : l'identifiant et le titre de chacun.
    void poserOnglets(const std::vector<std::pair<int, std::string>>& onglets, int choisi);
    QTabBar* barre() const { return barre_; }

signals:
    void choisi(int identifiant);

protected:
    void surChangement() override;
    void paintEvent(QPaintEvent*) override;
    void resizeEvent(QResizeEvent*) override;

private:
    void placerBarre();
    QTabBar* barre_;
    std::vector<int> identifiants_;
};

// uispinner : un champ de nombre et ses deux flèches.
class ToupieApp : public QAbstractSpinBox {
    Q_OBJECT
public:
    explicit ToupieApp(QWidget* parent);
    QLineEdit* champ() const { return lineEdit(); }
    void regler(const matlibre::Controle& c) { c_ = c; }
    void stepBy(int pas) override;

signals:
    void pas(double valeur);

protected:
    StepEnabled stepEnabled() const override;

private:
    double courante() const;
    matlibre::Controle c_;
};

// uialert et uiconfirm : une boîte par-dessus la fenêtre, un voile derrière
// quand elle est modale.
class BoiteApp : public QWidget {
    Q_OBJECT
public:
    BoiteApp(const matlibre::Controle& c, QWidget* parent);
    void placer();

signals:
    void repondu(int rang);

protected:
    void showEvent(QShowEvent* e) override;
    // Tab tourne parmi les boutons de la boîte, sans passer derrière.
    bool focusNextPrevChild(bool suivant) override;
    void paintEvent(QPaintEvent*) override;
    void keyPressEvent(QKeyEvent* e) override;
    void mousePressEvent(QMouseEvent* e) override;

private:
    matlibre::Controle c_;
    QFrame* cadre_;
};
