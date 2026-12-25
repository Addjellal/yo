// ToileSimulink.cpp — la toile de l'éditeur Simulink.
#include "ToileSimulink.h"

#include <QContextMenuEvent>
#include <QDragEnterEvent>
#include <QInputDialog>
#include <QLineEdit>
#include <QDropEvent>
#include <QKeyEvent>
#include <QKeySequence>
#include <QMimeData>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QResizeEvent>
#include <QWheelEvent>
#include <algorithm>
#include <cmath>

#include "matlibre/Toile.h"

namespace {

const QColor kTrait(0x26, 0x26, 0x26);
const QColor kChoix(0x00, 0x72, 0xbd);
const QColor kGrille(0xe8, 0xe8, 0xe8);

// La largeur en unités du schéma qu'occupe la zone sensible d'un port de
// sortie : au-delà du bord droit du bloc, on tire un fil plutôt que de
// déplacer le bloc.
const double kZonePort = 0.22;
// Le bleu des réseaux électriques de Simscape : fils et ports physiques.
const QColor kPhysique(0x2a, 0x4b, 0x8d);
// Une zone : un fond uni et clair, un bord et un titre plus soutenus.
const QColor kFondZone(0xe9, 0xf1, 0xfa);
const QColor kBordZone(0x9d, 0xb3, 0xcc);
const QColor kTitreZone(0x3a, 0x55, 0x75);

// La police des annotations suit le zoom, comme le reste du schéma.
QFont policeAnnotation(const QFont& base, double echelle) {
    QFont police = base;
    police.setPixelSize(qMax(7, int(std::lround(0.3 * echelle))));
    return police;
}

}  // namespace

ToileSimulink::ToileSimulink(QWidget* parent) : QWidget(parent) {
    setFocusPolicy(Qt::StrongFocus);
    setMouseTracking(true);
    setAcceptDrops(true);
    setAutoFillBackground(true);
    QPalette fond = palette();
    fond.setColor(QPalette::Window, Qt::white);
    setPalette(fond);
}

int ToileSimulink::nombreEntrees(const QString& type, const QString& signes) {
    if (type == QLatin1String("sum")) return qMax(1, signes.size());
    // Un sous-systeme a autant d'entrees qu'il abrege de blocs INPORT :
    // le modele les compte, et les fait voyager dans la meme chaine.
    if (type == QLatin1String("subsystem")) return qMax(1, signes.size());
    if (type == QLatin1String("switch")) return 3;
    if (type == QLatin1String("product") || type == QLatin1String("minmax") ||
        type == QLatin1String("logic") || type == QLatin1String("relational"))
        return 2;
    // Les sources n'ont pas d'entrée : un fil ne s'y raccroche pas.
    static const QStringList sources = {
        QStringLiteral("constant"), QStringLiteral("step"), QStringLiteral("ramp"),
        QStringLiteral("sine"), QStringLiteral("inport"), QStringLiteral("fromworkspace"),
        QStringLiteral("clock"), QStringLiteral("digitalclock"),
        QStringLiteral("pulsegenerator"), QStringLiteral("ground"),
        QStringLiteral("repeatingsequence"), QStringLiteral("randomnumber"),
        QStringLiteral("uniformrandomnumber"), QStringLiteral("from")};
    if (sources.contains(type)) return 0;
    if (type == QLatin1String("dotproduct") || type == QLatin1String("lookup2d"))
        return 2;
    return 1;
}

void ToileSimulink::definirSchema(const SchemaSimulink& schema) {
    const bool memeModele = (schema.nom == modele_);
    modele_ = schema.nom;
    hauteurType_ = schema.hauteurType > 0 ? schema.hauteurType : 1.0;
    const QStringList choisisAvant = blocsChoisis();
    blocs_.clear();
    liens_.clear();
    for (const BlocSchema& b : schema.blocs) {
        BlocToile t;
        t.nom = b.nom;
        t.type = b.type;
        t.etiquette = b.etiquette;
        t.signes = b.signes;
        t.entrees = b.entrees;
        t.sorties = qMax(0, b.sorties);
        t.physG = qMax(0, b.physG);
        t.physD = qMax(0, b.physD);
        t.cadre = QRectF(QPointF(b.gauche, b.haut), QPointF(b.droite, b.bas));
        t.orientation = b.orientation;
        t.icone = b.icone;
        // Un masque sans variable se reconnaît à ce qu'il montre.
        t.masque = b.masque || !b.icone.elements.isEmpty() || !b.typeMasque.isEmpty() ||
                   !b.description.isEmpty();
        blocs_.push_back(t);
    }
    connexions_.clear();
    for (const ConnexionSchema& c : schema.connexions) {
        ConnexionToile t;
        t.a = c.a;
        t.pa = c.pa;
        t.b = c.b;
        t.pb = c.pb;
        connexions_.push_back(t);
    }
    connexionChoisie_ = -1;
    const int idChoisi = (memeModele && annotChoisie_ >= 0 && annotChoisie_ < annotations_.size())
                             ? annotations_[annotChoisie_].id
                             : 0;
    QVector<int> idsAvant;
    for (const AnnotationToile& a : annotations_) idsAvant.push_back(a.id);
    annotations_.clear();
    annotChoisie_ = -1;
    annotSaisie_ = -1;
    for (const AnnotationSchema& a : schema.annotations) {
        AnnotationToile t;
        t.id = a.id;
        t.zone = a.zone;
        t.texte = a.texte;
        t.alignement = a.alignement;
        t.cadre = QRectF(QPointF(a.gauche, a.haut), QPointF(a.droite, a.bas)).normalized();
        if (memeModele && t.id == idChoisi) annotChoisie_ = annotations_.size();
        annotations_.push_back(t);
    }
    for (const LienSchema& l : schema.liens) {
        LienToile t;
        t.source = l.source;
        t.cible = l.cible;
        t.port = l.port;
        t.sortie = qMax(1, l.sortie);
        t.retour = l.retour;
        t.nom = l.nom;
        t.journal = l.journal;
        liens_.push_back(t);
    }
    // Le choix survit à une remise à jour du même modèle : sans cela,
    // ajouter un bloc à la console ferait perdre ce qu'on tenait.
    choisis_.clear();
    if (memeModele && !choisisAvant.isEmpty())
        for (int k = 0; k < blocs_.size(); ++k)
            if (choisisAvant.contains(blocs_[k].nom)) choisis_.push_back(k);
    lienChoisi_ = -1;
    actionCadre_ = QRectF();
    if (!memeModele) {
        ajusterVue();
        if (champNom_) champNom_->hide();
        renomme_.clear();
        etiquettes_.clear();
        sansDonnee_.clear();
        annotEditee_ = 0;
        titreAttendu_ = false;
    }
    update();
    annoncerChoix();
    // Une zone ou une annotation vide qu'on vient de créer : on tape son
    // texte aussitôt, comme Simulink le propose (« type the label »).
    if (memeModele && titreAttendu_) {
        titreAttendu_ = false;
        for (const AnnotationToile& a : annotations_)
            if (!idsAvantZone_.contains(a.id) && !idsAvant.contains(a.id)) {
                commencerEdition(a.id);
                break;
            }
    }
}

void ToileSimulink::vider() {
    if (champNom_) champNom_->hide();
    renomme_.clear();
    annotEditee_ = 0;
    annotations_.clear();
    annotChoisie_ = -1;
    annotSaisie_ = -1;
    actionCadre_ = QRectF();
    titreAttendu_ = false;
    modele_.clear();
    blocs_.clear();
    liens_.clear();
    connexions_.clear();
    connexionChoisie_ = -1;
    physDepuis_ = -1;
    choisis_.clear();
    lienChoisi_ = -1;
    update();
}

QString ToileSimulink::blocChoisi() const {
    if (choisis_.isEmpty()) return QString();
    const int k = choisis_.first();
    return (k >= 0 && k < blocs_.size()) ? blocs_[k].nom : QString();
}

QStringList ToileSimulink::blocsChoisis() const {
    QStringList noms;
    for (int k : choisis_)
        if (k >= 0 && k < blocs_.size()) noms << blocs_[k].nom;
    return noms;
}

void ToileSimulink::annoncerChoix() {
    emit choixChange();
    if (choisis_.size() > 1) {
        emit etatChange(QStringLiteral("%1 blocs choisis. Les déplacer les déplace "
                                       "tous ; « Suppr » les enlève tous.")
                            .arg(choisis_.size()));
    } else if (choisis_.size() == 1) {
        const BlocToile& b = blocs_[choisis_.first()];
        emit etatChange(QStringLiteral("%1 — %2. Tirez son bord droit pour "
                                       "cabler, « Suppr » pour l'enlever, "
                                       "double-cliquez pour le régler.")
                            .arg(b.nom, b.type));
    } else if (lienChoisi_ >= 0) {
        emit etatChange(QStringLiteral("Lien choisi. « Suppr » l'enlève."));
    }
}

// --- la vue ---------------------------------------------------------------

QPointF ToileSimulink::versEcran(const QPointF& point) const {
    return QPointF((point.x() - origine_.x()) * echelle_,
                   (point.y() - origine_.y()) * echelle_);
}

QPointF ToileSimulink::versSchema(const QPointF& point) const {
    return QPointF(point.x() / echelle_ + origine_.x(),
                   point.y() / echelle_ + origine_.y());
}

QRectF ToileSimulink::cadreEcran(const QRectF& cadre) const {
    return QRectF(versEcran(cadre.topLeft()), versEcran(cadre.bottomRight()));
}

QRectF ToileSimulink::cadreEcranDe(const QString& nom) const {
    for (const BlocToile& b : blocs_)
        if (b.nom == nom) return cadreEcran(b.cadre);
    return QRectF();
}

void ToileSimulink::ajusterVue() {
    if (blocs_.isEmpty() && annotations_.isEmpty()) {
        echelle_ = 40.0;
        origine_ = QPointF(-width() / 80.0, -height() / 80.0);
        return;
    }
    QRectF etendue = blocs_.isEmpty() ? annotations_[0].cadre : blocs_[0].cadre;
    for (const BlocToile& b : blocs_) etendue = etendue.united(b.cadre);
    // Les annotations et les zones comptent aussi : un texte posé à l'écart
    // doit rester en vue.
    for (const AnnotationToile& a : annotations_) etendue = etendue.united(a.cadre);
    // De la place sous le schéma pour les contre-réactions, et autour
    // pour les noms de blocs.
    int retours = 0;
    for (const LienToile& l : liens_)
        if (l.retour) ++retours;
    etendue.adjust(-1.2, -0.8, 1.2, hauteurType_ * (1.6 + 0.7 * qMax(0, retours - 1)));
    const double disponibleL = qMax(40, width() - 20);
    const double disponibleH = qMax(40, height() - 20);
    echelle_ = qMin(disponibleL / etendue.width(), disponibleH / etendue.height());
    echelle_ = qBound(6.0, echelle_, 90.0);
    origine_ = QPointF(etendue.center().x() - width() / (2 * echelle_),
                       etendue.center().y() - height() / (2 * echelle_));
}

void ToileSimulink::zoomer(double facteur) {
    const QPointF centre = versSchema(QPointF(width() / 2.0, height() / 2.0));
    echelle_ = qBound(6.0, echelle_ * facteur, 200.0);
    origine_ = QPointF(centre.x() - width() / (2 * echelle_),
                       centre.y() - height() / (2 * echelle_));
    update();
}

void ToileSimulink::resizeEvent(QResizeEvent* evenement) {
    QWidget::resizeEvent(evenement);
    ajusterVue();
}

void ToileSimulink::wheelEvent(QWheelEvent* evenement) {
    if (evenement->angleDelta().y() == 0) return;
    zoomer(evenement->angleDelta().y() > 0 ? 1.15 : 1 / 1.15);
    evenement->accept();
}

// --- la peinture ----------------------------------------------------------

// L'allure de ce que produit un bloc, dessinée dans son cadre. C'est la
// même que celle du tracé : un dessin dit d'un coup ce qu'un nom demande
// de lire, et la toile ne doit pas montrer autre chose que la figure.
static bool dessinerAllure(QPainter& peintre, const QString& type, const QRectF& r) {
    const double a = r.width() * 0.32, b = r.height() * 0.28;
    const double x = r.center().x(), y = r.center().y();
    auto ligne = [&](std::initializer_list<QPointF> points) {
        QPainterPath chemin;
        bool premier = true;
        for (const QPointF& p : points) {
            if (premier) chemin.moveTo(p);
            else chemin.lineTo(p);
            premier = false;
        }
        peintre.drawPath(chemin);
    };
    // L'ordonnée descend à l'écran : un signal qui monte s'y dessine vers
    // le haut, donc vers les y décroissants.
    if (type == QLatin1String("step")) {
        ligne({{x - a, y + b}, {x, y + b}, {x, y - b}, {x + a, y - b}});
        return true;
    }
    if (type == QLatin1String("ramp")) {
        ligne({{x - a, y + b}, {x, y + b}, {x + a, y - b}});
        return true;
    }
    if (type == QLatin1String("sine")) {
        QPainterPath chemin;
        for (int k = 0; k <= 40; ++k) {
            const double t = -M_PI + 2 * M_PI * k / 40.0;
            const QPointF p(x + a * t / M_PI, y - b * std::sin(t));
            if (k == 0) chemin.moveTo(p);
            else chemin.lineTo(p);
        }
        peintre.drawPath(chemin);
        return true;
    }
    if (type == QLatin1String("saturation")) {
        ligne({{x - a, y + b}, {x - a / 2, y + b}, {x + a / 2, y - b}, {x + a, y - b}});
        return true;
    }
    if (type == QLatin1String("relay")) {
        ligne({{x - a, y + b}, {x, y + b}, {x, y - b}, {x + a, y - b}});
        ligne({{x - a, y - b}, {x - a / 3, y - b}, {x - a / 3, y + b}});
        return true;
    }
    if (type == QLatin1String("deadzone")) {
        ligne({{x - a, y + b}, {x - a / 3, y}, {x + a / 3, y}, {x + a, y - b}});
        return true;
    }
    if (type == QLatin1String("quantizer")) {
        ligne({{x - a, y + b}, {x - a / 3, y + b}, {x - a / 3, y},
               {x + a / 3, y}, {x + a / 3, y - b}, {x + a, y - b}});
        return true;
    }
    if (type == QLatin1String("sign")) {
        ligne({{x - a, y + b}, {x - a / 8, y + b}, {x - a / 8, y},
               {x + a / 8, y}, {x + a / 8, y - b}, {x + a, y - b}});
        return true;
    }
    if (type == QLatin1String("ratelimiter")) {
        ligne({{x - a, y + b}, {x, y - b}, {x + a, y - b}});
        return true;
    }
    if (type == QLatin1String("zoh")) {
        ligne({{x - a, y + b}, {x - a / 3, y + b}, {x - a / 3, y - b / 2},
               {x + a / 3, y - b / 2}, {x + a / 3, y + b / 2}, {x + a, y + b / 2}});
        return true;
    }
    if (type == QLatin1String("lookup")) {
        ligne({{x - a, y + b}, {x - a / 3, y - b / 3}, {x + a / 4, y + b / 4},
               {x + a, y - b}});
        return true;
    }
    if (type == QLatin1String("scope")) {
        ligne({{x - a, y - b}, {x - a, y + b}, {x + a, y + b}});
        QPainterPath courbe;
        for (int k = 0; k <= 20; ++k) {
            const double t = k / 20.0;
            const QPointF p(x - a + 2 * a * t, y + b - 1.6 * b * t * t);
            if (k == 0) courbe.moveTo(p);
            else courbe.lineTo(p);
        }
        peintre.drawPath(courbe);
        return true;
    }
    return false;
}

// Un point du bloc donné dans son repère propre — U dans le sens du
// signal, V en travers, tous deux de 0 à 1 — placé dans le cadre R selon
// l'orientation : c'est ce qui tourne le triangle d'un gain ou la pointe
// d'un port avec le bloc.
static QPointF dansLeBloc(const QRectF& r, int orientation, double u, double v) {
    switch (orientation) {
        case 1: return {r.right() - v * r.width(), r.top() + u * r.height()};
        case 2: return {r.right() - u * r.width(), r.top() + v * r.height()};
        case 3: return {r.left() + v * r.width(), r.bottom() - u * r.height()};
        default: return {r.left() + u * r.width(), r.top() + v * r.height()};
    }
}

// Un texte d'icône, ancré en POINT ; l'interprète TeX est celui des figures.
static void dessinerTexte(QPainter& peintre, const QPointF& point, const ElementIcone& e,
                          int horizontal, char vertical) {
    const QFont police = peintre.font();
    const QFontMetricsF mesure(police);
    const QStringList lignes = e.texte.split(QLatin1Char('\n'));
    const double pas = mesure.lineSpacing();
    const double suite = (lignes.size() - 1) * pas;   // de la première à la dernière ligne
    double y = point.y();
    switch (vertical) {
        case 't': y += mesure.ascent(); break;
        case 'c': y += mesure.capHeight(); break;
        case 'b': y -= mesure.descent() + suite; break;
        case 'l': y -= suite; break;
        default: y += (mesure.capHeight() - suite) / 2; break;
    }
    for (const QString& ligne : lignes) {
        struct Bout {
            QString texte;
            QFont police;
            QColor couleur;
            double decalage, largeur;
        };
        QVector<Bout> bouts;
        double total = 0;
        for (const matlibre::Morceau& m :
             matlibre::morceauxInterpretes(ligne.toStdString(), e.tex ? "tex" : "none")) {
            Bout b;
            b.texte = QString::fromStdString(m.texte);
            b.police = police;
            if (m.echelle != 1.0)
                b.police.setPixelSize(qMax(5, int(std::lround(mesure.ascent() * m.echelle))));
            b.police.setItalic(m.italique);
            b.police.setBold(m.gras);
            b.couleur = m.couleur.empty() ? e.couleur
                                          : QColor(QString::fromStdString(m.couleur));
            b.decalage = m.niveau > 0   ? -0.4 * mesure.capHeight() * m.niveau
                         : m.niveau < 0 ? -0.3 * mesure.capHeight() * m.niveau
                                        : 0.0;
            b.largeur = QFontMetricsF(b.police).horizontalAdvance(b.texte);
            total += b.largeur;
            bouts.push_back(b);
        }
        double x = point.x() - (horizontal + 1) * total / 2;
        for (const Bout& b : bouts) {
            peintre.setFont(b.police);
            peintre.setPen(b.couleur);
            peintre.drawText(QPointF(x, y + b.decalage), b.texte);
            x += b.largeur;
        }
        y += pas;
    }
    peintre.setFont(police);
}

static QPainterPath formeDuBloc(const QRectF& r, int orientation,
                                std::initializer_list<QPointF> points) {
    QPainterPath forme;
    bool premier = true;
    for (const QPointF& p : points) {
        const QPointF q = dansLeBloc(r, orientation, p.x(), p.y());
        if (premier) forme.moveTo(q);
        else forme.lineTo(q);
        premier = false;
    }
    forme.closeSubpath();
    return forme;
}

// L'icône d'un masque. Ses points suivent l'orientation du bloc quand
// MaskIconRotate vaut 'port' ; les noms de ports la suivent toujours. Un
// texte reste à l'endroit.
void ToileSimulink::dessinerIcone(QPainter& peintre, const BlocToile& bloc) const {
    const QRectF r = cadreEcran(bloc.cadre);
    peintre.save();
    peintre.setPen(Qt::NoPen);
    if (bloc.icone.opaque) peintre.drawRect(r);
    peintre.setClipRect(r.adjusted(-1, -1, 1, 1), Qt::IntersectClip);
    for (const ElementIcone& e : bloc.icone.elements) {
        const int sens = bloc.icone.tourne || e.port ? bloc.orientation : 0;
        QPolygonF points;
        for (const QPointF& p : e.points) points << dansLeBloc(r, sens, p.x(), 1 - p.y());
        switch (e.genre) {
            case ElementIcone::Genre::Ligne:
                peintre.setPen(QPen(e.couleur, 1.2));
                if (points.size() == 1) peintre.drawPoint(points[0]);
                else peintre.drawPolyline(points);
                break;
            case ElementIcone::Genre::Face:
                peintre.setPen(QPen(e.couleur, 1.0));
                peintre.setBrush(e.couleur);
                peintre.drawPolygon(points);
                peintre.setBrush(Qt::white);
                break;
            case ElementIcone::Genre::Image:
                if (points.size() == 2)
                    peintre.drawImage(QRectF(points[0], points[1]).normalized(), e.image);
                break;
            case ElementIcone::Genre::Texte: {
                int horizontal = e.horizontal;
                char vertical = e.vertical;
                if (e.port && sens == 2) horizontal = -horizontal;
                if (e.port && (sens == 1 || sens == 3)) {
                    // Entrée en haut quand le signal descend, en bas quand il
                    // monte : le texte part du bord vers l'intérieur.
                    vertical = (horizontal < 0) == (sens == 1) ? 't' : 'b';
                    horizontal = 0;
                }
                dessinerTexte(peintre, points[0], e, horizontal, vertical);
                break;
            }
        }
    }
    peintre.restore();
}

void ToileSimulink::dessinerBloc(QPainter& peintre, const BlocToile& bloc,
                                 bool choisi) const {
    const QRectF r = cadreEcran(bloc.cadre);
    peintre.setBrush(Qt::white);
    peintre.setPen(QPen(choisi ? kChoix : kTrait, choisi ? 2.0 : 1.2));

    if (!bloc.icone.elements.isEmpty()) {
        dessinerIcone(peintre, bloc);
        // Choisi, un bloc montre toujours son cadre : c'est ce qui le dit.
        peintre.setBrush(Qt::NoBrush);
        peintre.setPen(QPen(choisi ? kChoix : kTrait, choisi ? 2.0 : 1.2));
        if (choisi || bloc.icone.cadre) peintre.drawRect(r);
    } else if (bloc.type == QLatin1String("gain") && bloc.orientation != 0) {
        peintre.drawPath(formeDuBloc(r, bloc.orientation, {{0, 0}, {1, 0.5}, {0, 1}}));
        peintre.setPen(kTrait);
        peintre.drawText(r, Qt::AlignCenter, bloc.etiquette);
    } else if ((bloc.type == QLatin1String("inport") || bloc.type == QLatin1String("outport")) &&
               bloc.orientation != 0) {
        const double p = 0.22;
        peintre.drawPath(bloc.type == QLatin1String("inport")
                             ? formeDuBloc(r, bloc.orientation,
                                           {{0, 0}, {1 - p, 0}, {1, 0.5}, {1 - p, 1}, {0, 1}})
                             : formeDuBloc(r, bloc.orientation,
                                           {{p, 0}, {1, 0}, {1, 1}, {p, 1}, {0, 0.5}}));
        peintre.setPen(kTrait);
        peintre.drawText(r, Qt::AlignCenter, bloc.etiquette);
    } else if (bloc.type == QLatin1String("gain")) {
        QPainterPath triangle;
        triangle.moveTo(r.left(), r.top());
        triangle.lineTo(r.right(), r.center().y());
        triangle.lineTo(r.left(), r.bottom());
        triangle.closeSubpath();
        peintre.drawPath(triangle);
        peintre.setPen(kTrait);
        peintre.drawText(QRectF(r.left(), r.top(), r.width() * 0.7, r.height()),
                         Qt::AlignCenter, bloc.etiquette);
    } else if (bloc.type == QLatin1String("sum")) {
        peintre.drawEllipse(r);
        peintre.setPen(kTrait);
        const QString signes = bloc.signes.isEmpty() ? QStringLiteral("++") : bloc.signes;
        for (int k = 0; k < signes.size(); ++k) {
            const double part =
                signes.size() == 1 ? 0.5 : double(k) / (signes.size() - 1);
            const double y = r.top() + r.height() * (0.26 + 0.48 * part);
            peintre.drawText(QRectF(r.left() + r.width() * 0.10, y - 8,
                                    r.width() * 0.42, 16),
                             Qt::AlignCenter, signes.mid(k, 1));
        }
    } else if (bloc.type == QLatin1String("inport") ||
               bloc.type == QLatin1String("outport")) {
        const double pointe = r.width() * 0.22;
        QPainterPath pentagone;
        if (bloc.type == QLatin1String("inport")) {
            pentagone.moveTo(r.left(), r.top());
            pentagone.lineTo(r.right() - pointe, r.top());
            pentagone.lineTo(r.right(), r.center().y());
            pentagone.lineTo(r.right() - pointe, r.bottom());
            pentagone.lineTo(r.left(), r.bottom());
        } else {
            pentagone.moveTo(r.left() + pointe, r.top());
            pentagone.lineTo(r.right(), r.top());
            pentagone.lineTo(r.right(), r.bottom());
            pentagone.lineTo(r.left() + pointe, r.bottom());
            pentagone.lineTo(r.left(), r.center().y());
        }
        pentagone.closeSubpath();
        peintre.drawPath(pentagone);
        peintre.setPen(kTrait);
        peintre.drawText(r, Qt::AlignCenter, bloc.etiquette);
    } else {
        peintre.drawRect(r);
        peintre.setPen(kTrait);
        if (!dessinerAllure(peintre, bloc.type, r))
            peintre.drawText(r, Qt::AlignCenter, bloc.etiquette);
    }

    // Les ports physiques : de petits carrés bleus, à cheval sur le bord.
    if (bloc.physG + bloc.physD > 0) {
        const int k = int(&bloc - blocs_.constData());
        peintre.setPen(QPen(kPhysique, 1.2));
        peintre.setBrush(Qt::white);
        const double cote = qMax(5.0, 0.12 * echelle_);
        for (int i = 1; i <= bloc.physG + bloc.physD; ++i) {
            const int code = i <= bloc.physG ? i : -(i - bloc.physG);
            const QPointF p = versEcran(pointPhysique(k, code));
            peintre.drawRect(QRectF(p.x() - cote / 2, p.y() - cote / 2, cote, cote));
        }
        peintre.setBrush(Qt::NoBrush);
    }

    // Le nom va dessous, hors du cadre : c'est là que Simulink le met, et
    // cela laisse l'intérieur à ce que le bloc calcule.
    peintre.setPen(kTrait);
    // Un bloc qui fait descendre ou monter le signal a ses fils dessus et
    // dessous : son nom passe à côté.
    if (bloc.orientation == 1 || bloc.orientation == 3)
        peintre.drawText(QRectF(r.right() + 4, r.center().y() - 8, 160, 16),
                         Qt::AlignLeft | Qt::AlignVCenter, bloc.nom);
    else
        peintre.drawText(QRectF(r.left() - 40, r.bottom() + 2, r.width() + 80, 16),
                         Qt::AlignHCenter | Qt::AlignTop, bloc.nom);
}

// Là où DESSINERBLOC écrit le nom, resserré sur le texte : c'est la cible
// du clic qui renomme.
QRectF ToileSimulink::cadreDuNom(int bloc) const {
    const BlocToile& b = blocs_[bloc];
    const QRectF r = cadreEcran(b.cadre);
    const QFontMetricsF mesure(font());
    const double l = mesure.horizontalAdvance(b.nom) + 6;
    const double h = mesure.height() + 2;
    if (b.orientation == 1 || b.orientation == 3)
        return QRectF(r.right() + 2, r.center().y() - h / 2, l, h);
    return QRectF(r.center().x() - l / 2, r.bottom() + 1, l, h);
}

QRectF ToileSimulink::cadreDuNomEcran(const QString& nom) const {
    for (int k = 0; k < blocs_.size(); ++k)
        if (blocs_[k].nom == nom) return cadreDuNom(k);
    return QRectF();
}

int ToileSimulink::nomSous(const QPointF& ecran) const {
    for (int k = blocs_.size() - 1; k >= 0; --k)
        if (cadreDuNom(k).contains(ecran)) return k;
    return -1;
}

void ToileSimulink::commencerRenommage(const QString& nom) {
    int bloc = -1;
    for (int k = 0; k < blocs_.size(); ++k)
        if (blocs_[k].nom == nom) bloc = k;
    if (bloc < 0) return;
    preparerChamp();
    champNom_->setAlignment(Qt::AlignCenter);
    annotEditee_ = 0;
    annotChoisie_ = -1;
    renomme_ = nom;
    choisis_ = {bloc};
    lienChoisi_ = -1;
    const QRectF r = cadreDuNom(bloc);
    const double l = qMax(r.width() + 40, 120.0);
    champNom_->setGeometry(QRectF(r.center().x() - l / 2, r.top() - 3, l, r.height() + 6)
                               .toRect());
    champNom_->setText(nom);
    champNom_->selectAll();
    champNom_->show();
    champNom_->setFocus();
    emit etatChange(QStringLiteral("Tapez le nouveau nom de « %1 », Entrée pour le garder, "
                                   "Échap pour renoncer.").arg(nom));
    update();
}

// Entrée, ou le champ qui perd le focus : le nom tapé part au modèle s'il
// a changé. RENOMME_ vidé d'abord, si bien qu'un seul des deux signaux du
// champ agit.
// Échap dans le champ du nom : on renonce, le nom reste.
bool ToileSimulink::eventFilter(QObject* objet, QEvent* evenement) {
    if (objet == champNom_ && evenement->type() == QEvent::KeyPress &&
        static_cast<QKeyEvent*>(evenement)->key() == Qt::Key_Escape) {
        renomme_.clear();
        annotEditee_ = 0;
        champNom_->hide();
        setFocus();
        return true;
    }
    return QWidget::eventFilter(objet, evenement);
}

void ToileSimulink::validerRenommage() {
    if (!champNom_) return;
    if (annotEditee_ != 0) {
        const int id = annotEditee_;
        annotEditee_ = 0;
        const QString texte = champNom_->text();
        champNom_->hide();
        setFocus();
        const int k = rangAnnotation(id);
        if (k >= 0 && texte != annotations_[k].texte) emit annotationEditee(id, texte);
        return;
    }
    if (renomme_.isEmpty()) return;
    const QString ancien = renomme_;
    const QString nouveau = champNom_->text().trimmed();
    renomme_.clear();
    champNom_->hide();
    setFocus();
    if (nouveau.isEmpty() || nouveau == ancien) return;
    emit renommageDemande(ancien, nouveau);
}

// Les sorties se répartissent sur le bord droit comme les entrées sur le
// bord gauche : un Demux montre autant de ports qu'il a de sorties, et un
// fil part de celui qu'on a pris.
// Le point de rang RANG parmi TOTAL sur un bord : au milieu s'il est seul,
// réparti entre les deux tiers du bord sinon.
//
// Un bloc tourné porte ses entrées sur un autre bord : en haut quand le
// signal descend, et le premier port est alors à droite, là où l'aurait
// mené un quart de tour ; en bas quand il monte, le premier à gauche.
enum class Bord { Gauche, Droite, Haut, Bas };

static Bord bordDesEntrees(int orientation) {
    switch (orientation) {
        case 1: return Bord::Haut;
        case 2: return Bord::Droite;
        case 3: return Bord::Bas;
        default: return Bord::Gauche;
    }
}

static Bord bordDesSorties(int orientation) {
    switch (orientation) {
        case 1: return Bord::Bas;
        case 2: return Bord::Gauche;
        case 3: return Bord::Haut;
        default: return Bord::Droite;
    }
}

// Le sens dans lequel le signal traverse un bloc d'orientation donnée.
static QPointF sensDu(int orientation) {
    switch (orientation) {
        case 1: return {0, 1};
        case 2: return {-1, 0};
        case 3: return {0, -1};
        default: return {1, 0};
    }
}

static QPointF pointDuBord(const QRectF& r, Bord bord, int rang, int total) {
    const double part =
        total <= 1 ? 0.5 : 0.22 + 0.56 * double(qBound(1, rang, total) - 1) / (total - 1);
    switch (bord) {
        case Bord::Gauche:
            return {r.left(), total <= 1 ? r.center().y() : r.top() + r.height() * part};
        case Bord::Droite:
            return {r.right(), total <= 1 ? r.center().y() : r.top() + r.height() * part};
        case Bord::Haut:
            return {total <= 1 ? r.center().x() : r.right() - r.width() * part, r.top()};
        case Bord::Bas:
            return {total <= 1 ? r.center().x() : r.left() + r.width() * part, r.bottom()};
    }
    return r.center();
}

QPointF ToileSimulink::pointSortie(int bloc, int sortie) const {
    const BlocToile& b = blocs_[bloc];
    // Les ports physiques de droite viennent après les sorties.
    return pointDuBord(b.cadre, bordDesSorties(b.orientation),
                       qBound(1, sortie, qMax(1, b.sorties)), b.sorties + b.physD);
}

bool ToileSimulink::presDesSorties(int bloc, const QPointF& ecran) const {
    const QRectF r = cadreEcran(blocs_[bloc].cadre);
    const double zone = qMax(6.0, kZonePort * echelle_);
    switch (bordDesSorties(blocs_[bloc].orientation)) {
        case Bord::Gauche: return ecran.x() <= r.left() + zone;
        case Bord::Haut: return ecran.y() <= r.top() + zone;
        case Bord::Bas: return ecran.y() >= r.bottom() - zone;
        case Bord::Droite: break;
    }
    return ecran.x() >= r.right() - zone;
}

// Un port physique : LConn i à gauche, après les entrées ; RConn i à
// droite, après les sorties.
QPointF ToileSimulink::pointPhysique(int bloc, int code) const {
    const BlocToile& b = blocs_[bloc];
    if (code > 0)
        return pointDuBord(b.cadre, bordDesEntrees(b.orientation),
                           qMax(0, entreesDe(bloc)) + code, qMax(0, entreesDe(bloc)) + b.physG);
    return pointDuBord(b.cadre, bordDesSorties(b.orientation), b.sorties + (-code),
                       b.sorties + b.physD);
}

QPointF ToileSimulink::pointPhysiqueEcran(const QString& nom, int code) const {
    for (int k = 0; k < blocs_.size(); ++k) {
        if (blocs_[k].nom != nom) continue;
        if ((code > 0 && code > blocs_[k].physG) || (code < 0 && -code > blocs_[k].physD) ||
            code == 0)
            return QPointF();
        return versEcran(pointPhysique(k, code));
    }
    return QPointF();
}

QString ToileSimulink::nomPortPhysique(int bloc, int code) const {
    return QStringLiteral("%1/%2%3")
        .arg(blocs_[bloc].nom, code > 0 ? QStringLiteral("LConn") : QStringLiteral("RConn"))
        .arg(qAbs(code));
}

int ToileSimulink::portPhysiqueSous(const QPointF& ecran, double tolerance,
                                    int& code) const {
    int meilleur = -1;
    double plusPres = tolerance;
    for (int k = 0; k < blocs_.size(); ++k) {
        const BlocToile& b = blocs_[k];
        for (int i = 1; i <= b.physG + b.physD; ++i) {
            const int c = i <= b.physG ? i : -(i - b.physG);
            const QPointF p = versEcran(pointPhysique(k, c));
            const double d = std::hypot(p.x() - ecran.x(), p.y() - ecran.y());
            if (d <= plusPres) {
                plusPres = d;
                meilleur = k;
                code = c;
            }
        }
    }
    return meilleur;
}

// Le tracé d'une connexion physique : à angles droits, par le milieu.
QVector<QPointF> ToileSimulink::traceConnexion(const ConnexionToile& c) const {
    if (c.a < 1 || c.a > blocs_.size() || c.b < 1 || c.b > blocs_.size()) return {};
    const QPointF p = pointPhysique(c.a - 1, c.pa);
    const QPointF q = pointPhysique(c.b - 1, c.pb);
    const double milieu = (p.x() + q.x()) / 2;
    return {p, {milieu, p.y()}, {milieu, q.y()}, q};
}

int ToileSimulink::connexionSous(const QPointF& ecran) const {
    const QPointF schema = versSchema(ecran);
    const double tolerance = 6.0 / echelle_;
    for (int k = 0; k < connexions_.size(); ++k) {
        const QVector<QPointF> points = traceConnexion(connexions_[k]);
        for (int i = 1; i < points.size(); ++i) {
            const QPointF a = points[i - 1], b = points[i];
            if (schema.x() < qMin(a.x(), b.x()) - tolerance ||
                schema.x() > qMax(a.x(), b.x()) + tolerance ||
                schema.y() < qMin(a.y(), b.y()) - tolerance ||
                schema.y() > qMax(a.y(), b.y()) + tolerance)
                continue;
            const double ecart = std::fabs(a.x() - b.x()) < 1e-9
                                     ? std::fabs(schema.x() - a.x())
                                     : std::fabs(schema.y() - a.y());
            if (ecart <= tolerance) return k;
        }
    }
    return -1;
}

// Le nombre d'entrées d'un bloc : celui que le schéma a relevé, sinon
// celui que son type laisse deviner.
int ToileSimulink::entreesDe(int bloc) const {
    const BlocToile& b = blocs_[bloc];
    if (b.entrees >= 0) return b.entrees;
    return nombreEntrees(b.type, b.signes);
}

QPointF ToileSimulink::pointEntree(int bloc, int port) const {
    const BlocToile& b = blocs_[bloc];
    const int entrees = entreesDe(bloc);
    // Les entrées se répartissent sur le bord gauche, dans l'ordre :
    // sans cela, deux liaisons arriveraient au même point et l'on ne
    // saurait plus laquelle est laquelle. Les ports physiques de gauche
    // viennent après elles.
    return pointDuBord(b.cadre, bordDesEntrees(b.orientation),
                       qBound(1, port, qMax(1, entrees)), qMax(0, entrees) + b.physG);
}

// Le tracé d'un fil, à angles droits. Entre deux blocs orientés vers la
// droite, comme Simulink le fait : par le milieu, ou, pour une
// contre-réaction, par le couloir sous le schéma. Dès qu'un bloc est
// tourné ou retourné, le fil sort de son port dans le sens du signal,
// tourne une ou deux fois, et entre dans le port d'arrivée dans le sien.
QVector<QPointF> ToileSimulink::traceLien(const LienToile& lien, double basRetour) const {
    if (lien.source < 1 || lien.source > blocs_.size()) return {};
    if (lien.cible < 1 || lien.cible > blocs_.size()) return {};
    const QPointF depart = pointSortie(lien.source - 1, lien.sortie);
    const QPointF arrivee = pointEntree(lien.cible - 1, lien.port);
    const double marge = 0.45;
    const int oSource = blocs_[lien.source - 1].orientation;
    const int oCible = blocs_[lien.cible - 1].orientation;
    if (oSource == 0 && oCible == 0) {
        const bool devant = arrivee.x() - marge >= depart.x() + marge;
        if (lien.retour || !devant)
            return {depart,
                    {depart.x() + marge, depart.y()},
                    {depart.x() + marge, basRetour},
                    {arrivee.x() - marge, basRetour},
                    {arrivee.x() - marge, arrivee.y()},
                    arrivee};
        if (std::fabs(depart.y() - arrivee.y()) < 1e-9) return {depart, arrivee};
        const double milieu = (depart.x() + arrivee.x()) / 2;
        return {depart, {milieu, depart.y()}, {milieu, arrivee.y()}, arrivee};
    }
    const QPointF sortie = sensDu(oSource);
    const QPointF entree = sensDu(oCible);
    const QPointF a = depart + sortie * marge;
    const QPointF b = arrivee - entree * marge;
    // Deux points confondus feraient un segment nul, sans direction.
    auto nettoyer = [](const QVector<QPointF>& points) {
        QVector<QPointF> nets;
        for (const QPointF& p : points)
            if (nets.isEmpty() ||
                std::hypot(p.x() - nets.last().x(), p.y() - nets.last().y()) > 1e-9)
                nets << p;
        return nets;
    };
    // Les demi-tours d'un tracé : un fil qui repasse sur lui-même se lit mal.
    auto demiTours = [](const QVector<QPointF>& points) {
        int n = 0;
        for (int k = 2; k < points.size(); ++k) {
            const QPointF u = points[k - 1] - points[k - 2];
            const QPointF v = points[k] - points[k - 1];
            if (u.x() * v.x() + u.y() * v.y() < -1e-12) ++n;
        }
        return n;
    };
    // Un coude par l'un ou l'autre coin du rectangle qu'ouvrent A et B :
    // celui qui ne fait pas revenir le fil sur ses pas, et, à égalité,
    // celui qui prolonge la sortie du bloc.
    const bool sortHorizontal = std::fabs(sortie.x()) > 0.5;
    const QPointF coinDroit = sortHorizontal ? QPointF(b.x(), a.y()) : QPointF(a.x(), b.y());
    const QPointF coinAutre = sortHorizontal ? QPointF(a.x(), b.y()) : QPointF(b.x(), a.y());
    const QVector<QPointF> premier = nettoyer({depart, a, coinDroit, b, arrivee});
    const QVector<QPointF> second = nettoyer({depart, a, coinAutre, b, arrivee});
    return demiTours(second) < demiTours(premier) ? second : premier;
}

void ToileSimulink::dessinerFil(QPainter& peintre, const LienToile& lien,
                                double basRetour) const {
    const QVector<QPointF> points = traceLien(lien, basRetour);
    if (points.size() < 2) return;
    const QPointF arrivee = points.last();
    QPainterPath chemin;
    chemin.moveTo(versEcran(points[0]));
    for (int k = 1; k < points.size(); ++k) chemin.lineTo(versEcran(points[k]));
    peintre.drawPath(chemin);

    // La pointe, qui dit le sens : sans elle un schéma ne dit pas où va
    // l'information, et c'est précisément ce qu'il sert à dire.
    // Elle suit le dernier segment : un bloc tourné reçoit son signal
    // d'en haut ou d'en bas.
    const QPointF bout = versEcran(arrivee);
    const QPointF avant = versEcran(points[points.size() - 2]);
    const double norme = std::hypot(bout.x() - avant.x(), bout.y() - avant.y());
    const QPointF u = norme > 1e-9 ? (bout - avant) / norme : QPointF(1, 0);
    const QPointF n(-u.y(), u.x());
    const double longueur = qMax(5.0, 0.22 * echelle_);
    const double demi = longueur / 2;
    QPainterPath pointe;
    pointe.moveTo(bout);
    pointe.lineTo(bout - u * longueur + n * demi);
    pointe.lineTo(bout - u * longueur - n * demi);
    pointe.closeSubpath();
    const QBrush ancien = peintre.brush();
    peintre.setBrush(peintre.pen().color());
    peintre.drawPath(pointe);
    peintre.setBrush(ancien);

    // Le nom du signal, au-dessus du fil près de sa source, et la marque
    // d'un signal journalisé : deux ondes qui partent du fil, comme dans
    // Simulink.
    const QPointF source = versEcran(points[0]);
    if (!lien.nom.isEmpty()) {
        QFont police = peintre.font();
        police.setPointSizeF(qBound(6.0, 0.2 * echelle_, 11.0));
        peintre.save();
        peintre.setFont(police);
        peintre.drawText(QPointF(source.x() + 0.15 * echelle_, source.y() - 0.12 * echelle_),
                         lien.nom);
        peintre.restore();
    }
    if (lien.journal) {
        peintre.save();
        QPen stylo(kChoix, qMax(1.0, 0.03 * echelle_));
        peintre.setPen(stylo);
        peintre.setBrush(Qt::NoBrush);
        const QPointF centre(source.x() + 0.3 * echelle_, source.y());
        for (int k = 1; k <= 2; ++k) {
            const double r = 0.09 * echelle_ * k;
            peintre.drawArc(QRectF(centre.x() - r, centre.y() - r, 2 * r, 2 * r), 30 * 16,
                            120 * 16);
        }
        peintre.setBrush(kChoix);
        peintre.drawEllipse(centre, 0.03 * echelle_, 0.03 * echelle_);
        peintre.restore();
    }
}

QString ToileSimulink::nomDuSignal(int lien) const {
    return (lien >= 0 && lien < liens_.size()) ? liens_[lien].nom : QString();
}

bool ToileSimulink::signalJournalise(int lien) const {
    return lien >= 0 && lien < liens_.size() && liens_[lien].journal;
}

void ToileSimulink::nommerSignal(int lien, const QString& nom) {
    if (lien < 0 || lien >= liens_.size()) return;
    const LienToile& l = liens_[lien];
    if (l.source < 1 || l.source > blocs_.size()) return;
    emit signalNomme(blocs_[l.source - 1].nom, l.sortie, nom);
}

void ToileSimulink::journaliserSignal(int lien, bool actif) {
    if (lien < 0 || lien >= liens_.size()) return;
    const LienToile& l = liens_[lien];
    if (l.source < 1 || l.source > blocs_.size()) return;
    emit journalisationDemandee(blocs_[l.source - 1].nom, l.sortie, actif);
}

QMenu* ToileSimulink::menuDuLien(int lien, QWidget* parent) {
    if (lien < 0 || lien >= liens_.size()) return nullptr;
    auto* menu = new QMenu(parent);
    QAction* nommer = menu->addAction(QStringLiteral("Nommer le signal…"));
    connect(nommer, &QAction::triggered, this, [this, lien]() {
        bool accepte = false;
        const QString nom = QInputDialog::getText(
            this, QStringLiteral("Nom du signal"),
            QStringLiteral("Le nom du signal, vide pour l'effacer :"), QLineEdit::Normal,
            nomDuSignal(lien), &accepte);
        if (accepte) nommerSignal(lien, nom.trimmed());
    });
    QAction* journaliser = menu->addAction(QStringLiteral("Journaliser le signal"));
    journaliser->setCheckable(true);
    journaliser->setChecked(signalJournalise(lien));
    connect(journaliser, &QAction::toggled, this,
            [this, lien](bool actif) { journaliserSignal(lien, actif); });
    // « Right-click a selection of one or more signals, and then click
    // Show port value label » : la page « View Signal Values Using Port
    // Value Labels ».
    QAction* valeur = menu->addAction(QStringLiteral("Afficher la valeur du port"));
    valeur->setCheckable(true);
    valeur->setChecked(etiquettes_.contains(portDuLien(lien)));
    connect(valeur, &QAction::triggered, this, [this, lien] { basculerEtiquette(lien); });
    return menu;
}

QMenu* ToileSimulink::menuDuBloc(int bloc, QWidget* parent) {
    auto* menu = new QMenu(parent);
    const QString nom = blocs_[bloc].nom;
    QAction* parametres = menu->addAction(QStringLiteral("Paramètres du bloc…"));
    connect(parametres, &QAction::triggered, this, [this, nom] { emit parametresDemandes(nom); });
    if (blocs_[bloc].type == QLatin1String("scope")) {
        QAction* courbes = menu->addAction(QStringLiteral("Ouvrir le Scope"));
        connect(courbes, &QAction::triggered, this, [this, nom] { emit blocOuvert(nom); });
    }
    menu->addSeparator();
    QAction* tourner = menu->addAction(QStringLiteral("Tourner\tCtrl+R"));
    connect(tourner, &QAction::triggered, this, [this] { emit rotationDemandee(blocsChoisis()); });
    QAction* retourner = menu->addAction(QStringLiteral("Retourner\tCtrl+I"));
    connect(retourner, &QAction::triggered, this,
            [this] { emit retournementDemande(blocsChoisis()); });
    QAction* copier = menu->addAction(QStringLiteral("Copier\tCtrl+C"));
    connect(copier, &QAction::triggered, this, [this] { emit copieDemandee(blocsChoisis()); });
    QAction* couper = menu->addAction(QStringLiteral("Couper\tCtrl+X"));
    connect(couper, &QAction::triggered, this, [this] { emit coupeDemandee(blocsChoisis()); });
    menu->addSeparator();
    const bool masque = blocs_[bloc].masque;
    QAction* masquer = menu->addAction(masque ? QStringLiteral("Modifier le masque…\tCtrl+M")
                                              : QStringLiteral("Créer un masque…\tCtrl+M"));
    connect(masquer, &QAction::triggered, this, [this, nom] { emit masqueDemande(nom); });
    if (masque && blocs_[bloc].type == QLatin1String("subsystem")) {
        QAction* dessous = menu->addAction(QStringLiteral("Regarder sous le masque\tCtrl+U"));
        connect(dessous, &QAction::triggered, this, [this, nom] { emit dessousDemande(nom); });
    }
    menu->addSeparator();
    QAction* renommer = menu->addAction(QStringLiteral("Renommer\tF2"));
    connect(renommer, &QAction::triggered, this, [this, nom] { commencerRenommage(nom); });
    QAction* grouper = menu->addAction(QStringLiteral("Créer un sous-système\tCtrl+G"));
    connect(grouper, &QAction::triggered, this,
            [this] { emit sousSystemeDemande(blocsChoisis()); });
    return menu;
}

void ToileSimulink::contextMenuEvent(QContextMenuEvent* evenement) {
    if (evenement->reason() == QContextMenuEvent::Mouse) {
        // Le bouton droit tient encore un fil : il peut encore tirer une
        // branche, le menu attend qu'on le relâche sans avoir glissé.
        if (droitLien_ >= 0) {
            droitMenuDiffere_ = true;
            return;
        }
        // Le menu qui suit le relâchement (Windows) n'a pas lieu d'être
        // quand le geste a tiré une branche.
        if (droitApresBranche_) {
            droitApresBranche_ = false;
            return;
        }
    }
    const int sous = blocSous(evenement->pos());
    if (sous >= 0) {
        // Le bloc visé rejoint le choix, comme au clic : les actions du
        // menu portent sur tout ce qui est choisi.
        if (!choisis_.contains(sous)) choisis_ = {sous};
        lienChoisi_ = -1;
        annoncerChoix();
        update();
        QMenu* menu = menuDuBloc(sous, this);
        menu->setAttribute(Qt::WA_DeleteOnClose);
        menu->popup(evenement->globalPos());
        return;
    }
    const int lien = lienSous(evenement->pos());
    if (lien < 0) {
        QWidget::contextMenuEvent(evenement);
        return;
    }
    lienChoisi_ = lien;
    choisis_.clear();
    update();
    QMenu* menu = menuDuLien(lien, this);
    menu->setAttribute(Qt::WA_DeleteOnClose);
    menu->popup(evenement->globalPos());
}

void ToileSimulink::paintEvent(QPaintEvent*) {
    QPainter peintre(this);
    peintre.setRenderHint(QPainter::Antialiasing, true);
    peintre.fillRect(rect(), Qt::white);

    // Une grille légère, comme la feuille de Simulink : elle donne l'échelle
    // et rend visible qu'on est sur une surface de travail, non sur une
    // image.
    const double pas = echelle_;
    if (pas > 12) {
        peintre.setPen(QPen(kGrille, 1.0));
        const double x0 = -std::fmod(origine_.x() * echelle_, pas);
        const double y0 = -std::fmod(origine_.y() * echelle_, pas);
        for (double x = x0; x < width(); x += pas)
            peintre.drawLine(QPointF(x, 0), QPointF(x, height()));
        for (double y = y0; y < height(); y += pas)
            peintre.drawLine(QPointF(0, y), QPointF(width(), y));
    }

    // Les zones d'abord : elles sont le fond sur lequel le reste se pose.
    for (int k = 0; k < annotations_.size(); ++k)
        if (annotations_[k].zone) dessinerAnnotation(peintre, k);

    if (blocs_.isEmpty() && annotations_.isEmpty()) {
        peintre.setPen(QColor(0x80, 0x80, 0x80));
        peintre.drawText(rect(), Qt::AlignCenter,
                         modele_.isEmpty()
                             ? QStringLiteral("Aucun modèle ouvert.\n"
                                              "« Nouveau modèle » en ouvre un, et un "
                                              "bloc glissé ici aussi.")
                             : QStringLiteral("« %1 » ne porte encore aucun bloc.\n"
                                              "Glissez-en un depuis la bibliothèque.")
                                   .arg(modele_));
        return;
    }

    const double basRetour = basDesRetours();

    peintre.setPen(QPen(kTrait, 1.2));
    peintre.setBrush(Qt::NoBrush);
    for (int k = 0; k < liens_.size(); ++k) {
        peintre.setPen(QPen(k == lienChoisi_ ? kChoix : kTrait,
                            k == lienChoisi_ ? 2.2 : 1.2));
        dessinerFil(peintre, liens_[k], basRetour);
    }
    // Le point de ramification d'un signal qui part vers plusieurs blocs.
    peintre.setPen(Qt::NoPen);
    peintre.setBrush(kTrait);
    const double rayon = qBound(2.0, 0.07 * echelle_, 4.5);
    for (const QPointF& j : jonctions()) peintre.drawEllipse(versEcran(j), rayon, rayon);
    peintre.setBrush(Qt::NoBrush);
    dessinerEtiquettes(peintre, basRetour);
    // Les connexions physiques : sans flèche, puisqu'elles n'ont pas de sens.
    for (int k = 0; k < connexions_.size(); ++k) {
        const QVector<QPointF> points = traceConnexion(connexions_[k]);
        if (points.isEmpty()) continue;
        peintre.setPen(QPen(k == connexionChoisie_ ? kChoix : kPhysique,
                            k == connexionChoisie_ ? 2.4 : 1.6));
        QPolygonF trace;
        for (const QPointF& p : points) trace << versEcran(p);
        peintre.drawPolyline(trace);
    }
    for (int k = 0; k < blocs_.size(); ++k)
        dessinerBloc(peintre, blocs_[k], choisis_.contains(k));
    // Les annotations de texte, par-dessus.
    for (int k = 0; k < annotations_.size(); ++k)
        if (!annotations_[k].zone) dessinerAnnotation(peintre, k);

    // Le rectangle qu'on trace pour choisir plusieurs blocs d'un coup.
    if (elastique_) {
        peintre.setPen(QPen(kChoix, 1.0, Qt::DashLine));
        QColor voile = kChoix;
        voile.setAlphaF(0.10);
        peintre.setBrush(voile);
        peintre.drawRect(QRectF(elastiqueDe_, elastiqueA_).normalized());
        peintre.setBrush(Qt::NoBrush);
    }
    // La sélection tracée reste, avec ses points de suspension : c'est de
    // là qu'on en fait une zone ou un sous-système.
    if (!actionCadre_.isNull()) {
        peintre.setPen(QPen(kChoix, 1.0, Qt::DashLine));
        peintre.setBrush(Qt::NoBrush);
        peintre.drawRect(actionCadre_);
        peintre.setPen(kChoix);
        peintre.drawText(QRectF(actionCadre_.right() + 2, actionCadre_.top() - 14, 24, 14),
                         Qt::AlignLeft | Qt::AlignVCenter, QStringLiteral("…"));
    }

    // Le fil qu'on est en train de tirer.
    if (filDepuis_ >= 0) {
        peintre.setPen(QPen(kChoix, 1.6, Qt::DashLine));
        peintre.drawLine(branche_ ? versEcran(brancheDepuis_)
                                  : versEcran(pointSortie(filDepuis_, filSortie_)),
                         filVers_);
    }
    if (physDepuis_ >= 0) {
        peintre.setPen(QPen(kPhysique, 1.6, Qt::DashLine));
        peintre.drawLine(versEcran(pointPhysique(physDepuis_, physCode_)), filVers_);
    }
}

// --- les gestes -----------------------------------------------------------

int ToileSimulink::blocSous(const QPointF& ecran) const {
    // Du dernier au premier : celui qui est dessiné par-dessus l'emporte.
    for (int k = blocs_.size() - 1; k >= 0; --k)
        if (cadreEcran(blocs_[k].cadre).contains(ecran)) return k;
    return -1;
}

// Le couloir des contre-réactions : sous le plus bas des blocs.
double ToileSimulink::basDesRetours() const {
    if (blocs_.isEmpty()) return 0;
    double basRetour = blocs_[0].cadre.bottom();
    for (const BlocToile& b : blocs_) basRetour = qMax(basRetour, b.cadre.bottom());
    return basRetour + hauteurType_ * 1.4;
}

int ToileSimulink::lienEntre(const QString& source, const QString& cible) const {
    for (int k = 0; k < liens_.size(); ++k) {
        const LienToile& l = liens_[k];
        if (l.source >= 1 && l.source <= blocs_.size() && l.cible >= 1 &&
            l.cible <= blocs_.size() && blocs_[l.source - 1].nom == source &&
            blocs_[l.cible - 1].nom == cible)
            return k;
    }
    return -1;
}

QPointF ToileSimulink::pointSurLien(int lien) const {
    if (lien < 0 || lien >= liens_.size()) return QPointF();
    const QVector<QPointF> points = traceLien(liens_[lien], basDesRetours());
    QPointF milieu;
    double plusLong = -1;
    for (int i = 1; i < points.size(); ++i) {
        const double l = std::hypot(points[i].x() - points[i - 1].x(),
                                    points[i].y() - points[i - 1].y());
        if (l > plusLong) {
            plusLong = l;
            milieu = (points[i] + points[i - 1]) / 2;
        }
    }
    return plusLong < 0 ? QPointF() : versEcran(milieu);
}

namespace {
// Vrai quand P est sur la ligne brisée POINTS, à EPS près.
bool surLeTrace(const QPointF& p, const QVector<QPointF>& points, double eps = 1e-7) {
    for (int i = 1; i < points.size(); ++i) {
        const QPointF a = points[i - 1], b = points[i];
        const QPointF ab = b - a;
        const double n2 = ab.x() * ab.x() + ab.y() * ab.y();
        double t = n2 > 0 ? ((p.x() - a.x()) * ab.x() + (p.y() - a.y()) * ab.y()) / n2 : 0;
        t = qBound(0.0, t, 1.0);
        const QPointF q = a + ab * t;
        if (std::hypot(p.x() - q.x(), p.y() - q.y()) <= eps) return true;
    }
    return false;
}

// L'abscisse curviligne de P le long de POINTS (P supposé dessus).
double abscisse(const QPointF& p, const QVector<QPointF>& points) {
    double parcouru = 0;
    for (int i = 1; i < points.size(); ++i) {
        const QVector<QPointF> segment = {points[i - 1], points[i]};
        if (surLeTrace(p, segment))
            return parcouru + std::hypot(p.x() - points[i - 1].x(), p.y() - points[i - 1].y());
        parcouru += std::hypot(points[i].x() - points[i - 1].x(),
                               points[i].y() - points[i - 1].y());
    }
    return -1;
}
}  // namespace

// Les fils d'un même signal partent tous du même port et se superposent
// jusqu'à ce qu'ils se séparent : c'est là que Simulink dessine le point de
// ramification. Chaque branche se compare au fil de la première
// destination ; le point est le dernier qu'elles ont en commun en partant
// du port, et il est toujours un sommet de l'un des deux tracés.
QVector<QPointF> ToileSimulink::jonctions() const {
    QVector<QPointF> points;
    const double basRetour = basDesRetours();
    for (int k = 0; k < liens_.size(); ++k) {
        int premier = -1;
        for (int j = 0; j < k && premier < 0; ++j)
            if (liens_[j].source == liens_[k].source && liens_[j].sortie == liens_[k].sortie)
                premier = j;
        if (premier < 0) continue;
        const QVector<QPointF> ref = traceLien(liens_[premier], basRetour);
        const QVector<QPointF> autre = traceLien(liens_[k], basRetour);
        if (ref.size() < 2 || autre.size() < 2) continue;
        // Les sommets des deux tracés qui sont sur celui de la branche,
        // rangés le long de la branche.
        QVector<QPair<double, QPointF>> candidats;
        for (const QVector<QPointF>* trace : {&ref, &autre})
            for (const QPointF& p : *trace)
                if (surLeTrace(p, autre)) candidats.push_back({abscisse(p, autre), p});
        std::sort(candidats.begin(), candidats.end(),
                  [](const QPair<double, QPointF>& a, const QPair<double, QPointF>& b) {
                      return a.first < b.first;
                  });
        QPointF commun = autre.first();
        for (int i = 1; i < candidats.size(); ++i) {
            const QPointF a = candidats[i - 1].second, b = candidats[i].second;
            // Le morceau de la branche entre deux candidats est commun aux
            // deux fils si son milieu l'est, et ses deux bouts.
            if (!surLeTrace(b, ref) || !surLeTrace((a + b) / 2, ref)) break;
            commun = b;
        }
        if (std::hypot(commun.x() - autre.first().x(), commun.y() - autre.first().y()) > 1e-7 &&
            std::hypot(commun.x() - autre.last().x(), commun.y() - autre.last().y()) > 1e-7)
            points.push_back(commun);
    }
    return points;
}

int ToileSimulink::lienSous(const QPointF& ecran) const {
    const double basRetour = basDesRetours();
    const QPointF schema = versSchema(ecran);
    const double tolerance = 6.0 / echelle_;
    for (int k = 0; k < liens_.size(); ++k) {
        const QVector<QPointF> points = traceLien(liens_[k], basRetour);
        for (int i = 1; i < points.size(); ++i) {
            const QPointF a = points[i - 1], b = points[i];
            // Les segments sont horizontaux ou verticaux : la distance se
            // mesure sans racine carrée.
            const bool dedansX = schema.x() >= qMin(a.x(), b.x()) - tolerance &&
                                 schema.x() <= qMax(a.x(), b.x()) + tolerance;
            const bool dedansY = schema.y() >= qMin(a.y(), b.y()) - tolerance &&
                                 schema.y() <= qMax(a.y(), b.y()) + tolerance;
            if (!dedansX || !dedansY) continue;
            const double ecart = std::fabs(a.x() - b.x()) < 1e-9
                                     ? std::fabs(schema.x() - a.x())
                                     : std::fabs(schema.y() - a.y());
            if (ecart <= tolerance) return k;
        }
    }
    return -1;
}

// Le port le plus proche du point visé, sur le bord qui le porte : un
// bloc tourné a ses ports en haut ou en bas, et c'est alors l'abscisse qui
// départage.
static int portLePlusProche(const QRectF& r, Bord bord, int nombre, int total,
                            const QPointF& schema) {
    if (nombre <= 1) return 1;
    int meilleur = 1;
    double plusPres = 1e300;
    for (int k = 1; k <= nombre; ++k) {
        const QPointF p = pointDuBord(r, bord, k, total);
        const double d = (bord == Bord::Gauche || bord == Bord::Droite)
                             ? std::fabs(p.y() - schema.y())
                             : std::fabs(p.x() - schema.x());
        if (d < plusPres) {
            plusPres = d;
            meilleur = k;
        }
    }
    return meilleur;
}

int ToileSimulink::sortieVisee(int bloc, const QPointF& ecran) const {
    const BlocToile& b = blocs_[bloc];
    return portLePlusProche(b.cadre, bordDesSorties(b.orientation), b.sorties,
                            b.sorties + b.physD, versSchema(ecran));
}

int ToileSimulink::portVise(int bloc, const QPointF& ecran) const {
    const BlocToile& b = blocs_[bloc];
    const int entrees = entreesDe(bloc);
    return portLePlusProche(b.cadre, bordDesEntrees(b.orientation), entrees,
                            qMax(0, entrees) + b.physG, versSchema(ecran));
}

void ToileSimulink::mousePressEvent(QMouseEvent* evenement) {
    setFocus();
    const QPointF ecran = evenement->position();
    const int sous = blocSous(ecran);
    droitApresBranche_ = false;
    if (evenement->button() == Qt::RightButton && sous < 0) {
        // Un clic droit sur un fil : glisser tire une branche, comme dans
        // Simulink ; relâcher sur place ouvre le menu du fil.
        const int lien = lienSous(ecran);
        if (lien >= 0) {
            droitLien_ = lien;
            droitDepart_ = ecran;
            droitGlisse_ = false;
            droitMenuDiffere_ = false;
            evenement->accept();
            return;
        }
    }
    if (evenement->button() != Qt::LeftButton) {
        QWidget::mousePressEvent(evenement);
        return;
    }
    const bool ctrl = evenement->modifiers().testFlag(Qt::ControlModifier);
    const bool ajoute = ctrl || evenement->modifiers().testFlag(Qt::ShiftModifier);
    // La sélection tracée : ses points de suspension ouvrent la barre
    // d'actions ; un clic dedans, sur le vide et rien n'étant choisi, crée
    // l'option en tête, la zone.
    if (!actionCadre_.isNull()) {
        const QRectF cadre = actionCadre_;
        const QRectF suspension(cadre.right() + 2, cadre.top() - 14, 24, 14);
        if (suspension.contains(ecran)) {
            QMenu* menu = menuDeSelection(this);
            menu->setAttribute(Qt::WA_DeleteOnClose);
            menu->popup(mapToGlobal(ecran.toPoint()));
            return;
        }
        actionCadre_ = QRectF();
        update();
        if (!ajoute && cadre.contains(ecran) && choisis_.isEmpty() && sous < 0 &&
            annotationSous(ecran) < 0) {
            creerZone(cadre);
            return;
        }
    }
    // Ctrl+glisser un fil en tire une branche.
    if (ctrl && sous < 0) {
        const int lien = lienSous(ecran);
        if (lien >= 0) {
            commencerBranche(lien, ecran);
            return;
        }
    }
    // Un clic sur le nom d'un bloc le renomme.
    if (!ajoute && sous < 0) {
        const int nomme = nomSous(ecran);
        if (nomme >= 0) {
            commencerRenommage(blocs_[nomme].nom);
            return;
        }
    }
    // Une annotation, ou le bord d'une zone : on la prend, pour la
    // déplacer ; Alt laisse dans la zone ce qu'elle contient.
    if (!ajoute && sous < 0) {
        const int annotation = annotationSous(ecran);
        if (annotation >= 0) {
            prendreAnnotation(annotation, ecran,
                              evenement->modifiers().testFlag(Qt::AltModifier));
            return;
        }
    }
    annotChoisie_ = -1;
    // Des blocs choisis, puis Ctrl+clic sur un autre : on les y relie.
    if (ctrl && sous >= 0 && !choisis_.isEmpty() && !choisis_.contains(sous)) {
        relierAuChoix(sous);
        return;
    }
    // Un port physique pris : on tire une connexion. Il est à cheval sur
    // le bord, si bien qu'on le cherche avant le bloc.
    int code = 0;
    const int porteur = ajoute ? -1 : portPhysiqueSous(ecran, qMax(7.0, 0.16 * echelle_), code);
    if (porteur >= 0) {
        physDepuis_ = porteur;
        physCode_ = code;
        filVers_ = ecran;
        connexionChoisie_ = -1;
        lienChoisi_ = -1;
        emit etatChange(QStringLiteral("Tirez jusqu'à un autre port physique."));
        update();
        return;
    }
    if (sous >= 0) {
        // Ctrl ou Maj ajoute au lot, comme partout ailleurs ; un clic nu
        // sur un bloc déjà du lot le garde, pour qu'on puisse déplacer
        // plusieurs blocs en en prenant un.
        if (ajoute) {
            if (choisis_.contains(sous)) choisis_.removeAll(sous);
            else choisis_.push_back(sous);
        } else if (!choisis_.contains(sous)) {
            choisis_ = {sous};
        }
        lienChoisi_ = -1;
        // Près du bord des sorties, on tire un fil ; ailleurs, on déplace
        // le bloc. C'est le geste de Simulink, et il évite un mode à choisir.
        if (!ajoute && blocs_[sous].sorties > 0 && presDesSorties(sous, ecran)) {
            filDepuis_ = sous;
            filSortie_ = sortieVisee(sous, ecran);
            filVers_ = ecran;
            emit etatChange(QStringLiteral("Tirez jusqu'à l'entrée d'un bloc."));
        } else if (!ajoute) {
            saisi_ = sous;
            saisiDepart_ = versSchema(ecran);
            saisiCadres_.clear();
            for (int k : choisis_) saisiCadres_.push_back(blocs_[k].cadre);
            deplacementFait_ = false;
        }
        annoncerChoix();
        update();
        return;
    }
    if (!ajoute) choisis_.clear();
    lienChoisi_ = lienSous(ecran);
    // Pendant une simulation, un clic sur un fil pose ou ôte son étiquette
    // de valeur (« During simulation, by default, clicking a signal line
    // adds or removes the port value label »).
    if (simulationEnCours_ && lienChoisi_ >= 0 && !ajoute) basculerEtiquette(lienChoisi_);
    connexionChoisie_ = lienChoisi_ < 0 ? connexionSous(ecran) : -1;
    if (lienChoisi_ < 0 && connexionChoisie_ < 0) {
        // Sur le vide : on trace un rectangle, et ce qu'il touche est pris.
        elastique_ = true;
        elastiqueDe_ = ecran;
        elastiqueA_ = ecran;
    }
    annoncerChoix();
    update();
}

void ToileSimulink::mouseMoveEvent(QMouseEvent* evenement) {
    const QPointF ecran = evenement->position();
    if (droitLien_ >= 0 && !droitGlisse_ &&
        evenement->buttons().testFlag(Qt::RightButton) &&
        (ecran - droitDepart_).manhattanLength() >= 4) {
        droitGlisse_ = true;
        commencerBranche(droitLien_, droitDepart_);
    }
    if (physDepuis_ >= 0) {
        filVers_ = ecran;
        update();
        return;
    }
    if (filDepuis_ >= 0) {
        filVers_ = ecran;
        update();
        return;
    }
    if (annotSaisie_ >= 0) {
        const QPointF ecart = versSchema(ecran) - annotDepart_;
        for (int i = 0; i < emporteesAnnot_.size(); ++i)
            annotations_[emporteesAnnot_[i]].cadre = emporteesCadres_[i].translated(ecart);
        for (int i = 0; i < emportesBlocs_.size(); ++i)
            blocs_[emportesBlocs_[i]].cadre = emportesCadres_[i].translated(ecart);
        if (!qFuzzyIsNull(ecart.x()) || !qFuzzyIsNull(ecart.y())) annotBougee_ = true;
        update();
        return;
    }
    if (saisi_ >= 0) {
        const QPointF maintenant = versSchema(ecran);
        const QPointF ecart = maintenant - saisiDepart_;
        for (int i = 0; i < choisis_.size() && i < saisiCadres_.size(); ++i)
            blocs_[choisis_[i]].cadre = saisiCadres_[i].translated(ecart);
        // Seul un deplacement reel compte. Un clic qui ne bouge pas d'un
        // pixel emettait pourtant sa POSITION : le modele etait recrit
        // pour rien, la pile d'annulation grossissait d'un etat
        // identique, et la commande qui suivait le clic se perdait, la
        // console la refusant pendant ce calcul inutile.
        if (!qFuzzyIsNull(ecart.x()) || !qFuzzyIsNull(ecart.y()))
            deplacementFait_ = true;
        update();
        return;
    }
    if (elastique_) {
        elastiqueA_ = ecran;
        update();
        return;
    }
    // Le curseur dit ce qu'un clic ferait : c'est ce qui rend le bord
    // droit d'un bloc découvrable sans avoir à le lire quelque part.
    const int sous = blocSous(ecran);
    if (sous >= 0) {
        setCursor(blocs_[sous].sorties > 0 && presDesSorties(sous, ecran) ? Qt::CrossCursor
                                                                         : Qt::SizeAllCursor);
    } else if (annotationSous(ecran) >= 0) {
        setCursor(Qt::SizeAllCursor);
    } else if (nomSous(ecran) >= 0) {
        setCursor(Qt::IBeamCursor);
    } else {
        setCursor(Qt::ArrowCursor);
    }
    QWidget::mouseMoveEvent(evenement);
}

void ToileSimulink::mouseReleaseEvent(QMouseEvent* evenement) {
    const QPointF ecran = evenement->position();
    if (physDepuis_ >= 0) {
        const int depuis = physDepuis_;
        const int codeDepuis = physCode_;
        physDepuis_ = -1;
        update();
        int code = 0;
        int cible = portPhysiqueSous(ecran, qMax(10.0, 0.3 * echelle_), code);
        if (cible == depuis && code == codeDepuis) cible = -1;
        if (cible < 0) {
            emit etatChange(QStringLiteral("La connexion n'aboutit à aucun port physique."));
            return;
        }
        emit connexionDemandee(nomPortPhysique(depuis, codeDepuis),
                               nomPortPhysique(cible, code));
        return;
    }
    if (evenement->button() == Qt::RightButton && droitLien_ >= 0) {
        const int lien = droitLien_;
        droitLien_ = -1;
        if (droitGlisse_) {
            droitApresBranche_ = true;
            terminerFil(ecran);
        } else if (droitMenuDiffere_ && lien < liens_.size()) {
            lienChoisi_ = lien;
            choisis_.clear();
            update();
            QMenu* menu = menuDuLien(lien, this);
            menu->setAttribute(Qt::WA_DeleteOnClose);
            menu->popup(evenement->globalPosition().toPoint());
        }
        droitMenuDiffere_ = false;
        droitGlisse_ = false;
        return;
    }
    if (filDepuis_ >= 0) {
        terminerFil(ecran);
        return;
    }
    if (annotSaisie_ >= 0) {
        annotSaisie_ = -1;
        if (annotBougee_) {
            QVector<int> ids;
            QVector<QRectF> cadres;
            for (int k : emporteesAnnot_) {
                ids << annotations_[k].id;
                cadres << annotations_[k].cadre;
            }
            QStringList noms;
            QVector<QRectF> places;
            for (int k : emportesBlocs_) {
                noms << blocs_[k].nom;
                places << blocs_[k].cadre;
            }
            emit annotationsDeplacees(ids, cadres, noms, places);
        }
        annotBougee_ = false;
        return;
    }
    if (saisi_ >= 0) {
        saisi_ = -1;
        if (deplacementFait_) {
            QStringList noms;
            QVector<QRectF> places;
            for (int k : choisis_) {
                noms << blocs_[k].nom;
                places << blocs_[k].cadre;
            }
            emit blocsDeplaces(noms, places);
        }
        deplacementFait_ = false;
        return;
    }
    if (elastique_) {
        elastique_ = false;
        const QRectF pris = QRectF(elastiqueDe_, elastiqueA_).normalized();
        // Un rectangle d'un pixel est un clic, non une sélection : sans
        // ce garde-fou, cliquer sur le vide prendrait ce qui est dessous.
        if (pris.width() > 3 && pris.height() > 3) {
            for (int k = 0; k < blocs_.size(); ++k)
                if (pris.intersects(cadreEcran(blocs_[k].cadre)) &&
                    !choisis_.contains(k))
                    choisis_.push_back(k);
            // Le cadre reste, avec ses points de suspension : la barre
            // d'actions de Simulink, d'où l'on crée une zone.
            actionCadre_ = pris;
        }
        std::sort(choisis_.begin(), choisis_.end());
        annoncerChoix();
        update();
        return;
    }
    QWidget::mouseReleaseEvent(evenement);
}

void ToileSimulink::terminerFil(const QPointF& ecran) {
    const int cible = blocSous(ecran);
    const int depuis = filDepuis_;
    filDepuis_ = -1;
    branche_ = false;
    update();
    if (depuis < 0 || depuis >= blocs_.size()) return;
    if (cible < 0 || cible == depuis) {
        emit etatChange(QStringLiteral("Le fil n'aboutit nulle part."));
        return;
    }
    if (entreesDe(cible) == 0) {
        emit etatChange(QStringLiteral("« %1 » est une source : elle n'a pas "
                                       "d'entrée.").arg(blocs_[cible].nom));
        return;
    }
    emit lienDemande(blocs_[depuis].nom, blocs_[cible].nom, portVise(cible, ecran),
                     filSortie_);
}

// Une branche porte le signal du fil qu'on a pris : sa source, et le port
// de sortie d'où il part. Elle se dessine depuis le point pris.
void ToileSimulink::commencerBranche(int lien, const QPointF& ecran) {
    if (lien < 0 || lien >= liens_.size()) return;
    const LienToile& l = liens_[lien];
    if (l.source < 1 || l.source > blocs_.size()) return;
    filDepuis_ = l.source - 1;
    filSortie_ = l.sortie;
    branche_ = true;
    brancheDepuis_ = versSchema(ecran);
    filVers_ = ecran;
    choisis_.clear();
    lienChoisi_ = lien;
    emit etatChange(QStringLiteral("Branche du signal de « %1 » : tirez jusqu'à l'entrée "
                                   "d'un bloc.").arg(blocs_[filDepuis_].nom));
    update();
}

// Les blocs choisis se relient au bloc CIBLE : chacun par sa première
// sortie libre (la première s'il n'en a pas), sur la première entrée
// libre de CIBLE, dans l'ordre où on les a choisis. CIBLE devient le choix,
// si bien qu'un second Ctrl+clic prolonge la chaîne.
void ToileSimulink::relierAuChoix(int cible) {
    const int entrees = entreesDe(cible);
    if (entrees <= 0) {
        emit etatChange(QStringLiteral("« %1 » est une source : elle n'a pas "
                                       "d'entrée.").arg(blocs_[cible].nom));
        return;
    }
    QVector<bool> prise(entrees + 1, false);
    for (const LienToile& l : liens_)
        if (l.cible - 1 == cible && l.port >= 1 && l.port <= entrees) prise[l.port] = true;
    QStringList sources;
    QVector<int> ports, sorties;
    int prochaine = 1;
    for (int k : choisis_) {
        if (k == cible || k < 0 || k >= blocs_.size() || blocs_[k].sorties <= 0) continue;
        bool dejaRelie = false;
        for (const LienToile& l : liens_)
            dejaRelie = dejaRelie || (l.source - 1 == k && l.cible - 1 == cible);
        if (dejaRelie) continue;
        while (prochaine <= entrees && prise[prochaine]) ++prochaine;
        if (prochaine > entrees) break;
        int sortie = 1;
        for (int s = 1; s <= blocs_[k].sorties; ++s) {
            bool occupee = false;
            for (const LienToile& l : liens_)
                occupee = occupee || (l.source - 1 == k && l.sortie == s);
            if (!occupee) {
                sortie = s;
                break;
            }
        }
        sources << blocs_[k].nom;
        ports << prochaine;
        sorties << sortie;
        prise[prochaine] = true;
    }
    choisis_ = {cible};
    lienChoisi_ = -1;
    update();
    if (sources.isEmpty()) {
        emit etatChange(QStringLiteral("Rien à relier : « %1 » n'a plus d'entrée libre, "
                                       "ou les blocs choisis y sont déjà reliés.")
                            .arg(blocs_[cible].nom));
        return;
    }
    emit liensDemandes(sources, blocs_[cible].nom, ports, sorties);
}

void ToileSimulink::mouseDoubleClickEvent(QMouseEvent* evenement) {
    const int sous = blocSous(evenement->position());
    if (sous >= 0) {
        choisis_ = {sous};
        update();
        emit blocOuvert(blocs_[sous].nom);
        return;
    }
    const int nomme = nomSous(evenement->position());
    if (nomme >= 0) {
        commencerRenommage(blocs_[nomme].nom);
        return;
    }
    // Une annotation, ou le titre d'une zone : on en retape le texte.
    const int annotation = annotationSous(evenement->position());
    if (annotation >= 0) {
        annotSaisie_ = -1;
        commencerEdition(annotations_[annotation].id);
        return;
    }
    if (lienSous(evenement->position()) < 0 && connexionSous(evenement->position()) < 0) {
        elastique_ = false;
        update();
        emit insertionRapideDemandee(versSchema(evenement->position()),
                                     evenement->globalPosition().toPoint());
        return;
    }
    QWidget::mouseDoubleClickEvent(evenement);
}

void ToileSimulink::keyPressEvent(QKeyEvent* evenement) {
    if (evenement->matches(QKeySequence::Undo)) {
        emit annulationDemandee();
        return;
    }
    if (evenement->matches(QKeySequence::Redo)) {
        emit retablissementDemande();
        return;
    }
    // Ctrl+R tourne, Ctrl+I retourne : les raccourcis de Simulink.
    if (evenement->modifiers() == Qt::ControlModifier &&
        (evenement->key() == Qt::Key_R || evenement->key() == Qt::Key_I)) {
        if (!choisis_.isEmpty()) {
            if (evenement->key() == Qt::Key_R) emit rotationDemandee(blocsChoisis());
            else emit retournementDemande(blocsChoisis());
        }
        return;
    }
    // Ctrl+G : un sous-système à partir de la sélection.
    if (evenement->modifiers() == Qt::ControlModifier && evenement->key() == Qt::Key_G) {
        if (!choisis_.isEmpty()) emit sousSystemeDemande(blocsChoisis());
        return;
    }
    // F2 : renommer le bloc choisi.
    if (evenement->key() == Qt::Key_F2 && evenement->modifiers() == Qt::NoModifier) {
        if (choisis_.size() == 1) commencerRenommage(blocChoisi());
        else if (choisis_.isEmpty() && annotChoisie_ >= 0)
            commencerEdition(annotations_[annotChoisie_].id);
        return;
    }
    // Entrée sur une sélection tracée vide : l'option en tête, la zone.
    if ((evenement->key() == Qt::Key_Return || evenement->key() == Qt::Key_Enter) &&
        !actionCadre_.isNull() && choisis_.isEmpty()) {
        creerZone(actionCadre_);
        return;
    }
    if (evenement->matches(QKeySequence::Copy) || evenement->matches(QKeySequence::Cut)) {
        if (!choisis_.isEmpty()) {
            if (evenement->matches(QKeySequence::Copy)) emit copieDemandee(blocsChoisis());
            else emit coupeDemandee(blocsChoisis());
        }
        return;
    }
    if (evenement->matches(QKeySequence::Paste)) {
        emit collageDemande();
        return;
    }
    if (evenement->matches(QKeySequence::SelectAll)) {
        choisis_.clear();
        for (int k = 0; k < blocs_.size(); ++k) choisis_.push_back(k);
        lienChoisi_ = -1;
        annoncerChoix();
        update();
        return;
    }
    if (evenement->key() == Qt::Key_Delete || evenement->key() == Qt::Key_Backspace) {
        // Une zone choisie seule part sans ce qu'elle contient.
        if (choisis_.isEmpty() && annotChoisie_ >= 0 && annotChoisie_ < annotations_.size()) {
            emit annotationSupprimee(annotations_[annotChoisie_].id);
            return;
        }
        if (!choisis_.isEmpty()) {
            emit blocsSupprimes(blocsChoisis());
            return;
        }
        if (connexionChoisie_ >= 0 && connexionChoisie_ < connexions_.size()) {
            const ConnexionToile& c = connexions_[connexionChoisie_];
            if (c.a >= 1 && c.a <= blocs_.size() && c.b >= 1 && c.b <= blocs_.size())
                emit connexionSupprimee(nomPortPhysique(c.a - 1, c.pa),
                                        nomPortPhysique(c.b - 1, c.pb));
            return;
        }
        if (lienChoisi_ >= 0 && lienChoisi_ < liens_.size()) {
            const LienToile& l = liens_[lienChoisi_];
            if (l.source >= 1 && l.source <= blocs_.size() && l.cible >= 1 &&
                l.cible <= blocs_.size())
                emit lienSupprime(blocs_[l.source - 1].nom, blocs_[l.cible - 1].nom,
                                  l.port, l.sortie);
            return;
        }
    }
    if (evenement->key() == Qt::Key_Escape) {
        choisis_.clear();
        lienChoisi_ = -1;
        connexionChoisie_ = -1;
        physDepuis_ = -1;
        filDepuis_ = -1;
        branche_ = false;
        droitLien_ = -1;
        elastique_ = false;
        annotChoisie_ = -1;
        annotSaisie_ = -1;
        actionCadre_ = QRectF();
        update();
        annoncerChoix();
        return;
    }
    QWidget::keyPressEvent(evenement);
}

void ToileSimulink::dragEnterEvent(QDragEnterEvent* evenement) {
    // Ce qui vient de la bibliothèque : Qt y met le texte de l'entrée.
    if (evenement->mimeData()->hasText() ||
        evenement->mimeData()->hasFormat(
            QStringLiteral("application/x-qabstractitemmodeldatalist")))
        evenement->acceptProposedAction();
}

void ToileSimulink::dropEvent(QDropEvent* evenement) {
    emit blocDepose(versSchema(evenement->position()));
    evenement->acceptProposedAction();
}

// --- les annotations et les zones -------------------------------------------

void ToileSimulink::preparerChamp() {
    if (champNom_) return;
    champNom_ = new QLineEdit(this);
    champNom_->setObjectName(QStringLiteral("renommageBloc"));
    connect(champNom_, &QLineEdit::returnPressed, this, &ToileSimulink::validerRenommage);
    connect(champNom_, &QLineEdit::editingFinished, this, &ToileSimulink::validerRenommage);
    champNom_->installEventFilter(this);
}

QVector<int> ToileSimulink::numerosAnnotations() const {
    QVector<int> ids;
    for (const AnnotationToile& a : annotations_) ids << a.id;
    return ids;
}

int ToileSimulink::rangAnnotation(int id) const {
    for (int k = 0; k < annotations_.size(); ++k)
        if (annotations_[k].id == id) return k;
    return -1;
}

QRectF ToileSimulink::cadreAnnotationEcran(int id) const {
    const int k = rangAnnotation(id);
    return k < 0 ? QRectF() : cadreAnnotation(k);
}

int ToileSimulink::annotationChoisie() const {
    return (annotChoisie_ >= 0 && annotChoisie_ < annotations_.size())
               ? annotations_[annotChoisie_].id
               : 0;
}

// Le cadre d'une annotation à l'écran : celui que porte le modèle, élargi
// à son texte quand le texte déborde. Pour une zone, le cadre seul.
QRectF ToileSimulink::cadreAnnotation(int k) const {
    const AnnotationToile& a = annotations_[k];
    const QRectF r = cadreEcran(a.cadre);
    if (a.zone || a.texte.isEmpty()) return r;
    const QFontMetricsF mesure(policeAnnotation(font(), echelle_));
    const QRectF texte = mesure.boundingRect(QRectF(r.topLeft(), QSizeF(1e5, 1e5)),
                                             Qt::AlignLeft | Qt::AlignTop, a.texte);
    return r.united(texte);
}

// Le titre d'une zone : une bande en haut, où le texte s'écrit à gauche.
QRectF ToileSimulink::bandeauZone(int k) const {
    const QRectF r = cadreEcran(annotations_[k].cadre);
    const double h = QFontMetricsF(policeAnnotation(font(), echelle_)).height() + 4;
    return QRectF(r.left(), r.top(), r.width(), qMin(h, r.height()));
}

// Ce qu'on prend sous la souris : une annotation de texte n'importe où sur
// elle ; une zone par son bord ou son titre seulement, puisque son dedans
// est de la toile où l'on pose et où l'on trace des sélections.
int ToileSimulink::annotationSous(const QPointF& ecran) const {
    for (int k = annotations_.size() - 1; k >= 0; --k)
        if (!annotations_[k].zone && cadreAnnotation(k).adjusted(-2, -2, 2, 2).contains(ecran))
            return k;
    for (int k = annotations_.size() - 1; k >= 0; --k) {
        if (!annotations_[k].zone) continue;
        const QRectF r = cadreEcran(annotations_[k].cadre);
        const bool surLeBord =
            r.adjusted(-5, -5, 5, 5).contains(ecran) && !r.adjusted(5, 5, -5, -5).contains(ecran);
        if (surLeBord || bandeauZone(k).contains(ecran)) return k;
    }
    return -1;
}

void ToileSimulink::dessinerAnnotation(QPainter& peintre, int k) const {
    const AnnotationToile& a = annotations_[k];
    const bool choisie = (k == annotChoisie_);
    const QFont avant = peintre.font();
    peintre.setFont(policeAnnotation(font(), echelle_));
    if (a.zone) {
        const QRectF r = cadreEcran(a.cadre);
        peintre.setPen(QPen(choisie ? kChoix : kBordZone, choisie ? 2.0 : 1.0));
        peintre.setBrush(kFondZone);
        peintre.drawRect(r);
        peintre.setBrush(Qt::NoBrush);
        if (!a.texte.isEmpty()) {
            peintre.setPen(kTitreZone);
            peintre.drawText(bandeauZone(k).adjusted(4, 2, -4, 0),
                             Qt::AlignLeft | Qt::AlignTop | Qt::TextSingleLine, a.texte);
        }
    } else {
        const QRectF r = cadreAnnotation(k);
        Qt::Alignment sens = Qt::AlignLeft;
        if (a.alignement == QLatin1String("center")) sens = Qt::AlignHCenter;
        else if (a.alignement == QLatin1String("right")) sens = Qt::AlignRight;
        peintre.setPen(kTrait);
        peintre.drawText(r, sens | Qt::AlignTop, a.texte);
        if (choisie || a.texte.isEmpty()) {
            peintre.setPen(QPen(choisie ? kChoix : kGrille.darker(130), 1.0, Qt::DashLine));
            peintre.drawRect(r.adjusted(-2, -2, 2, 2));
        }
    }
    peintre.setFont(avant);
}

// Prendre une annotation : elle devient le choix, et on la déplace en
// glissant. Une zone emporte ce qu'elle contient, blocs et annotations,
// sauf avec Alt (SEULE) ; un clic sur le titre d'une zone déjà choisie en
// retape le texte.
void ToileSimulink::prendreAnnotation(int k, const QPointF& ecran, bool seule) {
    const AnnotationToile& a = annotations_[k];
    if (k == annotChoisie_ && a.zone && bandeauZone(k).contains(ecran)) {
        commencerEdition(a.id);
        return;
    }
    annotChoisie_ = k;
    choisis_.clear();
    lienChoisi_ = -1;
    connexionChoisie_ = -1;
    annotSaisie_ = k;
    annotDepart_ = versSchema(ecran);
    annotBougee_ = false;
    emporteesAnnot_ = {k};
    emporteesCadres_ = {a.cadre};
    emportesBlocs_.clear();
    emportesCadres_.clear();
    if (a.zone && !seule) {
        for (int j = 0; j < blocs_.size(); ++j)
            if (a.cadre.contains(blocs_[j].cadre)) {
                emportesBlocs_ << j;
                emportesCadres_ << blocs_[j].cadre;
            }
        for (int j = 0; j < annotations_.size(); ++j)
            if (j != k && a.cadre.contains(annotations_[j].cadre)) {
                emporteesAnnot_ << j;
                emporteesCadres_ << annotations_[j].cadre;
            }
    }
    emit choixChange();
    emit etatChange(a.zone ? QStringLiteral("Zone choisie. Glissez son bord pour la déplacer "
                                            "avec ce qu'elle contient (Alt : elle seule), "
                                            "cliquez son titre pour le changer, « Suppr » "
                                            "l'enlève sans son contenu.")
                           : QStringLiteral("Annotation choisie. Glissez-la pour la déplacer, "
                                            "double-cliquez pour en changer le texte, "
                                            "« Suppr » l'enlève."));
    update();
}

void ToileSimulink::commencerEdition(int id) {
    const int k = rangAnnotation(id);
    if (k < 0) return;
    preparerChamp();
    renomme_.clear();
    choisis_.clear();
    annotChoisie_ = k;
    annotEditee_ = id;
    const AnnotationToile& a = annotations_[k];
    const QRectF r = a.zone ? bandeauZone(k) : cadreAnnotation(k);
    const double l = qMax(r.width(), 160.0);
    champNom_->setAlignment(Qt::AlignLeft);
    champNom_->setGeometry(QRectF(r.left(), r.top() - 3, l, qMax(r.height(), 18.0) + 6).toRect());
    champNom_->setText(a.texte);
    champNom_->selectAll();
    champNom_->show();
    champNom_->setFocus();
    emit etatChange(a.zone ? QStringLiteral("Tapez le titre de la zone, Entrée pour le garder.")
                           : QStringLiteral("Tapez le texte de l'annotation, Entrée pour le "
                                            "garder, Échap pour renoncer."));
    update();
}

// La barre d'actions d'une sélection tracée : une zone, et, si des blocs
// sont pris, un sous-système.
QMenu* ToileSimulink::menuDeSelection(QWidget* parent) {
    auto* menu = new QMenu(parent);
    menu->setObjectName(QStringLiteral("actionsSelection"));
    const QRectF cadre = actionCadre_;
    if (choisis_.isEmpty()) {
        menu->addAction(QStringLiteral("Zone"), this, [this, cadre] { creerZone(cadre); });
    } else {
        menu->addAction(QStringLiteral("Créer une zone"), this,
                        [this, cadre] { creerZone(cadre); });
        const QStringList noms = blocsChoisis();
        menu->addAction(QStringLiteral("Créer un sous-système\tCtrl+G"), this, [this, noms] {
            actionCadre_ = QRectF();
            update();
            emit sousSystemeDemande(noms);
        });
    }
    return menu;
}

void ToileSimulink::creerZone(const QRectF& cadre) {
    QRectF zone(versSchema(cadre.topLeft()), versSchema(cadre.bottomRight()));
    // Ce qu'on a pris y entre en entier, nom du bloc compris.
    for (int k : choisis_)
        if (k >= 0 && k < blocs_.size())
            zone = zone.united(blocs_[k].cadre.adjusted(-0.3, -0.6, 0.3, 0.6));
    actionCadre_ = QRectF();
    attendreTexte();
    update();
    emit zoneDemandee(zone);
}

void ToileSimulink::attendreTexte() {
    idsAvantZone_ = numerosAnnotations();
    titreAttendu_ = true;
}

// --- les valeurs des ports ----------------------------------------------------

QString ToileSimulink::portDuLien(int lien) const {
    if (lien < 0 || lien >= liens_.size()) return QString();
    const LienToile& l = liens_[lien];
    if (l.source < 1 || l.source > blocs_.size()) return QString();
    return QStringLiteral("%1:%2").arg(blocs_[l.source - 1].nom).arg(l.sortie);
}

// Les valeurs arrivent avec chaque schéma. Une simulation qui a avancé
// donne une valeur aux étiquettes qui n'en avaient pas encore. C'est le
// compte de ses avancées qui le dit, et non l'instant : le premier pas
// s'arrête à l'instant initial, T=0 comme avant lui.
void ToileSimulink::definirValeurs(const QMap<QString, QString>& valeurs, bool simulation,
                                   int course, int avancees) {
    const QPair<int, int> etape = simulation ? qMakePair(course, avancees) : qMakePair(0, 0);
    if (etape != etapeValeurs_) sansDonnee_.clear();
    if (!simulation) {
        // Sans simulation, une étiquette attend la prochaine.
        sansDonnee_ = etiquettes_;
    }
    valeurs_ = valeurs;
    simulationEnCours_ = simulation;
    etapeValeurs_ = etape;
    update();
}

// Une étiquette posée montre « pas encore de donnée » jusqu'à ce que la
// simulation avance (« the label initially shows no data yet ») ; ôtée,
// elle ne garde rien.
void ToileSimulink::basculerEtiquette(int lien) {
    const QString port = portDuLien(lien);
    if (port.isEmpty()) return;
    if (etiquettes_.contains(port)) {
        etiquettes_.removeAll(port);
        sansDonnee_.removeAll(port);
        emit etatChange(QStringLiteral("Étiquette de valeur ôtée du signal de %1.").arg(port));
    } else {
        etiquettes_ << port;
        sansDonnee_ << port;
        emit etatChange(QStringLiteral("Étiquette de valeur posée sur le signal de %1 ; "
                                       "elle se remplit quand la simulation avance.")
                            .arg(port));
    }
    update();
}

QString ToileSimulink::texteEtiquette(const QString& port) const {
    if (sansDonnee_.contains(port) || !simulationEnCours_)
        return QStringLiteral("pas encore de donnée");
    // Un port que la simulation ne range pas à part — la sortie d'un
    // sous-système, que le schéma aplati ne garde pas — est inaccessible.
    return valeurs_.value(port, QStringLiteral("inaccessible"));
}

void ToileSimulink::dessinerEtiquettes(QPainter& peintre, double basRetour) const {
    if (etiquettes_.isEmpty()) return;
    peintre.save();
    QFont police = font();
    police.setPixelSize(qMax(8, int(std::lround(0.28 * echelle_))));
    peintre.setFont(police);
    const QFontMetricsF mesure(police);
    for (const QString& port : etiquettes_) {
        int lien = -1;
        for (int k = 0; k < liens_.size() && lien < 0; ++k)
            if (portDuLien(k) == port) lien = k;
        if (lien < 0) continue;
        const QVector<QPointF> points = traceLien(liens_[lien], basRetour);
        if (points.size() < 2) continue;
        const QPointF source = versEcran(points[0]);
        const QString texte = texteEtiquette(port);
        const double l = mesure.horizontalAdvance(texte) + 8;
        const double h = mesure.height() + 4;
        // Au-dessus du nom du signal, s'il en a un.
        const double hauteurNom = liens_[lien].nom.isEmpty() ? 0.0 : 0.35 * echelle_;
        const QRectF cadre(source.x() + 0.2 * echelle_,
                           source.y() - 0.3 * echelle_ - hauteurNom - h, l, h);
        peintre.setPen(QPen(QColor(0x8c, 0x8c, 0x8c), 1.0));
        peintre.setBrush(QColor(0xff, 0xfb, 0xe6));
        peintre.drawRoundedRect(cadre, 3, 3);
        peintre.drawLine(QPointF(cadre.left() + 4, cadre.bottom()),
                         QPointF(source.x() + 0.12 * echelle_, source.y()));
        peintre.setPen(kTrait);
        peintre.drawText(cadre, Qt::AlignCenter, texte);
    }
    peintre.restore();
}
