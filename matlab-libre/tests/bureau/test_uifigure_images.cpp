// test_uifigure_images.cpp — « uiimage » et « uihyperlink » au bureau, sans
// ecran : ou l'image se dessine, ce qu'un clic ouvre, et ce qu'il lance.
#include <QDesktopServices>
#include <QFile>
#include <QImage>
#include <QUrl>

#include "BancUifigure.h"
#include "ImagesApp.h"
#include "Theme.h"

namespace {

// Prend la place du navigateur : note l'adresse qu'on lui demande.
class Navigateur : public QObject {
    Q_OBJECT
public:
    QStringList adresses;
public slots:
    void ouvrir(const QUrl& url) { adresses << url.toString(); }
};

QColor couleurEn(QWidget* w, int x, int y) {
    const QImage i = w->grab().toImage();
    const double r = i.devicePixelRatio();
    return i.pixelColor((int)(x * r), (int)(y * r));
}

// Un GIF de deux images, rouge puis bleue, un dixieme de seconde chacune.
const char* const GIF =
    "R0lGODlhBAAEAPAAAP8AAAAAACH/C05FVFNDQVBFMi4wAwEAAAAh+QQACgAAACH/C0ltYWdlTWFn"
    "aWNrDmdhbW1hPTAuNDU0NTQ1ACwAAAAABAAEAAACBISPCQUAIfkEAAoAAAAh/wtJbWFnZU1hZ2lj"
    "aw5nYW1tYT0wLjQ1NDU0NQAsAAAAAAQABACAAAD/AAAAAgSEjwkFADs=";

QRectF place(const char* mode, const QSizeF& image) {
    matlibre::Controle c;
    c.app.miseEchelle = mode;
    return placeImage(image, QRectF(0, 0, 100, 100), c);
}

}  // namespace

int main(int argc, char** argv) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    std::printf("--- uiimage et uihyperlink au bureau ---\n");
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication application(argc, argv);
    theme::appliquer();
    Banc b;
    if (!b.pret()) return 1;
    Navigateur navigateur;
    const QStringList schemas{"http", "https", "file", "mailto", "ftp"};
    for (const QString& schema : schemas)
        QDesktopServices::setUrlHandler(schema, &navigateur, "ouvrir");

    // --- la mise a l'echelle, page uiimage --------------------------------------
    const QSizeF grande(200, 50), petite(50, 20);
    b.verifier(place("fit", grande) == QRectF(0, 37.5, 100, 25) &&
                   place("fit", petite) == QRectF(0, 30, 100, 40),
               "fit : en entier, agrandie ou reduite");
    b.verifier(place("fill", grande) == QRectF(-150, 0, 400, 100), "fill : couvre tout");
    b.verifier(place("none", grande) == QRectF(-50, 25, 200, 50) &&
                   place("none", petite) == QRectF(25, 40, 50, 20),
               "none : a sa taille");
    b.verifier(place("scaledown", grande) == place("fit", grande) &&
                   place("scaledown", petite) == place("none", petite),
               "scaledown : reduite, jamais agrandie");
    b.verifier(place("scaleup", grande) == place("none", grande) &&
                   place("scaleup", petite) == place("fit", petite),
               "scaleup : agrandie, jamais reduite");
    b.verifier(place("stretch", grande) == QRectF(0, 0, 100, 100), "stretch : deformee");

    b.envoyer("f = uifigure('Name', 'Images', 'Position', [200 200 420 300]);"
              "rouge = cat(3, ones(10, 20), zeros(10, 20, 2));"
              "i = uiimage(f, 'Tag', 'i', 'Position', [20 180 100 100], 'ImageSource', rouge, "
              "'BackgroundColor', 'blue', 'URL', 'https://exemple.fr/image', 'AltText', 'Rouge', "
              "'ImageClickedFcn', @(s, e) fprintf('<%s>\\n', e.EventName));"
              "o = uiimage(f, 'Tag', 'o', 'Position', [140 180 100 100]);"
              "d = kron([0 1; 1 0], ones(30)); d = repmat(d, 2, 2);"
              "p = uiimage(f, 'Tag', 'p', 'Position', [260 180 140 100], 'ImageSource', d);"
              "l = uihyperlink(f, 'Tag', 'l', 'Position', [20 120 120 22], 'Text', 'MathWorks', "
              "'URL', 'https://exemple.fr/', 'VisitedColor', 'red', "
              "'HyperlinkClickedFcn', @(s, e) fprintf('<%s>\\n', e.EventName));"
              "m = uihyperlink(f, 'Tag', 'm', 'Position', [160 90 80 60], 'WordWrap', 'on', "
              "'Text', 'Un lien sur plusieurs lignes', 'Tooltip', 'Bulle', "
              "'URL', 'ftp://exemple.fr/');"
              "n = uihyperlink(f, 'Tag', 'n', 'Position', [280 120 100 22], 'Enable', 'off');");
    b.verifier(Banc::attendre([&] { return Banc::widget(b.fenetre("Images"), "n"); }, 30000),
               "la fenetre s'ouvre");
    FenetreFigure* f = b.fenetre("Images");
    auto* i = qobject_cast<ImageApp*>(Banc::widget(f, "i"));
    auto* o = qobject_cast<ImageApp*>(Banc::widget(f, "o"));
    auto* l = qobject_cast<LienApp*>(Banc::widget(f, "l"));
    auto* m = qobject_cast<LienApp*>(Banc::widget(f, "m"));
    auto* n = qobject_cast<LienApp*>(Banc::widget(f, "n"));
    if (!i || !o || !l || !m || !n) return 1;
    b.verifier(i->geometry() == QRect(20, 20, 100, 100), "l'image a sa Position");
    b.verifier(couleurEn(i, 50, 50) == QColor(Qt::red) &&
                   couleurEn(i, 50, 10) == QColor(Qt::blue),
               "le tableau se peint au milieu, le fond autour");
    b.verifier(i->accessibleName() == "Rouge", "AltText la decrit");
    b.verifier(!o->image().isNull(), "sans ImageSource, une image d'office");
    Banc::capturer(f, "images");

    // --- le clic -----------------------------------------------------------------
    Banc::cliquer(i, QPointF(50, 50));
    b.verifier(b.ecrit("<ImageClicked>") &&
                   navigateur.adresses == QStringList{"https://exemple.fr/image"},
               "un clic sur l'image ouvre URL et lance ImageClickedFcn");
    Banc::souris(i, QEvent::MouseButtonPress, QPointF(50, 50));
    Banc::souris(i, QEvent::MouseButtonRelease, QPointF(500, 50));
    b.verifier(navigateur.adresses.size() == 1, "relacher a cote ne fait rien");
    b.verifier(l->toolTip() == "https://exemple.fr/" && m->toolTip() == "Bulle",
               "sans Tooltip, la bulle montre l'adresse");
    const QColor avant = l->couleur();
    Banc::cliquer(l, QPointF(20, 11));
    b.verifier(b.ecrit("<HyperlinkClicked>") && navigateur.adresses.size() == 2 &&
                   navigateur.adresses.last() == "https://exemple.fr/",
               "un clic sur le lien ouvre URL et lance HyperlinkClickedFcn");
    b.verifier(avant != QColor(Qt::red) &&
                   Banc::attendre([&] { return l->couleur() == QColor(Qt::red); }),
               "il prend VisitedColor");
    Banc::touche(l, Qt::Key_Return);
    b.verifier(navigateur.adresses.size() == 3, "Entree le suit aussi");
    for (const int cle : {Qt::Key_Return, Qt::Key_Enter, Qt::Key_Space}) {
        QKeyEvent tenue(QEvent::KeyPress, cle, Qt::NoModifier, QString(), true);
        QCoreApplication::sendEvent(l, &tenue);
    }
    b.verifier(navigateur.adresses.size() == 3, "la tenir ne l'ouvre pas en boucle");
    Banc::cliquer(m, QPointF(10, 30));
    b.verifier(navigateur.adresses.size() == 3, "une adresse d'une autre sorte ne s'ouvre pas");
    b.verifier(!n->isEnabled(), "Enable 'off' le grise");

    // --- le programme --------------------------------------------------------------
    b.envoyer("i.ImageSource = zeros(4); i.ScaleMethod = 'stretch';"
              "l.URL = 'mailto:moi@exemple.fr';");
    b.verifier(Banc::attendre([&] { return couleurEn(i, 50, 5) == QColor(Qt::black); }),
               "un nouveau tableau se montre aussitot");
    b.envoyer("imwrite(cat(3, zeros(8, 8), ones(8, 8), zeros(8, 8)), 'vert.png');"
              "i.ImageSource = 'vert.png';");
    b.verifier(Banc::attendre([&] { return couleurEn(i, 50, 50) == QColor(Qt::green); }),
               "un fichier aussi");
    QFile gif("anime.gif");
    b.verifier(gif.open(QIODevice::WriteOnly) && gif.write(QByteArray::fromBase64(GIF)) > 0,
               "un GIF anime s'ecrit");
    gif.close();
    b.envoyer("i.ImageSource = 'anime.gif';");
    const auto montre = [&](const QColor& c) {
        return Banc::attendre([&] { return couleurEn(i, 50, 50) == c; });
    };
    b.verifier(montre(Qt::red) && montre(Qt::blue) && montre(Qt::red), "et il s'anime");
    Banc::cliquer(l, QPointF(20, 11));
    b.verifier(navigateur.adresses.last() == "mailto:moi@exemple.fr", "un courrier s'ouvre");
    Banc::capturer(f, "images_apres");
    b.envoyer("close(f);");
    b.verifier(Banc::attendre([&] { return b.fenetre("Images") == nullptr; }),
               "la fenetre se ferme");
    for (const QString& schema : schemas) QDesktopServices::unsetUrlHandler(schema);
    return b.conclure("uiimage et uihyperlink au bureau");
}

#include "test_uifigure_images.moc"
