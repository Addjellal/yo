// test_uifigure_date.cpp — « uidatepicker » au bureau, sans ecran : taper une
// date, en prendre une dans le calendrier, et ne pas pouvoir en prendre une
// exclue.
#include <QCalendarWidget>
#include <QTableView>
#include <QToolButton>

#include "BancUifigure.h"
#include "ChampDate.h"
#include "Theme.h"

namespace {

// Clique la case du JOUR dans le mois montre.
void cliquerJour(ChampDate* d, int jour) {
    auto* vue = d->calendrier()->findChild<QTableView*>();
    if (!vue) return;
    const QAbstractItemModel* m = vue->model();
    bool dansLeMois = false;   // les premieres cases sont du mois precedent
    for (int i = 0; i < m->rowCount(); ++i)
        for (int j = 0; j < m->columnCount(); ++j) {
            const int n = m->index(i, j).data().toInt();
            if (n == 1) dansLeMois = true;
            if (dansLeMois && n == jour) {
                Banc::cliquer(vue->viewport(),
                              QPointF(vue->visualRect(m->index(i, j)).center()));
                return;
            }
        }
}

}  // namespace

int main(int argc, char** argv) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    std::printf("--- uidatepicker au bureau ---\n");
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication application(argc, argv);
    theme::appliquer();
    Banc b;
    if (!b.pret()) return 1;

    b.envoyer("f = uifigure('Name', 'Dates', 'Position', [200 200 420 300]);"
              "d = uidatepicker(f, 'Tag', 'd', 'Position', [18 235 150 22], 'DisplayFormat', "
              "'dd-MM-yyyy', 'DisabledDaysOfWeek', 1, 'DisabledDates', datetime(2018,1,1), "
              "'ValueChangedFcn', @(s, e) fprintf('<date %s avant %s>\\n', char(e.Value), "
              "char(e.PreviousValue)));"
              "v = uidatepicker(f, 'Tag', 'v', 'Position', [200 235 150 22], 'Placeholder', "
              "'aaaa/mm/jj', 'Editable', 'off');");
    b.verifier(Banc::attendre([&] { return Banc::widget(b.fenetre("Dates"), "v"); }, 30000),
               "la fenetre s'ouvre");
    FenetreFigure* f = b.fenetre("Dates");
    auto* d = qobject_cast<ChampDate*>(Banc::widget(f, "d"));
    auto* v = qobject_cast<ChampDate*>(Banc::widget(f, "v"));
    if (!d || !v) return 1;
    b.verifier(d->geometry() == QRect(18, 300 - 257, 150, 22), "a sa Position");
    b.verifier(d->text().isEmpty() && d->placeholderText() == "dd-MM-yyyy",
               "vide, il rappelle son format");
    b.verifier(v->placeholderText() == "aaaa/mm/jj" && v->isReadOnly(),
               "ou montre Placeholder ; Editable 'off' ne se tape pas");

    // --- taper --------------------------------------------------------------
    const auto taper = [&](const char* texte) {
        d->setFocus();
        d->selectAll();
        d->insert(QString::fromLatin1(texte));
        emit d->textEdited(d->text());
        Banc::touche(d, Qt::Key_Return);
    };
    taper("3/1/2018");
    b.verifier(b.ecrit("<date 03-01-2018 avant NaT>"), "Entree lance ValueChangedFcn");
    b.verifier(Banc::attendre([&] { return d->text() == "03-01-2018"; }),
               "et le champ se remet a son format");
    taper("bonjour");
    b.verifier(Banc::attendre([&] { return d->text() == "03-01-2018"; }),
               "ce qui n'est pas une date s'efface");

    // --- le calendrier --------------------------------------------------------
    Banc::cliquer(d->bouton(), QPointF(8, 8));
    b.verifier(d->calendrier()->isVisible() && d->calendrier()->monthShown() == 1 &&
                   d->calendrier()->yearShown() == 2018,
               "le bouton deplie le calendrier, au mois de la date");
    Banc::capturer(d->calendrier(), "calendrier");
    cliquerJour(d, 1);
    cliquerJour(d, 7);
    b.verifier(d->calendrier()->isVisible() && b.fois("<date") == 1,
               "un jour exclu ne se prend pas, ni un dimanche");
    cliquerJour(d, 8);
    b.verifier(b.ecrit("<date 08-01-2018 avant 03-01-2018>") && !d->calendrier()->isVisible(),
               "un autre jour se prend, et le calendrier se replie");
    b.verifier(Banc::attendre([&] { return d->text() == "08-01-2018"; }), "le champ le montre");
    Banc::capturer(f, "dates");
    Banc::cliquer(v->bouton(), QPointF(8, 8));
    b.verifier(v->calendrier()->isVisible(), "le calendrier reste la sans Editable");
    v->calendrier()->hide();

    // --- le programme -----------------------------------------------------------
    b.envoyer("d.Value = datetime(2014, 4, 9); d.DisplayFormat = 'MMMM d, yyyy'; "
              "v.Enable = 'off';");
    b.verifier(Banc::attendre([&] { return d->text() == "April 9, 2014" && !v->isEnabled(); }),
               "ce que le programme change se voit");
    b.verifier(b.fois("<date") == 2, "sans lancer le rappel");
    b.envoyer("close(f);");
    b.verifier(Banc::attendre([&] { return b.fenetre("Dates") == nullptr; }),
               "la fenetre se ferme");
    return b.conclure("uidatepicker au bureau");
}
