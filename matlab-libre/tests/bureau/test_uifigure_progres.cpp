// test_uifigure_progres.cpp — « uiprogressdlg » au bureau, sans ecran : la
// barre qui avance et le bouton d'annulation pendant qu'un calcul tourne, sans
// un seul « drawnow », comme dans les exemples de la page.
#include <QFile>
#include <QLabel>
#include <QPushButton>
#include <QTemporaryDir>
#include <QToolButton>
#include <cmath>

#include "BancUifigure.h"
#include "ProgresApp.h"
#include "Theme.h"

int main(int argc, char** argv) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    std::printf("--- uiprogressdlg au bureau ---\n");
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication application(argc, argv);
    theme::appliquer();
    Banc b;
    if (!b.pret()) return 1;

    b.envoyer("f = uifigure('Name', 'Progres', 'Position', [200 200 420 300]);"
              "uibutton(f, 'Tag', 'bouton', 'Position', [20 20 100 22], 'ButtonPushedFcn', "
              "@(s, e) disp('<pousse>'));");
    b.verifier(Banc::attendre([&] { return Banc::widget(b.fenetre("Progres"), "bouton"); },
                              30000),
               "la fenetre s'ouvre");
    FenetreFigure* f = b.fenetre("Progres");
    if (!f) return 1;
    auto boite = [&]() -> ProgresApp* {
        for (ProgresApp* p : f->vue()->findChildren<ProgresApp*>())
            if (!p->isHidden()) return p;
        return nullptr;
    };
    auto porte = [&](const char* texte) {
        if (!boite()) return false;
        for (QLabel* l : boite()->findChildren<QLabel*>())
            if (!l->isHidden() && l->text() == QString::fromUtf8(texte)) return true;
        return false;
    };
    auto annuler = [&] { return boite()->findChild<QPushButton*>(); };
    auto plein = [&] {
        return boite()->barre()->pleine().width() / boite()->barre()->width();
    };

    // --- la boite suit le calcul, qui ne rend jamais la main ------------------
    // Le calcul attend deux fichiers, non un delai.
    QTemporaryDir dossier;
    const QString suiteIci = dossier.filePath("suite.txt"), finIci = dossier.filePath("fin.txt");
    const QString calcul =
        QStringLiteral(
            "d = uiprogressdlg(f, 'Title', 'Calcul', 'Message', 'Depart', 'Cancelable', 'on', "
            "'CancelText', 'Stop', 'ShowPercentage', 'on', 'Icon', 'info');"
            "while ~d.CancelRequested, end, "
            "d.Value = 0.4; d.Message = {'Une', 'Deux'}; "
            "while ~exist('%1', 'file'), end, "
            "d.Value = 1; close(d); disp('<annule>');"
            "while ~exist('%2', 'file'), end").arg(suiteIci, finIci);
    b.envoyer(calcul.toUtf8().constData());
    b.verifier(Banc::attendre([&] { return boite() != nullptr; }), "la boite parait");
    if (!boite()) return 1;
    b.verifier(porte("Calcul") && porte("Depart") && porte("0%"),
               "avec son titre, son message et son pourcentage");
    b.verifier(boite()->size() == f->vue()->size(), "elle couvre la fenetre");
    b.verifier(annuler() && !annuler()->isHidden() && annuler()->text() == "Stop",
               "son bouton porte CancelText");
    Banc::capturer(f, "progres_depart");
    annuler()->click();
    b.verifier(!annuler()->isEnabled(), "un clic suffit");
    b.verifier(Banc::attendre([&] { return porte("Une\nDeux") && porte("40%"); }),
               "le calcul voit CancelRequested, et ce qu'il ecrit se voit");
    b.verifier(!b.libre() && boite() && std::abs(plein() - 0.4) < 0.01,
               "la barre est a sa place, sans que la commande soit finie");
    Banc::capturer(f, "progres");
    QFile suite(suiteIci);
    b.verifier(suite.open(QIODevice::WriteOnly), "on laisse le calcul continuer");
    suite.close();
    b.verifier(Banc::attendre([&] { return boite() == nullptr; }) && !b.libre(),
               "close retire la boite avant la fin de la commande");
    QFile fin(finIci);
    b.verifier(fin.open(QIODevice::WriteOnly) && b.ecrit("<annule>"), "et le calcul finit");
    fin.close();

    // --- la barre indeterminee, les textes mis en forme ------------------------
    b.envoyer("d = uiprogressdlg(f, 'Indeterminate', 'on', 'ShowPercentage', 'on', "
              "'Interpreter', 'tex', 'Message', 'x^{2} \\bf gras', 'Value', 0.5);");
    b.verifier(Banc::attendre([&] { return boite() && b.libre(); }), "une autre boite parait");
    if (!boite()) return 1;
    b.verifier(boite()->barre()->animee() && !porte("50%"),
               "la barre indeterminee s'anime, sans pourcentage");
    const QRectF avant = boite()->barre()->pleine();
    b.verifier(Banc::attendre([&] { return boite()->barre()->pleine() != avant; }),
               "elle avance seule");
    bool exposant = false;
    for (QLabel* l : boite()->findChildren<QLabel*>())
        exposant = exposant || (l->textFormat() == Qt::RichText &&
                                l->text().contains("<sup>2</sup>") &&
                                l->text().contains("<b>"));
    b.verifier(exposant, "'tex' met le message en forme");
    b.verifier(annuler()->isHidden(), "sans Cancelable, pas de bouton");
    Banc::capturer(f, "progres_indetermine");
    b.envoyer("d.Interpreter = 'html'; d.Indeterminate = 'off'; d.Icon = ones(8);"
              "d.Message = '<p style=color:rgb(0%,50%,75%)>Calcul... </p>';");
    b.verifier(Banc::attendre([&] { return porte("50%"); }) && !boite()->barre()->animee(),
               "elle redevient determinee");
    Banc::capturer(f, "progres_html");

    // --- la fermer de force ------------------------------------------------------
    auto* croix = boite()->findChild<QToolButton*>();
    b.verifier(croix && croix->isHidden(), "pas de croix d'office");
    QKeyEvent arret(QEvent::KeyPress, Qt::Key_C, Qt::ControlModifier);
    QCoreApplication::sendEvent(boite(), &arret);
    b.verifier(croix && !croix->isHidden(), "Ctrl+C la montre");
    if (croix) croix->click();
    b.verifier(boite() == nullptr, "un clic ferme la boite");
    b.envoyer("fprintf('<valide %d>\\n', isvalid(d));");
    b.verifier(b.ecrit("<valide 0>"), "et le programme le sait");

    // --- le clavier ----------------------------------------------------------------
    b.envoyer("d = uiprogressdlg(f);");
    b.verifier(Banc::attendre([&] { return boite() && b.libre(); }), "une boite sans bouton");
    if (!boite()) return 1;
    Banc::touche(boite(), Qt::Key_Escape);
    Banc::touche(boite(), Qt::Key_Return);
    b.envoyer("d.Cancelable = 'on'; fprintf('<libre %d>\\n', d.CancelRequested);");
    b.verifier(b.ecrit("<libre 0>") && Banc::attendre([&] {
                   return !annuler()->isHidden() && annuler()->isEnabled();
               }), "sans Cancelable, le clavier ne demande rien, et le bouton reste neuf");
    // Son texte la distingue de la precedente, encore a l'ecran quand la
    // commande finit : Echap allait parfois a celle-la.
    b.envoyer("close(d); d = uiprogressdlg(f, 'Cancelable', 'on', 'CancelText', 'Dernier');");
    b.verifier(Banc::attendre([&] {
                   return boite() && annuler() && annuler()->text() == "Dernier" && b.libre();
               }), "une derniere boite");
    if (boite()) Banc::touche(boite(), Qt::Key_Escape);
    b.envoyer("fprintf('<demande %d>\\n', d.CancelRequested);");
    b.verifier(b.ecrit("<demande 1>") && boite(), "Echap presse le bouton, la boite reste");
    b.envoyer("close(f);");
    b.verifier(Banc::attendre([&] { return b.fenetre("Progres") == nullptr; }),
               "la fenetre se ferme avec elle");
    return b.conclure("uiprogressdlg au bureau");
}
