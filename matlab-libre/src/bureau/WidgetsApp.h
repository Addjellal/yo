// WidgetsApp.h — les widgets d'une fenêtre d'application que Qt n'a pas
// tels que MATLAB les dessine : curseur gradué, bouton rotatif, interrupteur,
// cadran, voyant, panneau, groupe d'onglets, champ à flèches, arbre, boîte de
// message.
//
// Ils montrent un Controle (Graphique.h) et disent ce que fait
// l'utilisateur ; CoucheApp.cpp les crée, les règle et les écoute.
#pragma once

#include <QAbstractSpinBox>
#include <QFrame>
#include <QTreeWidget>
#include <QWidget>

#include "matlibre/Graphique.h"

class QHBoxLayout;
class QLabel;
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

// uislider : la piste, le pouce (deux pour 'range'), les graduations et leurs
// textes. Le widget
// déborde de la Position de MATLAB, qui est celle de la piste seule : MARGE
// de chaque côté, GRADUATIONS sous elle (à droite, s'il est vertical).
class CurseurApp : public WidgetPeint {
    Q_OBJECT
public:
    static constexpr int MARGE = 12, GRADUATIONS = 34;
    explicit CurseurApp(QWidget* parent) : WidgetPeint(parent) {
        setFocusPolicy(Qt::StrongFocus);
    }
    bool tenu() const { return tenu_ >= 0; }
    double valeur() const { return pouces_[0]; }
    const std::vector<double>& pouces() const { return pouces_; }
    // Le point de la piste où se tient la valeur V (pour les tests aussi).
    QPointF point(double v) const;

signals:
    void change(const std::vector<double>& valeur, bool enCours);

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
    // Le pouce K va en V, sans passer l'autre. Vrai s'il a bougé.
    bool mener(int k, double v);
    // Le pouce tenu suit la souris jusqu'en V.
    bool tirer(double v);
    std::vector<double> pouces_{0};
    int tenu_ = -1;      // le pouce sous la souris
    bool hesite_ = false;   // deux pouces l'un sur l'autre : lequel ira ?
    int dernier_ = 0;    // celui que les flèches mènent
};

// uiknob : un bouton rotatif, gradué ou à positions. Le corps rond est la
// Position de MATLAB ; les textes sont autour.
class MoletteApp : public WidgetPeint {
    Q_OBJECT
public:
    explicit MoletteApp(QWidget* parent) : WidgetPeint(parent) {
        setFocusPolicy(Qt::StrongFocus);
    }
    static QMargins debord(const matlibre::Controle& c);
    bool tenu() const { return tenu_; }
    double valeur() const { return valeur_; }
    // Le point du bord où se lit la valeur, ou le rang, V.
    QPointF point(double v) const;

signals:
    // Une valeur, ou le rang d'un élément d'Items.
    void change(double valeur, bool enCours);

protected:
    void surChangement() override;
    void paintEvent(QPaintEvent*) override;
    void mousePressEvent(QMouseEvent* e) override;
    void mouseMoveEvent(QMouseEvent* e) override;
    void mouseReleaseEvent(QMouseEvent* e) override;
    void keyPressEvent(QKeyEvent* e) override;

private:
    bool positions() const { return c_.genre == matlibre::GenreControle::AppSelecteur; }
    std::size_t nombre() const;
    QRectF corps() const;
    // L'angle de V, en degrés depuis la droite et vers le haut.
    double angle(double v) const;
    // L'angle de la souris, de -90 (en bas) à 270 : le bas les sépare.
    double angleSous(const QPointF& p) const;
    double valeurSous(const QPointF& p) const;
    void tourner(double v, bool enCours);
    double valeur_ = 0;
    double tenuA_ = 0;   // l'angle de la main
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

// uitree : les nœuds sont des Controle eux aussi, mais c'est l'arbre qui les
// montre tous.
class ArbreApp : public QTreeWidget {
    Q_OBJECT
public:
    explicit ArbreApp(QWidget* parent);
    // Met l'arbre d'accord avec le modèle. NOEUDS sont ceux de toute la
    // figure ; ceux des autres arbres sont laissés.
    void montrer(const matlibre::Controle& arbre,
                 const std::vector<matlibre::Controle>& noeuds);
    // La ligne d'un nœud, nulle s'il n'est pas de cet arbre.
    QTreeWidgetItem* ligne(int noeud) const;
    // Le nœud d'une ligne ; 0 sans ligne.
    static int noeudDe(const QTreeWidgetItem* l);
    // La case de cette ligne (les tests la cliquent).
    QRect caseDe(const QTreeWidgetItem* ligne) const;
    // Un texte est en cours de frappe.
    bool enEdition() const { return state() == QAbstractItemView::EditingState; }

signals:
    void choisis(const std::vector<double>& noeuds);
    // ACTION est celle d'EvenementControle : expand, collapse, check, uncheck.
    void geste(const char* action, int noeud);
    void texteTape(int noeud, const QString& texte);
    // NOEUD est nul à côté de toute ligne.
    void clique(int noeud, bool deux, const QPoint& ou);
    void editionFinie();

protected:
    void mousePressEvent(QMouseEvent* e) override;
    void mouseReleaseEvent(QMouseEvent* e) override;
    void mouseDoubleClickEvent(QMouseEvent* e) override;
    void keyPressEvent(QKeyEvent* e) override;
    void closeEditor(QWidget* editeur, QAbstractItemDelegate::EndEditHint suite) override;
    QItemSelectionModel::SelectionFlags selectionCommand(const QModelIndex& ou,
                                                         const QEvent* e) const override;

private:
    void basculer(QTreeWidgetItem* l);
    bool cases_ = false;
    bool surCase_ = false, double_ = false;
    class PinceauStyle* pinceau_;
    std::vector<std::pair<int, int>> structure_;   // chaque nœud et son parent
};

// uialert et uiconfirm : une boîte par-dessus la fenêtre, un voile derrière
// quand elle est modale.
class BoiteApp : public QWidget {
    Q_OBJECT
public:
    BoiteApp(const matlibre::Controle& c, QWidget* parent);
    void placer();
    // Son titre, son icône et son message, tels que le programme les a changés.
    virtual void montrer(const matlibre::Controle& c);

signals:
    void repondu(int rang);

protected:
    void showEvent(QShowEvent* e) override;
    // Tab tourne parmi les boutons de la boîte, sans passer derrière.
    bool focusNextPrevChild(bool suivant) override;
    void paintEvent(QPaintEvent*) override;
    void keyPressEvent(QKeyEvent* e) override;
    void mousePressEvent(QMouseEvent* e) override;

    matlibre::Controle c_;
    QFrame* cadre_;
    // La rangée du titre et celle des boutons.
    QHBoxLayout *entete_, *boutons_;

private:
    QLabel *titre_, *icone_, *message_;
};
