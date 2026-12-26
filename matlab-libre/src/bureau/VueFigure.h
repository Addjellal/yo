// VueFigure.h — une figure peinte à même le widget.
//
// Le dessin est celui du SVG (dessinerFigure, voir Toile.h), peint avec
// QPainter : net à toutes les tailles, redimensionné avec la fenêtre, sans
// autre dépendance que Qt.
//
// La souris y agit comme dans une figure de MATLAB : sans outil choisi, la
// molette zoome autour du pointeur, glisser déplace un axe plan et tourne
// un axe en perspective, un double-clic rend la vue de départ ; la barre
// d'outils de la fenêtre choisit la loupe (clic ou rectangle), la loupe
// arrière, la main ou la rotation. Chaque geste est peint aussitôt, puis
// envoyé au fil de calcul (« vueReglee ») qui le pose dans la figure :
// « xlim » ou « ax.View » rendent ensuite ce qu'on voit.
#pragma once

#include <QMap>
#include <QWidget>
#include <vector>

#include "Moteur.h"
#include "matlibre/Toile.h"

class VueFigure : public QWidget {
    Q_OBJECT
public:
    // L'outil de la barre : aucun (les gestes par défaut de MATLAB), la
    // loupe, la loupe arrière, la main, la rotation, le curseur de données.
    enum class Outil { Aucun, ZoomAvant, ZoomArriere, Deplacer, Tourner, Curseur };

    explicit VueFigure(QWidget* parent = nullptr);

    void definirFigure(const FigureCopiee& figure);
    int numero() const { return figure_.numero; }
    void choisirOutil(Outil outil);
    Outil outil() const { return outil_; }
    // « Restaurer la vue » : chaque axe touché revient à ce qu'il était
    // avant le premier geste.
    void restaurerVue();
    // Les axes tels que le dernier dessin les a posés (pour les tests).
    const std::vector<matlibre::CadreAxe>& cadres() const { return cadres_; }

    // L'axe sous le point, et la courbe à quelques pixels de lui ; nuls s'il
    // n'y en a pas.
    void objetSous(const QPointF& point, int& axe, int& serie) const;
    // La figure attend des points (« ginput »).
    bool saisie() const { return aFigure_ && figure_.figure.saisiePoints; }

signals:
    void vueReglee(const ReglageVue& reglage);
    // Un mot pour la barre d'état : l'azimut et l'élévation pendant une
    // rotation, comme MATLAB les montre.
    void message(const QString& texte);
    // Un clic ou une touche pendant « ginput ».
    void pointSaisi(const PointSaisi& point);
    // Un clic sur une courbe : une bulle de données à poser.
    void bulleDemandee(const DemandeBulle& demande);

protected:
    void paintEvent(QPaintEvent* evenement) override;
    void mousePressEvent(QMouseEvent* evenement) override;
    void mouseMoveEvent(QMouseEvent* evenement) override;
    void mouseReleaseEvent(QMouseEvent* evenement) override;
    void mouseDoubleClickEvent(QMouseEvent* evenement) override;
    void wheelEvent(QWheelEvent* evenement) override;
    void keyPressEvent(QKeyEvent* evenement) override;

private:
    enum class Geste { Aucun, Deplacer, Tourner, Rectangle, Clic, Bulle };

    // L'axe sous le point, dans le dernier dessin ; -1 s'il n'y en a pas.
    int axeSous(const QPointF& point) const;
    // Retient l'état d'un axe avant son premier geste.
    void retenirOrigine(int identifiant);
    // Pose le réglage dans la copie peinte, puis l'envoie au moteur.
    void appliquer(const ReglageVue& reglage, bool envoyer);
    ReglageVue zoomAutour(const matlibre::CadreAxe& cadre, const QPointF& point,
                          double facteur) const;
    ReglageVue deplacement(const matlibre::CadreAxe& cadre, const QPointF& ecart) const;
    ReglageVue rectangle(const matlibre::CadreAxe& cadre, const QPointF& a,
                         const QPointF& b) const;
    void mettreCurseur();
    // Le point de « ginput » sous ce pixel, avec ce bouton.
    void saisir(const QPointF& point, int bouton);
    // Une bulle sur le point de courbe le plus proche du clic, s'il y en a.
    void tenterBulle(const QPointF& point, bool ajouter);

    FigureCopiee figure_;
    bool aFigure_ = false;
    std::vector<matlibre::CadreAxe> cadres_;
    Outil outil_ = Outil::Aucun;

    Geste geste_ = Geste::Aucun;
    matlibre::CadreAxe depart_;
    QPointF pointDepart_, pointCourant_;
    ReglageVue enCours_;
    bool aBouge_ = false;

    // L'état de chaque axe avant le premier geste, par identifiant.
    QMap<int, ReglageVue> origines_;
};
