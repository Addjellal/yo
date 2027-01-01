// PinceauStyle.cpp — voir PinceauStyle.h.
#include "PinceauStyle.h"

#include <algorithm>

#include <QAbstractTextDocumentLayout>
#include <QPainter>
#include <QTextDocument>
#include <QTextOption>

#include "WidgetsApp.h"
#include "matlibre/Toile.h"

using namespace matlibre;

namespace {

const int ICONE = 16, ESPACE = 4;

bool misEnForme(const StyleApp& s) { return !s.interprete.empty() && s.interprete != "none"; }

// Le TeX de MATLAB, en HTML de Qt.
QString teXEnHtml(const QString& texte, const std::string& interprete, bool insecable) {
    QString html;
    for (const Morceau& m : morceauxInterpretes(texte.toStdString(), interprete)) {
        QString b = QString::fromStdString(m.texte).toHtmlEscaped();
        if (insecable) b.replace(QLatin1Char(' '), QStringLiteral("&nbsp;"));
        if (m.italique) b = QStringLiteral("<i>%1</i>").arg(b);
        if (m.gras) b = QStringLiteral("<b>%1</b>").arg(b);
        if (!m.couleur.empty())
            b = QStringLiteral("<span style='color:%1'>%2</span>")
                    .arg(QString::fromStdString(m.couleur), b);
        if (m.niveau > 0) b = QStringLiteral("<sup>%1</sup>").arg(b);
        if (m.niveau < 0) b = QStringLiteral("<sub>%1</sub>").arg(b);
        html += b;
    }
    return html;
}

QString enHtml(const TexteStyle& t) {
    return t.style.interprete == "html" ? t.texte
                                        : teXEnHtml(t.texte, t.style.interprete, true);
}

void remplir(QTextDocument& d, const TexteStyle& t) {
    d.setDocumentMargin(0);
    d.setDefaultFont(t.police);
    QTextOption o;
    o.setWrapMode(QTextOption::NoWrap);
    d.setDefaultTextOption(o);
    d.setHtml(enHtml(t));
}

// La place du texte et celle de l'icône (page Style, IconAlignment).
struct Places {
    QRect texte, icone;
};

Places places(const QRect& zone, const TexteStyle& t, int largeur, bool icone) {
    Places p;
    QRect z = zone;
    std::string ou = icone ? t.style.placeIcone : "center";
    if (ou.empty()) ou = "left";
    const bool gauche = t.cote & Qt::AlignLeft, droite = t.cote & Qt::AlignRight;
    // « equivalent to 'left' when the value of HorizontalAlignment is 'left' ».
    if (ou == "leftmargin") {
        p.icone = QRect(z.left(), z.center().y() - ICONE / 2 + 1, ICONE, ICONE);
        z.setLeft(z.left() + ICONE + ESPACE);
    } else if (ou == "rightmargin") {
        p.icone = QRect(z.right() - ICONE + 1, z.center().y() - ICONE / 2 + 1, ICONE, ICONE);
        z.setRight(z.right() - ICONE - ESPACE);
    }
    const int bloc = std::min(largeur + (ou == "left" || ou == "right" ? ICONE + ESPACE : 0),
                              z.width());
    int x = gauche ? z.left() : droite ? z.right() - bloc + 1 : z.left() + (z.width() - bloc) / 2;
    const int y = z.center().y() - ICONE / 2 + 1;
    if (ou == "left") {
        p.icone = QRect(x, y, ICONE, ICONE);
        x += ICONE + ESPACE;
    } else if (ou == "right") {
        p.icone = QRect(x + bloc - ICONE, y, ICONE, ICONE);
    } else if (ou == "center") {
        p.icone = QRect(z.center().x() - ICONE / 2, y, ICONE, ICONE);
    }
    const int large = bloc - (ou == "left" || ou == "right" ? ICONE + ESPACE : 0);
    p.texte = QRect(x, z.top(), std::max(0, large), z.height());
    return p;
}

// Un texte trop long se coupe à droite, ou à gauche si le style le dit.
int decalage(const QRect& place, int largeur, const StyleApp& s) {
    return s.coupe == "left" && largeur > place.width() ? place.width() - largeur : 0;
}

}  // namespace

void poserDessus(StyleApp& dessous, const StyleApp& dessus) {
    for (auto champ : {&StyleApp::fond, &StyleApp::texte, &StyleApp::police, &StyleApp::graisse,
                       &StyleApp::angle, &StyleApp::alignement, &StyleApp::coupe,
                       &StyleApp::interprete, &StyleApp::icone, &StyleApp::placeIcone})
        if (!(dessus.*champ).empty()) dessous.*champ = dessus.*champ;
}

std::map<int, StyleApp> stylesElements(const Controle& c) {
    std::map<int, StyleApp> sortie;
    for (const StylePose& p : c.app.styles) {
        if (p.cible != "item") {
            for (int k = 0; k < (int)c.chaine.size(); ++k) poserDessus(sortie[k], p.style);
            continue;
        }
        // « If you add a Style object that specifies horizontal clipping to
        // [...] a subset of items [...], the HorizontalClipping value has no
        // effect » (page Style).
        StyleApp s = p.style;
        s.coupe.clear();
        for (int k : p.indices)
            if (k >= 1 && k <= (int)c.chaine.size()) poserDessus(sortie[k - 1], s);
    }
    return sortie;
}

QString enHtml(const QStringList& lignes, const std::string& interprete) {
    if (interprete == "html") return lignes.join(QStringLiteral("<br>"));
    // « Modifiers remain in effect until the end of the text » (page
    // ProgressDialog) : les lignes se lisent ensemble.
    return teXEnHtml(lignes.join(QLatin1Char('\n')), interprete, false)
        .replace(QLatin1Char('\n'), QStringLiteral("<br>"));
}

QFont policeStyle(QFont police, const StyleApp& s) {
    if (!s.police.empty()) police.setFamily(QString::fromStdString(s.police));
    if (!s.graisse.empty()) police.setBold(s.graisse == "bold");
    if (!s.angle.empty()) police.setItalic(s.angle == "italic");
    return police;
}

QPixmap imageStyle(const std::string& nom, const QWidget* w) {
    if (nom.empty() || nom == "none") return {};
    static const std::map<std::string, QStyle::StandardPixmap> connues = {
        {"error", QStyle::SP_MessageBoxCritical},
        {"warning", QStyle::SP_MessageBoxWarning},
        {"question", QStyle::SP_MessageBoxQuestion},
        {"info", QStyle::SP_MessageBoxInformation},
        {"success", QStyle::SP_DialogApplyButton}};
    const auto connue = connues.find(nom);
    if (connue != connues.end())
        return w->style()->standardIcon(connue->second).pixmap(ICONE, ICONE);
    const QPixmap image(QString::fromStdString(nom));
    return image.isNull() ? image
                          : image.scaled(ICONE, ICONE, Qt::KeepAspectRatio,
                                         Qt::SmoothTransformation);
}

void dessinerTexte(QPainter* p, const QRect& zone, const TexteStyle& t) {
    const QPixmap image = imageStyle(t.style.icone, t.widget);
    p->save();
    p->setClipRect(zone, Qt::IntersectClip);
    auto poserImage = [&](const QRect& r) {
        if (image.isNull()) return;
        const QSizeF s = image.deviceIndependentSize();
        p->drawPixmap(QPointF(r.x() + (r.width() - s.width()) / 2,
                              r.y() + (r.height() - s.height()) / 2), image);
    };
    if (misEnForme(t.style)) {
        QTextDocument d;
        remplir(d, t);
        const int large = (int)std::ceil(d.idealWidth());
        const Places ou = places(zone, t, large, !image.isNull());
        poserImage(ou.icone);
        p->setClipRect(ou.texte, Qt::IntersectClip);
        p->translate(ou.texte.x() + decalage(ou.texte, large, t.style),
                     ou.texte.y() + (ou.texte.height() - d.size().height()) / 2);
        QAbstractTextDocumentLayout::PaintContext contexte;
        contexte.palette.setColor(QPalette::Text, t.couleur);
        d.documentLayout()->draw(p, contexte);
    } else {
        const QFontMetrics m(t.police);
        const int large = m.size(0, t.texte).width();
        const Places ou = places(zone, t, large, !image.isNull());
        poserImage(ou.icone);
        p->setFont(t.police);
        p->setPen(t.couleur);
        const int cote = (int)(t.cote & Qt::AlignHorizontal_Mask) | (int)Qt::AlignVCenter;
        if (t.texte.contains(QLatin1Char('\n'))) p->drawText(ou.texte, cote, t.texte);
        else
            p->drawText(ou.texte, cote | (int)Qt::TextSingleLine,
                        m.elidedText(t.texte, t.style.coupe == "left" ? Qt::ElideLeft
                                                                      : Qt::ElideRight,
                                     ou.texte.width()));
    }
    p->restore();
}

QSize tailleTexte(const TexteStyle& t) {
    QSize s;
    if (misEnForme(t.style)) {
        QTextDocument d;
        remplir(d, t);
        s = QSize((int)std::ceil(d.idealWidth()), (int)std::ceil(d.size().height()));
    } else {
        s = QFontMetrics(t.police).size(0, t.texte);
    }
    const std::string& ou = t.style.placeIcone;
    if (!t.style.icone.empty() && t.style.icone != "none")
        s = QSize(ou == "center" ? std::max(s.width(), ICONE) : s.width() + ICONE + ESPACE,
                  std::max(s.height(), ICONE));
    return s;
}

QString lienSous(const QRect& zone, const TexteStyle& t, const QPoint& ou) {
    if (t.style.interprete != "html") return {};
    QTextDocument d;
    remplir(d, t);
    const int large = (int)std::ceil(d.idealWidth());
    const QRect place =
        places(zone, t, large, !imageStyle(t.style.icone, t.widget).isNull()).texte;
    if (!place.contains(ou)) return {};
    return d.documentLayout()->anchorAt(
        QPointF(ou.x() - place.x() - decalage(place, large, t.style),
                ou.y() - place.y() - (place.height() - d.size().height()) / 2));
}

// --- une liste, un arbre --------------------------------------------------------

bool PinceauStyle::poser(std::map<int, StyleApp> styles) {
    const bool change = !styles.empty() || !styles_.empty();
    styles_ = std::move(styles);
    return change;
}

const StyleApp* PinceauStyle::style(const QModelIndex& ou) const {
    const auto s = styles_.find(arbre_ ? ou.data(Qt::UserRole).toInt() : ou.row());
    return s == styles_.end() ? nullptr : &s->second;
}

TexteStyle PinceauStyle::texte(const QStyleOptionViewItem& option, const StyleApp& s) const {
    TexteStyle t;
    t.texte = option.text;
    t.police = policeStyle(option.font, s);
    const bool grise = !(option.state & QStyle::State_Enabled);
    t.couleur = grise ? option.palette.color(QPalette::Disabled, QPalette::Text)
                      : couleurApp(s.texte, option.palette.color(QPalette::Text));
    t.style = s;
    t.style.icone.clear();   // l'icône est à la place de celle de l'élément
    t.widget = widget_;
    return t;
}

void PinceauStyle::paint(QPainter* p, const QStyleOptionViewItem& option,
                         const QModelIndex& ou) const {
    const StyleApp* s = style(ou);
    if (!s) {
        QStyledItemDelegate::paint(p, option, ou);
        return;
    }
    QStyleOptionViewItem o(option);
    initStyleOption(&o, ou);
    if (!s->icone.empty()) {
        const QPixmap image = imageStyle(s->icone, widget_);
        o.icon = QIcon(image);
        o.features.setFlag(QStyleOptionViewItem::HasDecoration, !image.isNull());
        o.decorationSize = QSize(ICONE, ICONE);
    }
    const TexteStyle t = texte(o, *s);
    o.font = t.police;
    o.fontMetrics = QFontMetrics(o.font);
    const QRect zone =
        widget_->style()->subElementRect(QStyle::SE_ItemViewItemText, &o, widget_);
    if (!s->fond.empty()) p->fillRect(o.rect, couleurApp(s->fond, Qt::white));
    // La case, l'icône et le fond de sélection sont ceux de Qt ; le texte non.
    o.text.clear();
    if (!s->fond.empty() && (o.state & QStyle::State_Selected)) {
        o.state &= ~QStyle::State_Selected;
        QColor voile = o.palette.color(QPalette::Highlight);
        voile.setAlpha(90);
        p->fillRect(o.rect, voile);
    }
    widget_->style()->drawControl(QStyle::CE_ItemViewItem, &o, p, widget_);
    const int marge = widget_->style()->pixelMetric(QStyle::PM_FocusFrameHMargin, &o, widget_) + 1;
    dessinerTexte(p, zone.adjusted(marge, 0, -marge, 0), t);
}

QSize PinceauStyle::sizeHint(const QStyleOptionViewItem& option, const QModelIndex& ou) const {
    const QSize base = QStyledItemDelegate::sizeHint(option, ou);
    const StyleApp* s = style(ou);
    if (!s) return base;
    QStyleOptionViewItem o(option);
    initStyleOption(&o, ou);
    const QSize nu = o.fontMetrics.size(0, o.text), voulu = tailleTexte(texte(o, *s));
    const bool icone = !s->icone.empty() && s->icone != "none" && o.icon.isNull();
    return {base.width() - nu.width() + voulu.width() + (icone ? ICONE + 2 * ESPACE : 0),
            std::max({base.height(), voulu.height() + 2, icone ? ICONE + 2 : 0})};
}
