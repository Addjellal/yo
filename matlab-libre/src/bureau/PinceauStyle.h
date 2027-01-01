// PinceauStyle.h — les styles d'« uistyle » à l'écran : les fondre, dessiner
// un texte mis en forme et son icône, et le pinceau des listes et des arbres.
#pragma once

#include <map>

#include <QStyledItemDelegate>

#include "matlibre/Graphique.h"

// Ce que DESSUS dit remplace ce que DESSOUS disait.
void poserDessus(matlibre::StyleApp& dessous, const matlibre::StyleApp& dessus);
// Les styles d'une liste, par le rang (dès 0) de ses éléments.
std::map<int, matlibre::StyleApp> stylesElements(const matlibre::Controle& c);

// Un message mis en forme par INTERPRETE ('tex', 'latex', 'html'), en HTML de
// Qt. Ses lignes se coupent aux espaces.
QString enHtml(const QStringList& lignes, const std::string& interprete);
QFont policeStyle(QFont police, const matlibre::StyleApp& s);
// L'icône d'un nom de MATLAB ('warning'...) ou d'un fichier ; nulle sinon.
QPixmap imageStyle(const std::string& nom, const QWidget* w);

// Une case ou un élément à dessiner dans ZONE.
struct TexteStyle {
    QString texte;
    QFont police;
    QColor couleur;
    Qt::Alignment cote = Qt::AlignLeft;
    matlibre::StyleApp style;
    const QWidget* widget = nullptr;
};
void dessinerTexte(QPainter* p, const QRect& zone, const TexteStyle& t);
QSize tailleTexte(const TexteStyle& t);
// L'adresse du lien sous OU, un point de ZONE ; vide ailleurs.
QString lienSous(const QRect& zone, const TexteStyle& t, const QPoint& ou);

// Le pinceau d'une liste, ou d'un arbre dont chaque ligne porte le numéro de
// son nœud (Qt::UserRole).
class PinceauStyle : public QStyledItemDelegate {
public:
    PinceauStyle(QWidget* widget, bool arbre)
        : QStyledItemDelegate(widget), widget_(widget), arbre_(arbre) {}
    // Rend vrai si quelque chose a pu changer à l'écran.
    bool poser(std::map<int, matlibre::StyleApp> styles);
    void paint(QPainter* p, const QStyleOptionViewItem& option,
               const QModelIndex& ou) const override;
    QSize sizeHint(const QStyleOptionViewItem& option, const QModelIndex& ou) const override;

private:
    const matlibre::StyleApp* style(const QModelIndex& ou) const;
    TexteStyle texte(const QStyleOptionViewItem& option, const matlibre::StyleApp& s) const;
    QWidget* widget_;
    bool arbre_;
    std::map<int, matlibre::StyleApp> styles_;
};
