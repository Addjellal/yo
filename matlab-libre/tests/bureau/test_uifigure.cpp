// test_uifigure.cpp — les fenetres d'« uifigure » au bureau, sans ecran.
//
// La fenetre est construite et pilotee pour de vrai, sur le greffon
// « offscreen » de Qt : un bouton qu'on clique lance ButtonPushedFcn dans
// le fil de calcul, un curseur qu'on tire lance ValueChangingFcn puis
// ValueChangedFcn, une grille se range, un onglet montre sa page,
// « uiconfirm » attend sa reponse.
//
// MATLIBRE_CAPTURES=dossier y ecrit une image de chaque fenetre.
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDir>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMouseEvent>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QTabBar>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTimer>
#include <QWheelEvent>
#include <cstdio>
#include <cstdlib>

#include "ConsoleCommandes.h"
#include "FenetreFigure.h"
#include "FenetrePrincipale.h"
#include "Theme.h"
#include "VueFigure.h"
#include "WidgetsApp.h"

namespace {

int echecs = 0;
int verifications = 0;

void verifier(bool condition, const char* quoi) {
    ++verifications;
    std::printf("  %s %s\n", condition ? "ok  " : "ECHEC", quoi);
    if (!condition) ++echecs;
}

template <typename Condition>
bool attendre(Condition condition, int millisecondes = 8000) {
    QElapsedTimer chrono;
    chrono.start();
    while (!condition() && chrono.elapsed() < millisecondes) {
        QEventLoop boucle;
        QTimer::singleShot(5, &boucle, &QEventLoop::quit);
        boucle.exec();
    }
    return condition();
}

void souris(QWidget* w, QEvent::Type type, const QPointF& ou) {
    const Qt::MouseButton bouton = type == QEvent::MouseMove ? Qt::NoButton : Qt::LeftButton;
    const Qt::MouseButtons tenus = type == QEvent::MouseButtonRelease ? Qt::NoButton
                                                                      : Qt::LeftButton;
    QMouseEvent e(type, ou, w->mapToGlobal(ou), bouton, tenus, Qt::NoModifier);
    QCoreApplication::sendEvent(w, &e);
}

void cliquer(QWidget* w, const QPointF& ou) {
    souris(w, QEvent::MouseButtonPress, ou);
    souris(w, QEvent::MouseButtonRelease, ou);
}

void touche(QWidget* w, int cle, const QString& texte = QString()) {
    QKeyEvent presse(QEvent::KeyPress, cle, Qt::NoModifier, texte);
    QCoreApplication::sendEvent(w, &presse);
}

}  // namespace

int main(int argc, char** argv) {
#ifdef _WIN32
    std::setvbuf(stdout, nullptr, _IONBF, 0);
#else
    std::setvbuf(stdout, nullptr, _IOLBF, 0);
#endif
    std::printf("--- uifigure au bureau ---\n");
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication application(argc, argv);
    theme::appliquer();
    QTemporaryDir travail;
    if (travail.isValid()) QDir::setCurrent(travail.path());
    FenetrePrincipale principale;
    principale.resize(1000, 700);
    principale.show();
    auto* console = principale.findChild<ConsoleCommandes*>();
    verifier(console != nullptr, "la fenetre de commandes existe");
    if (!console) return 1;

    auto envoyer = [&](const char* commande) {
        const bool libre = attendre([&] { return !principale.occupe(); }, 30000);
        verifier(libre, "le bureau est libre");
        principale.envoyerCommande(QString::fromUtf8(commande));
    };
    // Ce que la console a ecrit, compte depuis le debut : les rappels y
    // ecrivent un mot que l'on attend.
    auto ecrit = [&](const char* mot, int millisecondes = 8000) {
        return attendre([&] { return console->toPlainText().contains(QString::fromUtf8(mot)); },
                        millisecondes);
    };
    auto fenetre = [&](const char* titre) -> FenetreFigure* {
        for (FenetreFigure* f : principale.findChildren<FenetreFigure*>())
            if (f->windowTitle() == QString::fromUtf8(titre) && !f->isHidden()) return f;
        return nullptr;
    };
    // Le widget d'un composant, par son Tag.
    auto widget = [&](FenetreFigure* f, const char* etiquette) -> QWidget* {
        if (f)
            for (QWidget* w : f->vue()->findChildren<QWidget*>())
                if (w->property("etiquette").toString() == QLatin1String(etiquette)) return w;
        return nullptr;
    };
    auto capturer = [&](FenetreFigure* f, const char* nom) {
        const char* dossier = std::getenv("MATLIBRE_CAPTURES");
        if (f && dossier)
            f->grab().save(QStringLiteral("%1/%2.png").arg(QString::fromLocal8Bit(dossier),
                                                           QLatin1String(nom)));
    };

    // --- des composants poses a la main ------------------------------------
    envoyer("fa = uifigure('Name', 'Appli', 'Position', [200 200 420 330]);"
            "ba = uibutton(fa, 'Tag', 'b', 'Text', 'Tracer & voir', 'Position', "
            "[20 20 110 22], 'ButtonPushedFcn', @(s, e) disp(['<presse ' s.Text '>']));"
            "sa = uibutton(fa, 'state', 'Tag', 's', 'Text', 'Grille', 'Position', "
            "[140 20 80 22], 'ValueChangedFcn', @(s, e) fprintf('<etat %d>\\n', e.Value));"
            "la = uilabel(fa, 'Tag', 'l', 'Text', 'Gain :', 'Position', [20 290 80 22]);"
            "ea = uieditfield(fa, 'Tag', 'e', 'Position', [110 290 120 22], "
            "'ValueChangingFcn', @(s, e) fprintf('<passe %s/%s>\\n', e.Value, s.Value), "
            "'ValueChangedFcn', @(s, e) fprintf('<texte %s>\\n', e.Value));"
            "na = uieditfield(fa, 'numeric', 'Tag', 'n', 'Position', [250 290 100 22], "
            "'Limits', [0 10], 'Value', 5, 'ValueDisplayFormat', '%.1f V', "
            "'ValueChangedFcn', @(s, e) fprintf('<nombre %g apres %g>\\n', e.Value, "
            "e.PreviousValue));"
            "ca = uicheckbox(fa, 'Tag', 'c', 'Position', [240 20 90 22], "
            "'ValueChangedFcn', @(s, e) fprintf('<case %d>\\n', e.Value));"
            "da = uidropdown(fa, 'Tag', 'd', 'Position', [20 250 110 22], 'Items', "
            "{'un', 'deux', 'trois'}, 'ValueChangedFcn', "
            "@(s, e) fprintf('<choix %s>\\n', e.Value));"
            "za = uilistbox(fa, 'Tag', 'z', 'Position', [20 150 110 80], 'Multiselect', 'on', "
            "'ValueChangedFcn', @(s, e) fprintf('<liste %d>\\n', numel(e.Value)));"
            "ra = uislider(fa, 'Tag', 'r', 'Position', [160 210 200 3], 'Step', 5, "
            "'ValueChangingFcn', @(s, e) fprintf('<tire %g, garde %g>\\n', e.Value, s.Value), "
            "'ValueChangedFcn', @(s, e) fprintf('<lache %g>\\n', e.Value));"
            "ua = uispinner(fa, 'Tag', 'u', 'Position', [250 250 100 22], 'Step', 2, "
            "'ValueChangingFcn', @(s, e) fprintf('<fleche %g>\\n', e.Value), "
            "'ValueChangedFcn', @(s, e) fprintf('<toupie %g>\\n', e.Value));"
            "ta = uitextarea(fa, 'Tag', 't', 'Position', [20 60 110 70], 'ValueChangedFcn', "
            "@(s, e) fprintf('<lignes %d>\\n', numel(e.Value)));"
            "ia = uiswitch(fa, 'Tag', 'i', 'Position', [200 130 45 20], 'ValueChangedFcn', "
            "@(s, e) fprintf('<interrupteur %s>\\n', e.Value));"
            "va = uilamp(fa, 'Tag', 'v', 'Position', [320 130 20 20]);"
            "ja = uigauge(fa, 'linear', 'Tag', 'j', 'Position', [160 60 200 40], 'Value', 30);");
    verifier(attendre([&] { return widget(fenetre("Appli"), "j") != nullptr; }, 30000),
             "la fenetre d'application s'ouvre, avec son titre");
    FenetreFigure* f = fenetre("Appli");
    if (!f) return 1;
    verifier(f->vue()->size() == QSize(420, 330), "a la taille de sa Position");
    capturer(f, "composants");
    auto* bouton = qobject_cast<QPushButton*>(widget(f, "b"));
    verifier(bouton && bouton->geometry() == QRect(20, 330 - 42, 110, 22),
             "le bouton est a sa place, en pixels");
    if (bouton) bouton->click();
    verifier(ecrit("<presse Tracer & voir>"), "cliquer lance ButtonPushedFcn");
    if (auto* b = qobject_cast<QPushButton*>(widget(f, "s"))) b->click();
    verifier(ecrit("<etat 1>"), "un bouton a deux etats rend sa valeur");
    if (auto* c = qobject_cast<QCheckBox*>(widget(f, "c"))) c->click();
    verifier(ecrit("<case 1>"), "une case aussi");

    auto* champ = qobject_cast<QLineEdit*>(widget(f, "e"));
    verifier(champ != nullptr, "le champ de texte existe");
    if (champ) {
        champ->setFocus();
        touche(champ, Qt::Key_A, QStringLiteral("a"));
        touche(champ, Qt::Key_B, QStringLiteral("b"));
        verifier(ecrit("<passe ab/>"), "chaque frappe lance ValueChangingFcn, Value attend");
        touche(champ, Qt::Key_Return);
        verifier(ecrit("<texte ab>"), "Entree lance ValueChangedFcn");
    }
    auto* nombre = qobject_cast<QLineEdit*>(widget(f, "n"));
    verifier(nombre && nombre->text() == QLatin1String("5.0 V"),
             "un nombre se montre dans son format");
    if (nombre) {
        nombre->setFocus();
        verifier(attendre([&] { return nombre->text() == QLatin1String("5"); }),
                 "et nu quand on le corrige");
        nombre->selectAll();
        touche(nombre, Qt::Key_7, QStringLiteral("7"));
        touche(nombre, Qt::Key_Return);
        verifier(ecrit("<nombre 7 apres 5>"), "un nombre valide lance le rappel");
        nombre->selectAll();
        touche(nombre, Qt::Key_9, QStringLiteral("99"));
        touche(nombre, Qt::Key_Return);
        verifier(attendre([&] { return nombre->text() == QLatin1String("7"); }),
                 "un nombre hors de Limits laisse la valeur d'avant");
        if (champ) champ->setFocus();
        verifier(attendre([&] { return nombre->text() == QLatin1String("7.0 V"); }),
                 "le format revient quand on quitte le champ");
    }
    if (auto* d = qobject_cast<QComboBox*>(widget(f, "d"))) {
        d->setCurrentIndex(2);
        emit d->activated(2);
    }
    verifier(ecrit("<choix trois>"), "choisir dans une liste deroulante");
    if (auto* l = qobject_cast<QListWidget*>(widget(f, "z")))
        l->item(2)->setSelected(true);
    verifier(ecrit("<liste 2>"), "choisir deux elements d'une liste");
    auto* curseur = qobject_cast<CurseurApp*>(widget(f, "r"));
    verifier(curseur != nullptr, "le curseur existe");
    if (curseur) {
        verifier(curseur->mapTo(f->vue(), curseur->point(0)).toPoint() == QPoint(160, 118),
                 "sa piste est a sa Position");
        souris(curseur, QEvent::MouseButtonPress, curseur->point(20));
        souris(curseur, QEvent::MouseMove, curseur->point(41));
        verifier(ecrit("<tire 40, garde 0>"), "le tirer lance ValueChangingFcn, au pas pres");
        souris(curseur, QEvent::MouseButtonRelease, curseur->point(41));
        verifier(ecrit("<lache 40>"), "le lacher lance ValueChangedFcn");
        // Un rappel qui tarde ne rejoue pas tout le chemin de la souris.
        envoyer("nTire = 0; ra.ValueChangingFcn = @(s, e) assignin('base', 'nTire', "
                "evalin('base', 'nTire') + 1); h = tic; while toc(h) < 0.6, end; "
                "disp('<libre>')");
        attendre([&] { return principale.occupe(); });
        souris(curseur, QEvent::MouseButtonPress, curseur->point(45));
        for (int v = 50; v <= 90; v += 5) souris(curseur, QEvent::MouseMove, curseur->point(v));
        souris(curseur, QEvent::MouseButtonRelease, curseur->point(90));
        verifier(ecrit("<lache 90>"), "un curseur tire pendant un calcul finit a sa valeur");
        envoyer("fprintf('<tires %d>\\n', nTire)");
        verifier(ecrit("<tires 1>"), "les valeurs passees entre-temps ne font qu'un rappel");
        envoyer("ra.Value = 80;");
        verifier(attendre([&] { return curseur->valeur() == 80; }),
                 "le programme deplace le pouce");
    }
    if (auto* t = qobject_cast<ToupieApp*>(widget(f, "u"))) {
        t->setFocus();
        t->stepUp();
        verifier(ecrit("<fleche 2>"), "une fleche lance ValueChangingFcn");
        touche(t, Qt::Key_Return);
        verifier(ecrit("<toupie 2>"), "Entree lance ValueChangedFcn");
    }
    if (auto* z = qobject_cast<QPlainTextEdit*>(widget(f, "t"))) {
        z->setFocus();
        z->setPlainText(QStringLiteral("un\ndeux"));
        if (champ) champ->setFocus();
    }
    verifier(ecrit("<lignes 2>"), "quitter une zone de texte la valide");
    if (QWidget* i = widget(f, "i")) cliquer(i, QPointF(i->width() / 2.0, i->height() / 2.0));
    verifier(ecrit("<interrupteur On>"), "un clic bascule l'interrupteur");
    envoyer("ba.Enable = 'off'; la.Text = 'Phase :'; ca.Visible = 'off'; va.Color = 'r';"
            "fa.Name = 'Appli 2';");
    verifier(attendre([&] { return fenetre("Appli 2") != nullptr && !bouton->isEnabled(); }),
             "Enable et Name se voient");
    auto* etiquette = qobject_cast<QLabel*>(widget(f, "l"));
    verifier(etiquette && etiquette->text() == QLatin1String("Phase :"), "Text se voit");
    verifier(widget(f, "c")->isHidden(), "Visible aussi");
    envoyer("delete(ba); close(fa);");
    verifier(attendre([&] { return fenetre("Appli 2") == nullptr; }), "close ferme la fenetre");

    // --- une grille, un panneau, des onglets, des axes -----------------------
    envoyer("fg = uifigure('Name', 'Grille', 'Position', [150 150 500 360]);"
            "gg = uigridlayout(fg, [2 2]); gg.ColumnWidth = {150, '1x'}; "
            "gg.RowHeight = {'1x', 30};"
            "pg = uibuttongroup(gg, 'Title', 'Couleur', 'SelectionChangedFcn', "
            "@(s, e) fprintf('<radio %s>\\n', e.NewValue.Text));"
            "r1 = uiradiobutton(pg, 'Text', 'Rouge', 'Position', [10 60 100 22]);"
            "r2 = uiradiobutton(pg, 'Tag', 'r2', 'Text', 'Vert', 'Position', [10 30 100 22]);"
            "og = uitabgroup(gg, 'Tag', 'o', 'SelectionChangedFcn', "
            "@(s, e) fprintf('<onglet %s>\\n', e.NewValue.Title));"
            "o1 = uitab(og, 'Title', 'Courbe'); o2 = uitab(og, 'Title', 'Table');"
            "g1 = uigridlayout(o1, [1 1]); ag = uiaxes(g1, 'Tag', 'a'); plot(ag, 1:5, "
            "[3 1 4 1 5]); title(ag, 'Mesures');"
            "tg = uitable(o2, 'Tag', 't', 'Data', magic(4), 'Position', [10 10 250 150]);"
            "bg = uibutton(gg, 'Tag', 'b', 'Text', 'Fermer', 'ButtonPushedFcn', "
            "@(s, e) uiresume(fg)); bg.Layout.Column = [1 2];");
    verifier(attendre([&] { return widget(fenetre("Grille"), "b") != nullptr; }),
             "la fenetre a grille s'ouvre");
    f = fenetre("Grille");
    if (!f) return 1;
    capturer(f, "grille");
    bouton = qobject_cast<QPushButton*>(widget(f, "b"));
    verifier(bouton && bouton->geometry() == QRect(10, 320, 480, 30),
             "un bouton occupe les deux colonnes de la grille");
    f->resize(f->width() + 100, f->height());
    verifier(attendre([&] { return bouton->width() == 580; }), "la grille suit la fenetre");
    if (auto* r = qobject_cast<QRadioButton*>(widget(f, "r2"))) r->click();
    verifier(ecrit("<radio Vert>"), "un bouton radio lance le rappel de son groupe");
    QWidget *axes = widget(f, "a"), *table = widget(f, "t");
    auto* vue = qobject_cast<VueFigure*>(axes);
    verifier(vue && attendre([&] {
                 vue->grab();
                 return vue->cadres().size() == 1;
             }),
             "uiaxes se peint dans son widget");
    f->vue()->grab();
    verifier(f->vue()->cadres().empty(), "et non dans le fond de la fenetre");
    verifier(axes && axes->isVisible() && table && !table->isVisible(),
             "un onglet ne montre que sa page");
    auto* onglets = qobject_cast<OngletsApp*>(widget(f, "o"));
    verifier(onglets && onglets->barre()->count() == 2, "les onglets portent leurs titres");
    if (onglets) cliquer(onglets->barre(), onglets->barre()->tabRect(1).center());
    verifier(ecrit("<onglet Table>"), "cliquer un onglet lance SelectionChangedFcn");
    verifier(attendre([&] { return table->isVisible() && !axes->isVisible(); }),
             "et montre l'autre page");
    capturer(f, "onglet");
    // Le clavier et la molette changent d'onglet comme un clic.
    if (onglets) touche(onglets->barre(), Qt::Key_Left);
    verifier(ecrit("<onglet Courbe>") && attendre([&] { return axes->isVisible(); }),
             "une fleche sur la barre change aussi de page");
    if (onglets) {
        QWheelEvent molette(QPointF(5, 5), onglets->barre()->mapToGlobal(QPointF(5, 5)),
                            QPoint(), QPoint(0, -120), Qt::NoButton, Qt::NoModifier,
                            Qt::NoScrollPhase, false);
        QCoreApplication::sendEvent(onglets->barre(), &molette);
        const bool suivi = attendre([&] {
            return axes->isVisible() == (onglets->barre()->currentIndex() == 0);
        });
        verifier(suivi, "et la molette ne laisse pas l'onglet sans sa page");
        onglets->barre()->setCurrentIndex(1);
        attendre([&] { return table->isVisible(); });
    }
    auto* tableau = qobject_cast<QTableWidget*>(table);
    verifier(tableau && tableau->rowCount() == 4 && tableau->item(0, 0)->text() ==
                                                        QLatin1String("16"),
             "le tableau montre ses donnees");

    // --- uiwait, uiresume, uiconfirm, uialert ---------------------------------
    envoyer("uiwait(fg); disp('<repris>');");
    verifier(attendre([&] { return principale.occupe(); }), "uiwait attend");
    if (bouton) bouton->click();
    verifier(ecrit("<repris>"), "uiresume rend la main");
    auto boite = [&]() -> BoiteApp* {
        for (BoiteApp* b : f->vue()->findChildren<BoiteApp*>())
            if (!b->isHidden()) return b;
        return nullptr;
    };
    envoyer("reponse = uiconfirm(fg, 'Fermer le document ?', 'Fermeture', 'Options', "
            "{'Fermer', 'Garder', 'Annuler'}, 'CancelOption', 3); disp(['<' reponse '>']);");
    verifier(attendre([&] { return boite() != nullptr; }), "uiconfirm montre sa boite");
    verifier(boite() && boite()->size() == f->vue()->size(), "modale, elle couvre la fenetre");
    capturer(f, "confirmer");
    // Le clavier est a la boite, et n'en sort pas.
    auto dedans = [&] {
        QWidget* foyer = f->focusWidget();
        return boite() && foyer && (foyer == boite() || boite()->isAncestorOf(foyer));
    };
    verifier(attendre([&] { return dedans(); }), "la boite prend le clavier");
    bool reste = true;
    for (int k = 0; k < 7; ++k) {
        if (QWidget* foyer = f->focusWidget())
            touche(foyer, k < 4 ? Qt::Key_Tab : Qt::Key_Backtab);
        reste = reste && dedans();
    }
    verifier(reste, "Tab tourne parmi ses boutons");
    if (boite())
        for (QPushButton* b : boite()->findChildren<QPushButton*>())
            if (b->text() == QLatin1String("Garder")) { b->click(); break; }
    verifier(ecrit("<Garder>"), "et rend le bouton choisi");
    verifier(attendre([&] { return boite() == nullptr; }), "la boite s'en va");
    envoyer("uialert(fg, 'Introuvable', 'Fichier', 'CloseFcn', @(s, e) disp('<ferme>'));");
    verifier(attendre([&] { return boite() != nullptr; }), "uialert montre sa boite");
    attendre([&] { return f->focusWidget() && boite()->isAncestorOf(f->focusWidget()); });
    if (QWidget* foyer = f->focusWidget()) touche(foyer, Qt::Key_Escape);
    verifier(ecrit("<ferme>"), "Echap la ferme et lance CloseFcn");

    // Une question, repondue d'Entree sans toucher la souris.
    envoyer("disp(['<entree ' uiconfirm(fg, 'Oui ?', 'Question', 'Options', "
            "{'Oui', 'Non'}, 'DefaultOption', 2) '>']);");
    attendre([&] { return boite() && f->focusWidget() &&
                          boite()->isAncestorOf(f->focusWidget()); });
    if (QWidget* foyer = f->focusWidget()) touche(foyer, Qt::Key_Return);
    verifier(ecrit("<entree Non>"), "Entree choisit le bouton par defaut");

    // La croix ferme la fenetre, ou laisse CloseRequestFcn decider.
    envoyer("fg.CloseRequestFcn = @(s, e) disp('<demande>');");
    attendre([&] { return !principale.occupe(); });
    verifier(attendre([&] {
                 f->close();
                 return console->toPlainText().contains(QLatin1String("<demande>"));
             }),
             "la croix lance CloseRequestFcn");
    verifier(fenetre("Grille") != nullptr, "qui garde la fenetre");
    envoyer("delete(fg);");
    verifier(attendre([&] { return fenetre("Grille") == nullptr; }), "delete la supprime");

    // --- les autres formes, et les gestes qui defont la fenetre ---------------
    envoyer("fv = uifigure('Name', 'Formes', 'Position', [100 100 520 340]);"
            "uislider(fv, 'Tag', 'rv', 'Orientation', 'vertical', 'Position', [30 40 3 200], "
            "'ValueChangedFcn', @(s, e) fprintf('<vertical %g>\\n', e.Value));"
            "uiswitch(fv, 'toggle', 'Tag', 'iv', 'Position', [120 60 20 45]);"
            "uiswitch(fv, 'rocker', 'Position', [180 60 20 45], 'Items', {'Arret', 'Marche'}, "
            "'Value', 'Marche');"
            "uigauge(fv, 'Position', [240 40 120 120], 'Value', 40, 'ScaleColors', "
            "{'green', 'red'}, 'ScaleColorLimits', [0 60; 60 100]);"
            "uigauge(fv, 'semicircular', 'Position', [380 40 120 65], 'Value', 70);"
            "uigauge(fv, 'ninetydegree', 'Position', [380 120 90 90], 'Value', 20);"
            "uidropdown(fv, 'Tag', 'dv', 'Editable', 'on', 'Position', [120 290 110 22], "
            "'Items', {'apple', 'zebre'}, "
            "'ValueChangedFcn', @(s, e) fprintf('<saisi %s>\\n', e.Value));"
            "pv = uipanel(fv, 'Title', 'Panneau', 'Position', [240 200 130 120]);"
            "uibutton(pv, 'Tag', 'bv', 'Position', [10 10 100 22], 'ButtonPushedFcn', "
            "@(s, e) delete(s.Parent));"
            "axv = uiaxes(fv, 'Tag', 'av', 'Position', [100 130 130 130]); surf(axv, peaks(15));");
    verifier(attendre([&] { return widget(fenetre("Formes"), "av") != nullptr; }),
             "la fenetre des autres formes s'ouvre");
    f = fenetre("Formes");
    if (!f || !widget(f, "av")) {
        std::printf("%s\n", qPrintable(console->toPlainText().right(1500)));
        return 1;
    }
    capturer(f, "formes");
    verifier(widget(f, "av")->geometry() == QRect(100, 80, 130, 130),
             "un petit uiaxes tient dans sa Position");
    curseur = qobject_cast<CurseurApp*>(widget(f, "rv"));
    if (curseur) {
        verifier(curseur->mapTo(f->vue(), curseur->point(0)).toPoint() == QPoint(31, 300),
                 "un curseur vertical part du bas de sa Position");
        cliquer(curseur, curseur->point(50));
    }
    verifier(ecrit("<vertical 50>"), "un clic sur sa piste y amene le pouce");
    if (auto* d = qobject_cast<QComboBox*>(widget(f, "dv"))) {
        verifier(d->isEditable(), "une liste deroulante editable");
        if (QLineEdit* l = d->lineEdit()) {
            l->setFocus();
            l->selectAll();
            touche(l, Qt::Key_Z, QStringLiteral("z"));
            touche(l, Qt::Key_Return);
        }
    }
    verifier(ecrit("<saisi z>"), "accepte un texte hors de sa liste");
    if (auto* b = qobject_cast<QPushButton*>(widget(f, "bv"))) b->click();
    verifier(attendre([&] { return widget(f, "bv") == nullptr; }),
             "un rappel peut supprimer le panneau de son bouton");
    envoyer("try, r = uiconfirm(fv, 'Continuer ?', 'Question'); disp(['<rendu ' r '>']); "
            "catch e, disp(['<interrompu ' e.identifier '>']); end");
    verifier(attendre([&] { return !f->vue()->findChildren<BoiteApp*>().isEmpty(); }),
             "la question est posee");
    f->close();
    verifier(attendre([&] { return fenetre("Formes") == nullptr && !principale.occupe(); }),
             "fermer la fenetre pendant uiconfirm rend la main");
    verifier(ecrit("<rendu Cancel>"), "avec la reponse d'annulation");

    // --- la taille prise a la souris, la saisie en cours, une figure ordinaire --
    envoyer("fr = uifigure('Name', 'Taille', 'Position', [120 120 400 300], "
            "'AutoResizeChildren', 'off', 'SizeChangedFcn', "
            "@(s, e) fprintf('<taille %d %d>\\n', s.Position(3), s.Position(4)));"
            "gr = uigridlayout(fr, [2 1]); gr.RowHeight = {22, '1x'}; "
            "er = uieditfield(gr, 'Tag', 'er', 'ValueChangingFcn', "
            "@(s, e) set(s, 'BackgroundColor', 'r', 'Tooltip', e.Value));"
            "ur = uispinner(gr, 'Tag', 'ur', 'Limits', [0 pi], 'Value', 3);");
    verifier(attendre([&] { return widget(fenetre("Taille"), "ur") != nullptr; }),
             "la fenetre a sa taille s'ouvre");
    f = fenetre("Taille");
    if (!f) return 1;
    verifier(ecrit("<taille 400 300>"), "SizeChangedFcn part quand la fenetre parait");
    for (int k = 1; k <= 10; ++k) f->resize(f->width() + 10, f->height() + 5);
    verifier(ecrit("<taille 500 350>"), "et quand on l'agrandit a la main");
    envoyer("fprintf('<grille %g, bas %d>\\n', ur.Position(3), fr.Position(2));");
    verifier(ecrit("<grille 480, bas 70>"), "Position et la grille du programme suivent");
    verifier(f->vue()->size() == QSize(500, 350), "sans que la fenetre revienne en arriere");
    envoyer("fr.Position(3:4) = [450 320];");
    verifier(attendre([&] { return f->vue()->size() == QSize(450, 320); }) &&
                 ecrit("<taille 450 320>"),
             "le programme peut la reprendre");
    envoyer("fr.Position(3:4) = [450 320]; fprintf('<encore %d>\\n', fr.Position(3));");
    verifier(ecrit("<encore 450>"), "et la redire");
    f->resize(f->width() + 50, f->height());
    verifier(ecrit("<taille 500 320>"), "la souris garde la main ensuite");
    if (auto* l = qobject_cast<QLineEdit*>(widget(f, "er"))) {
        l->setFocus();
        touche(l, Qt::Key_X, QStringLiteral("x"));
        verifier(attendre([&] {
                     return l->palette().color(QPalette::Base) == QColor(Qt::red) &&
                            l->toolTip() == QLatin1String("x");
                 }) && l->text() == QLatin1String("x"),
                 "ce que ValueChangingFcn change au champ se voit pendant la saisie");
    }
    if (auto* t = qobject_cast<ToupieApp*>(widget(f, "ur"))) {
        t->setFocus();
        t->stepUp();
        touche(t, Qt::Key_Return);
    }
    envoyer("fprintf('<pi %d>\\n', ur.Value == pi);");
    verifier(ecrit("<pi 1>"), "une fleche s'arrete a la borne, sans la depasser");
    envoyer("close(fr); fo = figure('Name', 'Ordinaire', 'NumberTitle', 'off'); "
            "go = uitabgroup(fo, 'Tag', 'go'); o1 = uitab(go, 'Title', 'Un'); "
            "o2 = uitab(go, 'Title', 'Deux'); uicontrol(o1, 'Style', 'pushbutton'); "
            "to = uitable(o2, 'Tag', 'to', 'Data', magic(3));");
    verifier(attendre([&] { return widget(fenetre("Ordinaire"), "to") != nullptr; }),
             "des onglets dans une figure ordinaire");
    f = fenetre("Ordinaire");
    if (!f) return 1;
    onglets = qobject_cast<OngletsApp*>(widget(f, "go"));
    table = widget(f, "to");
    verifier(onglets && onglets->barre()->count() == 2 && !table->isVisible() &&
                 onglets->size() == f->vue()->size(),
             "la remplissent, et montrent la premiere page");
    envoyer("go.SelectedTab = o2;");
    verifier(attendre([&] { return table->isVisible(); }), "puis l'autre");
    capturer(f, "ordinaire");
    verifier(table->parentWidget()->width() == f->vue()->width() - 2,
             "a la taille de la zone des pages");
    envoyer("to.Visible = 'off';");
    verifier(attendre([&] { return table->isHidden(); }), "Visible cache un tableau");
    envoyer("go.Visible = 'off';");
    verifier(attendre([&] { return onglets->isHidden(); }), "et un groupe d'onglets");
    envoyer("close(fo);");
    verifier(attendre([&] { return fenetre("Ordinaire") == nullptr; }), "la figure se ferme");

    const QString tout = console->toPlainText();
    verifier(!tout.contains(QLatin1String("Error")), "aucune erreur dans la console");
    if (echecs) std::printf("%s\n", qPrintable(tout.right(3000)));

    if (echecs == 0)
        std::printf("uifigure au bureau : toutes les verifications passent (%d)\n",
                    verifications);
    else
        std::printf("uifigure au bureau : %d ECHEC(S) sur %d\n", echecs, verifications);
    return echecs == 0 ? 0 : 1;
}
