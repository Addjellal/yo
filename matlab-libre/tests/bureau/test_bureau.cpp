// test_bureau.cpp — le bureau natif, verifie sans ouvrir de fenetre.
//
// Tourne sur le greffon « offscreen » de Qt : la fenetre est construite,
// peinte et pilotee pour de vrai, mais rien ne s'affiche. Ce qui est
// verifie est ce qu'on ne voit pas a l'oeil — l'espace de travail qui suit
// l'interpreteur, la figure qui se peint, le fil de calcul qui ne bloque
// pas l'interface, et la coloration qui distingue la transposee de la
// chaine de caracteres.
#include <algorithm>

#include <QScreen>
#include <QGuiApplication>
#include <QClipboard>
#include <QApplication>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QDir>
#include <QFileDialog>
#include <QDockWidget>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QImage>
#include <QContextMenuEvent>
#include <QKeyEvent>
#include <QMenu>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QPlainTextEdit>
#include <QFontMetrics>
#include <QTabWidget>
#include <QSpinBox>
#include <QToolButton>
#include <QTableWidget>
#include <QTreeWidget>
#include <QMimeData>
#include <QTreeWidgetItemIterator>
#include <QTextBrowser>
#include <QFrame>
#include <QLineEdit>
#include <QLabel>
#include <QAction>
#include <QToolBar>
#include <QListWidget>
#include <QMessageBox>
#include <QPointer>
#include <QPushButton>
#include <QProgressBar>
#include <QMenuBar>
#include <QScrollBar>
#include <QAbstractButton>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QKeyEvent>
#include <QTemporaryDir>
#include <QTextBlock>
#include <QTextLayout>
#include <QStatusBar>
#include <QTimer>

#include <cmath>
#include <clocale>
#include <cstdio>
#include <cstdlib>
#include <memory>

#include "ConsoleCommandes.h"
#include "Editeur.h"
#include "EditeurMasque.h"
#include "EditeurVariables.h"
#include "FenetreAide.h"
#include "FenetreFigure.h"
#include "FenetreInspecteur.h"
#include "FenetreProfileur.h"
#include "FenetreSimulink.h"
#include "DialogueBloc.h"
#include "DialogueConfiguration.h"
#include "ToileSimulink.h"
#include "Icone.h"
#include "Recherche.h"
#include "Ruban.h"
#include "Theme.h"
#include "FenetrePrincipale.h"
#include "Moteur.h"
#include "VueFigure.h"

namespace {

int echecs = 0;
int verifications = 0;

void verifier(bool condition, const char* quoi) {
    ++verifications;
    if (condition) {
        std::printf("  ok   %s\n", quoi);
    } else {
        std::printf("  ECHEC %s\n", quoi);
        ++echecs;
    }
}

// Fait tourner la boucle d'evenements jusqu'a ce que la condition tienne,
// ou jusqu'au delai. Sans cela, rien de ce que fait le fil de calcul
// n'arriverait jamais a la fenetre.
template <typename Condition>
bool attendre(Condition condition, int millisecondes = 8000) {
    QElapsedTimer chrono;
    chrono.start();
    // Attendre en dormant : une boucle qui ne ferait que traiter les
    // evenements tournerait a vide et prendrait un coeur entier au fil de
    // calcul qu'elle attend (sous Windows, le script de tous les blocs en
    // etait ralenti). La boucle locale se reveille au premier evenement ou
    // au bout de 5 ms.
    while (!condition() && chrono.elapsed() < millisecondes) {
        QEventLoop boucle;
        QTimer::singleShot(5, &boucle, &QEventLoop::quit);
        boucle.exec();
    }
    return condition();
}

}  // namespace

// Envoie une commande apres avoir attendu que la precedente soit finie.
// Sans cela on testerait le refus poli du bureau, pas la commande.
static bool envoyer(FenetrePrincipale& fenetre, const QString& commande) {
    if (!attendre([&] { return !fenetre.occupe(); })) return false;
    fenetre.envoyerCommande(commande);
    return true;
}

// L'inspecteur de donnees : la fenetre suit la console, et la souris agit
// sur ce que lit Simulink.sdi.
static void verifierInspecteur(FenetrePrincipale& fenetre, ConsoleCommandes* console) {
    // Ce que la console ecrit apres COMMANDE contient-il ATTENDU ?
    auto dit = [&](const QString& commande, const QString& attendu) {
        const int avant = console->toPlainText().size();
        envoyer(fenetre, commande);
        return attendre([&] {
            return !fenetre.occupe() && console->toPlainText().mid(avant).contains(attendu);
        });
    };
    auto executer = [&](const QString& commande) {
        envoyer(fenetre, commande);
        return attendre([&] { return !fenetre.occupe(); }, 20000);
    };
    executer(QStringLiteral("Simulink.sdi.clear; Simulink.sdi.clearPreferences;"));
    verifier(fenetre.findChild<FenetreInspecteur*>() == nullptr,
             "l'inspecteur n'est pas construit tant qu'on ne le demande pas");
    executer(QStringLiteral(
        "tI = (0:0.1:10)'; idA = Simulink.sdi.createRun('Mesure', 'vars', "
        "timeseries(sin(tI), tI, 'Name', 'onde'), timeseries(cos(tI), tI, 'Name', 'pente')); "
        "idB = Simulink.sdi.createRun('Essai', 'vars', "
        "timeseries(1.1*sin(tI), tI, 'Name', 'onde'), timeseries(cos(tI), tI, 'Name', "
        "'pente'));"));
    executer(QStringLiteral("Simulink.sdi.view"));
    FenetreInspecteur* inspecteur = nullptr;
    attendre([&] { return (inspecteur = fenetre.findChild<FenetreInspecteur*>()) != nullptr; });
    verifier(inspecteur && inspecteur->isVisible(), "Simulink.sdi.view ouvre l'inspecteur");
    if (!inspecteur) return;
    inspecteur->resize(1180, 760);
    auto* arbre = inspecteur->findChild<QTreeWidget*>(QStringLiteral("arbrePassages"));
    auto* traces = inspecteur->findChild<VueTraces*>(QStringLiteral("tracesInspecter"));
    auto* valeurs = inspecteur->findChild<QTableWidget*>(QStringLiteral("valeursCurseurs"));
    auto* resultats =
        inspecteur->findChild<QTableWidget*>(QStringLiteral("resultatsComparaison"));
    auto* ecarts = inspecteur->findChild<VueTraces*>(QStringLiteral("tracesComparer"));
    auto capturer = [&](const char* suffixe) {
        const char* capture = std::getenv("MATLIBRE_CAPTURE_INSPECTEUR");
        if (!capture) return;
        QCoreApplication::processEvents();
        inspecteur->grab().save(QString::fromLocal8Bit(capture) + QLatin1String(suffixe));
    };
    verifier(attendre([&] { return arbre->topLevelItemCount() == 2; }), "il liste les passages");
    verifier(arbre->topLevelItem(0)->text(0) == QLatin1String("Essai") &&
                 arbre->topLevelItem(1)->text(0) == QLatin1String("Mesure") &&
                 arbre->topLevelItem(1)->childCount() == 2 &&
                 arbre->topLevelItem(1)->child(0)->text(0) == QLatin1String("onde"),
             "le dernier en tete, et leurs signaux dessous");
    verifier(arbre->topLevelItem(1)->child(0)->checkState(0) == Qt::Unchecked,
             "rien n'est coche d'office");

    // Une coche trace, et la console le voit.
    arbre->topLevelItem(1)->child(0)->setCheckState(0, Qt::Checked);
    verifier(dit(QStringLiteral("disp(['coche ', num2str(getSignalByIndex("
                                "Simulink.sdi.getRun(idA), 1).Checked)])"),
                 QStringLiteral("coche 1")),
             "une coche trace le signal");
    executer(QStringLiteral("sB = getSignalByIndex(Simulink.sdi.getRun(idB), 1); "
                            "sB.Checked = true; sB.InterpMethod = 'zoh';"));
    verifier(attendre([&] {
                 return arbre->topLevelItem(0)->child(0)->checkState(0) == Qt::Checked;
             }),
             "et ce que trace la console se coche");

    // Deux curseurs, leurs valeurs, et un curseur tire a la souris.
    executer(QStringLiteral("Simulink.sdi.setCursorPositions(Left=2, Right=5.05)"));
    verifier(attendre([&] { return valeurs->isVisible() && valeurs->rowCount() == 2; }),
             "les curseurs montrent leurs valeurs");
    auto texte = [](QTableWidget* t, int l, int c) {
        return t->item(l, c) ? t->item(l, c)->text() : QString();
    };
    // sin(2) = 0.909297 ; entre 5 et 5.1, la moyenne de sin(5) et sin(5.1)
    // est -0.942369 ; 1.1*sin(5) = -1.05482, tenu.
    verifier(texte(valeurs, 0, 2) == QLatin1String("0.909297") &&
                 texte(valeurs, 0, 3) == QLatin1String("-0.942369*"),
             "une valeur interpolee porte un asterisque");
    verifier(texte(valeurs, 1, 3) == QLatin1String("-1.05482*"),
             "un signal en zoh garde sa derniere valeur");
    capturer("-inspecter.png");
    auto souris = [](QWidget* vue, QEvent::Type genre, const QPointF& point) {
        QMouseEvent e(genre, point, vue->mapToGlobal(point), Qt::LeftButton,
                      genre == QEvent::MouseButtonRelease ? Qt::NoButton : Qt::LeftButton,
                      Qt::NoModifier);
        QCoreApplication::sendEvent(vue, &e);
    };
    (void)traces->grab();
    verifier(traces->cadres().size() == 1, "une seule case d'office");
    if (traces->cadres().size() == 1) {
        const matlibre::CadreAxe cadre = traces->cadres()[0];
        double x = 0, y = 0, arrivee = 0;
        pixelDuPoint(cadre, 2, 0, 0, x, y);
        pixelDuPoint(cadre, 8, 0, 0, arrivee, y);
        souris(traces, QEvent::MouseButtonPress, QPointF(x, y));
        souris(traces, QEvent::MouseMove, QPointF(arrivee, y));
        souris(traces, QEvent::MouseButtonRelease, QPointF(arrivee, y));
        verifier(dit(QStringLiteral("[tG, tD] = Simulink.sdi.getCursorPositions; "
                                    "disp(['places ', num2str(tG), ' ', "
                                    "num2str(abs(tD - 8) < 0.05)])"),
                     QStringLiteral("places 5.05 1")),
                 "un curseur tire au-dela de l'autre echange sa place");
    }
    // Un renommage dans l'arbre.
    arbre->topLevelItem(1)->setText(0, QStringLiteral("Banc"));
    verifier(dit(QStringLiteral("disp(['nom ', Simulink.sdi.getRun(idA).Name])"),
                 QStringLiteral("nom Banc")),
             "renommer dans l'arbre renomme le passage");
    // La grille, et la case active.
    executer(QStringLiteral("Simulink.sdi.setSubPlotLayout(2, 1)"));
    verifier(attendre([&] {
                 (void)traces->grab();
                 return traces->cadres().size() == 2;
             }),
             "la grille suit setSubPlotLayout");
    if (traces->cadres().size() == 2) {
        const matlibre::CadreAxe bas = traces->cadres()[1];
        const QPointF milieu(bas.gauche + 20, (bas.haut + bas.bas) / 2);
        souris(traces, QEvent::MouseButtonPress, milieu);
        souris(traces, QEvent::MouseButtonRelease, milieu);
        verifier(attendre([&] {
                     return arbre->topLevelItem(1)->child(0)->checkState(0) == Qt::Unchecked;
                 }),
                 "un clic rend une case active, et les coches sont les siennes");
        arbre->topLevelItem(1)->child(1)->setCheckState(0, Qt::Checked);
        verifier(dit(QStringLiteral("disp(['case ', mat2str(getSignalByIndex("
                                    "Simulink.sdi.getRun(idA), 2).matlibre_traces)])"),
                     QStringLiteral("case [2 1]")),
                 "un signal coche va dans la case active");
        capturer("-grille.png");
    }

    // Comparer deux passages.
    executer(QStringLiteral("Simulink.sdi.view(Simulink.sdi.GUITabType.CompareRuns)"));
    auto* bouton = inspecteur->findChild<QPushButton*>(QStringLiteral("boutonComparer"));
    verifier(attendre([&] { return bouton->isVisible(); }), "view ouvre le volet Comparer");
    bouton->click();
    verifier(attendre([&] { return resultats->rowCount() == 2; }), "Comparer rend un resultat "
                                                                   "par signal");
    verifier(resultats->item(0, 1)->data(Qt::UserRole).toString() ==
                     QLatin1String("OutOfTolerance") &&
                 resultats->item(1, 1)->data(Qt::UserRole).toString() ==
                     QLatin1String("WithinTolerance"),
             "et son issue");
    (void)ecarts->grab();
    verifier(ecarts->cadres().size() == 2 && resultats->currentRow() == 0,
             "les courbes du premier ecart se tracent");
    capturer("-comparer.png");
    resultats->item(0, 4)->setText(QStringLiteral("0,11"));
    verifier(attendre([&] {
                 return resultats->item(0, 1)->data(Qt::UserRole).toString() ==
                        QLatin1String("WithinTolerance");
             }),
             "une tolerance ecrite dans la table refait la comparaison");
    capturer("-tolerance.png");

    // Le menu de la liste : les epaisseurs sont celles que LineWidth accepte.
    executer(QStringLiteral("Simulink.sdi.view(Simulink.sdi.GUITabType.InspectSignals)"));
    attendre([&] { return arbre->isVisible(); });
    QTreeWidgetItem* premierSignal = arbre->topLevelItem(0)->child(0);
    arbre->scrollToItem(premierSignal);
    QStringList epaisseurs;
    QTimer::singleShot(0, [&] {
        auto* menu = qobject_cast<QMenu*>(QApplication::activePopupWidget());
        if (!menu) return;
        for (QAction* a : menu->actions())
            if (a->menu() && a->text() == QString::fromUtf8("Épaisseur")) {
                for (QAction* e : a->menu()->actions()) epaisseurs << e->text();
                a->menu()->actions().last()->trigger();
            }
        menu->close();
    });
    QMetaObject::invokeMethod(arbre, "customContextMenuRequested",
                              Q_ARG(QPoint, arbre->visualItemRect(premierSignal).center()));
    bool entieres = !epaisseurs.isEmpty();
    for (const QString& e : epaisseurs) {
        bool lu = false;
        const int v = e.toInt(&lu);
        entieres = entieres && lu && v >= 1 && v <= 20;
    }
    verifier(entieres, "le menu n'offre que des epaisseurs entieres, de 1 a 20");
    verifier(!epaisseurs.isEmpty() &&
                 dit(QStringLiteral("fprintf('epais=%d\\n', "
                                    "getSignalByIndex(Simulink.sdi.getRun(idB), 1).LineWidth)"),
                     QStringLiteral("epais=") + epaisseurs.last()),
             "et celle qu'on choisit est posee");

    // Exporter : un nom sans extension prend « .mat », et un fichier deja la
    // n'est pas ecrase sans question.
    QTemporaryDir bacExport;
    const QString sansExtension = bacExport.filePath(QStringLiteral("mesure"));
    const QString avecExtension = sansExtension + QStringLiteral(".mat");
    bool question = false;
    auto exporterSous = [&](const QString& nom) {
        arbre->setCurrentItem(arbre->topLevelItem(0));
        QTimer::singleShot(0, [&question, nom] {
            auto* boite = qobject_cast<QFileDialog*>(QApplication::activeModalWidget());
            if (!boite) return;
            if (auto* champ = boite->findChild<QLineEdit*>()) champ->setText(nom);
            QTimer::singleShot(0, [&question] {
                auto* demande = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
                question = demande != nullptr;
                if (demande) demande->button(QMessageBox::No)->click();
            });
            if (auto* boutons = boite->findChild<QDialogButtonBox*>())
                boutons->button(QDialogButtonBox::Save)->click();
            if (boite->isVisible()) boite->reject();   // reste ouverte quand on a refuse d'ecraser
        });
        for (QAction* a : inspecteur->findChildren<QAction*>())
            if (a->text() == QLatin1String("Exporter")) a->trigger();
        attendre([&] { return !fenetre.occupe(); });
    };
    exporterSous(sansExtension);
    verifier(attendre([&] { return QFileInfo::exists(avecExtension); }) && !question,
             "un nom sans extension s'exporte en .mat, sans question");
    QFile dejaLa(avecExtension);
    if (dejaLa.open(QIODevice::WriteOnly)) dejaLa.write("a garder");
    dejaLa.close();
    exporterSous(sansExtension);
    attendre([] { return false; }, 300);
    QByteArray garde;
    if (dejaLa.open(QIODevice::ReadOnly)) garde = dejaLa.readAll();
    verifier(question && garde == "a garder",
             "et un fichier deja la n'est pas ecrase sans qu'on le demande");

    // Une recherche d'equilibre coupee par Ctrl-C ne laisse pas l'inspecteur
    // muet : la simulation suivante, plus bas, y parait.
    executer(QStringLiteral(
        "new_system('longI'); add_block('simulink/Sources/Sine Wave', 'longI/Onde'); "
        "add_block('simulink/Sinks/Out1', 'longI/S'); add_line('longI', 'Onde/1', 'S/1'); "
        "set_param('longI', 'MaxStep', '0.001');"));
    envoyer(fenetre, QStringLiteral("findop('longI', 1e5);"));
    attendre([&] { return fenetre.occupe(); });
    attendre([] { return false; }, 800);
    verifier(fenetre.occupe(), "findop simule longuement");
    QMetaObject::invokeMethod(&fenetre, "interrompre");
    verifier(attendre([&] { return !fenetre.occupe(); }, 15000), "Ctrl-C le coupe");
    executer(QStringLiteral("close_system('longI', 0);"));

    // Une simulation, lancee fenetre ouverte, y parait.
    executer(QStringLiteral(
        "new_system('mI'); add_block('simulink/Sources/Sine Wave', 'mI/Onde'); "
        "add_block('simulink/Sinks/Out1', 'mI/S'); add_line('mI', 'Onde/1', 'S/1'); "
        "sim('mI'); sim('mI');"));
    verifier(attendre([&] {
                 return arbre->topLevelItemCount() == 4 &&
                        arbre->topLevelItem(0)->text(0) == QLatin1String("Run 4: mI") &&
                        arbre->topLevelItem(3)->text(0) == QLatin1String("Archive (1)");
             }),
             "une simulation ajoute son passage, et archive le precedent");
    executer(QStringLiteral("Simulink.sdi.close"));
    verifier(attendre([&] { return !inspecteur->isVisible(); }), "Simulink.sdi.close la ferme");
    executer(QStringLiteral("Simulink.sdi.clear; Simulink.sdi.clearPreferences; "
                            "close_system('mI', 0); clear tI idA idB sB tG tD"));
    executer(QStringLiteral("Simulink.sdi.view"));
    verifier(attendre([&] { return inspecteur->isVisible() && arbre->topLevelItemCount() == 0; }),
             "rouverte, elle montre l'etat du moment");
    inspecteur->close();
}

// L'editeur de masque : ce qu'on y compose arrive au modele en une commande,
// que Ctrl+Z defait.
static void verifierEditeurMasque(FenetrePrincipale& fenetre, ConsoleCommandes* console) {
    auto executer = [&](const QString& commande) {
        envoyer(fenetre, commande);
        return attendre([&] { return !fenetre.occupe(); }, 20000);
    };
    auto dit = [&](const QString& commande, const QString& attendu) {
        attendre([&] { return !fenetre.occupe(); }, 20000);
        const int avant = console->toPlainText().size();
        envoyer(fenetre, commande);
        return attendre([&] {
            return !fenetre.occupe() && console->toPlainText().mid(avant).contains(attendu);
        });
    };
    executer(QStringLiteral(
        "clear; mMasque = add_block(new_system('mMasque'), 'gain', 'ampli', 'Gain', '2*K'); "
        "mBoite = add_block(new_system('mBoite'), 'gain', 'g', 'Gain', '1'); "
        "mMasque = add_block(mMasque, 'subsystem', 'boite', 'Model', mBoite);"));
    QMetaObject::invokeMethod(&fenetre, "montrerSimulink");
    auto* simulink = fenetre.findChild<FenetreSimulink*>();
    verifier(simulink != nullptr, "l'editeur Simulink s'ouvre");
    if (!simulink) return;
    simulink->resize(1200, 800);
    const auto bloc = [&](const char* nom) -> const BlocSchema* {
        for (const BlocSchema& b : simulink->schemaAffiche().blocs)
            if (b.nom == QLatin1String(nom)) return &b;
        return nullptr;
    };
    attendre([&] {
        const auto trouves =
            simulink->listeModeles()->findItems(QStringLiteral("mMasque"), Qt::MatchExactly);
        if (trouves.isEmpty()) return false;
        simulink->listeModeles()->setCurrentItem(trouves.first());
        return true;
    });
    verifier(attendre([&] { return bloc("ampli") != nullptr; }), "le modele s'affiche");
    auto capturer = [&](QWidget* vue, const char* suffixe) {
        const char* capture = std::getenv("MATLIBRE_CAPTURE_MASQUE");
        if (!capture) return;
        QCoreApplication::processEvents();
        vue->grab().save(QString::fromLocal8Bit(capture) + QLatin1String(suffixe));
    };

    // Le menu du bloc et Ctrl+M y menent.
    QStringList entrees;
    std::unique_ptr<QMenu> menu(simulink->toile()->menuDuBloc(0, nullptr));
    QAction* creer = nullptr;
    for (QAction* a : menu->actions())
        if (a->text().startsWith(QStringLiteral("Créer un masque"))) creer = a;
    verifier(creer != nullptr, "le menu d'un bloc sans masque propose d'en creer un");
    if (!creer) return;
    creer->trigger();
    EditeurMasque* editeur = simulink->editeurMasque();
    verifier(editeur && editeur->bloc() == QLatin1String("ampli"), "et ouvre l'editeur");
    if (!editeur) return;
    verifier(attendre([&] { return editeur->pret(); }), "qui lit le masque du bloc");
    auto* palette = editeur->findChild<QListWidget*>(QStringLiteral("paletteMasque"));
    auto* liste = editeur->findChild<QTreeWidget*>(QStringLiteral("listeMasque"));
    auto* message = editeur->findChild<QLabel*>(QStringLiteral("messageMasque"));
    auto ligne = [&](const char* nom) {
        return editeur->findChild<QLineEdit*>(QLatin1String(nom));
    };
    auto texte = [&](const char* nom) {
        return editeur->findChild<QPlainTextEdit*>(QLatin1String(nom));
    };
    auto choix = [&](const char* nom) {
        return editeur->findChild<QComboBox*>(QLatin1String(nom));
    };
    auto appuyer = [&](const char* nom) {
        editeur->findChild<QPushButton*>(QLatin1String(nom))->click();
    };
    // Un clic de souris sur une entree de la palette.
    auto prendre = [&](const char* type) {
        for (int k = 0; k < palette->count(); ++k) {
            if (palette->item(k)->data(Qt::UserRole).toString() != QLatin1String(type)) continue;
            palette->scrollToItem(palette->item(k));
            const QPoint p = palette->visualItemRect(palette->item(k)).center();
            const QPointF global = palette->viewport()->mapToGlobal(QPointF(p));
            QMouseEvent bas(QEvent::MouseButtonPress, p, global, Qt::LeftButton, Qt::LeftButton,
                            Qt::NoModifier);
            QMouseEvent haut(QEvent::MouseButtonRelease, p, global, Qt::LeftButton, Qt::NoButton,
                             Qt::NoModifier);
            QCoreApplication::sendEvent(palette->viewport(), &bas);
            QCoreApplication::sendEvent(palette->viewport(), &haut);
        }
    };
    prendre("edit");
    verifier(liste->topLevelItemCount() == 1 &&
                 liste->topLevelItem(0)->text(2) == QLatin1String("Parameter1"),
             "un clic dans la palette ajoute un parametre");
    ligne("masqueName")->setText(QStringLiteral("K"));
    ligne("masquePrompt")->setText(QStringLiteral("Gain de l'ampli"));
    choix("masqueValue")->setEditText(QStringLiteral("3"));
    prendre("popup");
    ligne("masqueName")->setText(QStringLiteral("mode"));
    texte("masqueTypeOptions")->setPlainText(QStringLiteral("lent\nvite"));
    verifier(choix("masqueValue")->count() == 2 &&
                 choix("masqueValue")->currentText() == QLatin1String("lent"),
             "un menu prend son premier choix");
    choix("masqueValue")->setCurrentIndex(1);
    // Corriger un choix, frappe apres frappe, garde celui qui est pris.
    for (const char* frappe : {"lente\nvite", "lent\nvite", "lent\nvit", "lent\nvi",
                               "lent\nvif", "lent\nvi", "lent\nvit", "lent\nvite"})
        texte("masqueTypeOptions")->setPlainText(QLatin1String(frappe));
    verifier(choix("masqueValue")->currentText() == QLatin1String("vite"),
             "corriger les choix d'un menu ne change pas celui qui est pris");
    texte("masqueTypeOptions")->setPlainText(QStringLiteral("lent"));
    const bool attend = choix("masqueValue")->currentText() == QLatin1String("vite");
    QFocusEvent sortie(QEvent::FocusOut);
    QCoreApplication::sendEvent(texte("masqueTypeOptions"), &sortie);
    verifier(attend && choix("masqueValue")->currentText() == QLatin1String("lent"),
             "un choix retire laisse sa place au premier, une fois le champ quitte");
    texte("masqueTypeOptions")->setPlainText(QStringLiteral("lent\nvite"));
    choix("masqueValue")->setCurrentIndex(1);
    verifier(liste->topLevelItem(0)->text(1) == QLatin1String("Gain de l'ampli") &&
                 liste->topLevelItem(1)->text(2) == QLatin1String("mode"),
             "la liste suit les proprietes");
    appuyer("monterParametre");
    verifier(liste->topLevelItem(0)->text(2) == QLatin1String("mode"), "les lignes se rangent");
    appuyer("descendreParametre");
    // Lacher ENTREE, une ligne de la palette ou de la liste, en un point de la
    // liste. La plateforme sans ecran de Qt ne mene aucun glisser : on donne a
    // la liste ce que la vue d'ou l'on tire y aurait mis.
    auto lacher = [&](QAbstractItemView* source, int entree, const QPoint& ou) {
        std::unique_ptr<QMimeData> contenu(
            source->model()->mimeData({source->model()->index(entree, 0)}));
        QDragEnterEvent entre(ou, Qt::CopyAction, contenu.get(), Qt::LeftButton, Qt::NoModifier);
        QCoreApplication::sendEvent(liste->viewport(), &entre);
        QDragMoveEvent survol(ou, Qt::CopyAction, contenu.get(), Qt::LeftButton, Qt::NoModifier);
        QCoreApplication::sendEvent(liste->viewport(), &survol);
        QDropEvent lache(ou, Qt::CopyAction, contenu.get(), Qt::NoButton, Qt::NoModifier);
        QCoreApplication::sendEvent(liste->viewport(), &lache);
        return survol.isAccepted() && lache.isAccepted();
    };
    auto rangs = [&] {
        QStringList noms;
        for (int k = 0; k < liste->topLevelItemCount(); ++k)
            noms << liste->topLevelItem(k)->text(2);
        return noms.join(QLatin1Char(' '));
    };
    const auto cadre = [&](int k) { return liste->visualItemRect(liste->topLevelItem(k)); };
    verifier(lacher(palette, 1, QPoint(60, cadre(1).top() + 2)) &&
                 rangs() == QLatin1String("K Parameter3 mode"),
             "un controle tire de la palette se pose entre deux lignes");
    verifier(lacher(liste, 0, QPoint(60, cadre(2).bottom())) &&
                 rangs() == QLatin1String("Parameter3 mode K"),
             "une ligne se range en la tirant");
    lacher(liste, 2, QPoint(60, cadre(0).top() + 1));
    liste->setCurrentItem(liste->topLevelItem(1));
    appuyer("retirerParametre");
    verifier(rangs() == QLatin1String("K mode"), "et « Retirer » en enleve une");
    liste->setCurrentItem(liste->topLevelItem(1));
    ligne("MaskType")->setText(QStringLiteral("Ampli"));
    texte("MaskDescription")->setPlainText(QStringLiteral("Un gain\nsur deux lignes"));
    texte("MaskDisplay")->setPlainText(QStringLiteral("disp(sprintf('K=%d %1', K))"));
    texte("MaskInitialization")->setPlainText(QStringLiteral("a = inconnue;"));
    capturer(editeur, "-parametres.png");

    // L'essai ne range rien, et montre l'erreur.
    appuyer("essayerMasque");
    verifier(attendre([&] { return message->text().contains(QLatin1String("inconnue")); }) &&
                 bloc("ampli")->typeMasque.isEmpty(),
             "l'essai montre l'erreur du code, sans rien ranger");
    texte("MaskInitialization")->setPlainText(QStringLiteral("a = 2*K; % l'essai"));
    appuyer("essayerMasque");
    verifier(attendre([&] { return message->text().contains(QLatin1String("sans erreur")); }),
             "un code juste passe l'essai");
    // Un code qui change le modele n'est pas joue, et l'essai le dit.
    texte("MaskInitialization")
        ->setPlainText(QStringLiteral("set_param(gcb, 'Tag', 'essai');"));
    appuyer("essayerMasque");
    verifier(attendre([&] {
                 return message->text().contains(QString::fromUtf8("n'a pas été exécuté"));
             }),
             "un code qui change le modele n'est pas joue, et l'essai le dit");
    // Un code sans fin : le bouton d'arret rend la main.
    texte("MaskInitialization")->setPlainText(QStringLiteral("while true, a = 1; end"));
    appuyer("enregistrerMasque");
    auto* arreter = fenetre.findChild<QToolButton*>(QStringLiteral("boutonArreter"));
    verifier(attendre([&] { return arreter && arreter->isEnabled(); }),
             "un essai qui dure laisse le bouton d'arret actif");
    QMetaObject::invokeMethod(&fenetre, "interrompre");
    verifier(attendre([&] { return message->text().contains(QLatin1String("interrompu")); }) &&
                 !bloc("ampli")->masque,
             "il coupe l'essai, et rien n'est enregistre");
    texte("MaskInitialization")->setPlainText(QStringLiteral("a = 2*K; % l'essai"));
    ligne("masqueName")->setText(QStringLiteral("K"));
    appuyer("enregistrerMasque");
    verifier(attendre([&] { return message->text().contains(QLatin1String("already has")); }) &&
                 bloc("ampli")->typeMasque.isEmpty(),
             "un nom pris deux fois ne s'enregistre pas");
    ligne("masqueName")->setText(QStringLiteral("mode"));
    verifier(editeur->modifie(), "l'editeur sait qu'il porte des changements");
    appuyer("enregistrerMasque");
    // Ce qu'on tape pendant l'essai n'en est pas : c'est le masque essaye qui
    // s'enregistre, et la suite reste a enregistrer.
    ligne("masqueName")->setText(QStringLiteral("1a"));
    verifier(attendre([&] {
                 const BlocSchema* b = bloc("ampli");
                 return b && b->masque && b->typeMasque == QLatin1String("Ampli") &&
                        !b->icone.elements.isEmpty();
             }),
             "le masque s'enregistre");
    verifier(editeur->modifie() && ligne("masqueName")->text() == QLatin1String("1a"),
             "tel qu'on l'a essaye ; ce qu'on tapait pendant ce temps reste a enregistrer");
    ligne("masqueName")->setText(QStringLiteral("mode"));
    verifier(!editeur->modifie() && simulink->editeurMasque() == editeur && editeur->isVisible(),
             "et l'editeur reste ouvert");
    const BlocSchema* vu = bloc("ampli");
    verifier(vu->parametresNoms ==
                     QStringList({QStringLiteral("K"), QStringLiteral("mode")}) &&
                 vu->parametresValeurs ==
                     QStringList({QStringLiteral("3"), QStringLiteral("vite")}) &&
                 vu->parametresLibelles.value(0) == QLatin1String("Gain de l'ampli"),
             "avec ses parametres dans l'ordre");
    verifier(vu->icone.elements[0].texte.startsWith(QLatin1String("K=3")) &&
                 vu->description == QLatin1String("Un gain\nsur deux lignes"),
             "son icone et sa description");
    editeur->findChild<QTabWidget*>()->setCurrentIndex(2);
    capturer(editeur, "-icone.png");
    editeur->findChild<QTabWidget*>()->setCurrentIndex(0);

    // La boite du bloc, par « Apercu ».
    QString titre;
    auto* guet = new QTimer(simulink);
    QObject::connect(guet, &QTimer::timeout, simulink, [&] {
        auto* ouverte = simulink->findChild<DialogueBloc*>(QStringLiteral("dialogueBloc"));
        if (!ouverte) return;
        if (auto* e = ouverte->findChild<QLabel*>(QStringLiteral("enteteBloc")))
            titre = e->text();
        guet->stop();
        ouverte->reject();
    });
    guet->start(20);
    ligne("MaskType")->setText(QStringLiteral("Ampli 2"));
    appuyer("apercuMasque");
    verifier(attendre([&] { return !titre.isEmpty(); }) &&
                 titre == QLatin1String("Ampli 2 (masque)"),
             "l'apercu enregistre et ouvre la boite du bloc");
    delete guet;

    // Ce qui change ailleurs se voit dans l'editeur, et Ctrl+Z defait.
    attendre([&] { return !fenetre.occupe(); });
    executer(QStringLiteral("mMasque = set_param(mMasque, 'ampli', 'K', '9');"));
    liste->setCurrentItem(liste->topLevelItem(0));
    verifier(attendre([&] {
                 return choix("masqueValue")->currentText() == QLatin1String("9");
             }),
             "une valeur changee dans la console se lit dans l'editeur");
    QMetaObject::invokeMethod(simulink, "surAnnulation");
    verifier(attendre([&] { return ligne("MaskType")->text() == QLatin1String("Ampli"); }),
             "Ctrl+Z rend le masque d'avant, et l'editeur le suit");

    // Un parametre qu'on promeut prend la valeur du bloc, et ne l'ecrase pas.
    prendre("edit");
    ligne("masqueName")->setText(QStringLiteral("promu"));
    choix("masqueType")->setCurrentIndex(
        choix("masqueType")->findData(QStringLiteral("promote")));
    texte("masqueTypeOptions")->setPlainText(QStringLiteral("Gain"));
    appuyer("enregistrerMasque");
    verifier(attendre([&] {
                 const BlocSchema* b = bloc("ampli");
                 return b && b->parametresNoms.contains(QStringLiteral("promu")) &&
                        b->parametresValeurs.value(b->parametresNoms.indexOf(
                            QStringLiteral("promu"))) == QLatin1String("2*K");
             }),
             "un parametre promu prend la valeur du bloc");

    // Renommer le bloc : l'editeur suit.
    attendre([&] { return !fenetre.occupe(); });
    executer(QStringLiteral("mMasque = set_param(mMasque, 'ampli', 'Name', 'neuf');"));
    verifier(attendre([&] { return editeur->bloc() == QLatin1String("neuf"); }),
             "un bloc renomme garde son editeur");
    ligne("MaskType")->setText(QStringLiteral("Suivi"));
    appuyer("enregistrerMasque");
    verifier(attendre([&] {
                 return bloc("neuf") && bloc("neuf")->typeMasque == QLatin1String("Suivi");
             }),
             "qui enregistre sous le nouveau nom");
    attendre([&] { return !fenetre.occupe(); });
    executer(QStringLiteral("mMasque = set_param(mMasque, 'neuf', 'Name', 'ampli');"));
    attendre([&] { return editeur->bloc() == QLatin1String("ampli"); });

    // Un autre modele affiche, qui simule : enregistrer ce masque-ci ne
    // l'arrete pas, et la boite ne surgit pas devant lui.
    executer(QStringLiteral(
        "mVoisin = add_block(new_system('mVoisin'), 'sine wave', 'onde'); "
        "mVoisin = add_block(mVoisin, 'scope', 'vue'); "
        "mVoisin = add_line(mVoisin, 'onde', 'vue'); "
        "mVoisin = set_param(mVoisin, 'StopTime', '1e9', 'MaxStep', '0.1');"));
    attendre([&] {
        const auto trouves =
            simulink->listeModeles()->findItems(QStringLiteral("mVoisin"), Qt::MatchExactly);
        if (trouves.isEmpty()) return false;
        simulink->listeModeles()->setCurrentItem(trouves.first());
        return true;
    });
    attendre([&] { return bloc("onde") != nullptr; });
    QMetaObject::invokeMethod(simulink, "simuler");
    verifier(attendre([&] { return simulink->schemaAffiche().simulation.active; }),
             "un autre modele simule");
    ligne("MaskType")->setText(QStringLiteral("Ampli 3"));
    appuyer("apercuMasque");
    verifier(attendre([&] {
                 return message->text().contains(QString::fromUtf8("revenez au schéma"));
             }),
             "l'apercu d'un bloc qu'on ne voit pas dit ou aller");
    // Le morceau deja parti finit de toute facon : c'est la suite qui compte.
    attendre([] { return false; }, 1000);
    const double instant = simulink->schemaAffiche().simulation.t;
    verifier(attendre([&] {
                 return simulink->schemaAffiche().simulation.active &&
                        !simulink->schemaAffiche().simulation.terminee &&
                        simulink->schemaAffiche().simulation.t > instant + 1;
             }),
             "et la simulation de l'autre modele continue");
    simulink->actionArreter()->trigger();
    attendre([&] { return !simulink->schemaAffiche().simulation.active && !fenetre.occupe(); });
    simulink->listeModeles()->setCurrentItem(
        simulink->listeModeles()->findItems(QStringLiteral("mMasque"), Qt::MatchExactly).first());
    attendre([&] {
        return bloc("ampli") && bloc("ampli")->typeMasque == QLatin1String("Ampli 3");
    });
    attendre([] { return false; }, 200);
    verifier(bloc("ampli") && !simulink->findChild<DialogueBloc*>(QStringLiteral("dialogueBloc")),
             "revenu devant le bloc, aucune boite ne surgit");

    // Quitter demande avant de perdre un masque.
    auto repondre = [](QMessageBox::StandardButton bouton, int* questions) {
        QTimer::singleShot(0, [bouton, questions] {
            auto* boite = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
            if (!boite) return;
            ++*questions;
            boite->button(bouton)->click();
        });
    };
    int questions = 0;
    ligne("MaskType")->setText(QStringLiteral("Perdu"));
    repondre(QMessageBox::Cancel, &questions);
    QCloseEvent fermeture;
    QCoreApplication::sendEvent(&fenetre, &fermeture);
    verifier(questions == 1 && !fermeture.isAccepted() && simulink->editeurMasque() == editeur,
             "quitter demande avant de perdre un masque");
    ligne("MaskType")->setText(QStringLiteral("Ampli 3"));

    // La suppression ferme l'editeur.
    appuyer("supprimerMasque");
    verifier(attendre([&] { return bloc("ampli") && !bloc("ampli")->masque; }) &&
                 simulink->editeurMasque() == nullptr,
             "« Supprimer le masque » demasque le bloc et ferme l'editeur");
    verifier(dit(QStringLiteral("disp(['gain ', get_param(mMasque, 'ampli', 'Gain')])"),
                 QStringLiteral("gain 2*K")),
             "le bloc garde ses reglages");

    // « Regarder sous le masque » ouvre le bloc du menu, non celui qui est choisi.
    executer(QStringLiteral("mMasque = set_param(mMasque, 'boite', 'Mask', 'on', "
                            "'MaskVariables', 'P=@1;', 'MaskValueString', '1');"));
    attendre([&] { return bloc("boite") && bloc("boite")->masque; });
    int rangBoite = 0;
    while (simulink->schemaAffiche().blocs[rangBoite].nom != QLatin1String("boite")) ++rangBoite;
    menu.reset(simulink->toile()->menuDuBloc(rangBoite, nullptr));
    for (QAction* a : menu->actions())
        if (a->text().startsWith(QStringLiteral("Regarder sous"))) a->trigger();
    verifier(simulink->toile()->blocChoisi() != QLatin1String("boite") &&
                 simulink->cheminOuvert() == QLatin1String("boite"),
             "« Regarder sous le masque » ouvre le bloc du menu");
    attendre([&] { return bloc("g") != nullptr; });
    simulink->remonter();
    executer(QStringLiteral("mMasque = set_param(mMasque, 'boite', 'Mask', 'off');"));
    attendre([&] { return bloc("boite") && !bloc("boite")->masque; });

    // Dans un sous-systeme, le masque va au bloc du dedans.
    QMetaObject::invokeMethod(simulink, "surBlocOuvert",
                              Q_ARG(QString, QStringLiteral("boite")));
    verifier(attendre([&] { return bloc("g") != nullptr; }), "on descend dans un sous-systeme");
    QMetaObject::invokeMethod(simulink, "editerMasque", Q_ARG(QString, QStringLiteral("g")));
    editeur = simulink->editeurMasque();
    verifier(editeur && attendre([&] { return editeur->pret(); }),
             "l'editeur s'ouvre sur un bloc du dedans");
    if (!editeur) return;
    editeur->ajouterParametre(QStringLiteral("edit"));
    // On remonte avant d'enregistrer : le masque va quand meme au bon bloc.
    simulink->remonter();
    editeur->findChild<QPushButton*>(QStringLiteral("enregistrerMasque"))->click();
    verifier(attendre([&] { return !editeur->modifie(); }) &&
                 dit(QStringLiteral("disp(['vaut ', get_param(matlibre_sl_dedans(mMasque, "
                                    "'boite'), 'g', 'Parameter1')])"),
                     QStringLiteral("vaut []")),
             "et y range le masque, meme remonte au-dessus");
    // Renommer le sous-systeme qui le contient ne le perd pas non plus.
    attendre([&] { return bloc("boite") != nullptr; });
    executer(QStringLiteral("mMasque = set_param(mMasque, 'boite', 'Name', 'caisse');"));
    attendre([&] { return bloc("caisse") != nullptr; });
    editeur->findChild<QLineEdit*>(QStringLiteral("MaskType"))->setText(QStringLiteral("Loin"));
    editeur->findChild<QPushButton*>(QStringLiteral("enregistrerMasque"))->click();
    verifier(attendre([&] { return !editeur->modifie(); }) &&
                 dit(QStringLiteral("disp(['type ', get_param(matlibre_sl_dedans(mMasque, "
                                    "'caisse'), 'g', 'MaskType')])"),
                     QStringLiteral("type Loin")),
             "un sous-systeme renomme garde l'editeur ouvert sur son bloc");
    editeur->reject();
    QCoreApplication::processEvents();
    verifier(simulink->editeurMasque() == nullptr, "« Fermer » le ferme");

    // Un masque que le moteur ne peut pas lire : l'editeur se ferme quand meme.
    QMetaObject::invokeMethod(simulink, "editerMasque",
                              Q_ARG(QString, QStringLiteral("absent")));
    editeur = simulink->editeurMasque();
    if (!editeur) return;
    auto* fermer = editeur->findChild<QPushButton*>(QStringLiteral("fermerMasque"));
    verifier(attendre([&] {
                 return !editeur->findChild<QLabel*>(QStringLiteral("messageMasque"))
                             ->text().isEmpty();
             }) && !editeur->pret() && fermer->isEnabled() &&
                 !editeur->findChild<QPushButton*>(QStringLiteral("enregistrerMasque"))
                      ->isEnabled(),
             "un masque illisible le dit, et laisse fermer");
    fermer->click();
    verifier(simulink->editeurMasque() == nullptr, "l'editeur se ferme alors");
    executer(QStringLiteral("clear mMasque mBoite mVoisin"));
}

int main(int argc, char** argv) {
    // Sortie ligne a ligne : si le test meurt en cours de route, on garde
    // tout ce qui a deja ete verifie au lieu de perdre le tampon.
    // Sous Windows, _IOLBF vaut un tampon complet : un test tue par son
    // delai ne montrait rien de ce qu'il avait verifie. Sans tampon, on
    // voit ou il s'est arrete.
#ifdef _WIN32
    std::setvbuf(stdout, nullptr, _IONBF, 0);
#else
    std::setvbuf(stdout, nullptr, _IOLBF, 0);
#endif
    // Ecrit avant QApplication : un test qui ne montre meme pas cette ligne
    // s'est arrete au demarrage de Qt (greffon de plateforme introuvable).
    std::printf("--- bureau ---\n");
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication application(argc, argv);
    theme::appliquer();

    QTemporaryDir travail;
    if (travail.isValid()) QDir::setCurrent(travail.path());
    const QString dossierTravail = QDir::currentPath();
    // Un systeme regle en francais ou en allemand, ou le separateur decimal
    // est la virgule : QApplication l'adopte pour tout le programme.
    for (const char* nom : {"fr_FR.UTF-8", "de_DE.UTF-8", "fr_FR", "de_DE", "French_France.1252"})
        if (std::setlocale(LC_NUMERIC, nom)) {
            std::printf("    separateur decimal de %s\n", nom);
            break;
        }
    FenetrePrincipale fenetre;
    fenetre.resize(1280, 820);
    fenetre.show();

    auto* console = fenetre.findChild<ConsoleCommandes*>();
    auto* variables = fenetre.findChild<QTableWidget*>();
    verifier(console != nullptr, "la fenetre de commandes existe");
    verifier(variables != nullptr, "l'espace de travail existe");
    if (!console || !variables) return 1;
    // L'invite vit dans le texte, comme sous MATLAB : pas de ligne de
    // saisie separee sous la console.
    verifier(console->toPlainText().endsWith(QLatin1String(">> ")),
             "l'invite est posee dans la fenetre de commandes elle-meme");

    // L'interpreteur demarre dans son fil ; on attend qu'il reponde.
    verifier(attendre([&] { return variables->rowCount() >= 0 && console->isVisible(); }),
             "la fenetre s'ouvre");

    // --- une commande simple, et l'espace de travail qui suit -------------
    envoyer(fenetre, QStringLiteral("x = 0:0.01:2; y = sin(2*pi*x); nom = 'essai';"));
    bool vu = attendre([&] {
        for (int k = 0; k < variables->rowCount(); ++k)
            if (variables->item(k, 0) && variables->item(k, 0)->text() == QLatin1String("y"))
                return true;
        return false;
    });
    verifier(vu, "l'espace de travail montre les variables creees");

    auto ligneDe = [&](const QString& nom) {
        for (int k = 0; k < variables->rowCount(); ++k)
            if (variables->item(k, 0) && variables->item(k, 0)->text() == nom) return k;
        return -1;
    };
    int ligneY = ligneDe(QStringLiteral("y"));
    verifier(ligneY >= 0 && variables->item(ligneY, 2)->text() == QLatin1String("1x201"),
             "y est annonce 1x201, comme le veut 0:0.01:2");
    verifier(ligneY >= 0 && variables->item(ligneY, 3)->text() == QLatin1String("double"),
             "y est de classe double");
    int ligneNom = ligneDe(QStringLiteral("nom"));
    verifier(ligneNom >= 0 && variables->item(ligneNom, 3)->text() == QLatin1String("char"),
             "une chaine est annoncee char");
    // La colonne « Valeur » resume : un grand tableau n'y deverse pas son
    // rendu complet, avec ses « Columns 1 through 6 ».
    verifier(ligneY >= 0 && variables->item(ligneY, 1)->text() ==
                                QLatin1String("<1x201 double>"),
             "un grand tableau est resume par sa forme");
    verifier(ligneNom >= 0 && variables->item(ligneNom, 1)->text() ==
                                  QLatin1String("'essai'"),
             "une chaine courte est montree telle quelle");

    // --- la sortie de l'interpreteur arrive dans la console ---------------
    envoyer(fenetre, QStringLiteral("disp(max(y))"));
    verifier(attendre([&] { return console->toPlainText().contains(QLatin1String("1")); }),
             "la sortie de disp arrive dans la fenetre de commandes");
    verifier(console->toPlainText().contains(QLatin1String(">> disp(max(y))")),
             "la commande est repetee avec son invite");

    // --- le point decimal, quel que soit le reglage du systeme -------------
    envoyer(fenetre, QStringLiteral("disp([sprintf('%g', 2.5 + 0.25) '|' "
                                    "num2str(2 * str2double('3.5')) '|'])"));
    verifier(attendre([&] { return console->toPlainText().contains(QLatin1String("2.75|7|")); }),
             "les nombres gardent le point decimal sur un systeme a virgule");

    // --- les avertissements et fprintf(2, ...) -----------------------------
    // Ils partaient dans la sortie d'erreur du programme, que personne ne lit.
    envoyer(fenetre, QStringLiteral("warning('avis du bureau'), fprintf(2, 'sur la voie 2\\n')"));
    verifier(attendre([&] {
                 const QString texte = console->toPlainText();
                 return texte.contains(QLatin1String("Warning: avis du bureau")) &&
                        texte.contains(QLatin1String("\nsur la voie 2"));
             }),
             "un avertissement arrive dans la fenetre de commandes");

    // --- une erreur est signalee, sans arreter le bureau ------------------
    envoyer(fenetre, QStringLiteral("undefinedThing(3)"));
    verifier(attendre([&] { return console->toPlainText().contains(QLatin1String("Error")); }),
             "une erreur s'affiche au lieu de tuer la fenetre");
    // Une faute de frappe : comme MATLAB, la commande corrigee attend dans
    // la saisie, et Entree l'executerait.
    envoyer(fenetre, QStringLiteral("dispp(max(y))"));
    verifier(attendre([&] {
                 return console->toPlainText().contains(QLatin1String("Did you mean:"));
             }),
             "une faute de frappe appelle « Did you mean: »");
    verifier(attendre([&] { return console->commandeEnCours() == QLatin1String("disp(max(y))"); }),
             "la commande corrigee attend dans la saisie");
    // La commande suivante remplace la proposition au lieu de s'y coller.
    envoyer(fenetre, QStringLiteral("apresErreur = 42;"));
    verifier(attendre([&] { return ligneDe(QStringLiteral("apresErreur")) >= 0; }),
             "l'interpreteur repond encore apres une erreur");
    // Le fil du moteur a une pile a la mesure de la limite de recursion :
    // une fonction anonyme qui se rappelle sans fin leve une erreur au lieu
    // de faire tomber le bureau.
    envoyer(fenetre, QStringLiteral("rappel = @(g, n) g(g, n + 1); try, rappel(rappel, 0); "
                                    "catch e, idRecursion = e.identifier; end"));
    verifier(attendre([&] { return ligneDe(QStringLiteral("idRecursion")) >= 0; }, 60000),
             "une recursion sans fin s'arrete par une erreur dans le bureau");
    envoyer(fenetre, QStringLiteral("disp(idRecursion), disp(e.message)"));
    verifier(attendre([&] {
                 return console->toPlainText().contains(QLatin1String("MATLAB:recursionLimit"));
             }),
             "l'erreur est MATLAB:recursionLimit");
    verifier(attendre([&] {
                 return console->toPlainText().contains(
                     QLatin1String("Maximum recursion limit of 500 reached"));
             }),
             "la limite arrive avant la fin de la pile, comme en ligne de commande");

    envoyer(fenetre, QStringLiteral("petit = [1 2 3];"));
    verifier(attendre([&] {
                 int l = ligneDe(QStringLiteral("petit"));
                 return l >= 0 && variables->item(l, 1)->text() == QLatin1String("[1 2 3]");
             }),
             "un petit vecteur est montre en clair");

    // --- une figure : l'onglet apparait et se peint pour de vrai ----------
    envoyer(fenetre, QStringLiteral("plot(x, y); hold on; plot(x, cos(2*pi*x)); title('deux signaux'); "
        "xlabel('t'); ylabel('a'); legend('sin','cos'); grid on;"));
    VueFigure* vue = nullptr;
    FenetreFigure* fenetreFigure = nullptr;
    verifier(attendre([&] {
                 fenetreFigure = fenetre.findChild<FenetreFigure*>();
                 vue = fenetreFigure ? fenetreFigure->vue() : nullptr;
                 return vue != nullptr;
             }),
             "une fenetre de figure s'ouvre, comme sous MATLAB");
    if (fenetreFigure) {
        verifier(fenetreFigure->isWindow(), "la figure est une fenetre a part entiere");
        verifier(fenetreFigure->windowTitle().startsWith(QLatin1String("Figure 1")),
                 "la fenetre s'appelle « Figure 1 »");
        verifier(!fenetreFigure->windowIcon().isNull(), "la fenetre de figure a une icone");
    }
    if (vue) {
        vue->resize(640, 480);
        QImage image(640, 480, QImage::Format_ARGB32);
        image.fill(Qt::white);
        vue->render(&image);
        // Une figure peinte n'est pas une page blanche : on compte les
        // pixels qui ne le sont pas. Le compte exact n'a pas de sens, la
        // presence si — c'est ce qui distingue « ca a peint » de « ca a
        // plante en silence ».
        int encre = 0;
        for (int y = 0; y < image.height(); y += 2)
            for (int x = 0; x < image.width(); x += 2)
                if (qGray(image.pixel(x, y)) < 220) ++encre;
        verifier(encre > 500, "la figure est reellement peinte, pas une page blanche");
        // La courbe doit etre coloree : la palette de MATLAB, pas du gris.
        bool couleur = false;
        for (int y = 0; y < image.height() && !couleur; ++y)
            for (int x = 0; x < image.width(); ++x) {
                QColor c = image.pixelColor(x, y);
                if (std::abs(c.red() - c.blue()) > 40) { couleur = true; break; }
            }
        verifier(couleur, "la courbe est tracee dans une couleur, pas en gris");
        // La legende ne doit pas rogner son texte : on verifie qu'il reste
        // de l'encre a droite du dernier caractere, dans la boite.
        vue->resize(900, 560);
        QImage grande(900, 560, QImage::Format_ARGB32);
        grande.fill(Qt::white);
        vue->render(&grande);
        int encreLarge = 0;
        for (int y = 0; y < grande.height(); y += 2)
            for (int x = 0; x < grande.width(); x += 2)
                if (qGray(grande.pixel(x, y)) < 220) ++encreLarge;
        verifier(encreLarge > encre, "la figure se redessine quand on l'agrandit");
    }

    // --- l'echelle logarithmique se voit a l'ecran ------------------------
    //
    // « semilogx » doit dessiner une abscisse logarithmique dans la
    // fenetre, comme il le fait deja dans le SVG. Le controle est celui
    // qu'un oeil ferait : sur cinq decades, une droite y = x remplit la
    // largeur ; en echelle lineaire elle serait ecrasee contre le bord
    // gauche.
    {
        envoyer(fenetre, QStringLiteral("figure; w = logspace(-5, 5, 400); "
                                        "semilogx(w, w); grid on;"));
        VueFigure* vueLog = nullptr;
        verifier(attendre([&] {
                     for (FenetreFigure* f : fenetre.findChildren<FenetreFigure*>())
                         if (!f->isHidden() &&
                             f->windowTitle().startsWith(QLatin1String("Figure 2")))
                             vueLog = f->vue();
                     return vueLog != nullptr;
                 }),
                 "la figure de la courbe logarithmique s'ouvre");
        if (vueLog) {
            vueLog->resize(640, 480);
            QCoreApplication::processEvents();
            QImage image(640, 480, QImage::Format_ARGB32);
            image.fill(Qt::white);
            vueLog->render(&image);
            int colonnesEncrees = 0;
            for (int x = 0; x < image.width(); ++x) {
                bool encre = false;
                for (int y = 0; y < image.height() && !encre; ++y) {
                    QColor c = image.pixelColor(x, y);
                    if (c.blue() - c.red() > 60) encre = true;  // le bleu du trace
                }
                if (encre) ++colonnesEncrees;
            }
            verifier(colonnesEncrees > image.width() / 2,
                     "l'abscisse logarithmique etale la courbe sur la largeur");
            const char* capture = std::getenv("MATLIBRE_CAPTURE_FIGURE");
            if (capture) image.save(QString::fromLocal8Bit(capture));
        }
        // Refermer la sienne : la suite compte les fenetres ouvertes.
        envoyer(fenetre, QStringLiteral("close(2)"));
        verifier(attendre([&] { return !fenetre.occupe(); }), "le bureau est libre");
    }

    // --- la souris dans une figure : zoom, deplacement, rotation ----------
    //
    // Les gestes de MATLAB : la molette zoome autour du pointeur, glisser
    // deplace un axe plan et tourne un axe en perspective, la loupe arriere
    // eloigne d'un clic, « Restaurer la vue » rend les bornes d'avant. Le
    // geste entre dans la figure du moteur : xlim et view le rendent.
    {
        auto vueDe = [&](int numero) -> VueFigure* {
            VueFigure* trouvee = nullptr;
            attendre([&] {
                for (FenetreFigure* f : fenetre.findChildren<FenetreFigure*>())
                    if (!f->isHidden() &&
                        f->windowTitle().startsWith(QStringLiteral("Figure %1").arg(numero)))
                        trouvee = f->vue();
                return trouvee != nullptr;
            });
            if (trouvee) {
                trouvee->resize(640, 480);
                QImage image(640, 480, QImage::Format_ARGB32);
                trouvee->render(&image);   // le dessin pose les cadres des axes
            }
            return trouvee;
        };
        auto souris = [](QWidget* w, QEvent::Type type, const QPointF& p) {
            QMouseEvent e(type, p, w->mapToGlobal(p), Qt::LeftButton,
                          type == QEvent::MouseButtonRelease ? Qt::NoButton : Qt::LeftButton,
                          Qt::NoModifier);
            QCoreApplication::sendEvent(w, &e);
        };
        auto lire = [&](const QString& commande, const QString& attendu) {
            const int depart = console->toPlainText().size();
            envoyer(fenetre, commande);
            return attendre([&] {
                return console->toPlainText().mid(depart).contains(attendu);
            });
        };
        envoyer(fenetre, QStringLiteral("figure(5); plot(0:10, 0:10);"));
        VueFigure* vue = vueDe(5);
        verifier(vue && vue->cadres().size() == 1, "la figure dit ou est son axe");
        // Avant chaque geste, la vue doit montrer l'état du moteur, à sa
        // taille : sous charge, la mise en page de la fenêtre peut la
        // redimensionner après vueDe (700 x 452 au lieu de 640 x 480), et
        // une figure publiée en retard peut arriver entre deux gestes. On
        // traite ce qui est en attente, on fixe la taille, on repeint (les
        // cadres suivent), et l'on attend que l'axe montre la largeur
        // LARGEUR et une borne de gauche (xmin) sous XMINMAX ; le geste vise le
        // centre de l'axe tel qu'il est dessiné.
        QPointF centre;
        auto preparer = [&](double largeur, double xminMax) {
            const bool pret = attendre([&] {
                vue->resize(640, 480);
                QImage image(640, 480, QImage::Format_ARGB32);
                vue->render(&image);
                if (vue->cadres().size() != 1) return false;
                const matlibre::CadreAxe& c = vue->cadres()[0];
                return std::fabs((c.xmax - c.xmin) - largeur) < 1e-9 && c.xmin < xminMax;
            });
            if (pret) {
                const matlibre::CadreAxe& c = vue->cadres()[0];
                centre = QPointF((c.gauche + c.droite) / 2, (c.haut + c.bas) / 2);
            }
            return pret;
        };
        if (vue && vue->cadres().size() == 1) {
            verifier(preparer(10, 1e300), "la vue montre l'axe de depart, bornes [0 10]");
            QWheelEvent molette(centre, vue->mapToGlobal(centre), QPoint(), QPoint(0, 120),
                                Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase, false);
            QCoreApplication::sendEvent(vue, &molette);
            verifier(lire(QStringLiteral("l = xlim; fprintf('molette %d %s\\n', "
                                         "abs(diff(l) - 8.5) < 1e-9, xlim('mode'))"),
                          QStringLiteral("molette 1 manual")),
                     "un cran de molette rapproche de 15 %, et xlim le rend");
            // Deux crans de suite, sans repeindre entre eux : chacun compte.
            verifier(preparer(8.5, 1e300), "la vue montre le cran de molette");
            QWheelEvent avant(centre, vue->mapToGlobal(centre), QPoint(), QPoint(0, 120),
                              Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase, false);
            QWheelEvent arriere(centre, vue->mapToGlobal(centre), QPoint(), QPoint(0, -120),
                                Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase, false);
            QCoreApplication::sendEvent(vue, &avant);
            QCoreApplication::sendEvent(vue, &arriere);
            verifier(lire(QStringLiteral("fprintf('crans %d\\n', abs(diff(xlim) - 8.5) < 1e-9)"),
                          QStringLiteral("crans 1")),
                     "deux crans de suite comptent chacun : l'aller et le retour s'annulent");
            verifier(preparer(8.5, 1e300), "la vue montre les deux crans annules");
            souris(vue, QEvent::MouseButtonPress, centre);
            souris(vue, QEvent::MouseMove, centre + QPointF(60, 0));
            souris(vue, QEvent::MouseButtonRelease, centre + QPointF(60, 0));
            verifier(lire(QStringLiteral("l = xlim; fprintf('glisse %d\\n', "
                                         "l(1) < 0.75 - 0.5 && abs(diff(l) - 8.5) < 1e-9)"),
                          QStringLiteral("glisse 1")),
                     "glisser vers la droite fait venir ce qui est a gauche");
            verifier(preparer(8.5, 0.25), "la vue montre le deplacement");
            vue->choisirOutil(VueFigure::Outil::ZoomArriere);
            souris(vue, QEvent::MouseButtonPress, centre);
            souris(vue, QEvent::MouseButtonRelease, centre);
            vue->choisirOutil(VueFigure::Outil::Aucun);
            if (const char* capture = std::getenv("MATLIBRE_CAPTURE_OUTILS"))
                vue->window()->grab().save(QString::fromLocal8Bit(capture));
            verifier(lire(QStringLiteral("fprintf('loupe %d\\n', abs(diff(xlim) - 17) < 1e-9)"),
                          QStringLiteral("loupe 1")),
                     "la loupe arriere eloigne de moitie");
            vue->restaurerVue();
            verifier(lire(QStringLiteral("fprintf('retour %d %s\\n', isequal(xlim, [0 10]), "
                                         "xlim('mode'))"),
                          QStringLiteral("retour 1 auto")),
                     "Restaurer la vue rend les bornes automatiques");
        }
        // « zoom on » choisit la loupe dans la fenetre, « zoom off » la rend.
        if (vue) {
            envoyer(fenetre, QStringLiteral("zoom on"));
            verifier(attendre([&] { return vue->outil() == VueFigure::Outil::ZoomAvant; }),
                     "zoom on choisit la loupe dans la fenetre");
            envoyer(fenetre, QStringLiteral("rotate3d on"));
            verifier(attendre([&] { return vue->outil() == VueFigure::Outil::Tourner; }),
                     "rotate3d on choisit la rotation");
            envoyer(fenetre, QStringLiteral("rotate3d off"));
            verifier(attendre([&] { return vue->outil() == VueFigure::Outil::Aucun; }),
                     "rotate3d off rend les gestes par defaut");
        }
        envoyer(fenetre, QStringLiteral("figure(6); surf(peaks(12));"));
        VueFigure* espace = vueDe(6);
        verifier(espace && espace->cadres().size() == 1 && espace->cadres()[0].espace,
                 "une surface est un axe en perspective");
        if (espace && !espace->cadres().empty()) {
            const matlibre::CadreAxe c = espace->cadres()[0];
            const QPointF centre((c.gauche + c.droite) / 2, (c.haut + c.bas) / 2);
            souris(espace, QEvent::MouseButtonPress, centre);
            souris(espace, QEvent::MouseMove, centre + QPointF(40, 20));
            souris(espace, QEvent::MouseButtonRelease, centre + QPointF(40, 20));
            verifier(lire(QStringLiteral("[az, el] = view; fprintf('tourne %g %g\\n', az, el)"),
                          QStringLiteral("tourne -57.5 40")),
                     "glisser tourne la vue : l'azimut suit la main, l'elevation aussi");
            // La fenetre suit « shading interp » et « lighting » tapes dans
            // la console : l'empreinte de la figure les lit.
            auto image = [&] {
                QImage i(640, 480, QImage::Format_ARGB32);
                i.fill(Qt::white);
                espace->render(&i);
                return i;
            };
            const QImage avant = image();
            envoyer(fenetre, QStringLiteral("shading interp; camlight; lighting gouraud"));
            verifier(attendre([&] { return image() != avant; }),
                     "la fenetre repeint apres shading interp et lighting gouraud");
        }
        // Les poignees de figure de MATLAB : le titre suit Name et
        // NumberTitle, Color peint le fond, Visible 'off' n'ouvre rien.
        if (vue) {
            envoyer(fenetre, QStringLiteral("f = figure(5); f.Name = 'Mesures';"));
            verifier(attendre([&] {
                         return vue->window()->windowTitle() == QLatin1String("Figure 5: Mesures");
                     }),
                     "le titre de la fenetre est celui de MATLAB, Figure 5: Mesures");
            envoyer(fenetre, QStringLiteral("set(5, 'NumberTitle', 'off', 'Color', 'k');"));
            verifier(attendre([&] {
                         return vue->window()->windowTitle() == QLatin1String("Mesures");
                     }),
                     "NumberTitle off laisse le nom seul");
            QImage fond(640, 480, QImage::Format_ARGB32);
            vue->render(&fond);
            verifier(qGray(fond.pixel(3, 3)) < 40, "Color 'k' peint le fond de la figure");
        }
        // E67 : « figure » seul ouvre une fenêtre sans axe — son fond blanc,
        // rien d'autre — ; la molette, un clic, la loupe et « Restaurer la
        // vue » n'y trouvent rien à faire et n'en créent pas.
        envoyer(fenetre, QStringLiteral("figure(8);"));
        VueFigure* videVue = vueDe(8);
        verifier(videVue && videVue->cadres().empty(), "une figure neuve n'a pas d'axe");
        if (videVue) {
            QImage blanc(videVue->size(), QImage::Format_ARGB32);
            videVue->render(&blanc);
            bool uni = true;
            for (int y = 0; y < blanc.height() && uni; y += 7)
                for (int x = 0; x < blanc.width() && uni; x += 7)
                    if (blanc.pixel(x, y) != blanc.pixel(0, 0)) uni = false;
            verifier(uni && qGray(blanc.pixel(0, 0)) > 250,
                     "la fenetre d'une figure vide est blanche, sans boite ni texte");
            const QPointF centre(videVue->width() / 2.0, videVue->height() / 2.0);
            QWheelEvent molette(centre, videVue->mapToGlobal(centre), QPoint(), QPoint(0, 120),
                                Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase, false);
            QCoreApplication::sendEvent(videVue, &molette);
            videVue->choisirOutil(VueFigure::Outil::ZoomAvant);
            souris(videVue, QEvent::MouseButtonPress, centre);
            souris(videVue, QEvent::MouseMove, centre + QPointF(30, 30));
            souris(videVue, QEvent::MouseButtonRelease, centre + QPointF(30, 30));
            videVue->choisirOutil(VueFigure::Outil::Aucun);
            videVue->restaurerVue();
            if (const char* capture = std::getenv("MATLIBRE_CAPTURE_VIDE"))
                videVue->window()->grab().save(QString::fromLocal8Bit(capture));
            verifier(lire(QStringLiteral("fprintf('vide %d\\n', "
                                         "numel(get(figure(8), 'Children')))"),
                          QStringLiteral("vide 0")),
                     "les gestes sur une figure vide n'y creent pas d'axe");
        }
        envoyer(fenetre, QStringLiteral("close(8)"));
        envoyer(fenetre, QStringLiteral("figure(9); set(gcf, 'Visible', 'off'); plot(1:3);"));
        verifier(attendre([&] { return !fenetre.occupe(); }), "le bureau est libre");
        bool invisible = true;
        for (FenetreFigure* f : fenetre.findChildren<FenetreFigure*>())
            if (f->numero() == 9 && f->isVisible()) invisible = false;
        verifier(invisible, "une figure Visible 'off' n'ouvre pas de fenetre");
        // E18 : ginput attend des clics dans la fenetre (page ginput : le
        // bouton de chacun, Entree qui termine) ; un clic sur une courbe y
        // pose une bulle de donnees (interactions par defaut des axes) ; le
        // curseur de donnees la remplace, et Maj en ajoute une.
        envoyer(fenetre, QStringLiteral("figure(30); plot(0:10, 0:10);"));
        VueFigure* pointee = vueDe(30);
        verifier(attendre([&] { return !fenetre.occupe(); }), "le bureau est libre");
        auto pixelDe = [&](double x, double y) {
            const matlibre::CadreAxe& c = pointee->cadres()[0];
            double px = 0, py = 0;
            matlibre::pixelDuPoint(c, x, y, 0, px, py);
            return QPointF(px, py);
        };
        auto clic = [&](const QPointF& p, Qt::MouseButton b, Qt::KeyboardModifiers m) {
            QMouseEvent presse(QEvent::MouseButtonPress, p, pointee->mapToGlobal(p), b, b, m);
            QCoreApplication::sendEvent(pointee, &presse);
            QMouseEvent lache(QEvent::MouseButtonRelease, p, pointee->mapToGlobal(p), b,
                              Qt::NoButton, m);
            QCoreApplication::sendEvent(pointee, &lache);
        };
        if (pointee && pointee->cadres().size() == 1) {
            const int depart = console->toPlainText().size();
            envoyer(fenetre, QStringLiteral(
                                 "[gx, gy, gb] = ginput(3); fprintf('ginput %d %d %d\\n', "
                                 "numel(gx), max(max(abs([gx gy] - [2 3; 5 5]))) < 0.1, "
                                 "isequal(gb, [1; 3]))"));
            verifier(attendre([&] { return pointee->cursor().shape() == Qt::CrossCursor; }),
                     "ginput met la croix dans la fenetre");
            clic(pixelDe(2, 3), Qt::LeftButton, Qt::NoModifier);
            clic(pixelDe(5, 5), Qt::RightButton, Qt::NoModifier);
            QKeyEvent entree(QEvent::KeyPress, Qt::Key_Return, Qt::NoModifier,
                             QStringLiteral("\r"));
            QCoreApplication::sendEvent(pointee, &entree);
            verifier(attendre([&] {
                         return console->toPlainText().mid(depart).contains(
                             QStringLiteral("ginput 2 1 1"));
                     }),
                     "ginput rend les points cliques et leurs boutons, Entree termine");
            verifier(attendre([&] { return pointee->cursor().shape() != Qt::CrossCursor; }),
                     "la croix s'en va avec ginput");
            // Un clic sans glisser sur la courbe, sans outil : une bulle.
            clic(pixelDe(4, 4) + QPointF(2, -1), Qt::LeftButton, Qt::NoModifier);
            verifier(lire(QStringLiteral("t = findobj(gcf, 'Type', 'datatip'); "
                                         "fprintf('bulle %d %d\\n', numel(t), t(1).DataIndex)"),
                          QStringLiteral("bulle 1 5")),
                     "un clic sur une courbe y pose une bulle de donnees");
            envoyer(fenetre, QStringLiteral("datacursormode on"));
            verifier(attendre([&] { return pointee->outil() == VueFigure::Outil::Curseur; }),
                     "datacursormode on choisit le curseur de donnees");
            clic(pixelDe(7, 7), Qt::LeftButton, Qt::NoModifier);
            verifier(lire(QStringLiteral("t = findobj(gcf, 'Type', 'datatip'); "
                                         "fprintf('remplace %d %d\\n', numel(t), t(1).DataIndex)"),
                          QStringLiteral("remplace 1 8")),
                     "le curseur de donnees remplace la bulle");
            clic(pixelDe(9, 9), Qt::LeftButton, Qt::ShiftModifier);
            verifier(lire(QStringLiteral("fprintf('ajoute %d\\n', "
                                         "numel(findobj(gcf, 'Type', 'datatip')))"),
                          QStringLiteral("ajoute 2")),
                     "avec Maj, une bulle s'ajoute");
            // La bulle se voit dans la fenetre : le bord gris de sa boite.
            QImage image(640, 480, QImage::Format_ARGB32);
            image.fill(Qt::white);
            pointee->render(&image);
            if (const char* capture = std::getenv("MATLIBRE_CAPTURE_BULLES"))
                image.save(QString::fromLocal8Bit(capture));
            envoyer(fenetre, QStringLiteral("datacursormode off"));
            verifier(attendre([&] { return pointee->outil() == VueFigure::Outil::Aucun; }),
                     "datacursormode off rend les gestes par defaut");
            // Sans outil, un clic ajoute une bulle (les bulles persistantes de
            // la page « Interactively Explore Plotted Data ») ; la main et la
            // rotation n'en posent aucune.
            clic(pixelDe(3, 3), Qt::LeftButton, Qt::NoModifier);
            verifier(lire(QStringLiteral("fprintf('sans outil %d\\n', "
                                         "numel(findobj(gcf, 'Type', 'datatip')))"),
                          QStringLiteral("sans outil 3")),
                     "sans outil, le clic ajoute une bulle");
            pointee->choisirOutil(VueFigure::Outil::Deplacer);
            clic(pixelDe(6, 6), Qt::LeftButton, Qt::NoModifier);
            pointee->choisirOutil(VueFigure::Outil::Tourner);
            clic(pixelDe(8, 8), Qt::LeftButton, Qt::NoModifier);
            pointee->choisirOutil(VueFigure::Outil::Aucun);
            verifier(lire(QStringLiteral("fprintf('main %d\\n', "
                                         "numel(findobj(gcf, 'Type', 'datatip')))"),
                          QStringLiteral("main 3")),
                     "la main et la rotation ne posent pas de bulle");
            // Pendant ginput, Suppr et Retour arriere retirent le dernier
            // point et n'en donnent jamais un.
            const int departRetrait = console->toPlainText().size();
            envoyer(fenetre, QStringLiteral(
                                 "[gx, gy, gb] = ginput(2); fprintf('retrait %d %d %d\\n', "
                                 "numel(gx), max(max(abs([gx gy] - [6 6; 7 7]))) < 0.1, "
                                 "isequal(gb, [1; 1]))"));
            verifier(attendre([&] { return pointee->cursor().shape() == Qt::CrossCursor; }),
                     "ginput reprend la croix");
            auto touche = [&](int code, const QString& texte) {
                QKeyEvent e(QEvent::KeyPress, code, Qt::NoModifier, texte);
                QCoreApplication::sendEvent(pointee, &e);
            };
            clic(pixelDe(2, 3), Qt::LeftButton, Qt::NoModifier);
            touche(Qt::Key_Delete, QString(QChar(0x7f)));
            clic(pixelDe(5, 5), Qt::LeftButton, Qt::NoModifier);
            touche(Qt::Key_Backspace, QString(QChar(0x08)));
            touche(Qt::Key_Backspace, QString(QChar(0x08)));
            clic(pixelDe(6, 6), Qt::LeftButton, Qt::NoModifier);
            clic(pixelDe(7, 7), Qt::LeftButton, Qt::NoModifier);
            verifier(attendre([&] {
                         return console->toPlainText().mid(departRetrait).contains(
                             QStringLiteral("retrait 2 1 1"));
                     }),
                     "Suppr et Retour arriere retirent un point sans en compter");
        }
        envoyer(fenetre, QStringLiteral("close(5); close(6); close(9); close(30)"));
        verifier(attendre([&] { return !fenetre.occupe(); }), "le bureau est libre");
    }

    // --- une figure d'automatique, comme celles du BE ----------------------
    //
    // Quatre cases, un diagramme de Bode dans l'une d'elles : c'est la
    // figure que produit un sujet de travaux pratiques. On verifie que
    // chaque case porte de l'encre — donc que le Bode n'a pas deplace les
    // autres — et que l'abscisse logarithmique s'etale.
    {
        envoyer(fenetre, QStringLiteral(
                    "figure(7); G = tf(200, [10 1]) * tf(1, [0.05 1])^2; "
                    "K = mixsyn(G, tf(10, [1 0.1]), 0.1, []); "
                    "L = loopsens(G, K); w = logspace(-2, 3, 200); "
                    "subplot(2,2,1), bodemag(L.So, w), title('sensibilite'); "
                    "subplot(2,2,2), bodemag(L.To, w), title('complementaire'); "
                    "subplot(2,2,3), step(feedback(series(K, ss(G)), 1)), title('indicielle'); "
                    "subplot(2,2,4), bode(L.So, w);"));
        VueFigure* vueBe = nullptr;
        verifier(attendre([&] {
                     for (FenetreFigure* f : fenetre.findChildren<FenetreFigure*>())
                         if (!f->isHidden() &&
                             f->windowTitle().startsWith(QLatin1String("Figure 7")))
                             vueBe = f->vue();
                     return vueBe != nullptr;
                 }),
                 "la figure du BE s'ouvre");
        if (vueBe) {
            vueBe->resize(900, 700);
            QCoreApplication::processEvents();
            QImage image(900, 700, QImage::Format_ARGB32);
            image.fill(Qt::white);
            vueBe->render(&image);
            // Chaque quart de l'image doit porter de l'encre : c'est ce
            // qui dit que les quatre cases sont dessinees, et qu'aucune
            // n'a ete recouverte par le decoupage d'une autre.
            auto encreDans = [&](int x0, int y0, int x1, int y1) {
                int n = 0;
                for (int y = y0; y < y1; y += 2)
                    for (int x = x0; x < x1; x += 2)
                        if (qGray(image.pixel(x, y)) < 220) ++n;
                return n;
            };
            verifier(encreDans(0, 0, 450, 350) > 200, "la case en haut a gauche est dessinee");
            verifier(encreDans(450, 0, 900, 350) > 200, "celle en haut a droite aussi");
            verifier(encreDans(0, 350, 450, 700) > 200, "celle en bas a gauche aussi");
            verifier(encreDans(450, 350, 900, 700) > 200, "celle en bas a droite aussi");
            const char* capture = std::getenv("MATLIBRE_CAPTURE_BE");
            if (capture) image.save(QString::fromLocal8Bit(capture));
        }
        envoyer(fenetre, QStringLiteral("close(7)"));
        verifier(attendre([&] { return !fenetre.occupe(); }), "le bureau est libre");
    }

    // --- les traces neufs : contour, pie, quiver, texte --------------------
    //
    // Quatre cases, quatre familles de trace qui n'existaient pas : les
    // lignes de niveau par marching squares, le diagramme circulaire fait
    // de polygones, le champ de vecteurs, et un texte pose dans l'axe.
    // On verifie que chaque case porte de l'encre, et que le texte est
    // bien rendu par le peintre Qt — c'est lui, et non le SVG, qui montre
    // ce que l'utilisateur voit.
    {
        envoyer(fenetre, QStringLiteral(
                    "figure(8); [X, Y] = meshgrid(linspace(-3,3,60), linspace(-2,2,40)); "
                    "Z = X .* exp(-X.^2 - Y.^2); "
                    "subplot(2,2,1), contour(X, Y, Z, 10), title('lignes de niveau'); "
                    "subplot(2,2,2), pie([3 1 1], [0 0 1], {'un','deux','trois'}); "
                    "subplot(2,2,3), quiver(X(1:4:end,1:6:end), Y(1:4:end,1:6:end), "
                    "  -Y(1:4:end,1:6:end), X(1:4:end,1:6:end)), title('champ'); "
                    "subplot(2,2,4), plot(1:10, (1:10).^2), "
                    "  text(3, 60, 'un texte pose'), title('texte');"));
        VueFigure* vueTraces = nullptr;
        verifier(attendre([&] {
                     for (FenetreFigure* f : fenetre.findChildren<FenetreFigure*>())
                         if (!f->isHidden() &&
                             f->windowTitle().startsWith(QLatin1String("Figure 8")))
                             vueTraces = f->vue();
                     return vueTraces != nullptr;
                 }),
                 "la figure des traces neufs s'ouvre");
        if (vueTraces) {
            vueTraces->resize(900, 700);
            QCoreApplication::processEvents();
            QImage image(900, 700, QImage::Format_ARGB32);
            image.fill(Qt::white);
            vueTraces->render(&image);
            auto encreDans = [&](int x0, int y0, int x1, int y1) {
                int n = 0;
                for (int y = y0; y < y1; y += 2)
                    for (int x = x0; x < x1; x += 2)
                        if (qGray(image.pixel(x, y)) < 220) ++n;
                return n;
            };
            verifier(encreDans(0, 0, 450, 350) > 200, "les lignes de niveau sont dessinees");
            verifier(encreDans(450, 0, 900, 350) > 200, "le diagramme circulaire aussi");
            verifier(encreDans(0, 350, 450, 700) > 200, "le champ de vecteurs aussi");
            verifier(encreDans(450, 350, 900, 700) > 200, "la courbe et son texte aussi");
            // Le secteur decolle est colorie : la case du haut a droite
            // porte des pixels franchement colores, non du seul trait noir.
            int colores = 0;
            for (int y = 20; y < 340; y += 2)
                for (int x = 470; x < 880; x += 2) {
                    QRgb p = image.pixel(x, y);
                    int maximum = std::max(qRed(p), std::max(qGreen(p), qBlue(p)));
                    int minimum = std::min(qRed(p), std::min(qGreen(p), qBlue(p)));
                    if (maximum - minimum > 60) ++colores;
                }
            verifier(colores > 300, "les secteurs du camembert sont remplis");
            const char* capture = std::getenv("MATLIBRE_CAPTURE_TRACES");
            if (capture) image.save(QString::fromLocal8Bit(capture));
        }
        envoyer(fenetre, QStringLiteral("close(8)"));
        verifier(attendre([&] { return !fenetre.occupe(); }), "le bureau est libre");
    }

    // --- la vie des fenetres de figure ------------------------------------
    //
    // Trois choses que MATLAB fait, et que le bureau ne faisait pas : une
    // commande sans rapport ne remonte pas les figures au premier plan,
    // « close all » les ferme vraiment, et une figure fermee a la main
    // reste fermee au lieu de revenir a la commande suivante.
    {
        auto fenetresOuvertes = [&] {
            int n = 0;
            for (FenetreFigure* f : fenetre.findChildren<FenetreFigure*>())
                if (!f->isHidden()) ++n;
            return n;
        };
        verifier(attendre([&] { return !fenetre.occupe(); }), "le bureau est libre");
        // La fenetre de figure parait au tour de boucle suivant, non a
        // l'instant ou le moteur se libere : l'attendre, sinon la machine
        // chargee fait echouer ce qui n'a rien a se reprocher.
        verifier(attendre([&] { return fenetresOuvertes() == 1; }, 8000),
                 "une figure est ouverte");

        // Une commande qui ne trace rien ne doit pas toucher aux figures.
        FenetreFigure* premiere = fenetre.findChild<FenetreFigure*>();
        premiere->hide();
        envoyer(fenetre, QStringLiteral("sansRapport = 1 + 1;"));
        verifier(attendre([&] { return ligneDe(QStringLiteral("sansRapport")) >= 0; }),
                 "la commande sans rapport passe");
        verifier(premiere->isHidden(),
                 "une commande sans trace ne rouvre pas la figure");

        // Tracer dedans la ramene, comme sous MATLAB.
        envoyer(fenetre, QStringLiteral("plot(1:10);"));
        verifier(attendre([&] { return !premiere->isHidden(); }),
                 "tracer dedans la ramene au premier plan");

        // Fermer la fenetre ferme la figure : elle ne revient pas.
        int numero = premiere->numero();
        premiere->close();
        QCoreApplication::processEvents();
        envoyer(fenetre, QStringLiteral("encoreSansRapport = 2;"));
        verifier(attendre([&] { return ligneDe(QStringLiteral("encoreSansRapport")) >= 0; }),
                 "la commande suivante passe");
        verifier(attendre([&] { return fenetresOuvertes() == 0; }, 4000),
                 "une figure fermee a la main ne revient pas");
        verifier(numero == 1, "c'etait bien la figure 1");

        // Deux figures, puis « close all » : les deux fenetres s'en vont.
        envoyer(fenetre, QStringLiteral("figure(1); plot(1:5); figure(2); plot(1:5);"));
        verifier(attendre([&] { return fenetresOuvertes() == 2; }, 8000),
                 "deux figures, deux fenetres");
        envoyer(fenetre, QStringLiteral("close all"));
        verifier(attendre([&] { return fenetresOuvertes() == 0; }, 8000),
                 "« close all » ferme vraiment les fenetres");

        // On repart d'une figure pour la suite des verifications.
        envoyer(fenetre, QStringLiteral("figure(1); plot(x, y); title('deux signaux');"));
        verifier(attendre([&] { return fenetresOuvertes() == 1; }, 8000),
                 "on peut retracer apres « close all »");
        vue = nullptr;
        for (FenetreFigure* f : fenetre.findChildren<FenetreFigure*>())
            if (!f->isHidden()) vue = f->vue();
        verifier(vue != nullptr, "la nouvelle figure a sa vue");
    }

    // --- les uicontrol : de vrais widgets, des rappels dans le fil de calcul
    //
    // Un bouton qu'on clique lance son rappel dans le fil de calcul ; un
    // curseur, un champ de saisie rendent leur valeur ; uiwait attend en
    // laissant passer les rappels, et rend la main a uiresume, a la
    // fermeture de la figure ou a Ctrl-C ; pause laisse passer un rappel
    // pendant une boucle ; une erreur de rappel est rapportee comme MATLAB.
    {
        auto fenetreFigure = [&](int numero) -> FenetreFigure* {
            for (FenetreFigure* f : fenetre.findChildren<FenetreFigure*>())
                if (f->numero() == numero && !f->isHidden()) return f;
            return nullptr;
        };
        auto bouton = [&](int numero, const QString& texte) -> QPushButton* {
            FenetreFigure* f = fenetreFigure(numero);
            if (!f) return nullptr;
            for (QPushButton* b : f->vue()->findChildren<QPushButton*>())
                if (b->text() == texte && b->isVisible()) return b;
            return nullptr;
        };
        auto valeurDe = [&](const QString& nom) {
            const int k = ligneDe(nom);
            return k >= 0 && variables->item(k, 1) ? variables->item(k, 1)->text() : QString();
        };
        verifier(attendre([&] { return !fenetre.occupe(); }), "le bureau est libre");
        envoyer(fenetre, QStringLiteral(
            "fb = figure(11); uicontrol(fb, 'String', 'Cliquer', 'Position', [20 20 100 30], "
            "'Callback', 'clique = 42;'); us = uicontrol(fb, 'Style', 'slider', 'Min', 0, "
            "'Max', 10, 'Value', 2, 'Position', [20 60 200 20], 'Callback', "
            "'lu = get(gcbo, ''Value'');'); ue = uicontrol(fb, 'Style', 'edit', 'Position', "
            "[20 90 120 24], 'Callback', 'saisi = get(gcbo, ''String'');'); "
            "uicontrol(fb, 'Style', 'checkbox', 'String', 'Journaliser', 'Position', "
            "[20 120 120 20]); uicontrol(fb, 'Style', 'text', 'String', 'Gain :', "
            "'Position', [160 90 60 20]);"));
        verifier(attendre([&] { return bouton(11, QStringLiteral("Cliquer")) != nullptr; }),
                 "le bouton parait dans la fenetre de figure");
        QPushButton* b = bouton(11, QStringLiteral("Cliquer"));
        if (b) {
            VueFigure* vueB = fenetreFigure(11)->vue();
            verifier(b->geometry() == QRect(20, vueB->height() - 50, 100, 30),
                     "le bouton est pose en pixels depuis le coin bas-gauche");
            if (const char* capture = std::getenv("MATLIBRE_CAPTURE_CONTROLES"))
                fenetreFigure(11)->grab().save(QString::fromLocal8Bit(capture));
            b->click();
            verifier(attendre([&] { return valeurDe(QStringLiteral("clique")) == "42"; }),
                     "cliquer le bouton lance son rappel dans le fil de calcul");
            QScrollBar* curseur = vueB->findChild<QScrollBar*>();
            verifier(curseur && curseur->value() == 2000, "le curseur montre Value");
            envoyer(fenetre, QStringLiteral("us.Value = 7;"));
            verifier(attendre([&] { return curseur && curseur->value() == 7000; }),
                     "us.Value = 7 deplace le curseur");
            verifier(attendre([&] { return !fenetre.occupe(); }), "le bureau est libre");
            if (curseur) curseur->setValue(5000);
            verifier(attendre([&] { return valeurDe(QStringLiteral("lu")) == "5"; }),
                     "deplacer le curseur rend sa valeur au rappel");
            QLineEdit* champ = vueB->findChild<QLineEdit*>();
            verifier(champ != nullptr, "le champ de saisie existe");
            if (champ) {
                champ->setFocus();
                champ->setText(QStringLiteral("apres"));
                QKeyEvent entree(QEvent::KeyPress, Qt::Key_Return, Qt::NoModifier);
                QCoreApplication::sendEvent(champ, &entree);
            }
            verifier(attendre([&] {
                         return valeurDe(QStringLiteral("saisi")).contains("apres");
                     }),
                     "Entree dans le champ rend son texte au rappel");
        }

        // uiwait rend la main au rappel qui appelle uiresume.
        verifier(attendre([&] { return !fenetre.occupe(); }), "le bureau est libre");
        envoyer(fenetre, QStringLiteral(
            "fw = figure(12); uicontrol(fw, 'String', 'Reprendre', 'Callback', "
            "'uiresume(gcbf)'); uiwait(fw); apresAttente = 1;"));
        verifier(attendre([&] { return bouton(12, QStringLiteral("Reprendre")) != nullptr; }),
                 "la figure attendue montre son bouton");
        attendre([] { return false; }, 300);
        verifier(fenetre.occupe() && ligneDe(QStringLiteral("apresAttente")) < 0,
                 "uiwait attend");
        if (QPushButton* r = bouton(12, QStringLiteral("Reprendre"))) r->click();
        verifier(attendre([&] {
                     return !fenetre.occupe() && ligneDe(QStringLiteral("apresAttente")) >= 0;
                 }),
                 "uiresume dans le rappel rend la main a uiwait");

        // uiwait rend la main quand on ferme la figure.
        envoyer(fenetre, QStringLiteral(
            "fx = figure(13); uicontrol(fx, 'String', 'Rien'); uiwait(fx); "
            "apresFermeture = 1;"));
        verifier(attendre([&] { return bouton(13, QStringLiteral("Rien")) != nullptr; }),
                 "la seconde figure attendue parait");
        if (FenetreFigure* f = fenetreFigure(13)) f->close();
        verifier(attendre([&] { return ligneDe(QStringLiteral("apresFermeture")) >= 0; }),
                 "fermer la figure rend la main a uiwait");

        // Ctrl-C pendant uiwait.
        verifier(attendre([&] { return !fenetre.occupe(); }), "le bureau est libre");
        envoyer(fenetre, QStringLiteral(
            "fy = figure(14); uicontrol(fy, 'String', 'Rien'); uiwait(fy); jamais = 1;"));
        verifier(attendre([&] { return bouton(14, QStringLiteral("Rien")) != nullptr; }),
                 "la troisieme figure attendue parait");
        attendre([] { return false; }, 200);
        QMetaObject::invokeMethod(&fenetre, "interrompre");
        verifier(attendre([&] { return !fenetre.occupe(); }), "Ctrl-C interrompt uiwait");
        verifier(console->toPlainText().contains(QLatin1String("Operation terminated by user")) &&
                     ligneDe(QStringLiteral("jamais")) < 0,
                 "uiwait interrompu ne poursuit pas le script");

        // Le rappel d'une liaison TCP/IP part aussi quand rien ne tourne.
        verifier(attendre([&] { return !fenetre.occupe(); }), "le bureau est libre");
        envoyer(fenetre, QStringLiteral(
            "for essaiPort = 1:50, portEcho = randi([20000 60000]); "
            "try, echotcpip('on', portEcho); break; catch, end, end; "
            "liaison = tcpclient('localhost', portEcho); "
            "configureCallback(liaison, 'terminator', "
            "@(s, e) assignin('base', 'ligneRecue', readline(s))); "
            "writeline(liaison, 'au repos');"));
        verifier(attendre([&] { return ligneDe(QStringLiteral("ligneRecue")) >= 0; }),
                 "un rappel de tcpclient part quand le bureau est au repos");
        // Et pendant une pause.
        envoyer(fenetre, QStringLiteral(
            "clear ligneRecue; writeline(liaison, 'en pause'); pause(0.5); "
            "vuPendant = exist('ligneRecue', 'var');"));
        verifier(attendre([&] { return ligneDe(QStringLiteral("vuPendant")) >= 0; }) &&
                     variables->item(ligneDe(QStringLiteral("vuPendant")), 1)->text() ==
                         QLatin1String("1"),
                 "et pendant une pause");
        // Deux rappels à moins d'un dixième de seconde : l'espace de travail
        // montre aussi ce qu'a fait le second, la liaison restant ouverte.
        envoyer(fenetre, QStringLiteral(
            "recus = 0; configureCallback(liaison, 'terminator', "
            "@(s, e) assignin('base', 'recus', evalin('base', 'recus') + numel(readline(s)))); "
            "emet = timer('TimerFcn', @(t, ~) writeline(liaison, 'a'), 'Period', 0.05, "
            "'ExecutionMode', 'fixedRate', 'TasksToExecute', 3);"));
        envoyer(fenetre, QStringLiteral("start(emet)"));
        verifier(attendre([&] {
                     return ligneDe(QStringLiteral("recus")) >= 0 &&
                            variables->item(ligneDe(QStringLiteral("recus")), 1)->text() ==
                                QLatin1String("3");
                 }),
                 "l'espace de travail montre le dernier rappel, une liaison restant ouverte");
        envoyer(fenetre, QStringLiteral("delete(emet); clear liaison emet; echotcpip('off');"));

        // Une minuterie (timer) part de même ; l'espace de travail la suit.
        envoyer(fenetre, QStringLiteral(
            "tours = 0; lente = timer('TimerFcn', 'jamaisLente = 1;', 'StartDelay', 600); "
            "start(lente); vive = timer('TimerFcn', 'tours = tours + 1;', 'Period', 0.05, "
            "'ExecutionMode', 'fixedRate', 'TasksToExecute', 5, "
            "'StopFcn', 'viveFinie = 1;');"));
        envoyer(fenetre, QStringLiteral("start(vive)"));
        verifier(attendre([&] {
                     return ligneDe(QStringLiteral("viveFinie")) >= 0 &&
                            variables->item(ligneDe(QStringLiteral("tours")), 1)->text() ==
                                QLatin1String("5");
                 }),
                 "une minuterie part quand le bureau est au repos, une autre plus lente en marche");
        // « exit » dans un rappel n'abat pas le bureau.
        envoyer(fenetre, QStringLiteral(
            "sortie = timer('TimerFcn', 'exit', 'StopFcn', '', 'StartDelay', 0.05); "
            "start(sortie)"));
        attendre([] { return false; }, 300);
        envoyer(fenetre, QStringLiteral("apresExit = 1; delete(sortie); clear sortie"));
        verifier(attendre([&] { return ligneDe(QStringLiteral("apresExit")) >= 0; }),
                 "exit dans un rappel laisse le bureau ouvert");
        // « wait » attend au bureau, une figure ouverte par le rappel paraît.
        envoyer(fenetre, QStringLiteral(
            "vive.TasksToExecute = 1; vive.TimerFcn = 'ft = figure(16); "
            "uicontrol(ft, ''String'', ''Minuterie'');'; start(vive); wait(vive); "
            "apresWait = vive.Running;"));
        verifier(attendre([&] {
                     return bouton(16, QStringLiteral("Minuterie")) != nullptr &&
                            ligneDe(QStringLiteral("apresWait")) >= 0;
                 }),
                 "wait rend la main a l'arret, la figure du rappel est la");
        // Ctrl-C arrete un rappel trop long, et sa minuterie.
        envoyer(fenetre, QStringLiteral(
            "delete(timerfindall); vive = timer('TimerFcn', 'debutLong = 1; pause(60)', "
            "'ExecutionMode', 'fixedRate', 'StartDelay', 0.1); start(vive)"));
        attendre([&] { return !fenetre.occupe(); });
        attendre([] { return false; }, 500);
        QMetaObject::invokeMethod(&fenetre, "interrompre");
        envoyer(fenetre, QStringLiteral("marcheEncore = strcmp(vive.Running, 'on'); "
                                        "delete(timerfindall)"));
        verifier(attendre([&] { return ligneDe(QStringLiteral("marcheEncore")) >= 0; }) &&
                     variables->item(ligneDe(QStringLiteral("marcheEncore")), 1)->text() ==
                         QLatin1String("0") &&
                     ligneDe(QStringLiteral("jamaisLente")) < 0,
                 "Ctrl-C interrompt un TimerFcn, et sa minuterie ne repart pas");

        // pause laisse passer le rappel d'un bouton pendant une boucle.
        envoyer(fenetre, QStringLiteral(
            "fp = figure(15); uicontrol(fp, 'String', 'Stop', 'Callback', 'arret = 1;'); "
            "arret = 0; while arret == 0, pause(0.05); end; finBoucle = 1;"));
        verifier(attendre([&] { return bouton(15, QStringLiteral("Stop")) != nullptr; }),
                 "le bouton d'arret parait");
        if (QPushButton* s2 = bouton(15, QStringLiteral("Stop"))) s2->click();
        verifier(attendre([&] { return ligneDe(QStringLiteral("finBoucle")) >= 0; }),
                 "pause laisse passer le rappel, la boucle s'arrete");

        // Une erreur dans un rappel, puis un rappel qui ferme sa figure.
        verifier(attendre([&] { return !fenetre.occupe(); }), "le bureau est libre");
        envoyer(fenetre, QStringLiteral(
            "fe = figure(16); uicontrol(fe, 'String', 'Boom', 'Callback', 'error(''boom'')'); "
            "uicontrol(fe, 'String', 'Fermer', 'Position', [100 20 60 20], 'Callback', "
            "'close(gcbf)');"));
        verifier(attendre([&] { return bouton(16, QStringLiteral("Boom")) != nullptr; }),
                 "les boutons de la derniere figure paraissent");
        if (QPushButton* e2 = bouton(16, QStringLiteral("Boom"))) e2->click();
        verifier(attendre([&] {
                     return console->toPlainText().contains(
                         QLatin1String("Error while evaluating UIControl Callback"));
                 }),
                 "l'erreur d'un rappel est rapportee comme MATLAB");
        verifier(attendre([&] { return !fenetre.occupe(); }), "le bureau est libre");
        if (QPushButton* f2 = bouton(16, QStringLiteral("Fermer"))) f2->click();
        verifier(attendre([&] { return fenetreFigure(16) == nullptr; }),
                 "un rappel qui ferme sa figure ferme la fenetre");
        verifier(attendre([&] { return !fenetre.occupe(); }), "le bureau est libre");
        // figure n'est pas un point ou MATLAB traite les rappels : il ne
        // publie pas la figure au milieu de la commande. Il le faisait, et une
        // figure a moitie construite (l'axe d'office, sans les traces qui
        // suivent) paraissait sous macOS, plus lent.
        verifier(attendre([&] { return !fenetre.occupe(); }), "le bureau est libre");
        envoyer(fenetre, QStringLiteral(
            "figure(21); d21 = tic; while toc(d21) < 2, s21 = 1; end; plot(1:3);"));
        attendre([] { return false; }, 400);
        verifier(fenetre.occupe() && fenetreFigure(21) == nullptr,
                 "figure ne montre pas une figure a moitie construite pendant la commande");
        verifier(attendre([&] { return !fenetre.occupe() && fenetreFigure(21) != nullptr; },
                          20000),
                 "la figure parait a la fin de la commande");
        envoyer(fenetre, QStringLiteral("close(21);"));

        // Un panneau qui change de parent avec ses enfants : la fenetre
        // recree le panneau et ce qu'il porte (elle plantait sur un widget
        // detruit).
        envoyer(fenetre, QStringLiteral(
            "fq = figure(17); pa = uipanel(fq, 'Position', [0 0 .5 1]); "
            "pb = uipanel(fq, 'Position', [.5 0 .5 1]); uicontrol(pb, 'String', 'Dedans');"));
        verifier(attendre([&] { return bouton(17, QStringLiteral("Dedans")) != nullptr; }),
                 "le bouton du panneau parait");
        envoyer(fenetre, QStringLiteral("pb.Parent = pa;"));
        verifier(attendre([&] { return !fenetre.occupe(); }), "le bureau est libre");
        envoyer(fenetre, QStringLiteral("pb.Title = 'Deplace';"));
        verifier(attendre([&] {
                     return !fenetre.occupe() && bouton(17, QStringLiteral("Dedans")) != nullptr;
                 }),
                 "un panneau deplace garde ses enfants, et le bureau ne plante pas");

        // Une disposition en tuiles se peint, ses textes communs aussi, et
        // changer l'un ou l'autre redessine la figure sans nouveau tracé.
        envoyer(fenetre, QStringLiteral(
            "figure(19); tm = tiledlayout(1, 2); plot(nexttile, 1:3); plot(nexttile, 1:3);"));
        verifier(attendre([&] { return !fenetre.occupe() && fenetreFigure(19) != nullptr; }),
                 "une disposition en tuiles a sa fenetre");
        if (FenetreFigure* fm = fenetreFigure(19)) {
            auto image = [&] {
                QImage i(fm->vue()->size(), QImage::Format_ARGB32);
                i.fill(Qt::white);
                fm->vue()->render(&i);
                return i;
            };
            QImage avant = image();
            auto change = [&](const char* commande, const char* quoi) {
                envoyer(fenetre, QString::fromUtf8(commande));
                verifier(attendre([&] { return !fenetre.occupe() && image() != avant; }), quoi);
                avant = image();
            };
            change("tm.TileSpacing = 'none';", "TileSpacing redessine la figure");
            change("title(tm, 'Ensemble');", "le titre d'une disposition se voit");
            change("tm.Title.Color = 'red';", "sa couleur aussi");
            change("sgtitle('Commun');", "le titre commun d'une figure se voit");
        }
        envoyer(fenetre, QStringLiteral("close(19);"));

        // Les axes d'un panneau le suivent quand il change de parent.
        envoyer(fenetre, QStringLiteral(
            "fs = figure(19); ps = uipanel(fs); qs = uipanel(fs, 'Position', [0 0 .5 1]); "
            "plot(axes(ps), 1:5);"));
        auto vuesPanneau = [&] {
            QList<VueFigure*> vues;
            if (FenetreFigure* f = fenetreFigure(19))
                for (VueFigure* v : f->vue()->findChildren<VueFigure*>())
                    if (v->objectName().startsWith(QLatin1String("axes_"))) vues << v;
            return vues;
        };
        verifier(attendre([&] { return !fenetre.occupe() && vuesPanneau().size() == 1; }),
                 "l'axe du panneau a sa vue");
        envoyer(fenetre, QStringLiteral("ps.Parent = qs;"));
        verifier(attendre([&] { return !fenetre.occupe(); }), "le bureau est libre");
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        verifier(vuesPanneau().size() == 1 && !vuesPanneau().front()->isHidden(),
                 "la vue des axes suit son panneau chez un autre parent");
        // En 'flow', la vue d'un panneau étroit a la grille que rend GridSize.
        auto grillePanneau = [&](const char* disposition) {
            envoyer(fenetre, QStringLiteral("figure(19); clf; ps = uipanel('Position', "
                                            "[0 0 .25 1]); tf = %1; for k = 1:3, "
                                            "plot(nexttile(tf), 1:3); end, gf = tf.GridSize;")
                                 .arg(QLatin1String(disposition)));
            QImage i;
            if (!attendre([&] { return !fenetre.occupe() && vuesPanneau().size() == 1; }))
                return i;
            QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
            VueFigure* vue = vuesPanneau().front();
            i = QImage(vue->size(), QImage::Format_ARGB32);
            i.fill(Qt::white);
            vue->render(&i);
            return i;
        };
        const QImage enFlow = grillePanneau("tiledlayout(ps, 'flow')");
        verifier(!enFlow.isNull() && enFlow == grillePanneau("tiledlayout(ps, 3, 1)"),
                 "une disposition 'flow' d'un panneau etroit empile ses tuiles");
        // Clipping d'un texte et InterceptAxis d'une droite redessinent.
        envoyer(fenetre, QStringLiteral(
            "figure(19); clf; plot(1:10); ts = text(9, 5, 'un texte qui deborde'); "
            "ds = xline(3); hold on; ss = surf(eye(4)); view(2);"));
        verifier(attendre([&] { return !fenetre.occupe() && vuesPanneau().isEmpty(); }),
                 "la figure videe n'a plus de vue de panneau");
        if (FenetreFigure* fs = fenetreFigure(19)) {
            auto image = [&] {
                QImage i(fs->vue()->size(), QImage::Format_ARGB32);
                i.fill(Qt::white);
                fs->vue()->render(&i);
                return i;
            };
            QImage avant = image();
            envoyer(fenetre, QStringLiteral("ts.Clipping = 'on';"));
            verifier(attendre([&] { return !fenetre.occupe() && image() != avant; }),
                     "Clipping d'un texte redessine la figure");
            avant = image();
            envoyer(fenetre, QStringLiteral("ds.InterceptAxis = 'y';"));
            verifier(attendre([&] { return !fenetre.occupe() && image() != avant; }),
                     "InterceptAxis d'une droite redessine la figure");
            avant = image();
            envoyer(fenetre, QStringLiteral("ss.EdgeAlpha = 0.1;"));
            verifier(attendre([&] { return !fenetre.occupe() && image() != avant; }),
                     "EdgeAlpha d'une surface redessine la figure");
        }
        envoyer(fenetre, QStringLiteral("close(19);"));

        // Des axes dans un panneau (axes(p), subplot(...,'Parent',p)) : une
        // vue dans le panneau, sous ses controles ; celle de la figure ne les
        // peint pas. Les outils de la barre valent pour les deux.
        envoyer(fenetre, QStringLiteral(
            "fr = figure(18); pr = uipanel(fr, 'Position', [.5 0 .5 1]); "
            "uicontrol(pr, 'String', 'Dessus'); ar = axes(pr); plot(ar, 1:3); "
            "subplot(1, 2, 1); plot(1:5);"));
        auto vueAxes = [&]() -> VueFigure* {
            FenetreFigure* f = fenetreFigure(18);
            if (!f) return nullptr;
            for (VueFigure* v : f->vue()->findChildren<VueFigure*>())
                if (v->objectName().startsWith(QLatin1String("axes_"))) return v;
            return nullptr;
        };
        verifier(attendre([&] { return !fenetre.occupe() && vueAxes() != nullptr; }),
                 "l'axe d'un panneau a sa vue");
        if (VueFigure* v = vueAxes()) {
            VueFigure* toute = fenetreFigure(18)->vue();
            auto peindre = [](VueFigure* quoi) {
                QImage image(quoi->size(), QImage::Format_ARGB32);
                quoi->render(&image);
            };
            peindre(toute);
            peindre(v);
            verifier(toute->cadres().size() == 1 && v->cadres().size() == 1,
                     "chaque vue peint ses axes, et ceux-la seulement");
            verifier(v->mapTo(toute, QPoint(0, 0)).x() >= toute->width() / 2 - 2 &&
                         v->width() <= toute->width() / 2,
                     "la vue tient dans le panneau");
            QPushButton* dessus = bouton(18, QStringLiteral("Dessus"));
            verifier(dessus && dessus->parentWidget() == v->parentWidget() &&
                         v->parentWidget()->childAt(dessus->geometry().center()) == dessus,
                     "le controle du panneau reste devant l'axe");
            if (QAction* loupe = fenetreFigure(18)->findChild<QAction*>(
                    QStringLiteral("zoom-avant"))) {
                loupe->setChecked(true);
                verifier(v->cursor().shape() == Qt::CrossCursor &&
                             toute->cursor().shape() == Qt::CrossCursor,
                         "l'outil vaut pour les axes du panneau aussi");
                loupe->setChecked(false);
            }
            if (const char* capture = std::getenv("MATLIBRE_CAPTURE_PANNEAU"))
                fenetreFigure(18)->grab().save(QString::fromLocal8Bit(capture));
            // Position changee : la vue se repeint.
            if (!v->cadres().empty()) {
                const double avant = v->cadres()[0].gauche;
                envoyer(fenetre, QStringLiteral("ar.Position(1) = 0.4; ar.Position(3) = 0.5;"));
                verifier(attendre([&] {
                             if (fenetre.occupe() || !vueAxes()) return false;
                             peindre(vueAxes());
                             return vueAxes()->cadres().size() == 1 &&
                                    vueAxes()->cadres()[0].gauche > avant + 20;
                         }),
                         "Position ecrite deplace l'axe a l'ecran");
            }
        }
        envoyer(fenetre, QStringLiteral("delete(ar);"));
        verifier(attendre([&] { return !fenetre.occupe() && vueAxes() == nullptr; }),
                 "l'axe supprime, sa vue s'en va");
        envoyer(fenetre, QStringLiteral("close([11 12 13 14 15 17 18]); figure(1);"));
        verifier(attendre([&] { return !fenetre.occupe(); }), "le bureau est libre");
    }

    // --- les boites standard : figures a controles, et vraies boites modales
    {
        auto fenetreNommee = [&](const QString& titre) -> FenetreFigure* {
            for (FenetreFigure* f : fenetre.findChildren<FenetreFigure*>())
                if (f->windowTitle() == titre && !f->isHidden()) return f;
            return nullptr;
        };
        auto boutonDans = [&](QWidget* w, const QString& texte) -> QPushButton* {
            if (!w) return nullptr;
            for (QPushButton* b : w->findChildren<QPushButton*>())
                if (b->text() == texte) return b;
            return nullptr;
        };
        auto valeurDe = [&](const QString& nom) {
            const int k = ligneDe(nom);
            return k >= 0 && variables->item(k, 1) ? variables->item(k, 1)->text() : QString();
        };
        verifier(attendre([&] { return !fenetre.occupe(); }), "le bureau est libre");
        envoyer(fenetre, QStringLiteral(
            "fm = errordlg('Le fichier mesures.csv est introuvable.', 'Lecture');"));
        verifier(attendre([&] { return fenetreNommee(QStringLiteral("Lecture")) != nullptr; }),
                 "errordlg ouvre une fenetre a son titre");
        if (FenetreFigure* f = fenetreNommee(QStringLiteral("Lecture"))) {
            verifier(!f->menuBar()->isVisible(), "une boite n'a pas de menu");
            if (const char* capture = std::getenv("MATLIBRE_CAPTURE_BOITE"))
                f->grab().save(QString::fromLocal8Bit(capture));
            if (QPushButton* ok = boutonDans(f, QStringLiteral("OK"))) ok->click();
        }
        verifier(attendre([&] { return fenetreNommee(QStringLiteral("Lecture")) == nullptr; }),
                 "OK ferme la boite");
        // clipboard : le presse-papiers du systeme, dans les deux sens.
        verifier(attendre([&] { return !fenetre.occupe(); }), "le bureau est libre");
        QGuiApplication::clipboard()->setText(QStringLiteral("d'ailleurs"));
        envoyer(fenetre, QStringLiteral(
            "colle = clipboard('paste'); clipboard('copy', [1 2; 3 4]); fcolle = 1;"));
        verifier(attendre([&] {
                     return !fenetre.occupe() && ligneDe(QStringLiteral("fcolle")) >= 0;
                 }),
                 "clipboard rend la main");
        verifier(QGuiApplication::clipboard()->text() == QLatin1String("[1 2;3 4]"),
                 "clipboard('copy') ecrit le presse-papiers");
        envoyer(fenetre, QStringLiteral("assert(strcmp(colle, 'd''ailleurs')); colleBon = 1;"));
        verifier(attendre([&] { return ligneDe(QStringLiteral("colleBon")) >= 0; }),
                 "clipboard('paste') le lit");
        // Position et movegui deplacent la fenetre d'une figure.
        envoyer(fenetre, QStringLiteral(
            "fplace = figure('Name', 'Placee', 'NumberTitle', 'off', 'Position', [120 60 300 200]);"));
        verifier(attendre([&] { return fenetreNommee(QStringLiteral("Placee")) != nullptr; }),
                 "la figure placee parait");
        if (FenetreFigure* f = fenetreNommee(QStringLiteral("Placee"))) {
            const QRect ecran = QGuiApplication::primaryScreen()->geometry();
            const QPoint avant = f->pos();
            const VueFigure* vue = f->findChild<VueFigure*>();
            const QPoint coin = vue->mapTo(f, QPoint(0, vue->height())) + avant;
            verifier(vue->size() == QSize(300, 200) && coin.x() - ecran.left() == 120 &&
                         ecran.top() + ecran.height() - coin.y() == 60,
                     "le dessin va ou le dit Position, depuis le bas de l'ecran");
            envoyer(fenetre, QStringLiteral("movegui(fplace, [220 90])"));
            verifier(attendre([&] { return f->pos() == avant + QPoint(100, -30); }),
                     "movegui deplace la fenetre");
            envoyer(fenetre, QStringLiteral("close(fplace), clear fplace"));
            verifier(attendre([&] {
                         return fenetreNommee(QStringLiteral("Placee")) == nullptr;
                     }),
                     "et la figure se ferme");
        }
        // uiwait(msgbox(...)) attend qu'on ferme la boite.
        verifier(attendre([&] { return !fenetre.occupe(); }), "le bureau est libre");
        envoyer(fenetre, QStringLiteral(
            "uiwait(msgbox('Termine', 'Fin')); apresBoite = 1;"));
        verifier(attendre([&] { return fenetreNommee(QStringLiteral("Fin")) != nullptr; }),
                 "la boite attendue parait");
        attendre([] { return false; }, 200);
        verifier(ligneDe(QStringLiteral("apresBoite")) < 0, "uiwait attend la boite");
        if (QPushButton* ok = boutonDans(fenetreNommee(QStringLiteral("Fin")),
                                         QStringLiteral("OK")))
            ok->click();
        verifier(attendre([&] { return ligneDe(QStringLiteral("apresBoite")) >= 0; }),
                 "fermer la boite rend la main a uiwait");

        // questdlg : une vraie boite modale ; le bouton clique est la reponse.
        verifier(attendre([&] { return !fenetre.occupe(); }), "le bureau est libre");
        envoyer(fenetre, QStringLiteral(
            "rq = questdlg('Continuer ?', 'Confirmation', 'Oui', 'Non', 'Oui');"));
        verifier(attendre([&] {
                     QWidget* m = QApplication::activeModalWidget();
                     return m && m->objectName() == QLatin1String("questdlg");
                 }),
                 "questdlg ouvre une boite modale");
        if (const char* capture = std::getenv("MATLIBRE_CAPTURE_QUESTION"))
            if (QWidget* m = QApplication::activeModalWidget())
                m->grab().save(QString::fromLocal8Bit(capture));
        if (QPushButton* non = boutonDans(QApplication::activeModalWidget(),
                                          QStringLiteral("Non")))
            non->click();
        verifier(attendre([&] { return valeurDe(QStringLiteral("rq")).contains("Non"); }),
                 "questdlg rend le libelle du bouton clique");

        // inputdlg : les champs remplis, puis OK.
        verifier(attendre([&] { return !fenetre.occupe(); }), "le bureau est libre");
        envoyer(fenetre, QStringLiteral(
            "ri = inputdlg({'Nom', 'Age'}, 'Fiche', 1, {'', '30'});"));
        verifier(attendre([&] {
                     QWidget* m = QApplication::activeModalWidget();
                     return m && m->objectName() == QLatin1String("inputdlg");
                 }),
                 "inputdlg ouvre une boite modale");
        if (QWidget* m = QApplication::activeModalWidget()) {
            QList<QLineEdit*> champs = m->findChildren<QLineEdit*>();
            verifier(champs.size() == 2 && champs[1]->text() == QLatin1String("30"),
                     "les champs portent leurs valeurs par defaut");
            if (!champs.isEmpty()) champs[0]->setText(QStringLiteral("Ada"));
            if (QPushButton* ok = boutonDans(m, QStringLiteral("&OK")))
                ok->click();
            else if (QPushButton* ok2 = boutonDans(m, QStringLiteral("OK")))
                ok2->click();
        }
        verifier(attendre([&] { return ligneDe(QStringLiteral("ri")) >= 0; }),
                 "inputdlg rend ses reponses");
        envoyer(fenetre, QStringLiteral("nomSaisi = ri{1};"));
        verifier(attendre([&] { return valeurDe(QStringLiteral("nomSaisi")).contains("Ada"); }),
                 "la reponse est le texte saisi");

        // waitbar : une jauge qui avance.
        verifier(attendre([&] { return !fenetre.occupe(); }), "le bureau est libre");
        envoyer(fenetre, QStringLiteral(
            "fj = waitbar(0, 'Calcul...', 'Name', 'Progression'); waitbar(0.4, fj, "
            "'Etape 2');"));
        verifier(attendre([&] {
                     FenetreFigure* f = fenetreNommee(QStringLiteral("Progression"));
                     QProgressBar* b = f ? f->findChild<QProgressBar*>() : nullptr;
                     return b && b->value() == 400;
                 }),
                 "waitbar montre sa fraction");
        if (const char* capture = std::getenv("MATLIBRE_CAPTURE_JAUGE"))
            if (FenetreFigure* f = fenetreNommee(QStringLiteral("Progression")))
                f->grab().save(QString::fromLocal8Bit(capture));
        envoyer(fenetre, QStringLiteral("close(fj);"));
        verifier(attendre([&] {
                     return !fenetre.occupe() &&
                            fenetreNommee(QStringLiteral("Progression")) == nullptr;
                 }),
                 "close ferme la barre d'attente");
    }

    // L'application a son icone : sur le fichier comme sur la fenetre.
    verifier(!iconeApplication().isNull(), "l'icone de l'application existe");
    verifier(iconeApplication().availableSizes().size() >= 5,
             "l'icone est fournie en plusieurs tailles");

    // --- le ruban ---------------------------------------------------------
    auto* ruban = fenetre.findChild<QTabWidget*>(QString(), Qt::FindChildrenRecursively);
    QTabWidget* bandeau = nullptr;
    for (QTabWidget* t : fenetre.findChildren<QTabWidget*>())
        if (t->count() >= 2 && t->tabText(0) == QLatin1String("Accueil")) bandeau = t;
    (void)ruban;
    verifier(bandeau != nullptr, "le ruban a ses onglets");
    if (bandeau) {
        verifier(bandeau->tabText(1) == QString::fromUtf8("Tracés"),
                 "l'onglet des traces est la");
        // Les fleches de defilement de la barre d'onglets sont aussi des
        // QToolButton, sans texte : ce ne sont pas des boutons du ruban.
        QList<QToolButton*> boutons;
        for (QToolButton* b : bandeau->findChildren<QToolButton*>())
            if (!b->text().isEmpty()) boutons << b;
        verifier(boutons.size() >= 10, "le ruban porte ses boutons");
        int avecIcone = 0, assezLarges = 0;
        for (QToolButton* b : boutons) {
            if (!b->icon().isNull()) ++avecIcone;
            // Un bouton doit etre assez large pour son libelle : sinon Qt
            // elide, et « Nouveau script » sort en « ouveau scrip ».
            QFontMetrics m(b->font());
            int large = 0;
            for (const QString& mot : b->text().split(QLatin1Char('\n')))
                large = qMax(large, m.horizontalAdvance(mot));
            if (b->width() >= large) ++assezLarges;
        }
        verifier(avecIcone == boutons.size(), "chaque bouton du ruban a son icone");
        verifier(assezLarges == boutons.size(),
                 "aucun libelle du ruban n'est rogne");
    }

    // Les panneaux de droite doivent avoir une largeur utilisable : sans
    // elle, leur titre lui-meme se reduit a « ... ».
    for (QDockWidget* d : fenetre.findChildren<QDockWidget*>()) {
        if (!d->isVisible()) continue;
        verifier(d->width() >= 180,
                 qPrintable(QStringLiteral("le panneau « %1 » a une largeur utilisable")
                                .arg(d->windowTitle())));
    }

    // « clc » efface la fenetre au lieu d'y ecrire « [2J[H » : une
    // interface graphique n'interprete pas les sequences ANSI.
    envoyer(fenetre, QStringLiteral("clc"));
    verifier(attendre([&] {
                 return !console->toPlainText().contains(QLatin1String("[2J")) &&
                        console->toPlainText().count(QLatin1Char('\n')) < 4;
             }),
             "« clc » efface la console sans y ecrire de sequence ANSI");

    // --- l'editeur : coloration et numerotation ---------------------------
    auto* editeur = fenetre.findChild<Editeur*>();
    verifier(editeur != nullptr, "l'editeur existe");
    if (editeur) {
        editeur->setPlainText(QStringLiteral(
            "function y = essai(x)   % un commentaire\n"
            "    m = 'texte';\n"
            "    y = x' * 2;\n"
            "end\n"));
        QCoreApplication::processEvents();
        auto formatsDe = [&](int numero) {
            QTextBlock bloc = editeur->document()->findBlockByNumber(numero);
            return bloc.layout() ? bloc.layout()->formats() : QList<QTextLayout::FormatRange>();
        };
        auto contientCouleur = [&](int numero, const QColor& couleur) {
            for (const auto& f : formatsDe(numero))
                if (f.format.foreground().color() == couleur) return true;
            return false;
        };
        verifier(contientCouleur(0, QColor("#0000ff")), "« function » est colore en mot-cle");
        verifier(contientCouleur(0, QColor("#028009")), "le commentaire est colore");
        verifier(contientCouleur(1, QColor("#a020f0")), "la chaine 'texte' est coloree");
        // Le piege de la coloration MATLAB : dans « x' * 2 », l'apostrophe
        // transpose, elle n'ouvre pas une chaine. Rien ne doit etre colore
        // en chaine sur cette ligne.
        verifier(!contientCouleur(2, QColor("#a020f0")),
                 "l'apostrophe de transposition n'est pas prise pour une chaine");
        verifier(editeur->largeurMarge() > 12, "la marge des numeros de ligne a une largeur");
    }

    // --- executer un fichier depuis l'editeur -----------------------------
    if (editeur) {
        // Un fichier dont le nom n'est pas un identifiant MATLAB doit
        // s'executer aussi : c'est le cas de « sans-titre.m », le nom que
        // le bureau propose par defaut.
        {
            QString avecTiret = QDir::current().filePath(QStringLiteral("sans-titre.m"));
            editeur->setPlainText(QStringLiteral("valeurAvecTiret = 5 * 5;\n"));
            editeur->definirFichier(avecTiret);
            QMetaObject::invokeMethod(&fenetre, "enregistrer");
            verifier(attendre([&] { return !fenetre.occupe(); }), "le bureau est libre");
            QMetaObject::invokeMethod(&fenetre, "executerScript");
            verifier(attendre([&] { return ligneDe(QStringLiteral("valeurAvecTiret")) >= 0; }),
                     "un fichier nomme « sans-titre.m » s'execute quand meme");
        }

        QString chemin = QDir::current().filePath(QStringLiteral("essaiBureau.m"));
        editeur->setPlainText(QStringLiteral("valeurDuScript = 6 * 7;\n"));
        editeur->definirFichier(chemin);
        // On passe par la commande « Enregistrer » de la fenetre, pas par
        // l'editeur seul : c'est elle qui demande la reconstruction de
        // l'index, et c'est donc elle qu'il faut verifier.
        QMetaObject::invokeMethod(&fenetre, "enregistrer");
        verifier(QFileInfo::exists(chemin), "l'editeur enregistre son fichier");
        verifier(attendre([&] { return !fenetre.occupe(); }), "le bureau redevient libre");
        envoyer(fenetre, QStringLiteral("essaiBureau"));
        verifier(attendre([&] { return ligneDe(QStringLiteral("valeurDuScript")) >= 0; }),
                 "un script ecrit dans l'editeur s'execute");
        int ligne = ligneDe(QStringLiteral("valeurDuScript"));
        verifier(ligne >= 0 && variables->item(ligne, 1)->text() == QLatin1String("42"),
                 "le script a bien calcule 42");
    }

    // --- les toolboxes sont la ---------------------------------------------
    //
    // Le bureau doit voir les 1067 fonctions ecrites en langage MATLAB, pas
    // seulement les natives : elles vivent dans toolbox/, qu'il faut
    // trouver a cote de l'executable. Le jour ou les binaires ont demenage
    // dans build/bin, la recherche a cesse d'aboutir et le bureau s'est
    // retrouve sans ses toolboxes — et sans les fiches d'aide.
    envoyer(fenetre, QStringLiteral("[bb, aa] = butter(2, 0.2);"));
    verifier(attendre([&] { return ligneDe(QStringLiteral("bb")) >= 0; }, 20000),
             "une fonction de toolbox repond dans le bureau");
    envoyer(fenetre, QStringLiteral("prixAppel = blsprice(100, 100, 0.05, 1, 0.2);"));
    verifier(attendre([&] { return ligneDe(QStringLiteral("prixAppel")) >= 0; }, 20000),
             "et une autre, prise dans une toolbox differente");
    envoyer(fenetre, QStringLiteral("clear bb aa prixAppel"));
    verifier(attendre([&] { return !fenetre.occupe(); }), "le bureau est libre");

    // --- le fil de calcul ne bloque pas l'interface ------------------------
    verifier(envoyer(fenetre, QStringLiteral("s = 0; for k = 1:400000, s = s + k; end")),
             "une commande longue est acceptee");
    // Pendant le calcul, la fenetre doit continuer a traiter ses evenements.
    int tours = 0;
    QElapsedTimer chrono;
    chrono.start();
    while (chrono.elapsed() < 300) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 5);
        ++tours;
    }
    verifier(tours > 5, "l'interface repond pendant qu'un calcul tourne");
    verifier(attendre([&] { return ligneDe(QStringLiteral("s")) >= 0; }, 20000),
             "le calcul long finit et publie son resultat");

    // --- le debogueur ------------------------------------------------------
    //
    // Un bureau MATLAB sans points d'arret n'en est pas un. Ce qui suit
    // pose un point d'arret, verifie que l'execution s'y arrete, que la
    // ligne est montree, qu'on peut lire ET MODIFIER une variable a
    // l'arret — le « K>> » de MATLAB —, puis avancer et reprendre.
    if (editeur) {
        QString scriptDebug = QDir::current().filePath(QStringLiteral("essaiDebug.m"));
        editeur->setPlainText(QStringLiteral("a = 1;\n"
                                             "b = a + 1;\n"
                                             "c = b * 10;\n"
                                             "d = c + 5;\n"));
        editeur->definirFichier(scriptDebug);
        QMetaObject::invokeMethod(&fenetre, "enregistrer");
        verifier(attendre([&] { return !fenetre.occupe(); }), "le bureau est libre");

        // Le clic dans la marge pose le point d'arret ; ici on appelle le
        // meme chemin que ce clic.
        editeur->basculerPointArret(3);
        verifier(editeur->pointsArret().contains(3),
                 "le point d'arret est pose sur la ligne 3");

        envoyer(fenetre, QStringLiteral("run('") + scriptDebug + QStringLiteral("')"));
        verifier(attendre([&] { return editeur->ligneArret() == 3; }, 15000),
                 "l'execution s'arrete sur le point d'arret");
        verifier(fenetre.enPause(), "le bureau se sait en pause");

        // A l'arret, les variables deja calculees sont visibles.
        verifier(attendre([&] {
                     int l = ligneDe(QStringLiteral("b"));
                     return l >= 0 && variables->item(l, 1)->text() == QLatin1String("2");
                 }),
                 "les variables sont lisibles a l'arret");
        // ... et « c » ne l'est pas encore : la ligne 3 n'a pas tourne.
        verifier(ligneDe(QStringLiteral("c")) < 0,
                 "la ligne ou l'on est arrete n'a pas encore tourne");
        // L'invite est passee a « K>> ».
        verifier(console->toPlainText().contains(QLatin1String("K>> ")),
                 "l'invite passe a « K>> », comme sous MATLAB");

        // On modifie une variable a l'arret : c'est ce qui distingue un
        // vrai debogueur d'un simple point d'observation.
        fenetre.envoyerCommande(QStringLiteral("b = 7;"));
        verifier(attendre([&] {
                     int l = ligneDe(QStringLiteral("b"));
                     return l >= 0 && variables->item(l, 1)->text() == QLatin1String("7");
                 }),
                 "on peut modifier une variable a l'arret");

        // Pas a pas : la ligne 3 s'execute, on s'arrete ligne 4.
        QMetaObject::invokeMethod(&fenetre, "pasAPas");
        verifier(attendre([&] { return editeur->ligneArret() == 4; }, 15000),
                 "le pas a pas avance d'une ligne");
        verifier(attendre([&] {
                     int l = ligneDe(QStringLiteral("c"));
                     return l >= 0 && variables->item(l, 1)->text() == QLatin1String("70");
                 }),
                 "la ligne franchie a bien calcule, avec la valeur modifiee");

        // Reprise : le script finit.
        QMetaObject::invokeMethod(&fenetre, "continuerExecution");
        verifier(attendre([&] { return !fenetre.enPause() && !fenetre.occupe(); }, 15000),
                 "l'execution reprend et le script finit");
        verifier(editeur->ligneArret() == 0, "la fleche d'arret disparait");
        int ligneD = ligneDe(QStringLiteral("d"));
        verifier(ligneD >= 0 && variables->item(ligneD, 1)->text() == QLatin1String("75"),
                 "le script rend 75, la modification comprise");

        // Retirer le point d'arret : le script ne s'arrete plus.
        QMetaObject::invokeMethod(&fenetre, "retirerTousPointsArret");
        verifier(editeur->pointsArret().isEmpty(), "les points d'arret sont retires");
        envoyer(fenetre, QStringLiteral("clear c d"));
        verifier(attendre([&] { return !fenetre.occupe(); }), "le bureau est libre");
        fenetre.envoyerCommande(QStringLiteral("run('") + scriptDebug + QStringLiteral("')"));
        verifier(attendre([&] {
                     return !fenetre.occupe() && ligneDe(QStringLiteral("d")) >= 0;
                 }, 15000),
                 "sans point d'arret, le script tourne d'un trait");
        verifier(!fenetre.enPause(), "et ne s'arrete pas");

        // Les commandes tapees a « K>> » avancent et reprennent aussi, dans
        // un script lance par une fonction.
        QFile lanceur(QDir::current().filePath(QStringLiteral("essaiLanceur.m")));
        if (lanceur.open(QIODevice::WriteOnly))
            lanceur.write("function essaiLanceur\nessaiDebug\nend\n");
        lanceur.close();
        envoyer(fenetre, QStringLiteral("rehash; dbstop in essaiDebug at 2"));
        verifier(attendre([&] { return !fenetre.occupe(); }), "le point d'arret est tape");
        fenetre.envoyerCommande(QStringLiteral("essaiLanceur"));
        verifier(attendre([&] { return editeur->ligneArret() == 2; }, 15000),
                 "l'arret tombe dans le script que la fonction lance");
        fenetre.envoyerCommande(QStringLiteral("dbstep"));
        verifier(attendre([&] { return editeur->ligneArret() == 3; }, 15000),
                 "« dbstep » tape avance d'une ligne");
        fenetre.envoyerCommande(QStringLiteral("dbcont"));
        verifier(attendre([&] { return !fenetre.enPause() && !fenetre.occupe(); }, 15000),
                 "« dbcont » tape reprend");
        fenetre.envoyerCommande(QStringLiteral("dbclear all"));
        verifier(attendre([&] { return !fenetre.occupe(); }), "plus de point d'arret");

        // Une bulle posee a la souris sur un point d'arret attend la reprise :
        // son UpdateFcn est du code de l'utilisateur, qui ne tourne que dans
        // le fil de calcul, jamais dans celui de la fenetre.
        QString scriptBulle = QDir::current().filePath(QStringLiteral("essaiBulle.m"));
        editeur->setPlainText(QStringLiteral(
            "figure(31); plot(0:10, 0:10); dcm = datacursormode(gcf);\n"
            "dcm.UpdateFcn = @(~, i) sprintf('vu %g', i.Position(1));\n"
            "marque = 1;\n"));
        editeur->definirFichier(scriptBulle);
        QMetaObject::invokeMethod(&fenetre, "enregistrer");
        verifier(attendre([&] { return !fenetre.occupe(); }), "le bureau est libre");
        editeur->basculerPointArret(3);
        fenetre.envoyerCommande(QStringLiteral("run('") + scriptBulle + QStringLiteral("')"));
        verifier(attendre([&] { return editeur->ligneArret() == 3; }, 15000),
                 "le script de la bulle s'arrete");
        VueFigure* vueArret = nullptr;
        attendre([&] {
            for (FenetreFigure* f : fenetre.findChildren<FenetreFigure*>())
                if (!f->isHidden() && f->windowTitle().startsWith(QStringLiteral("Figure 31")))
                    vueArret = f->vue();
            return vueArret != nullptr;
        });
        verifier(vueArret != nullptr, "la figure du script arrete s'ouvre");
        if (vueArret) {
            vueArret->resize(640, 480);
            QImage image(640, 480, QImage::Format_ARGB32);
            vueArret->render(&image);
            if (!vueArret->cadres().empty()) {
                double px = 0, py = 0;
                matlibre::pixelDuPoint(vueArret->cadres()[0], 4, 4, 0, px, py);
                const QPointF p(px, py);
                QMouseEvent presse(QEvent::MouseButtonPress, p, vueArret->mapToGlobal(p),
                                   Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
                QCoreApplication::sendEvent(vueArret, &presse);
                QMouseEvent lache(QEvent::MouseButtonRelease, p, vueArret->mapToGlobal(p),
                                  Qt::LeftButton, Qt::NoButton, Qt::NoModifier);
                QCoreApplication::sendEvent(vueArret, &lache);
            }
            const int departArret = console->toPlainText().size();
            fenetre.envoyerCommande(QStringLiteral(
                "fprintf('arret %d\\n', numel(findobj(31, 'Type', 'datatip')))"));
            verifier(attendre([&] {
                         return console->toPlainText().mid(departArret).contains(
                             QStringLiteral("arret 0"));
                     }),
                     "a l'arret, la bulle n'est pas posee depuis la fenetre");
        }
        QMetaObject::invokeMethod(&fenetre, "continuerExecution");
        verifier(attendre([&] { return !fenetre.enPause() && !fenetre.occupe(); }, 15000),
                 "le script de la bulle reprend et finit");
        QMetaObject::invokeMethod(&fenetre, "retirerTousPointsArret");
        const int departReprise = console->toPlainText().size();
        envoyer(fenetre, QStringLiteral(
                             "t = findobj(31, 'Type', 'datatip'); fprintf('reprise %d %s\\n', "
                             "numel(t), t(1).Content{1}); close(31)"));
        verifier(attendre([&] {
                     return console->toPlainText().mid(departReprise).contains(
                         QStringLiteral("reprise 1 vu 4"));
                 }),
                 "a la reprise, la bulle est posee par le fil de calcul");
    }

    // --- le ruban qui se replie --------------------------------------------
    //
    // Quand la fenetre retrecit, MATLAB ne rogne pas les libelles : il
    // replie les groupes en un bouton a menu. Ce qui suit verifie les deux
    // sens — retrecir replie, elargir redeploie — et surtout qu'aucun
    // libelle visible n'est jamais elide.
    {
        // Un libelle est elide si le bouton est plus etroit que son plus
        // long mot : c'est exactement ce que l'oeil voit comme « ouveau
        // scrip ».
        auto aucunLibelleRogne = [&](FenetrePrincipale& f) {
            for (GroupeRuban* g : f.findChildren<GroupeRuban*>()) {
                if (g->compact()) continue;
                for (QToolButton* b : g->findChildren<QToolButton*>()) {
                    if (!b->isVisibleTo(g) || b->text().isEmpty()) continue;
                    QFontMetrics metrique(b->font());
                    int plusLong = 0;
                    for (const QString& mot : b->text().split(QLatin1Char('\n')))
                        plusLong = qMax(plusLong, metrique.horizontalAdvance(mot));
                    if (b->width() < plusLong) return false;
                }
            }
            return true;
        };
        auto nombreReplies = [&](FenetrePrincipale& f) {
            int n = 0;
            for (GroupeRuban* g : f.findChildren<GroupeRuban*>())
                if (g->compact()) ++n;
            return n;
        };

        QSize avant = fenetre.size();
        fenetre.resize(1500, avant.height());
        QCoreApplication::processEvents();
        int repliesLarge = nombreReplies(fenetre);
        verifier(aucunLibelleRogne(fenetre), "au large, aucun libelle du ruban n'est rogne");

        // La cause de l'ancien echec : le ruban exigeait la largeur de ses
        // groupes deployes, si bien que la fenetre ne pouvait pas devenir
        // plus etroite que lui — et qu'il ne se repliait donc jamais.
        if (Ruban* ruban = fenetre.findChild<Ruban*>())
            verifier(ruban->minimumSizeHint().width() < ruban->sizeHint().width(),
                     "le ruban se contente de ses groupes replies comme largeur minimale");

        fenetre.resize(760, avant.height());
        QCoreApplication::processEvents();
        int repliesEtroit = nombreReplies(fenetre);
        verifier(repliesEtroit > repliesLarge,
                 "a l'etroit, le ruban replie des groupes au lieu de rogner");
        verifier(aucunLibelleRogne(fenetre), "et ce qui reste deploye reste lisible");

        // Un groupe replie garde ses commandes : elles passent dans un menu.
        GroupeRuban* replie = nullptr;
        for (GroupeRuban* g : fenetre.findChildren<GroupeRuban*>())
            if (g->compact() && !replie) replie = g;
        verifier(replie != nullptr, "un groupe replie existe");
        if (replie) {
            QToolButton* bouton = nullptr;
            for (QToolButton* b : replie->findChildren<QToolButton*>())
                if (b->menu()) bouton = b;
            verifier(bouton != nullptr && bouton->menu() &&
                         !bouton->menu()->actions().isEmpty(),
                     "il porte ses commandes dans un menu");
        }

        // Reelargir doit rendre exactement l'etat de depart : le repli est
        // une fonction de la largeur, pas un chemin sans retour.
        fenetre.resize(1500, avant.height());
        verifier(attendre([&] { return nombreReplies(fenetre) == repliesLarge; }, 4000),
                 "en reelargissant, le ruban se redeploie");
        verifier(aucunLibelleRogne(fenetre), "et rien n'est rogne au retour");
        fenetre.resize(avant);
        QCoreApplication::processEvents();
    }

    // --- Ctrl-C ------------------------------------------------------------
    //
    // Un calcul long doit pouvoir etre coupe : sans cela, afficher un
    // vecteur de dix millions d'elements fige la fenetre pour de bon.
    {
        verifier(attendre([&] { return !fenetre.occupe(); }), "le bureau est libre");
        fenetre.envoyerCommande(
            QStringLiteral("interminable = 0; for k = 1:2000000000, "
                           "interminable = interminable + 1; end"));
        verifier(attendre([&] { return fenetre.occupe(); }, 8000),
                 "le calcul interminable est parti");
        // Pendant qu'il tourne, l'interface repond encore.
        int tours = 0;
        QElapsedTimer patience;
        patience.start();
        while (patience.elapsed() < 200) {
            QCoreApplication::processEvents(QEventLoop::AllEvents, 5);
            ++tours;
        }
        verifier(tours > 5, "l'interface repond pendant le calcul interminable");
        QMetaObject::invokeMethod(&fenetre, "interrompre");
        verifier(attendre([&] { return !fenetre.occupe(); }, 15000),
                 "Ctrl-C coupe le calcul et rend l'invite");
        verifier(console->toPlainText().contains(
                     QLatin1String("Operation terminated by user")),
                 "le message est celui de MATLAB");
        // Et le bureau repart : l'interpreteur n'est pas casse.
        envoyer(fenetre, QStringLiteral("apresArret = 7;"));
        verifier(attendre([&] { return ligneDe(QStringLiteral("apresArret")) >= 0; }),
                 "on peut retravailler juste apres");

        // Une sortie abondante ne doit pas noyer le fil graphique : elle
        // arrive groupee, pas un signal par ligne. Sans cela la fenetre
        // cessait de repondre, et Windows proposait de la tuer.
        // La variable parait avant que la commande ne soit finie : sans
        // attendre, le bureau, encore occupe, refusait celle-ci.
        int paquetsAvant = fenetre.paquetsSortie();
        envoyer(fenetre,
                QStringLiteral("for k = 1:20000, fprintf('ligne %d\\n', k); end"));
        verifier(attendre([&] { return !fenetre.occupe(); }, 20000),
                 "la sortie abondante finit");
        int paquets = fenetre.paquetsSortie() - paquetsAvant;
        // Vingt mille lignes doivent arriver en quelques centaines de
        // paquets, pas en vingt mille signaux : c'est la file du fil
        // graphique qui debordait, et la fenetre cessait de repondre.
        std::printf("  (paquets recus : %d pour 20000 lignes)\n", paquets);
        verifier(paquets > 0 && paquets < 500,
                 "vingt mille lignes arrivent groupees, pas une par signal");
        verifier(console->toPlainText().contains(QLatin1String("ligne 20000")),
                 "et rien n'est perdu en chemin");

        // L'affichage d'un tableau enorme se coupe aussi : c'est la que le
        // bureau se figeait. Un million d'elements font seize megaoctets
        // de texte ; la fenetre doit les voir arriver au fil de l'eau,
        // rester vivante pendant, et s'arreter au Ctrl-C.
        fenetre.envoyerCommande(QStringLiteral("enorme = 0:0.0001:100;"));
        verifier(attendre([&] { return !fenetre.occupe(); }, 20000),
                 "le grand vecteur est construit");
        paquetsAvant = fenetre.paquetsSortie();
        QElapsedTimer chronoAffichage;
        chronoAffichage.start();
        fenetre.envoyerCommande(QStringLiteral("enorme"));
        verifier(attendre([&] { return fenetre.occupe(); }, 8000),
                 "son affichage est parti");
        // Au fil de l'eau : du texte paraît AVANT la fin. Tant que
        // l'affichage se rendait dans une seule chaine, rien ne sortait
        // avant la derniere colonne — seize megaoctets plus tard.
        verifier(attendre([&] {
                     return fenetre.paquetsSortie() > paquetsAvant && fenetre.occupe();
                 }, 15000),
                 "le texte paraît pendant l'affichage, pas seulement a la fin");
        std::printf("  (premier texte apres %lld ms)\n",
                    (long long)chronoAffichage.elapsed());
        // Et la fenetre repond toujours, sous le flot : c'est ce qui
        // permet au Ctrl-C d'arriver jusqu'au moteur. Plus de cinq tours
        // de la boucle d'evenements en une seconde : sur une machine
        // chargee (l'integration continue), un tour qui insere un gros
        // paquet de texte en prend parfois 50 ms, et une fenetre de 200 ms
        // echouait sans que rien ne soit fige.
        tours = 0;
        patience.restart();
        while (patience.elapsed() < 1000) {
            QCoreApplication::processEvents(QEventLoop::AllEvents, 5);
            ++tours;
        }
        verifier(tours > 5, "l'interface repond pendant l'affichage enorme");
        chronoAffichage.restart();
        QMetaObject::invokeMethod(&fenetre, "interrompre");
        verifier(attendre([&] { return !fenetre.occupe(); }, 20000),
                 "l'affichage d'un tableau enorme se coupe");
        std::printf("  (coupe apres %lld ms)\n", (long long)chronoAffichage.elapsed());
        envoyer(fenetre, QStringLiteral("clear enorme interminable"));
        verifier(attendre([&] { return !fenetre.occupe(); }), "le bureau est libre");

        // Un Ctrl-C qui arrive alors qu'il n'y a plus rien a couper ne
        // doit pas couper la commande suivante.
        QMetaObject::invokeMethod(&fenetre, "interrompre");
        envoyer(fenetre, QStringLiteral("apresCtrlC = 1 + 1;"));
        verifier(attendre([&] { return ligneDe(QStringLiteral("apresCtrlC")) >= 0; }),
                 "un Ctrl-C sans calcul a couper ne gene pas la commande suivante");
    }

    // --- le navigateur d'aide ----------------------------------------------
    //
    // MATLAB n'imprime pas « doc fft » dans la console : il ouvre une
    // fenetre, avec la liste des fonctions, la page mise en forme, et des
    // renvois cliquables. Ce qui suit verifie que c'est bien ce qui se
    // passe — y compris pour une fonction ecrite par l'utilisateur.
    {
        verifier(attendre([&] { return !fenetre.occupe(); }), "le bureau est libre");
        envoyer(fenetre, QStringLiteral("doc fft"));
        FenetreAide* aide = nullptr;
        verifier(attendre([&] {
                     aide = fenetre.findChild<FenetreAide*>();
                     return aide && aide->page() &&
                            aide->page()->toPlainText().contains(QLatin1String("Fourier"));
                 }, 15000),
                 "« doc fft » ouvre le navigateur d'aide sur la bonne page");
        if (aide) {
            QString texte = aide->page()->toPlainText();
            verifier(texte.contains(QLatin1String("Syntaxe")),
                     "la page montre la syntaxe");
            verifier(texte.contains(QLatin1String("Exemples")),
                     "la page montre des exemples");
            verifier(texte.contains(QLatin1String("Voir aussi")),
                     "la page montre les fonctions voisines");
            verifier(aide->page()->toHtml().contains(QLatin1String("aide:ifft")),
                     "les voisines sont des liens cliquables");
            verifier(attendre([&] { return aide->liste()->count() > 300; }, 20000),
                     "la liste des fonctions est remplie");

            // La recherche filtre, comme la case de MATLAB.
            aide->recherche()->setText(QStringLiteral("fft"));
            QCoreApplication::processEvents();
            int filtrees = aide->liste()->count();
            verifier(filtrees > 0 && filtrees < 100,
                     "la recherche reduit la liste aux fonctions qui collent");
            aide->recherche()->clear();
            QCoreApplication::processEvents();

            // L'aide d'une fonction ecrite par l'utilisateur vient de son
            // bloc de commentaires : c'est la regle de MATLAB.
            QString fonctionAMoi = QDir::current().filePath(QStringLiteral("maFonctionAMoi.m"));
            {
                QFile f(fonctionAMoi);
                if (f.open(QIODevice::WriteOnly | QIODevice::Text))
                    f.write(
                        "function y = maFonctionAMoi(x)\n"
                        "%MAFONCTIONAMOI Double son argument, et rien de plus.\n"
                        "%   Y = MAFONCTIONAMOI(X) rend 2*X.\n"
                        "%\n"
                        "%   Exemples\n"
                        "%      maFonctionAMoi(21)   % 42\n"
                        "%\n"
                        "%   Voir aussi TIMES, PLUS.\n"
                        "    y = 2 * x;\n"
                        "end\n");
            }
            envoyer(fenetre, QStringLiteral("rehash"));
            verifier(attendre([&] { return !fenetre.occupe(); }), "le chemin est reindexe");
            envoyer(fenetre, QStringLiteral("doc maFonctionAMoi"));
            verifier(attendre([&] {
                         return aide->page()->toPlainText().contains(
                             QLatin1String("Double son argument"));
                     }, 15000),
                     "l'aide d'une fonction ecrite par l'utilisateur s'affiche");
            QString mienne = aide->page()->toPlainText();
            verifier(mienne.contains(QLatin1String("maFonctionAMoi(21)")),
                     "ses exemples sont repris");
            verifier(mienne.contains(QLatin1String("Voir aussi")),
                     "ses renvois aussi");
            verifier(mienne.contains(QLatin1String("maFonctionAMoi.m")),
                     "la page dit dans quel fichier elle est definie");

            // F1 sur un mot de l'editeur ouvre sa page.
            if (editeur) {
                editeur->setPlainText(QStringLiteral("y = fftshift(x);"));
                QTextCursor curseur = editeur->textCursor();
                curseur.setPosition(6);
                editeur->setTextCursor(curseur);
                QMetaObject::invokeMethod(&fenetre, "aideSurMotCourant");
                verifier(attendre([&] {
                             return aide->nomCourant() == QLatin1String("fftshift");
                         }, 8000),
                         "F1 ouvre l'aide du mot sous le curseur");
            }
        }
    }

    // --- le profileur ------------------------------------------------------
    //
    // « Executer et chronometrer » de MATLAB : on mesure un script qui
    // appelle une fonction chere, et on verifie que la fenetre du
    // profileur nomme cette fonction, compte ses appels, et montre son
    // code ligne a ligne avec le nombre de passages.
    if (editeur) {
        QString scriptProfil = QDir::current().filePath(QStringLiteral("essaiProfil.m"));
        {
            QFile f(scriptProfil);
            if (f.open(QIODevice::WriteOnly | QIODevice::Text))
                f.write(
                    "total = 0;\n"
                    "for k = 1:40\n"
                    "    total = total + coutDEssai(k);\n"
                    "end\n");
        }
        {
            QFile f(QDir::current().filePath(QStringLiteral("coutDEssai.m")));
            if (f.open(QIODevice::WriteOnly | QIODevice::Text))
                f.write(
                    "function r = coutDEssai(n)\n"
                    "    r = 0;\n"
                    "    for j = 1:200\n"
                    "        r = r + j * n;\n"
                    "    end\n"
                    "end\n");
        }
        verifier(attendre([&] { return !fenetre.occupe(); }), "le bureau est libre");
        // Le dossier vient de changer de contenu : sans reindexation, la
        // fonction reste introuvable — comme sous MATLAB.
        envoyer(fenetre, QStringLiteral("rehash"));
        verifier(attendre([&] { return !fenetre.occupe(); }), "le chemin est reindexe");

        editeur->definirFichier(scriptProfil);
        editeur->setPlainText(QString::fromUtf8(
            "total = 0;\nfor k = 1:40\n    total = total + coutDEssai(k);\nend\n"));
        QMetaObject::invokeMethod(&fenetre, "enregistrer");
        verifier(attendre([&] { return !fenetre.occupe(); }), "le script mesure est ecrit");

        QMetaObject::invokeMethod(&fenetre, "executerEtChronometrer");
        verifier(attendre([&] { return !fenetre.occupe(); }, 20000),
                 "la mesure finit");

        FenetreProfileur* profileur = fenetre.findChild<FenetreProfileur*>();
        verifier(profileur != nullptr, "la fenetre du profileur s'ouvre d'elle-meme");
        if (profileur) {
            QTableWidget* mesures = profileur->tableFonctions();
            int rangeeCout = -1;
            for (int k = 0; k < mesures->rowCount(); ++k)
                if (mesures->item(k, 0) &&
                    mesures->item(k, 0)->text() == QLatin1String("coutDEssai"))
                    rangeeCout = k;
            verifier(rangeeCout >= 0, "le profil nomme la fonction mesuree");
            if (rangeeCout >= 0) {
                verifier(mesures->item(rangeeCout, 1)->text() == QLatin1String("40"),
                         "il compte ses quarante appels");
                // Le temps est mesure, pas invente : il est non nul.
                verifier(!mesures->item(rangeeCout, 2)->text().isEmpty(),
                         "il donne un temps total");
                mesures->selectRow(rangeeCout);
                QCoreApplication::processEvents();
                QTableWidget* detail = profileur->tableLignes();
                verifier(detail->rowCount() >= 6,
                         "le detail montre le code de la fonction, ligne a ligne");
                bool corpsCompte = false;
                for (int k = 0; k < detail->rowCount(); ++k) {
                    if (!detail->item(k, 2) || !detail->item(k, 1)) continue;
                    if (detail->item(k, 2)->text().contains(QLatin1String("r + j * n")) &&
                        detail->item(k, 1)->text().toLongLong() >= 8000)
                        corpsCompte = true;
                }
                verifier(corpsCompte,
                         "la ligne chaude porte ses 8000 passages, avec son code");
            }
            verifier(profileur->resume().contains(QLatin1String("fonction")),
                     "le resume annonce ce qui a ete mesure");
        }
    }

    // Fermer le bureau pendant un arret : le fil de calcul dort dans le
    // crochet et n'entend plus rien. S'il n'est pas libere, Qt abandonne
    // le programme sur « QThread: Destroyed while thread is still
    // running ». Ce bloc est la pour que cela ne revienne pas.
    {
        auto* second = new FenetrePrincipale;
        QString scriptFermeture =
            QDir::current().filePath(QStringLiteral("essaiFermeture.m"));
        {
            QFile f(scriptFermeture);
            if (f.open(QIODevice::WriteOnly | QIODevice::Text))
                f.write("x = 1;\ny = x + 1;\nz = y + 1;\n");
        }
        second->ouvrirFichier(scriptFermeture);
        auto* editeurFermeture =
            qobject_cast<Editeur*>(second->findChild<Editeur*>());
        bool pose = false;
        for (Editeur* e : second->findChildren<Editeur*>())
            if (e->fichier() == scriptFermeture) {
                e->basculerPointArret(2);
                editeurFermeture = e;
                pose = true;
            }
        verifier(pose, "le second bureau ouvre le script et y pose un point d'arret");
        (void)editeurFermeture;
        second->envoyerCommande(QStringLiteral("run('") + scriptFermeture +
                                QStringLiteral("')"));
        verifier(attendre([&] { return second->enPause(); }, 15000),
                 "le second bureau s'arrete sur son point d'arret");
        // C'est le geste qui faisait tomber le programme : detruire la
        // fenetre alors que le fil de calcul dort dans le crochet.
        delete second;
        verifier(true, "fermer le bureau pendant un arret ne tue pas le programme");
    }

    // « doc » sur une classe : le navigateur ouvre sa page comme pour une
    // fonction. Il ne trouvait plus rien depuis que tf est une classe.
    {
        verifier(attendre([&] { return !fenetre.occupe(); }), "le bureau est libre");
        envoyer(fenetre, QStringLiteral("doc tf"));
        verifier(attendre([&] {
                     FenetreAide* a = fenetre.findChild<FenetreAide*>();
                     return a && a->page() &&
                            a->page()->toPlainText().contains(
                                QLatin1String("fonction de transfert"));
                 }, 15000),
                 "« doc tf » ouvre la page d'une classe");
    }

    // --- le panneau « Dossier courant » ------------------------------------
    //
    // MATLAB y montre TOUT le dossier — fichiers et sous-dossiers, quelle
    // que soit l'extension —, avec la taille, le type et une icone par
    // famille. Il n'a longtemps montre ici que les .m, ce qui cachait les
    // donnees a cote desquelles on travaille.
    {
        QDir dossier = QDir::current();
        dossier.mkdir(QStringLiteral("resultats"));
        auto ecrire = [&](const QString& nom, const QByteArray& contenu) {
            QFile f(dossier.filePath(nom));
            if (f.open(QIODevice::WriteOnly)) f.write(contenu);
        };
        ecrire(QStringLiteral("mesures.csv"), "a,b\n1,2\n");
        ecrire(QStringLiteral("notes.txt"), "quelques notes\n");
        ecrire(QStringLiteral("courbe.svg"), "<svg/>");
        ecrire(QStringLiteral("donnees.mat"), QByteArray(64, '\0'));
        fenetre.rafraichirListeFichiers();
        auto* arbre = fenetre.findChild<QTreeWidget*>();
        verifier(arbre != nullptr, "le panneau du dossier courant est un arbre a colonnes");
        if (arbre) {
            auto ligneDe = [&](const QString& nom) -> QTreeWidgetItem* {
                for (int k = 0; k < arbre->topLevelItemCount(); ++k)
                    if (arbre->topLevelItem(k)->text(0) == nom) return arbre->topLevelItem(k);
                return nullptr;
            };
            verifier(arbre->columnCount() == 3, "il a les colonnes nom, taille et type");
            verifier(ligneDe(QStringLiteral("mesures.csv")) != nullptr,
                     "un fichier qui n'est pas un .m y figure");
            verifier(ligneDe(QStringLiteral("notes.txt")) != nullptr,
                     "un fichier texte aussi");
            verifier(ligneDe(QStringLiteral("donnees.mat")) != nullptr,
                     "un fichier de donnees aussi");
            verifier(ligneDe(QStringLiteral("resultats")) != nullptr,
                     "un sous-dossier aussi");
            verifier(ligneDe(QStringLiteral("..")) != nullptr, "et le dossier parent");
            QTreeWidgetItem* csv = ligneDe(QStringLiteral("mesures.csv"));
            QTreeWidgetItem* dos = ligneDe(QStringLiteral("resultats"));
            verifier(csv && !csv->text(1).isEmpty(), "la taille est donnee");
            verifier(csv && csv->text(2) == QLatin1String("Fichier CSV"),
                     "le type nomme ce qu'est le fichier");
            QTreeWidgetItem* mat = ligneDe(QStringLiteral("donnees.mat"));
            verifier(mat && mat->text(2) == QLatin1String("Fichier MAT"),
                     "et il distingue les familles entre elles");
            verifier(dos && dos->text(2) == QLatin1String("Dossier"),
                     "un dossier est annonce comme tel");
            verifier(csv && !csv->icon(0).isNull(), "chaque entree porte son icone");
            // Deux familles differentes ne portent pas la meme icone :
            // c'est ce qui permet de les distinguer d'un coup d'oeil.
            QTreeWidgetItem* m = ligneDe(QStringLiteral("sans-titre.m"));
            if (!m) m = ligneDe(QStringLiteral("essaiProfil.m"));
            if (m && csv) {
                QImage a = m->icon(0).pixmap(16, 16).toImage();
                QImage b = csv->icon(0).pixmap(16, 16).toImage();
                verifier(a != b, "un .m et un .csv n'ont pas la meme icone");
            }
            QImage c = dos ? dos->icon(0).pixmap(16, 16).toImage() : QImage();
            QImage d = csv ? csv->icon(0).pixmap(16, 16).toImage() : QImage();
            verifier(!c.isNull() && c != d, "un dossier et un fichier non plus");
        }
    }

    // Le dialogue « Dossier courant » montre les fichiers en plus des
    // dossiers : c'est a eux qu'on se repere. Qt les cache par defaut.
    {
        QFileDialog sonde(&fenetre, QStringLiteral("essai"), QDir::currentPath());
        sonde.setFileMode(QFileDialog::Directory);
        sonde.setOption(QFileDialog::ShowDirsOnly, false);
        sonde.setOption(QFileDialog::DontUseNativeDialog, true);
        verifier(!sonde.testOption(QFileDialog::ShowDirsOnly),
                 "le dialogue de dossier ne se limite pas aux dossiers");
    }

    // --- le clic droit dans le dossier courant -----------------------------
    //
    // MATLAB y met de quoi travailler sans quitter la fenetre : creer,
    // renommer, supprimer, copier le chemin. On verifie le menu lui-meme,
    // puis chacun des gestes sur un dossier d'essai.
    {
        QTemporaryDir bac;
        verifier(bac.isValid(), "un dossier d'essai pour le menu contextuel");
        envoyer(fenetre, QStringLiteral("cd('%1')").arg(bac.path()));
        verifier(attendre([&] { return !fenetre.occupe(); }), "le bureau y est alle");
        fenetre.rafraichirListeFichiers();

        // Creer : un script, une fonction, un dossier.
        fenetre.creerDansDossier(QStringLiteral("script"), QStringLiteral("essai_menu.m"));
        fenetre.creerDansDossier(QStringLiteral("fonction"), QStringLiteral("ma_fonction.m"));
        fenetre.creerDansDossier(QStringLiteral("dossier"), QStringLiteral("sous_dossier"));
        verifier(QFile::exists(QDir(bac.path()).filePath(QStringLiteral("essai_menu.m"))),
                 "le script est cree");
        verifier(QDir(bac.path()).exists(QStringLiteral("sous_dossier")),
                 "le dossier est cree");
        // Une fonction neuve porte deja son en-tete.
        QFile modele(QDir(bac.path()).filePath(QStringLiteral("ma_fonction.m")));
        verifier(modele.open(QIODevice::ReadOnly | QIODevice::Text),
                 "la fonction neuve se relit");
        QString texteModele = QString::fromUtf8(modele.readAll());
        modele.close();
        verifier(texteModele.contains(QLatin1String("function sortie = ma_fonction")),
                 "la fonction neuve porte sa ligne de definition");

        // Le panneau les montre.
        fenetre.rafraichirListeFichiers();
        auto* liste = fenetre.findChild<QTreeWidget*>();
        auto trouver = [&](const QString& nom) -> QTreeWidgetItem* {
            for (int k = 0; k < liste->topLevelItemCount(); ++k)
                if (liste->topLevelItem(k)->text(0) == nom) return liste->topLevelItem(k);
            return nullptr;
        };
        verifier(trouver(QStringLiteral("essai_menu.m")) != nullptr,
                 "le panneau montre le fichier cree");

        // Le menu du clic droit : ce qu'il propose depend de ce qui est
        // choisi.
        QTreeWidgetItem* cible = trouver(QStringLiteral("essai_menu.m"));
        liste->setCurrentItem(cible);
        verifier(fenetre.selectionFichiers() == QStringList{QStringLiteral("essai_menu.m")},
                 "la selection est celle qu'on croit");

        // Renommer.
        fenetre.renommerSelection(QStringLiteral("renomme.m"));
        verifier(!QFile::exists(QDir(bac.path()).filePath(QStringLiteral("essai_menu.m"))) &&
                     QFile::exists(QDir(bac.path()).filePath(QStringLiteral("renomme.m"))),
                 "le fichier est renomme");

        // Supprimer, y compris un dossier et son contenu.
        fenetre.rafraichirListeFichiers();
        liste->setCurrentItem(trouver(QStringLiteral("renomme.m")));
        fenetre.supprimerSelection(true);
        verifier(!QFile::exists(QDir(bac.path()).filePath(QStringLiteral("renomme.m"))),
                 "le fichier est supprime");
        fenetre.rafraichirListeFichiers();
        liste->setCurrentItem(trouver(QStringLiteral("sous_dossier")));
        fenetre.supprimerSelection(true);
        verifier(!QDir(bac.path()).exists(QStringLiteral("sous_dossier")),
                 "le dossier est supprime avec son contenu");

        // Le dossier parent ne fait jamais partie d'une selection : on ne
        // renomme ni ne supprime « .. ».
        fenetre.rafraichirListeFichiers();
        if (QTreeWidgetItem* parent = trouver(QStringLiteral(".."))) {
            liste->setCurrentItem(parent);
            verifier(fenetre.selectionFichiers().isEmpty(),
                     "le dossier parent n'est pas une cible");
        }

        // Un nom deja pris ne remplace rien en silence.
        fenetre.creerDansDossier(QStringLiteral("script"), QStringLiteral("unique.m"));
        QFile pris(QDir(bac.path()).filePath(QStringLiteral("unique.m")));
        verifier(pris.open(QIODevice::WriteOnly | QIODevice::Text),
                 "le fichier deja pris s'ecrit");
        pris.write("% ne pas effacer\n");
        pris.close();
        fenetre.creerDansDossier(QStringLiteral("script"), QStringLiteral("unique.m"));
        QFile relu(QDir(bac.path()).filePath(QStringLiteral("unique.m")));
        verifier(relu.open(QIODevice::ReadOnly | QIODevice::Text),
                 "le fichier deja pris se relit");
        verifier(QString::fromUtf8(relu.readAll()).contains(QLatin1String("ne pas effacer")),
                 "un fichier existant n'est pas ecrase");
        relu.close();
        // Revenir au dossier de travail avant que « bac » ne soit efface :
        // sinon le bureau reste dans un dossier qui n'existe plus, getcwd
        // echoue, et la suite ecrit ses fichiers a la racine du disque — ce
        // que seul l'administrateur peut faire. Le conteneur de
        // developpement l'etant, cela passait ; sur le runner de
        // l'integration continue, « les blocs de la bibliotheque se
        // simulent tous » echouait sur « Unable to find file
        // '/essaiBlocs.m' ».
        envoyer(fenetre, QStringLiteral("cd('%1')").arg(dossierTravail));
        verifier(attendre([&] { return !fenetre.occupe(); }),
                 "le bureau revient a son dossier de travail");
    }

    // --- Ctrl-F : rechercher et remplacer ---------------------------------
    //
    // MATLAB ouvre une fenetre qui ne bloque pas, cherche dans les deux
    // sens, boucle, et remplace. Elle vise l'editeur courant, ou la
    // console — ou l'on ne remplace pas.
    {
        fenetre.ouvrirRecherche();
        auto* recherche = fenetre.findChild<DialogueRecherche*>();
        verifier(recherche != nullptr, "Ctrl-F ouvre « Rechercher et remplacer »");
        if (recherche) {
            verifier(recherche->isVisible(), "la fenetre de recherche s'affiche");
            verifier(!recherche->isModal(), "elle ne bloque pas le reste");
            verifier(recherche->cible() != nullptr, "elle vise une zone de texte");

            // Un editeur avec du texte : on cherche, on remplace.
            fenetre.ouvrirNouveauScript();
            fenetre.ouvrirRecherche();
            auto* editeur = qobject_cast<Editeur*>(recherche->cible());
            verifier(editeur != nullptr, "un editeur s'ouvre pour la recherche");
            if (editeur) {
                editeur->setPlainText(QStringLiteral(
                    "alpha = 1;\nbeta = alpha + 2;\ngamma = alpha * beta;\n"));
                QTextCursor debut = editeur->textCursor();
                debut.movePosition(QTextCursor::Start);
                editeur->setTextCursor(debut);
                recherche->definirRecherche(QStringLiteral("alpha"));
                verifier(recherche->chercherSuivant(true), "la premiere occurrence est trouvee");
                verifier(editeur->textCursor().selectedText() == QLatin1String("alpha"),
                         "elle est selectionnee");
                verifier(recherche->chercherSuivant(true), "la deuxieme aussi");
                verifier(recherche->chercherSuivant(true), "la troisieme aussi");
                // Boucler : la quatrieme recherche revient a la premiere.
                verifier(recherche->chercherSuivant(true),
                         "la recherche boucle au lieu de s'arreter");
                recherche->definirRemplacement(QStringLiteral("delta"));
                int faits = recherche->remplacerTout();
                verifier(faits == 3, "les trois occurrences sont remplacees");
                verifier(!editeur->toPlainText().contains(QLatin1String("alpha")),
                         "il n'en reste aucune");
                verifier(editeur->toPlainText().contains(QLatin1String("delta = 1;")),
                         "le texte remplace est le bon");
                recherche->definirRecherche(QStringLiteral("introuvableIci"));
                verifier(!recherche->chercherSuivant(true),
                         "ce qui n'y est pas n'est pas trouve");
            }
            recherche->close();
        }
    }

    // --- la tabulation complete, comme dans MATLAB ------------------------
    //
    // Entre guillemets, MATLAB propose des fichiers coherents avec ce
    // qu'on a deja ecrit : « load('K » ne doit proposer que ce qui
    // commence par K. Ailleurs, ce sont les noms de fonctions et de
    // variables.
    {
        QTemporaryDir bac;
        verifier(bac.isValid(), "un dossier d'essai pour la completion");
        QDir(bac.path()).mkdir(QStringLiteral("Fig"));
        for (const char* nom : {"Khinf.mat", "Kbis.mat", "analyse.m"}) {
            QFile f(QDir(bac.path()).filePath(QLatin1String(nom)));
            if (f.open(QIODevice::WriteOnly)) f.write("1\n");
            f.close();
        }
        envoyer(fenetre, QStringLiteral("cd('%1')").arg(bac.path()));
        verifier(attendre([&] { return !fenetre.occupe(); }), "le bureau a change de dossier");

        QString prefixe;
        bool fichiers = false;
        QString ligne = QStringLiteral("load('K");
        QStringList choix = console->completionsDe(ligne, ligne.size(), &prefixe, &fichiers);
        verifier(fichiers, "entre guillemets, ce sont des fichiers qu'on propose");
        verifier(prefixe == QLatin1String("K"), "le prefixe est ce qui suit le guillemet");
        verifier(choix.contains(QStringLiteral("Khinf.mat")) &&
                     choix.contains(QStringLiteral("Kbis.mat")),
                 "les deux fichiers en K sont proposes");
        verifier(!choix.contains(QStringLiteral("analyse.m")),
                 "un fichier qui ne commence pas par K ne l'est pas");

        // Un dossier se termine par une barre : on continue a taper dedans.
        ligne = QStringLiteral("cd('F");
        choix = console->completionsDe(ligne, ligne.size(), &prefixe, &fichiers);
        verifier(choix.contains(QStringLiteral("Fig/")), "un dossier propose sa barre");

        // Hors guillemets, ce sont les noms qu'on peut ecrire.
        ligne = QStringLiteral("bodem");
        choix = console->completionsDe(ligne, ligne.size(), &prefixe, &fichiers);
        verifier(!fichiers, "hors guillemets, ce ne sont pas des fichiers");
        verifier(choix.contains(QStringLiteral("bodemag")),
                 "une fonction de toolbox est proposee");
        // Les variables de l'espace de travail aussi, et en premier.
        envoyer(fenetre, QStringLiteral("resultatDeLEssai = 42;"));
        verifier(attendre([&] { return ligneDe(QStringLiteral("resultatDeLEssai")) >= 0; }),
                 "la variable d'essai est creee");
        ligne = QStringLiteral("resultatD");
        choix = console->completionsDe(ligne, ligne.size(), &prefixe, &fichiers);
        verifier(!choix.isEmpty() && choix.first() == QLatin1String("resultatDeLEssai"),
                 "une variable de l'espace de travail est proposee la premiere");

        // Et la touche elle-meme : une seule proposition s'ecrit d'emblee.
        console->poserInvite();
        for (QChar lettre : QStringLiteral("bodema")) {
            QKeyEvent frappe(QEvent::KeyPress, 0, Qt::NoModifier, QString(lettre));
            QCoreApplication::sendEvent(console, &frappe);
        }
        QKeyEvent tabulation(QEvent::KeyPress, Qt::Key_Tab, Qt::NoModifier,
                             QStringLiteral("\t"));
        QCoreApplication::sendEvent(console, &tabulation);
        verifier(console->commandeEnCours() == QLatin1String("bodemag"),
                 "la tabulation ecrit la seule proposition");
        console->effacer();
        envoyer(fenetre, QStringLiteral("clear resultatDeLEssai"));
        verifier(attendre([&] { return !fenetre.occupe(); }), "le bureau est libre");
        // Comme plus haut : revenir au dossier de travail avant d'effacer « bac ».
        envoyer(fenetre, QStringLiteral("cd('%1')").arg(dossierTravail));
        verifier(attendre([&] { return !fenetre.occupe(); }),
                 "le bureau revient a son dossier de travail");
    }

    // Une capture, pour qu'un humain puisse regarder ce qui a ete construit.
    const char* sortie = std::getenv("MATLIBRE_CAPTURE");
    if (sortie) {
        QImage image(fenetre.size(), QImage::Format_ARGB32);
        image.fill(Qt::white);
        fenetre.render(&image);
        image.save(QString::fromLocal8Bit(sortie));
        std::printf("  capture ecrite dans %s\n", sortie);
        // Le navigateur d'aide a sa fenetre : capture aussi.
        if (auto* aide = fenetre.findChild<FenetreAide*>()) {
            QString chemin = QString::fromLocal8Bit(sortie);
            chemin.replace(QRegularExpression(QStringLiteral("\\.png$")),
                           QStringLiteral("-aide.png"));
            aide->resize(1000, 700);
            QCoreApplication::processEvents();
            QImage vue(aide->size(), QImage::Format_ARGB32);
            vue.fill(Qt::white);
            aide->render(&vue);
            vue.save(chemin);
            std::printf("  capture de l'aide ecrite dans %s\n",
                        chemin.toLocal8Bit().constData());
        }
        // Le profileur a sa fenetre : elle merite sa propre capture.
        if (auto* profileur = fenetre.findChild<FenetreProfileur*>()) {
            QString chemin = QString::fromLocal8Bit(sortie);
            chemin.replace(QRegularExpression(QStringLiteral("\\.png$")),
                           QStringLiteral("-profileur.png"));
            QImage vue(profileur->size(), QImage::Format_ARGB32);
            vue.fill(Qt::white);
            profileur->render(&vue);
            vue.save(chemin);
            std::printf("  capture du profileur ecrite dans %s\n",
                        chemin.toLocal8Bit().constData());
        }
    }


    // --- une surface remplie, peinte comme le SVG la rend ---------------
    //
    // La toile du bureau et le SVG doivent montrer la meme chose. La toile
    // figeait l'opacite a 0,4 et prenait le contour sur la couleur de
    // fond : un polygone blanc au bord noir y perdait son bord, et un
    // fond opaque y paraissait delave. C'est ce que ces deux mesures
    // attrapent, en comptant des pixels plutot qu'en croyant le code.
    {
        verifier(attendre([&] { return !fenetre.occupe(); }), "le bureau est libre");
        envoyer(fenetre, QStringLiteral(
            "figure(11); hold on; "
            "patch([0.05 0.45 0.45 0.05], [0.2 0.2 0.8 0.8], [1 1 1], "
            "'EdgeColor', [0 0 0], 'FaceAlpha', 1); "
            "patch([0.55 0.95 0.95 0.55], [0.2 0.2 0.8 0.8], [1 0 0], "
            "'FaceAlpha', 1); "
            "axis([0 1 0 1]); axis off;"));
        VueFigure* vuePatch = nullptr;
        verifier(attendre([&] {
                     for (FenetreFigure* f : fenetre.findChildren<FenetreFigure*>())
                         if (!f->isHidden() &&
                             f->windowTitle().startsWith(QLatin1String("Figure 11")))
                             vuePatch = f->vue();
                     return vuePatch != nullptr;
                 }),
                 "la figure des surfaces remplies s'ouvre");
        if (vuePatch) {
            vuePatch->resize(600, 400);
            QImage image(600, 400, QImage::Format_ARGB32);
            // Le polygone blanc doit garder son contour : de l'encre
            // sombre quelque part dans sa moitie de l'image. La fenetre
            // parait avant que son contenu n'arrive du fil de calcul : on
            // attend qu'il soit peint. Et le trait, d'un pixel, peut tomber
            // a cheval sur deux colonnes : lisse, il donne alors deux
            // pixels gris a moitie (qGray ~ 128), que le seuil de 100
            // d'avant ne comptait pas — le test echouait ou passait selon
            // l'alignement au sous-pixel du carre. Un contour absent, ou
            // pris sur la couleur du fond, ne laisse lui aucun pixel sous
            // 200.
            int sombres = 0;
            attendre([&] {
                image.fill(Qt::white);
                vuePatch->render(&image);
                sombres = 0;
                for (int y = 0; y < 400; ++y)
                    for (int x = 0; x < 300; ++x)
                        if (qGray(image.pixel(x, y)) < 200) ++sombres;
                return sombres > 200;
            }, 5000);
            verifier(sombres > 200,
                     "un polygone blanc garde le contour noir qu'on lui a donne");
            // Le polygone rouge doit etre franc, non delave : au centre,
            // le vert doit avoir cede la place.
            QRgb centre = image.pixel(450, 200);
            verifier(qRed(centre) > 180 && qGreen(centre) < 90,
                     "et un fond opaque est peint opaque, non a quatre dixiemes");
        }
        envoyer(fenetre, QStringLiteral("close(11)"));
        verifier(attendre([&] { return !fenetre.occupe(); }), "le bureau est libre");
    }

    // --- Simulink dans le bureau --------------------------------------
    //
    // MATLAB donne a Simulink un bouton et une fenetre. Ici la fenetre
    // montre la bibliotheque de blocs a gauche et, a droite, les modeles
    // que porte l'espace de travail — car un modele MatLibre est une
    // valeur, non un fichier. Ce qui se verifie : que le bouton ouvre la
    // fenetre, que la bibliotheque ne ment pas sur ce qu'elle propose, et
    // que l'espace de travail est bien le meme des deux cotes.
    {
        verifier(attendre([&] { return !fenetre.occupe(); }), "le bureau est libre");
        QMetaObject::invokeMethod(&fenetre, "montrerSimulink");
        QCoreApplication::processEvents();
        FenetreSimulink* simulink = fenetre.findChild<FenetreSimulink*>();
        verifier(simulink != nullptr, "le bouton du ruban ouvre la fenetre Simulink");
        if (simulink) {
            QTreeWidget* biblio = simulink->bibliotheque();
            verifier(!simulink->findChildren<QToolBar*>().isEmpty(),
                     "l'editeur a sa barre d'outils, comme une fenetre a part entiere");
            verifier(simulink->findChildren<QDockWidget*>().size() >= 2,
                     "la bibliotheque et les modeles sont des volets detachables");
            verifier(simulink->centralWidget() != nullptr &&
                         simulink->toile() != nullptr,
                     "et le schema occupe le centre");
            verifier(simulink->width() >= 1000 && simulink->height() >= 600,
                     "la fenetre est pleine, non un panneau");

            // La bibliotheque se range comme celle de Simulink, des que le
            // catalogue des blocs est arrive du fil de calcul : « Simulink »,
            // « Simscape », « Stateflow », leurs familles (« Commonly Used
            // Blocks » en tete), et chaque bloc sous son nom de Simulink.
            verifier(attendre([&] {
                         return biblio->topLevelItemCount() > 0 &&
                                biblio->topLevelItem(0)->text(0) == QLatin1String("Simulink");
                     }, 20000),
                     "la bibliotheque prend les noms de Simulink");
            auto enfant = [](QTreeWidgetItem* parent, const QString& nom) -> QTreeWidgetItem* {
                if (!parent) return nullptr;
                for (int k = 0; k < parent->childCount(); ++k)
                    if (parent->child(k)->text(0) == nom) return parent->child(k);
                return nullptr;
            };
            QTreeWidgetItem* racineSimulink = biblio->topLevelItem(0);
            QStringList bibliotheques;
            for (int k = 0; k < biblio->topLevelItemCount(); ++k)
                bibliotheques << biblio->topLevelItem(k)->text(0);
            verifier(bibliotheques.contains(QStringLiteral("Simscape")) &&
                         bibliotheques.contains(QStringLiteral("Stateflow")),
                     "Simscape et Stateflow ont leur bibliotheque");
            verifier(racineSimulink->childCount() >= 15 &&
                         racineSimulink->child(0)->text(0) ==
                             QLatin1String("Commonly Used Blocks"),
                     "Simulink a ses familles, « Commonly Used Blocks » en tete");
            QTreeWidgetItem* sources = enfant(racineSimulink, QStringLiteral("Sources"));
            QTreeWidgetItem* sinus = enfant(sources, QStringLiteral("Sine Wave"));
            verifier(sinus && sinus->data(0, Qt::UserRole).toString() ==
                                  QLatin1String("sine"),
                     "« Sine Wave » est dans Sources");
            verifier(enfant(enfant(racineSimulink, QStringLiteral("Continuous")),
                            QStringLiteral("Transfer Fcn")) != nullptr &&
                         enfant(enfant(racineSimulink, QStringLiteral("Discrete")),
                                QStringLiteral("Resettable Delay")) != nullptr &&
                         enfant(enfant(racineSimulink, QStringLiteral("Signal Routing")),
                                QStringLiteral("Index Vector")) != nullptr &&
                         enfant(enfant(racineSimulink, QStringLiteral("Commonly Used Blocks")),
                                QStringLiteral("Gain")) != nullptr,
                     "Transfer Fcn, Resettable Delay, Index Vector, Gain sont a leur place");
            int blocs = 0;
            bool rangees = true, uniques = true, accentsIntacts = false;
            for (QTreeWidgetItemIterator it(biblio); *it; ++it) {
                QTreeWidgetItem* item = *it;
                if (item->data(0, Qt::UserRole).toString().isEmpty()) {
                    // Une famille : ses blocs dans l'ordre alphabetique, sans
                    // deux du meme nom.
                    QStringList noms;
                    for (int k = 0; k < item->childCount(); ++k)
                        if (!item->child(k)->data(0, Qt::UserRole).toString().isEmpty())
                            noms << item->child(k)->text(0);
                    for (int k = 1; k < noms.size(); ++k) {
                        if (noms[k - 1].compare(noms[k], Qt::CaseInsensitive) > 0) {
                            rangees = false;
                            std::printf("  desordre : %s avant %s\n",
                                        noms[k - 1].toUtf8().constData(),
                                        noms[k].toUtf8().constData());
                        }
                        if (noms[k - 1] == noms[k]) {
                            uniques = false;
                            std::printf("  en double dans %s : %s\n",
                                        item->text(0).toUtf8().constData(),
                                        noms[k].toUtf8().constData());
                        }
                    }
                    continue;
                }
                ++blocs;
                if (item->text(1).contains(QString::fromUtf8("é"))) accentsIntacts = true;
            }
            verifier(rangees, "chaque famille range ses blocs dans l'ordre alphabetique");
            verifier(uniques, "et n'en montre pas deux sous le meme nom");
            verifier(blocs >= 280, "la bibliotheque propose tous les blocs du catalogue");
            verifier(accentsIntacts,
                     "et les decrit sans abimer leurs accents : le fichier est en UTF-8");

            // La recherche ne laisse voir que les blocs qui repondent.
            simulink->rechercheBibliotheque()->setText(QStringLiteral("transfer fcn"));
            QCoreApplication::processEvents();
            int visibles = 0;
            bool tousRepondent = true;
            for (QTreeWidgetItemIterator it(biblio); *it; ++it) {
                if ((*it)->data(0, Qt::UserRole).toString().isEmpty() || (*it)->isHidden())
                    continue;
                QTreeWidgetItem* parent = (*it)->parent();
                bool cache = false;
                for (; parent; parent = parent->parent()) cache = cache || parent->isHidden();
                if (cache) continue;
                ++visibles;
                if (!(*it)->text(0).contains(QStringLiteral("Transfer Fcn"), Qt::CaseInsensitive) &&
                    !(*it)->text(1).contains(QStringLiteral("transfer fcn"), Qt::CaseInsensitive))
                    tousRepondent = false;
            }
            verifier(visibles >= 3 && tousRepondent,
                     "la recherche « transfer fcn » ne montre que les transmittances");
            simulink->rechercheBibliotheque()->clear();
            QCoreApplication::processEvents();
            verifier(sinus && !sinus->isHidden(), "vide, elle rend toute la bibliotheque");

            // Choisir un bloc donne la ligne qui le pose, et « Inserer »
            // l'ecrit dans l'editeur : c'est la que vit un modele, qui est
            // un programme.
            QTreeWidgetItem* constante = simulink->entreeBibliotheque(QStringLiteral("constant"));
            verifier(constante != nullptr && constante->text(0) == QLatin1String("Constant"),
                     "la bibliotheque propose « Constant »");
            biblio->setCurrentItem(constante);
            QCoreApplication::processEvents();
            const QString ligne = simulink->ligneInsertion();
            verifier(ligne.startsWith(QLatin1String("m = add_block(m, 'constant', 'Constant'")),
                     "le bloc choisi donne sa ligne ADD_BLOCK, sous son nom de Simulink");
            verifier(simulink->description()->text().contains(QLatin1String("add_block")),
                     "et la fenetre la montre avant de l'ecrire");

            if (editeur) {
                // L'insertion vise l'editeur courant : on amene celui qu'on
                // observe au premier plan, comme le ferait un clic d'onglet.
                for (QTabWidget* t : fenetre.findChildren<QTabWidget*>())
                    if (t->indexOf(editeur) >= 0) t->setCurrentWidget(editeur);
                QCoreApplication::processEvents();
                editeur->setPlainText(QStringLiteral("m = new_system('depuisRuban');"));
                QMetaObject::invokeMethod(simulink, "insererBloc");
                QCoreApplication::processEvents();
                verifier(editeur->toPlainText().contains(ligne),
                         "« Inserer » ecrit la ligne dans l'editeur");
            }

            // Comme dans Simulink : un bloc lache sur la feuille quand aucun
            // modele n'est ouvert ne se perd pas, il en ouvre un, « untitled » ;
            // « Nouveau modele » ouvre un modele vide, choisi aussitot ; un
            // bloc glisse ensuite s'y ajoute. Avant, le bouton ecrivait un
            // script dans l'editeur, cache derriere la fenetre, et le bloc
            // lache sans modele etait refuse : rien ne semblait se passer.
            verifier(simulink->listeModeles()->count() == 0,
                     "aucun modele n'est encore ouvert");
            QTreeWidgetItem* blocGain = simulink->entreeBibliotheque(QStringLiteral("gain"));
            verifier(blocGain != nullptr, "la bibliotheque propose un gain");
            if (blocGain) {
                auto modeleOuvert = [&](const char* nom, int blocs) {
                    return attendre([&] {
                        return !fenetre.occupe() &&
                               simulink->modeleChoisi() == QLatin1String(nom) &&
                               simulink->modeleAffiche() == QLatin1String(nom) &&
                               simulink->schemaAffiche().blocs.size() == blocs;
                    });
                };
                biblio->setCurrentItem(blocGain);
                emit simulink->toile()->blocDepose(QPointF(4, 2));
                verifier(modeleOuvert("untitled", 1),
                         "un bloc lache sans modele ouvre « untitled », qui le porte");
                simulink->nouveauModele();
                verifier(modeleOuvert("untitled1", 0),
                         "« Nouveau modele » ouvre un modele vide, « untitled1 »");
                emit simulink->toile()->blocDepose(QPointF(4, 2));
                verifier(modeleOuvert("untitled1", 1),
                         "un bloc glisse sur la feuille s'ajoute au modele ouvert");
                // Il porte le nom de la bibliotheque, numerote quand il est
                // pris : « Gain », puis « Gain1 », comme dans Simulink.
                verifier(simulink->schemaAffiche().blocs.size() == 1 &&
                             simulink->schemaAffiche().blocs[0].nom == QLatin1String("Gain"),
                         "le bloc pose s'appelle « Gain »");
                emit simulink->toile()->blocDepose(QPointF(8, 2));
                verifier(modeleOuvert("untitled1", 2), "un deuxieme gain s'ajoute");
                emit simulink->toile()->blocDepose(QPointF(8, 6));
                verifier(modeleOuvert("untitled1", 3), "et un troisieme");
                QStringList nomsPoses;
                for (const BlocSchema& b : simulink->schemaAffiche().blocs) nomsPoses << b.nom;
                nomsPoses.sort();
                verifier(nomsPoses == QStringList({QStringLiteral("Gain"), QStringLiteral("Gain1"),
                                                   QStringLiteral("Gain2")}),
                         "qui s'appellent « Gain1 » et « Gain2 »");

                // L'insertion rapide de Simulink : un double-clic sur le fond
                // ouvre une liste ou l'on tape le nom d'un bloc ; Entree le
                // pose la ou l'on a clique.
                const QList<QTreeWidgetItem*> pourGain = simulink->blocsPour(QStringLiteral("gai"));
                verifier(!pourGain.isEmpty() && pourGain.first()->text(0) == QLatin1String("Gain"),
                         "l'insertion rapide propose « Gain » d'abord pour « gai »");
                emit simulink->toile()->insertionRapideDemandee(QPointF(12, 2), QPoint(200, 200));
                QCoreApplication::processEvents();
                auto* liste = simulink->findChild<QFrame*>(QStringLiteral("insertionRapide"));
                verifier(liste != nullptr && liste->isVisible(),
                         "un double-clic sur le fond ouvre l'insertion rapide");
                if (liste) {
                    QLineEdit* champ = liste->findChild<QLineEdit*>();
                    QListWidget* proposes = liste->findChild<QListWidget*>();
                    verifier(champ && proposes, "avec son champ et sa liste");
                    if (champ && proposes) {
                        champ->setText(QStringLiteral("transfer f"));
                        QCoreApplication::processEvents();
                        verifier(proposes->count() >= 1 &&
                                     proposes->item(0)->text().startsWith(
                                         QLatin1String("Transfer Fcn")),
                                 "« transfer f » propose « Transfer Fcn » en tete");
                        emit champ->returnPressed();
                        verifier(modeleOuvert("untitled1", 4),
                                 "Entree pose le bloc dans le modele");
                        bool pose = false;
                        for (const BlocSchema& b : simulink->schemaAffiche().blocs)
                            pose = pose || (b.nom == QLatin1String("Transfer Fcn") &&
                                            b.type == QLatin1String("transferfcn"));
                        verifier(pose, "sous le nom « Transfer Fcn »");
                    }
                }

                // Ctrl+C, Ctrl+V : les blocs choisis et les liens qui les
                // relient sont copies, puis colles a cote sous des noms
                // libres ; Ctrl+Z defait le collage, Ctrl+X coupe.
                {
                    ToileSimulink* t = simulink->toile();
                    QKeyEvent toutPrendre(QEvent::KeyPress, Qt::Key_A, Qt::ControlModifier);
                    QCoreApplication::sendEvent(t, &toutPrendre);
                    QKeyEvent copier(QEvent::KeyPress, Qt::Key_C, Qt::ControlModifier);
                    QCoreApplication::sendEvent(t, &copier);
                    verifier(attendre([&] { return !fenetre.occupe(); }), "Ctrl+C passe");
                    QKeyEvent coller(QEvent::KeyPress, Qt::Key_V, Qt::ControlModifier);
                    QCoreApplication::sendEvent(t, &coller);
                    verifier(modeleOuvert("untitled1", 8),
                             "Ctrl+V colle les quatre blocs copies");
                    QStringList apresCollage;
                    for (const BlocSchema& b : simulink->schemaAffiche().blocs)
                        apresCollage << b.nom;
                    verifier(apresCollage.contains(QStringLiteral("Gain3")) &&
                                 apresCollage.contains(QStringLiteral("Transfer Fcn1")),
                             "sous des noms libres : Gain3, Transfer Fcn1");
                    QKeyEvent defaireCollage(QEvent::KeyPress, Qt::Key_Z, Qt::ControlModifier);
                    QCoreApplication::sendEvent(t, &defaireCollage);
                    verifier(modeleOuvert("untitled1", 4), "Ctrl+Z defait le collage");
                    QKeyEvent toutReprendre(QEvent::KeyPress, Qt::Key_A, Qt::ControlModifier);
                    QCoreApplication::sendEvent(t, &toutReprendre);
                    QKeyEvent couper(QEvent::KeyPress, Qt::Key_X, Qt::ControlModifier);
                    QCoreApplication::sendEvent(t, &couper);
                    verifier(modeleOuvert("untitled1", 0), "Ctrl+X coupe les blocs choisis");
                    QKeyEvent recoller(QEvent::KeyPress, Qt::Key_V, Qt::ControlModifier);
                    QCoreApplication::sendEvent(t, &recoller);
                    verifier(modeleOuvert("untitled1", 4),
                             "et Ctrl+V les rend, sous leurs noms, libres a nouveau");
                    QStringList recolles;
                    for (const BlocSchema& b : simulink->schemaAffiche().blocs) recolles << b.nom;
                    recolles.sort();
                    verifier(recolles == QStringList({QStringLiteral("Gain"),
                                                      QStringLiteral("Gain1"),
                                                      QStringLiteral("Gain2"),
                                                      QStringLiteral("Transfer Fcn")}),
                             "Gain, Gain1, Gain2, Transfer Fcn");

                    // Ctrl+I retourne, Ctrl+R tourne d'un quart, le cadre
                    // pivotant sur son centre : le reglage Orientation de
                    // Simulink.
                    auto orientationDe = [&](const QString& nom) {
                        for (const BlocSchema& b : simulink->schemaAffiche().blocs)
                            if (b.nom == nom) return b.orientation;
                        return -1;
                    };
                    auto cadreDe = [&](const QString& nom) {
                        for (const BlocSchema& b : simulink->schemaAffiche().blocs)
                            if (b.nom == nom)
                                return QRectF(QPointF(b.gauche, b.haut), QPointF(b.droite, b.bas));
                        return QRectF();
                    };
                    const QRectF avantTour = cadreDe(QStringLiteral("Gain"));
                    QKeyEvent tout2(QEvent::KeyPress, Qt::Key_A, Qt::ControlModifier);
                    QCoreApplication::sendEvent(t, &tout2);
                    QKeyEvent retourner(QEvent::KeyPress, Qt::Key_I, Qt::ControlModifier);
                    QCoreApplication::sendEvent(t, &retourner);
                    verifier(attendre([&] {
                                 return !fenetre.occupe() &&
                                        orientationDe(QStringLiteral("Gain")) == 2 &&
                                        orientationDe(QStringLiteral("Transfer Fcn")) == 2;
                             }),
                             "Ctrl+I retourne les blocs choisis : le signal va a gauche");
                    QKeyEvent tourner(QEvent::KeyPress, Qt::Key_R, Qt::ControlModifier);
                    QCoreApplication::sendEvent(t, &tourner);
                    verifier(attendre([&] {
                                 return !fenetre.occupe() &&
                                        orientationDe(QStringLiteral("Gain")) == 3;
                             }),
                             "Ctrl+R tourne d'un quart : le signal monte");
                    const QRectF apresTour = cadreDe(QStringLiteral("Gain"));
                    verifier(std::abs(apresTour.width() - avantTour.height()) < 1e-9 &&
                                 std::abs(apresTour.height() - avantTour.width()) < 1e-9 &&
                                 (apresTour.center() - avantTour.center()).manhattanLength() < 1e-9,
                             "et le cadre pivote sur son centre");
                    QKeyEvent defaireTour(QEvent::KeyPress, Qt::Key_Z, Qt::ControlModifier);
                    QCoreApplication::sendEvent(t, &defaireTour);
                    verifier(attendre([&] {
                                 return !fenetre.occupe() &&
                                        orientationDe(QStringLiteral("Gain")) == 2;
                             }),
                             "Ctrl+Z defait le quart de tour");
                }
                // Le bouton du ruban de l'accueil fait de meme, fenetre
                // Simulink comprise.
                QToolButton* boutonRuban = nullptr;
                for (QToolButton* b : fenetre.findChildren<QToolButton*>())
                    if (b->text() == QString::fromUtf8("Nouveau\nmodèle")) boutonRuban = b;
                verifier(boutonRuban != nullptr, "le ruban a son bouton « Nouveau modele »");
                if (boutonRuban) {
                    boutonRuban->click();
                    verifier(modeleOuvert("untitled2", 0) && simulink->isVisible(),
                             "il ouvre la fenetre Simulink sur un modele vide");
                }
                envoyer(fenetre, QStringLiteral("clear untitled untitled1 untitled2"));
                verifier(attendre([&] {
                             return !fenetre.occupe() &&
                                    simulink->listeModeles()->count() == 0;
                         }),
                         "les modeles d'essai s'effacent");
            }

            // L'espace de travail est partage : un modele cree a la console
            // apparait dans la liste de la fenetre, sans qu'on la rafraichisse.
            envoyer(fenetre, QStringLiteral(
                "modeleDuBureau = add_block(new_system('modeleDuBureau'), "
                "'integrator', 'x');"));
            verifier(attendre([&] { return !fenetre.occupe(); }), "le modele est cree");
            verifier(attendre([&] {
                         QCoreApplication::processEvents();
                         return simulink->listeModeles()->count() > 0;
                     }),
                     "le modele de l'espace de travail apparait dans la fenetre");
            bool nomme = false;
            for (int k = 0; k < simulink->listeModeles()->count(); ++k)
                if (simulink->listeModeles()->item(k)->text() ==
                    QLatin1String("modeleDuBureau"))
                    nomme = true;
            verifier(nomme, "et il y porte son nom");



            // Une variable qui n'est pas un modele n'y entre pas : la liste
            // dit ce qu'elle promet.
            envoyer(fenetre, QStringLiteral("pasUnModele = struct('a', 1);"));
            verifier(attendre([&] { return !fenetre.occupe(); }), "la structure est creee");
            QCoreApplication::processEvents();
            bool intrus = false;
            for (int k = 0; k < simulink->listeModeles()->count(); ++k)
                if (simulink->listeModeles()->item(k)->text() ==
                    QLatin1String("pasUnModele"))
                    intrus = true;
            verifier(!intrus, "une structure quelconque n'est pas prise pour un modele");

            int avant = 0;
            QString sortie;

            // La bibliotheque ne propose que des blocs qui existent : chacun
            // est pose puis simule. Sans ce controle, un bloc offert au
            // clic pourrait ne pas etre reconnu par SIM.
            // V choisit la variante des blocs à variantes de la
            // bibliothèque, garnis de conditions V == 1 et V == 2.
            QString essaiTous = QStringLiteral(
                "signal = [0 0; 1 1]; V = 1; writematrix(signal, 'signal.csv');\n"
                "Scenario = Simulink.SimulationData.Dataset; "
                "Scenario = addElement(Scenario, timeseries([0; 1], [0; 1], 'Name', 's')); "
                "save('scenario.mat', 'Scenario');\n");
            for (const BlocBibliotheque* b = bibliothequeSimulink(); b->famille; ++b) {
                essaiTous += QStringLiteral("m = new_system('t');\n");
                essaiTous += QStringLiteral("m = add_block(m, '%1', '%1'").arg(
                    QLatin1String(b->type));
                if (*b->parametres) essaiTous += QStringLiteral(", ") +
                                                 QString::fromUtf8(b->parametres);
                essaiTous += QStringLiteral(");\n");
                // Deux blocs ne vivent pas seuls, dans Simulink non plus : un
                // From lit un Goto, un Demux sépare un vecteur. On leur donne
                // ce qu'ils attendent.
                if (QLatin1String(b->type) == QLatin1String("from"))
                    essaiTous += QStringLiteral(
                        "m = add_block(m, 'goto', 'envoi', 'GotoTag', 'A');\n");
                // Une mémoire partagée se lit et s'écrit là où elle est
                // définie ; un bloc discret par nature veut une entrée
                // échantillonnée.
                if (QLatin1String(b->type) == QLatin1String("datastoreread") ||
                    QLatin1String(b->type) == QLatin1String("datastorewrite"))
                    essaiTous += QStringLiteral(
                        "m = add_block(m, 'datastorememory', 'memoire', "
                        "'DataStoreName', 'A');\n");
                if (QLatin1String(b->type) == QLatin1String("difference") ||
                    QLatin1String(b->type) == QLatin1String("discretederivative") ||
                    QLatin1String(b->type) == QLatin1String("transferfcndirectformii"))
                    essaiTous += QStringLiteral(
                        "m = add_line(add_block(m, 'zoh', 'echantillon', 'SampleTime', "
                        "0.01), 'echantillon', '%1');\n").arg(QLatin1String(b->type));
                // Un sous-système appelé par fonction veut son générateur.
                if (QLatin1String(b->type) == QLatin1String("Function-Call Subsystem"))
                    essaiTous += QStringLiteral(
                        "m = add_line(add_block(m, 'functioncallgenerator', 'appel', "
                        "'sample_time', 0.01), 'appel', 'Function-Call Subsystem/Trigger');\n");
                if (QLatin1String(b->type) == QLatin1String("busselector"))
                    essaiTous += QStringLiteral(
                        "m = add_line(add_block(m, 'buscreator', 'bus', 'Inputs', 'a,b'), "
                        "'bus', 'busselector');\n");
                // Un Algebraic Constraint ferme une boucle ; un Bus
                // Assignment reçoit un bus.
                if (QLatin1String(b->type) == QLatin1String("algebraicconstraint"))
                    essaiTous += QStringLiteral(
                        "m = add_line(add_block(m, 'gain', 'boucle', 'Gain', 2), "
                        "'algebraicconstraint', 'boucle'); "
                        "m = add_line(m, 'boucle', 'algebraicconstraint');\n");
                if (QLatin1String(b->type) == QLatin1String("busassignment"))
                    essaiTous += QStringLiteral(
                        "m = add_line(add_block(m, 'buscreator', 'bus', 'Inputs', "
                        "'signal1,signal2'), 'bus', 'busassignment');\n");
                if (QLatin1String(b->type) == QLatin1String("demux"))
                    essaiTous += QStringLiteral(
                        "m = add_line(add_block(m, 'constant', 'v', 'Value', [1 2]), "
                        "'v', 'demux');\n");
                // Un Function Caller appelle un Simulink Function, f.
                if (QLatin1String(b->type) == QLatin1String("functioncaller"))
                    essaiTous += QStringLiteral(
                        "m = add_block(m, 'Simulink Function', 'fonction');\n");
                // Un produit vectoriel veut deux vecteurs à trois éléments.
                if (QLatin1String(b->type) == QLatin1String("crossproduct"))
                    essaiTous += QStringLiteral(
                        "m = add_line(add_block(m, 'constant', 'a', 'Value', [1 2 3]), "
                        "'a', 'crossproduct/1'); "
                        "m = add_line(add_block(m, 'constant', 'b', 'Value', [4 5 6]), "
                        "'b', 'crossproduct/2');\n");
                // Un bloc de Simscape vit dans un réseau : essaiReseauPhysique
                // donne à chacun de ses ports une charge de son domaine,
                // reliée à la référence de ce domaine, un Solver
                // Configuration, et une commande à chacune de ses entrées.
                if (QString::fromUtf8(b->famille) == QLatin1String("Simscape") &&
                    QLatin1String(b->type) != QLatin1String("simulinkpsconverter") &&
                    QLatin1String(b->type) != QLatin1String("pssimulinkconverter"))
                    essaiTous += QStringLiteral("m = essaiReseauPhysique(m, '%1');\n")
                                     .arg(QLatin1String(b->type));
                // Un contrôle dynamique aux entrées nulles est hors de ses
                // bornes, comme dans Simulink : il avertit sans s'arrêter.
                if (QLatin1String(b->type).startsWith(QLatin1String("checkdynamic")))
                    essaiTous += QStringLiteral(
                        "m = set_param(m, '%1', 'stopWhenAssertionFail', 'off');\n")
                                     .arg(QLatin1String(b->type));
                essaiTous += QStringLiteral("sim(m, 0.02, 0.01);\n");
            }
            essaiTous += QStringLiteral("disp('TOUS LES BLOCS OK')\n");
            QString fichierTous =
                QDir::current().absoluteFilePath(QStringLiteral("essaiBlocs.m"));
            {
                QFile f(fichierTous);
                if (f.open(QIODevice::WriteOnly | QIODevice::Text))
                    f.write(essaiTous.toUtf8());
            }
            // Le plus petit réseau qui simule un bloc physique, quel qu'il
            // soit : ses ports et leurs domaines le décrivent.
            const QString fichierReseau =
                QDir::current().absoluteFilePath(QStringLiteral("essaiReseauPhysique.m"));
            {
                QFile f(fichierReseau);
                if (f.open(QIODevice::WriteOnly | QIODevice::Text))
                    f.write(R"(function m = essaiReseauPhysique(m, type)
if ~matlibre_sl_physique('est', type)
    return   % un bloc de signaux physiques n'est qu'un bloc de calcul
end
charges = struct('electrique', 'resistor', 'translation', 'translationaldamper', ...
                 'rotation', 'rotationaldamper', 'thermique', 'conductiveheattransfer');
references = struct('electrique', 'electricalreference', ...
                    'translation', 'mechanicaltranslationalreference', ...
                    'rotation', 'mechanicalrotationalreference', ...
                    'thermique', 'thermalreference');
[g, d, e] = matlibre_sl_physique('ports', type);
if strcmp(type, 'solverconfiguration')
    m = add_block(add_block(m, 'electricalreference', 'masse'), 'resistor', 'charge');
    m = add_line(add_line(m, 'charge/LConn1', 'masse/LConn1'), 'charge/RConn1', 'masse/LConn1');
    m = add_line(m, 'solverconfiguration/RConn1', 'masse/LConn1');
    return
end
m = add_block(m, 'solverconfiguration', 'cfg');
codes = [1:g, -(1:d)];
relie = false;
for k = 1:numel(codes)
    domaine = matlibre_sl_physique('domaine', type, codes(k));
    masse = ['masse_' domaine];
    if ~any(cellfun(@(b) strcmp(b.nom, masse), m.blocs))
        m = add_block(m, references.(domaine), masse);
        if ~relie
            m = add_line(m, 'cfg/RConn1', [masse '/LConn1']);
            relie = true;
        end
    end
    charge = sprintf('charge%d', k);
    m = add_block(m, charges.(domaine), charge);
    m = add_line(m, [charge '/RConn1'], [masse '/LConn1']);
    m = add_line(m, [type '/' matlibre_sl_physique('nomPort', codes(k))], [charge '/LConn1']);
end
if strcmp(type, 'opamp')
    % sans contre-réaction, la sortie d'un amplificateur idéal n'est pas déterminée
    m = add_block(m, 'resistor', 'retour');
    m = add_line(add_line(m, 'retour/LConn1', 'opamp/RConn1'), 'retour/RConn1', 'opamp/LConn2');
end
for k = 1:e
    % une commande de Simulink devient physique par un Simulink-PS Converter
    nom = sprintf('commande%d', k);
    convertisseur = sprintf('versPhysique%d', k);
    m = add_block(add_block(m, 'constant', nom), 'simulinkpsconverter', convertisseur);
    m = add_line(add_line(m, nom, convertisseur), convertisseur, type, k);
end
end
)");
            }
            avant = console->toPlainText().size();
            QElapsedTimer dureeTous;
            dureeTous.start();
            envoyer(fenetre, QStringLiteral("run('%1')").arg(fichierTous));
            // Neuf secondes sous Linux. Sur le runner Windows de
            // l'integration continue, plus d'une minute tant que chaque
            // appel d'une native interrogeait le dossier courant, et encore
            // 58 s tant que l'attente du test tournait a vide sur un coeur
            // (elle ralentissait le calcul de moitie, ici aussi). Le delai
            // borne une attente qui ne finirait pas ; la duree s'ecrit,
            // pour qu'on la lise dans le journal de chaque systeme.
            verifier(attendre([&] { return !fenetre.occupe(); }, 300000),
                     "les blocs de la bibliotheque se posent tous");
            std::printf("  duree du script de tous les blocs : %.1f s\n",
                        dureeTous.elapsed() / 1000.0);
            sortie = console->toPlainText().mid(avant);
            verifier(sortie.contains(QLatin1String("TOUS LES BLOCS OK")),
                     "et se simulent tous : la bibliotheque ne propose rien qui n'existe");
            // En cas d'echec, ce que la console a dit : sans cela, le journal
            // d'une integration continue ne montre pas quel bloc a echoue.
            if (!sortie.contains(QLatin1String("TOUS LES BLOCS OK")))
                std::printf("--- console ---\n%s\n", sortie.right(3000).toUtf8().constData());
            // MATLIBRE_ESSAI_BLOCS=dossier y garde les deux fichiers, pour
            // rejouer le meme script a la console, sous un profileur (la nuit
            // le fait sous Windows).
            if (const char* garder = std::getenv("MATLIBRE_ESSAI_BLOCS")) {
                const QDir dossier(QString::fromLocal8Bit(garder));
                for (const QString& f : {fichierTous, fichierReseau}) {
                    const QString cible = dossier.filePath(QFileInfo(f).fileName());
                    QFile::remove(cible);
                    QFile::copy(f, cible);
                }
            }
            QFile::remove(fichierTous);
            QFile::remove(fichierReseau);

            // La toile porte le schema du modele choisi : c'est le fil de
            // calcul qui le trace, et l'editeur qui le peint. C'est la
            // difference avec la fenetre utilitaire d'avant — ici le
            // schema est au centre, et MATLAB reste derriere.
            for (int k = 0; k < simulink->listeModeles()->count(); ++k)
                if (simulink->listeModeles()->item(k)->text() ==
                    QLatin1String("modeleDuBureau"))
                    simulink->listeModeles()->setCurrentRow(k);
            verifier(attendre([&] {
                         return simulink->modeleChoisi() ==
                                QLatin1String("modeleDuBureau");
                     }),
                     "le modele choisi est celui qu'on a designe");
            verifier(attendre([&] {
                         return simulink->modeleAffiche() ==
                                QLatin1String("modeleDuBureau");
                     }, 20000),
                     "et la toile porte son schema");
            verifier(simulink->toile()->modele() == QLatin1String("modeleDuBureau"),
                     "la toile porte bien ce modele");

            // L'explorateur nomme les blocs et les liens du modele.
            auto compter = [&](const QString& rubrique) {
                for (int k = 0; k < simulink->explorateur()->topLevelItemCount(); ++k) {
                    QTreeWidgetItem* item = simulink->explorateur()->topLevelItem(k);
                    if (item->text(0).startsWith(rubrique)) return item->childCount();
                }
                return -1;
            };
            verifier(compter(QStringLiteral("Blocs")) == 1,
                     "l'explorateur compte le bloc du modele");
            verifier(compter(QStringLiteral("Liens")) == 0,
                     "et ses liens, qu'il n'y en ait pas");

            // L'espace de travail est partage jusqu'au bout : un bloc
            // ajoute a la console apparait sur la toile sans qu'on
            // touche a la fenetre.
            envoyer(fenetre, QStringLiteral(
                "modeleDuBureau = add_block(modeleDuBureau, 'gain', 'k', 'Gain', 2); "
                "modeleDuBureau = add_line(modeleDuBureau, 'x', 'k');"));
            verifier(attendre([&] { return !fenetre.occupe(); }), "le modele grandit");
            verifier(attendre([&] {
                         QCoreApplication::processEvents();
                         return compter(QStringLiteral("Blocs")) == 2 &&
                                compter(QStringLiteral("Liens")) == 1;
                     }, 20000),
                     "et le schema le montre : deux blocs, un lien, sans un clic");

            // Un vrai asservissement, avec sa contre-reaction : c'est ce
            // que l'editeur doit savoir montrer, et c'est ce qu'on garde
            // en image.
            envoyer(fenetre, QStringLiteral(
                "K = 4; modeleDuBureau = new_system('modeleDuBureau'); "
                "modeleDuBureau = add_block(modeleDuBureau, 'step', 'consigne', "
                "'Time', 0, 'After', 1); "
                "modeleDuBureau = add_block(modeleDuBureau, 'sum', 'ecart', "
                "'Signs', '+-'); "
                "modeleDuBureau = add_block(modeleDuBureau, 'gain', 'correcteur', "
                "'Gain', 'K'); "
                "modeleDuBureau = add_block(modeleDuBureau, 'integrator', 'sortie'); "
                "modeleDuBureau = add_block(modeleDuBureau, 'scope', 'oscillo'); "
                "modeleDuBureau = add_line(modeleDuBureau, 'consigne', 'ecart', 1); "
                "modeleDuBureau = add_line(modeleDuBureau, 'sortie', 'ecart', 2); "
                "modeleDuBureau = add_line(modeleDuBureau, 'ecart', 'correcteur'); "
                "modeleDuBureau = add_line(modeleDuBureau, 'correcteur', 'sortie'); "
                "modeleDuBureau = add_line(modeleDuBureau, 'sortie', 'oscillo');"));
            verifier(attendre([&] { return !fenetre.occupe(); }), "l'asservissement est bati");
            verifier(attendre([&] {
                         QCoreApplication::processEvents();
                         return compter(QStringLiteral("Blocs")) == 5 &&
                                compter(QStringLiteral("Liens")) == 5;
                     }, 20000),
                     "l'editeur suit : cinq blocs, cinq liens, dont la contre-reaction");

            // --- les gestes sur la toile ---------------------------
            //
            // C'est ce qui separe un editeur d'une image : on prend un
            // bloc, on le deplace, on tire un fil, on efface. Chaque
            // geste devient une commande sur le modele, si bien qu'une
            // modification a la souris se relit au clavier.
            // Ce que la fenetre demande a la console : chaque geste doit
            // s'y retrouver, sans quoi la souris et le clavier ne
            // travailleraient pas sur le meme modele.
            QString commandeVue;
            QObject ecoute;   // debranche a la fin du bloc, avant COMMANDEVUE
            QObject::connect(simulink, &FenetreSimulink::commandeDemandee, &ecoute,
                             [&commandeVue](const QString& c) { commandeVue = c; });
            ToileSimulink* toile = simulink->toile();
            simulink->resize(1180, 780);
            QCoreApplication::processEvents();
            toile->ajusterVue();
            QCoreApplication::processEvents();

            verifier(ToileSimulink::nombreEntrees(QStringLiteral("sum"),
                                                  QStringLiteral("+-+")) == 3,
                     "une sommation a autant d'entrees que de signes");
            verifier(ToileSimulink::nombreEntrees(QStringLiteral("gain"),
                                                  QString()) == 1,
                     "un gain n'en a qu'une");
            verifier(ToileSimulink::nombreEntrees(QStringLiteral("step"),
                                                  QString()) == 0,
                     "et une source aucune : un fil ne s'y raccroche pas");

            auto viser = [&](const QString& nom) {
                return toile->cadreEcranDe(nom).center();
            };
            auto glisser = [&](QPointF depuis, QPointF vers) {
                QMouseEvent presse(QEvent::MouseButtonPress, depuis,
                                   toile->mapToGlobal(depuis), Qt::LeftButton,
                                   Qt::LeftButton, Qt::NoModifier);
                QCoreApplication::sendEvent(toile, &presse);
                QMouseEvent bouge(QEvent::MouseMove, vers, toile->mapToGlobal(vers),
                                  Qt::NoButton, Qt::LeftButton, Qt::NoModifier);
                QCoreApplication::sendEvent(toile, &bouge);
                QMouseEvent lache(QEvent::MouseButtonRelease, vers,
                                  toile->mapToGlobal(vers), Qt::LeftButton,
                                  Qt::NoButton, Qt::NoModifier);
                QCoreApplication::sendEvent(toile, &lache);
                QCoreApplication::processEvents();
            };

            // Deplacer un bloc : sa place part dans le modele, et le
            // schema revient avec elle.
            const QPointF avantDeplacement = viser(QStringLiteral("correcteur"));
            verifier(!avantDeplacement.isNull(),
                     "la toile sait ou se trouve chaque bloc");
            commandeVue.clear();
            glisser(avantDeplacement, avantDeplacement + QPointF(0, 90));
            verifier(commandeVue.contains(QLatin1String("set_param")) &&
                         commandeVue.contains(QLatin1String("'Position'")),
                     "deplacer un bloc pose sa POSITION dans le modele");
            verifier(commandeVue.startsWith(QLatin1String("matlibre_sl_pile('poser'")),
                     "et l'etat d'avant est mis en reserve, pour Ctrl+Z");
            verifier(attendre([&] { return !fenetre.occupe(); }, 20000),
                     "la commande de deplacement passe");
            verifier(attendre([&] {
                         QCoreApplication::processEvents();
                         const QPointF apres = viser(QStringLiteral("correcteur"));
                         return !apres.isNull() && apres.y() > avantDeplacement.y() + 20;
                     }, 20000),
                     "et le bloc reste ou on l'a laisse");

            // Tirer un fil : depuis le bord droit d'un bloc jusqu'a un
            // autre. Le port vise depend de l'endroit ou l'on lache.
            envoyer(fenetre, QStringLiteral(
                "modeleDuBureau = add_block(modeleDuBureau, 'gain', 'ajout', "
                "'Gain', 1, 'Position', [2 4 3.7 5]);"));
            verifier(attendre([&] { return !fenetre.occupe(); }), "un bloc de plus");
            verifier(attendre([&] {
                         QCoreApplication::processEvents();
                         return !toile->cadreEcranDe(QStringLiteral("ajout")).isNull();
                     }, 20000),
                     "il parait sur la toile");
            const QRectF cadreSortie = toile->cadreEcranDe(QStringLiteral("sortie"));
            commandeVue.clear();
            glisser(QPointF(cadreSortie.right() - 2, cadreSortie.center().y()),
                    viser(QStringLiteral("ajout")));
            verifier(commandeVue.contains(QLatin1String("add_line")) &&
                         commandeVue.contains(QLatin1String("'ajout'")),
                     "tirer depuis le bord droit cable les deux blocs");
            verifier(attendre([&] { return !fenetre.occupe(); }, 20000),
                     "le cablage passe");
            verifier(attendre([&] {
                         QCoreApplication::processEvents();
                         return compter(QStringLiteral("Liens")) == 6;
                     }, 20000),
                     "et le lien de plus est dans le modele");

            // Un fil ne se raccroche pas a une source : elle n'a pas
            // d'entree, et le dire vaut mieux que poser un lien mort.
            const QRectF cadreAjout = toile->cadreEcranDe(QStringLiteral("ajout"));
            commandeVue.clear();
            glisser(QPointF(cadreAjout.right() - 2, cadreAjout.center().y()),
                    viser(QStringLiteral("consigne")));
            verifier(commandeVue.isEmpty(),
                     "un fil vers une source est refuse, non pose");

            // « Suppr » sur le bloc choisi l'enleve, avec ses liens.
            QMouseEvent choix(QEvent::MouseButtonPress, viser(QStringLiteral("ajout")),
                              toile->mapToGlobal(viser(QStringLiteral("ajout"))),
                              Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
            QCoreApplication::sendEvent(toile, &choix);
            QMouseEvent relache(QEvent::MouseButtonRelease,
                                viser(QStringLiteral("ajout")),
                                toile->mapToGlobal(viser(QStringLiteral("ajout"))),
                                Qt::LeftButton, Qt::NoButton, Qt::NoModifier);
            QCoreApplication::sendEvent(toile, &relache);
            QCoreApplication::processEvents();
            verifier(toile->blocChoisi() == QLatin1String("ajout"),
                     "un clic choisit le bloc");
            commandeVue.clear();
            QKeyEvent suppr(QEvent::KeyPress, Qt::Key_Delete, Qt::NoModifier);
            QCoreApplication::sendEvent(toile, &suppr);
            QCoreApplication::processEvents();
            verifier(commandeVue.contains(QLatin1String("delete_block")),
                     "« Suppr » retire le bloc choisi");
            verifier(attendre([&] { return !fenetre.occupe(); }, 20000),
                     "la suppression passe");
            verifier(attendre([&] {
                         QCoreApplication::processEvents();
                         return compter(QStringLiteral("Blocs")) == 5 &&
                                compter(QStringLiteral("Liens")) == 5;
                     }, 20000),
                     "et le modele revient a cinq blocs et cinq liens");

            // --- brancher un fil, relier par Ctrl+clic ------------------
            //
            // Simulink (« Connect Blocks », « Keyboard Shortcuts and Mouse
            // Actions ») : Ctrl+glisser un fil, ou le glisser du bouton
            // droit, en tire une branche ; choisir un bloc puis Ctrl+clic
            // sur un autre les relie.
            {
                envoyer(fenetre, QStringLiteral(
                    "modeleDuBureau = add_block(modeleDuBureau, 'gain', 'b1', "
                    "'Position', [2 5 3.5 6]); "
                    "modeleDuBureau = add_block(modeleDuBureau, 'gain', 'b2', "
                    "'Position', [5 5 6.5 6]); "
                    "modeleDuBureau = add_block(modeleDuBureau, 'gain', 'b3', "
                    "'Position', [8 5 9.5 6]);"));
                verifier(attendre([&] {
                             QCoreApplication::processEvents();
                             return !fenetre.occupe() && compter(QStringLiteral("Blocs")) == 8;
                         }, 20000),
                         "trois gains de plus pour les branches");
                auto glisserAvec = [&](QPointF depuis, QPointF vers, Qt::MouseButton bouton,
                                       Qt::KeyboardModifiers touches) {
                    QMouseEvent presse(QEvent::MouseButtonPress, depuis,
                                       toile->mapToGlobal(depuis), bouton, bouton, touches);
                    QCoreApplication::sendEvent(toile, &presse);
                    // Qt annonce le menu des la pression sous X11 : il doit
                    // attendre de savoir si l'on glisse.
                    if (bouton == Qt::RightButton) {
                        QContextMenuEvent menu(QContextMenuEvent::Mouse, depuis.toPoint(),
                                               toile->mapToGlobal(depuis.toPoint()));
                        QCoreApplication::sendEvent(toile, &menu);
                    }
                    const QPointF moitie = (depuis + vers) / 2;
                    QMouseEvent bouge1(QEvent::MouseMove, moitie, toile->mapToGlobal(moitie),
                                       Qt::NoButton, bouton, touches);
                    QCoreApplication::sendEvent(toile, &bouge1);
                    QMouseEvent bouge2(QEvent::MouseMove, vers, toile->mapToGlobal(vers),
                                       Qt::NoButton, bouton, touches);
                    QCoreApplication::sendEvent(toile, &bouge2);
                    QMouseEvent lache(QEvent::MouseButtonRelease, vers, toile->mapToGlobal(vers),
                                      bouton, Qt::NoButton, touches);
                    QCoreApplication::sendEvent(toile, &lache);
                    QCoreApplication::processEvents();
                };
                // La sortie de l'integrateur part deja vers l'ecart et le
                // Scope : un point de ramification avant les branches.
                const int jonctionsAvant = toile->jonctions().size();
                verifier(jonctionsAvant == 1, "le signal de sortie se ramifie deja, une fois");
                const int fil = toile->lienEntre(QStringLiteral("correcteur"),
                                                 QStringLiteral("sortie"));
                verifier(fil >= 0 && !toile->pointSurLien(fil).isNull(),
                         "la toile sait ou passe le fil correcteur -> sortie");
                commandeVue.clear();
                glisserAvec(toile->pointSurLien(fil), viser(QStringLiteral("b1")),
                            Qt::LeftButton, Qt::ControlModifier);
                verifier(commandeVue.contains(QLatin1String(
                             "add_line(modeleDuBureau, 'correcteur', 'b1', 1)")),
                         "Ctrl+glisser le fil en tire une branche : le signal du correcteur");
                verifier(attendre([&] {
                             QCoreApplication::processEvents();
                             return !fenetre.occupe() && compter(QStringLiteral("Liens")) == 6;
                         }, 20000),
                         "la branche est un lien de plus");
                verifier(attendre([&] {
                             QCoreApplication::processEvents();
                             return toile->jonctions().size() == jonctionsAvant + 1;
                         }, 20000),
                         "et la toile marque le point ou le signal se ramifie");
                commandeVue.clear();
                const int fil2 = toile->lienEntre(QStringLiteral("correcteur"),
                                                  QStringLiteral("sortie"));
                glisserAvec(toile->pointSurLien(fil2), viser(QStringLiteral("b2")),
                            Qt::RightButton, Qt::NoModifier);
                verifier(commandeVue.contains(QLatin1String(
                             "add_line(modeleDuBureau, 'correcteur', 'b2', 1)")),
                         "glisser le fil du bouton droit en tire une branche aussi");
                bool menuOuvert = false;
                for (QMenu* m : toile->findChildren<QMenu*>())
                    menuOuvert = menuOuvert || m->isVisible();
                verifier(!menuOuvert, "sans ouvrir le menu du fil");
                verifier(attendre([&] {
                             QCoreApplication::processEvents();
                             return !fenetre.occupe() && compter(QStringLiteral("Liens")) == 7;
                         }, 20000),
                         "un lien de plus encore");
                // Choisir b1, puis Ctrl+clic sur b3 : b1 alimente b3.
                QMouseEvent prendre(QEvent::MouseButtonPress, viser(QStringLiteral("b1")),
                                    toile->mapToGlobal(viser(QStringLiteral("b1"))),
                                    Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
                QCoreApplication::sendEvent(toile, &prendre);
                QMouseEvent lacher(QEvent::MouseButtonRelease, viser(QStringLiteral("b1")),
                                   toile->mapToGlobal(viser(QStringLiteral("b1"))),
                                   Qt::LeftButton, Qt::NoButton, Qt::NoModifier);
                QCoreApplication::sendEvent(toile, &lacher);
                commandeVue.clear();
                QMouseEvent ctrlClic(QEvent::MouseButtonPress, viser(QStringLiteral("b3")),
                                     toile->mapToGlobal(viser(QStringLiteral("b3"))),
                                     Qt::LeftButton, Qt::LeftButton, Qt::ControlModifier);
                QCoreApplication::sendEvent(toile, &ctrlClic);
                QMouseEvent ctrlLache(QEvent::MouseButtonRelease, viser(QStringLiteral("b3")),
                                      toile->mapToGlobal(viser(QStringLiteral("b3"))),
                                      Qt::LeftButton, Qt::NoButton, Qt::ControlModifier);
                QCoreApplication::sendEvent(toile, &ctrlLache);
                QCoreApplication::processEvents();
                verifier(commandeVue.contains(QLatin1String(
                             "add_line(modeleDuBureau, 'b1', 'b3', 1)")),
                         "un bloc choisi puis Ctrl+clic sur un autre les relie");
                verifier(toile->blocChoisi() == QLatin1String("b3"),
                         "et le bloc vise devient le choix, pour prolonger la chaine");
                verifier(attendre([&] {
                             QCoreApplication::processEvents();
                             return !fenetre.occupe() && compter(QStringLiteral("Liens")) == 8;
                         }, 20000),
                         "le lien est dans le modele");
                if (const char* capture = std::getenv("MATLIBRE_CAPTURE_BRANCHES"))
                    toile->grab().save(QString::fromLocal8Bit(capture));
                envoyer(fenetre, QStringLiteral(
                    "modeleDuBureau = delete_block(modeleDuBureau, 'b1'); "
                    "modeleDuBureau = delete_block(modeleDuBureau, 'b2'); "
                    "modeleDuBureau = delete_block(modeleDuBureau, 'b3');"));
                verifier(attendre([&] {
                             QCoreApplication::processEvents();
                             return !fenetre.occupe() && compter(QStringLiteral("Blocs")) == 5 &&
                                    compter(QStringLiteral("Liens")) == 5 &&
                                    toile->jonctions().size() == jonctionsAvant;
                         }, 20000),
                         "les trois gains retires, le modele revient a cinq blocs");
            }

            // --- renommer un bloc, Ctrl+G --------------------------------
            //
            // Simulink (« Keyboard Shortcuts and Mouse Actions ») : « Rename
            // selected model element: Click or double-click the label. Select
            // the element and press F2 » ; « Create subsystem from selection:
            // Ctrl+G ».
            {
                auto cliquer = [&](QPointF p, Qt::KeyboardModifiers touches) {
                    QMouseEvent presse(QEvent::MouseButtonPress, p, toile->mapToGlobal(p),
                                       Qt::LeftButton, Qt::LeftButton, touches);
                    QCoreApplication::sendEvent(toile, &presse);
                    QMouseEvent lache(QEvent::MouseButtonRelease, p, toile->mapToGlobal(p),
                                      Qt::LeftButton, Qt::NoButton, touches);
                    QCoreApplication::sendEvent(toile, &lache);
                    QCoreApplication::processEvents();
                };
                auto aLeBloc = [&](const char* nom) {
                    for (const BlocSchema& b : simulink->schemaAffiche().blocs)
                        if (b.nom == QLatin1String(nom)) return true;
                    return false;
                };
                const QRectF nomOscillo = toile->cadreDuNomEcran(QStringLiteral("oscillo"));
                verifier(!nomOscillo.isNull(), "la toile sait ou est ecrit le nom d'un bloc");
                cliquer(nomOscillo.center(), Qt::NoModifier);
                QLineEdit* champ = toile->champDeNom();
                verifier(champ && champ->isVisible() && champ->text() == QLatin1String("oscillo"),
                         "un clic sur le nom ouvre le champ qui le renomme");
                commandeVue.clear();
                if (champ) {
                    champ->setText(QStringLiteral("vue"));
                    emit champ->returnPressed();
                    emit champ->editingFinished();
                }
                verifier(commandeVue.contains(QLatin1String(
                             "set_param(modeleDuBureau, 'oscillo', 'Name', 'vue')")),
                         "Entree renomme le bloc dans le modele, une seule fois");
                verifier(attendre([&] {
                             QCoreApplication::processEvents();
                             return !fenetre.occupe() && aLeBloc("vue");
                         }, 20000),
                         "le schema montre le nouveau nom");
                // F2 sur le bloc choisi, puis Echap : rien ne change.
                cliquer(viser(QStringLiteral("vue")), Qt::NoModifier);
                QKeyEvent f2(QEvent::KeyPress, Qt::Key_F2, Qt::NoModifier);
                QCoreApplication::sendEvent(toile, &f2);
                verifier(champ && champ->isVisible() && champ->text() == QLatin1String("vue"),
                         "F2 renomme le bloc choisi");
                commandeVue.clear();
                QKeyEvent echap(QEvent::KeyPress, Qt::Key_Escape, Qt::NoModifier);
                if (champ) QCoreApplication::sendEvent(champ, &echap);
                verifier(champ && !champ->isVisible() && commandeVue.isEmpty(),
                         "Echap renonce, sans commande");
                QCoreApplication::sendEvent(toile, &f2);
                if (champ) {
                    champ->setText(QStringLiteral("oscillo"));
                    emit champ->returnPressed();
                }
                verifier(attendre([&] {
                             QCoreApplication::processEvents();
                             return !fenetre.occupe() && aLeBloc("oscillo");
                         }, 20000),
                         "et le Scope reprend son nom");

                // Ctrl+G sur correcteur et sortie : un sous-systeme, dont
                // les fils coupes sont les ports ; Ctrl+Z le defait.
                cliquer(viser(QStringLiteral("correcteur")), Qt::NoModifier);
                cliquer(viser(QStringLiteral("sortie")), Qt::ShiftModifier);
                verifier(toile->blocsChoisis().size() == 2, "Maj+clic ajoute au choix");
                commandeVue.clear();
                QKeyEvent grouper(QEvent::KeyPress, Qt::Key_G, Qt::ControlModifier);
                QCoreApplication::sendEvent(toile, &grouper);
                verifier(commandeVue.contains(QLatin1String(
                             "matlibre_sl_restructurer('regrouper', modeleDuBureau, "
                             "{'correcteur', 'sortie'}")),
                         "Ctrl+G range la selection dans un sous-systeme");
                verifier(attendre([&] {
                             QCoreApplication::processEvents();
                             return !fenetre.occupe() && compter(QStringLiteral("Blocs")) == 4 &&
                                    compter(QStringLiteral("Liens")) == 4 &&
                                    aLeBloc("Subsystem");
                         }, 20000),
                         "consigne, ecart, oscillo et Subsystem, quatre liens");
                if (const char* capture = std::getenv("MATLIBRE_CAPTURE_SOUSSYSTEME"))
                    toile->grab().save(QString::fromLocal8Bit(capture));
                const QRectF cadreSous = toile->cadreEcranDe(QStringLiteral("Subsystem"));
                verifier(cadreSous.width() > 10 && toile->rect().contains(cadreSous.center().toPoint()),
                         "le sous-systeme est pose ou etait le groupe");
                envoyer(fenetre, QStringLiteral(
                    "interieurG = get_param(modeleDuBureau, 'Subsystem', 'Model'); "
                    "disp(['DEDANS ' strjoin(sort(cellfun(@(b) b.nom, interieurG.blocs, "
                    "'UniformOutput', false)), ',')])"));
                verifier(attendre([&] { return !fenetre.occupe(); }, 20000), "le dedans se lit");
                verifier(console->toPlainText().contains(
                             QLatin1String("DEDANS In1,Out1,correcteur,sortie")),
                         "dedans : les deux blocs, un Inport et un Outport");
                QKeyEvent defaireG(QEvent::KeyPress, Qt::Key_Z, Qt::ControlModifier);
                QCoreApplication::sendEvent(toile, &defaireG);
                verifier(attendre([&] {
                             QCoreApplication::processEvents();
                             return !fenetre.occupe() && compter(QStringLiteral("Blocs")) == 5 &&
                                    compter(QStringLiteral("Liens")) == 5;
                         }, 20000),
                         "Ctrl+Z defait le sous-systeme");
            }

            // --- annotations et zones ------------------------------------
            //
            // Simulink (« Annotate Models ») : « Double-click the canvas where
            // you want the annotation. The quick insert menu opens. The
            // default option in the quick insert menu is Create Annotation » ;
            // (« Visually Organize Models Using Area Annotations ») : une zone
            // se crée d'une sélection tracée sur le vide, se déplace avec son
            // contenu, et « Suppr » sur la zone seule la retire sans lui.
            {
                auto annotations = [&] { return simulink->schemaAffiche().annotations; };
                auto presser = [&](QPointF p, QEvent::Type type, Qt::MouseButtons boutons) {
                    QMouseEvent e(type, p, toile->mapToGlobal(p), Qt::LeftButton, boutons,
                                  Qt::NoModifier);
                    QCoreApplication::sendEvent(toile, &e);
                };
                const int avant = annotations().size();
                emit toile->insertionRapideDemandee(QPointF(1, -8), QPoint(200, 200));
                QCoreApplication::processEvents();
                QFrame* liste = nullptr;
                for (QFrame* f : simulink->findChildren<QFrame*>(QStringLiteral("insertionRapide")))
                    if (f->isVisible()) liste = f;
                QLineEdit* champ = liste ? liste->findChild<QLineEdit*>() : nullptr;
                QListWidget* proposes = liste ? liste->findChild<QListWidget*>() : nullptr;
                verifier(proposes && proposes->count() > 1 &&
                             proposes->item(0)->text() == QStringLiteral("Créer une annotation"),
                         "champ vide : « Créer une annotation » en tete de l'insertion rapide");
                if (champ && proposes) {
                    champ->setText(QStringLiteral("Boucle de régulation"));
                    QCoreApplication::processEvents();
                    proposes->setCurrentRow(proposes->count() - 1);
                    verifier(proposes->currentItem()->text().startsWith(
                                 QStringLiteral("Créer une annotation « Boucle")),
                             "un texte tape : l'annotation qui le porte, en fin de liste");
                    emit champ->returnPressed();
                }
                verifier(attendre([&] {
                             QCoreApplication::processEvents();
                             return !fenetre.occupe() && annotations().size() == avant + 1;
                         }, 20000),
                         "Entree pose l'annotation dans le modele");
                const AnnotationSchema note = annotations().isEmpty() ? AnnotationSchema()
                                                                     : annotations().last();
                verifier(!note.zone && note.texte == QStringLiteral("Boucle de régulation") &&
                             qAbs(note.gauche - 1) < 1e-9 && qAbs(note.haut + 8) < 1e-9,
                         "un texte, la ou l'on a double-clique");
                toile->ajusterVue();
                // La glisser la deplace.
                const QRectF cadreNote = toile->cadreAnnotationEcran(note.id);
                presser(cadreNote.center(), QEvent::MouseButtonPress, Qt::LeftButton);
                verifier(toile->annotationChoisie() == note.id, "un clic choisit l'annotation");
                presser(cadreNote.center() + QPointF(0, 2 * toile->echelle()), QEvent::MouseMove,
                        Qt::LeftButton);
                presser(cadreNote.center() + QPointF(0, 2 * toile->echelle()),
                        QEvent::MouseButtonRelease, Qt::NoButton);
                verifier(attendre([&] {
                             QCoreApplication::processEvents();
                             return !fenetre.occupe() && !annotations().isEmpty() &&
                                    qAbs(annotations().last().haut + 6) < 0.05;
                         }, 20000),
                         "la glisser la deplace dans le modele");
                // Un double-clic en retape le texte.
                const QRectF cadreNote2 = toile->cadreAnnotationEcran(note.id);
                QMouseEvent double_(QEvent::MouseButtonDblClick, cadreNote2.center(),
                                    toile->mapToGlobal(cadreNote2.center()), Qt::LeftButton,
                                    Qt::LeftButton, Qt::NoModifier);
                QCoreApplication::sendEvent(toile, &double_);
                QLineEdit* texte = toile->champDeNom();
                verifier(texte && texte->isVisible() &&
                             texte->text() == QStringLiteral("Boucle de régulation"),
                         "un double-clic ouvre le texte de l'annotation");
                if (texte) {
                    texte->setText(QStringLiteral("Boucle PI"));
                    emit texte->returnPressed();
                }
                verifier(attendre([&] {
                             QCoreApplication::processEvents();
                             return !fenetre.occupe() && !annotations().isEmpty() &&
                                    annotations().last().texte == QLatin1String("Boucle PI");
                         }, 20000),
                         "Entree change le texte dans le modele");

                // Une zone tracee sur le vide, autour de l'annotation : Entree
                // la cree, et l'on tape aussitot son titre.
                toile->zoomer(0.5);
                const QRectF ici = toile->cadreAnnotationEcran(note.id);
                const QPointF coin1 = ici.topLeft() - QPointF(25, 25);
                const QPointF coin2 = ici.bottomRight() + QPointF(25, 25);
                presser(coin1, QEvent::MouseButtonPress, Qt::LeftButton);
                presser(coin2, QEvent::MouseMove, Qt::LeftButton);
                presser(coin2, QEvent::MouseButtonRelease, Qt::NoButton);
                if (toile->cadreDeSelection().isNull() || !toile->blocsChoisis().isEmpty())
                    std::fprintf(stderr, "  [selection] coin1 %g,%g coin2 %g,%g choisis %s lien %d "
                                 "annotation %d champ %d\n", coin1.x(), coin1.y(), coin2.x(),
                                 coin2.y(), qPrintable(toile->blocsChoisis().join(',')),
                                 toile->lienChoisi(), toile->annotationChoisie(),
                                 toile->champDeNom() && toile->champDeNom()->isVisible());
                verifier(!toile->cadreDeSelection().isNull() && toile->blocsChoisis().isEmpty(),
                         "une selection tracee sur le vide reste, prete a devenir une zone");
                QKeyEvent entree(QEvent::KeyPress, Qt::Key_Return, Qt::NoModifier);
                QCoreApplication::sendEvent(toile, &entree);
                verifier(attendre([&] {
                             QCoreApplication::processEvents();
                             return !fenetre.occupe() && annotations().size() == avant + 2;
                         }, 20000),
                         "Entree cree la zone");
                int zone = 0;
                for (const AnnotationSchema& a : annotations())
                    if (a.zone) zone = a.id;
                verifier(zone != 0 && toile->champDeNom()->isVisible(),
                         "une zone, dont on tape aussitot le titre");
                toile->champDeNom()->setText(QStringLiteral("Régulateur"));
                emit toile->champDeNom()->returnPressed();
                verifier(attendre([&] {
                             QCoreApplication::processEvents();
                             for (const AnnotationSchema& a : annotations())
                                 if (a.id == zone) return !fenetre.occupe() &&
                                                          a.texte == QStringLiteral("Régulateur");
                             return false;
                         }, 20000),
                         "le titre part dans le modele");
                if (const char* capture = std::getenv("MATLIBRE_CAPTURE_ANNOTATIONS"))
                    toile->grab().save(QString::fromLocal8Bit(capture));
                // La zone, prise par son bord gauche, emporte l'annotation.
                const QRectF cadreZone = toile->cadreAnnotationEcran(zone);
                const QPointF bord(cadreZone.left(), cadreZone.center().y());
                double hautNote = 0;
                for (const AnnotationSchema& a : annotations())
                    if (a.id == note.id) hautNote = a.haut;
                presser(bord, QEvent::MouseButtonPress, Qt::LeftButton);
                verifier(toile->annotationChoisie() == zone, "le bord d'une zone la choisit");
                presser(bord + QPointF(0, toile->echelle()), QEvent::MouseMove, Qt::LeftButton);
                presser(bord + QPointF(0, toile->echelle()), QEvent::MouseButtonRelease,
                        Qt::NoButton);
                verifier(attendre([&] {
                             QCoreApplication::processEvents();
                             for (const AnnotationSchema& a : annotations())
                                 if (a.id == note.id)
                                     return !fenetre.occupe() && qAbs(a.haut - hautNote - 1) < 0.05;
                             return false;
                         }, 20000),
                         "deplacer la zone deplace l'annotation qu'elle contient");
                // Suppr sur la zone seule : elle part, l'annotation reste.
                presser(bord + QPointF(0, toile->echelle()), QEvent::MouseButtonPress,
                        Qt::LeftButton);
                presser(bord + QPointF(0, toile->echelle()), QEvent::MouseButtonRelease,
                        Qt::NoButton);
                QKeyEvent suppr(QEvent::KeyPress, Qt::Key_Delete, Qt::NoModifier);
                QCoreApplication::sendEvent(toile, &suppr);
                verifier(attendre([&] {
                             QCoreApplication::processEvents();
                             return !fenetre.occupe() && annotations().size() == avant + 1 &&
                                    !annotations().last().zone;
                         }, 20000),
                         "Suppr retire la zone et garde son contenu");
                QKeyEvent defaire(QEvent::KeyPress, Qt::Key_Z, Qt::ControlModifier);
                QCoreApplication::sendEvent(toile, &defaire);
                verifier(attendre([&] {
                             QCoreApplication::processEvents();
                             return !fenetre.occupe() && annotations().size() == avant + 2;
                         }, 20000),
                         "Ctrl+Z la rend");
                // On laisse le modele comme on l'a trouve.
                envoyer(fenetre, QStringLiteral(
                    "modeleDuBureau = matlibre_sl_annotations('retirer', modeleDuBureau, %1); "
                    "modeleDuBureau = matlibre_sl_annotations('retirer', modeleDuBureau, %2);")
                    .arg(note.id).arg(zone));
                verifier(attendre([&] {
                             QCoreApplication::processEvents();
                             return !fenetre.occupe() && annotations().size() == avant;
                         }, 20000),
                         "et les annotations s'en vont");
                toile->ajusterVue();
            }

            // --- nommer et journaliser un signal ---------------------
            //
            // Le clic droit sur un lien ouvre son menu : nommer le
            // signal, le journaliser. Chaque action devient un SET_PARAM
            // sur la poignee du port d'ou part le signal ; le schema
            // redessine montre le nom et la marque du journal, et SIM
            // range le signal dans logsout.
            {
                int lienCorrecteur = -1;
                for (int k = 0; k < simulink->explorateur()->topLevelItemCount(); ++k) {
                    QTreeWidgetItem* rubrique = simulink->explorateur()->topLevelItem(k);
                    if (!rubrique->text(0).startsWith(QLatin1String("Liens"))) continue;
                    for (int j = 0; j < rubrique->childCount(); ++j)
                        if (rubrique->child(j)->text(0).startsWith(
                                QString::fromUtf8("correcteur \u2192")))
                            lienCorrecteur = j;
                }
                verifier(lienCorrecteur >= 0, "le lien qui part du correcteur est dans la liste");
                QMenu* menu = toile->menuDuLien(lienCorrecteur, simulink);
                verifier(menu != nullptr && menu->actions().size() == 3,
                         "le menu d'un lien : nommer le signal, le journaliser, afficher sa "
                         "valeur");
                QAction* journaliser = menu ? menu->actions().value(1) : nullptr;
                verifier(journaliser && journaliser->isCheckable() &&
                             !journaliser->isChecked(),
                         "un signal n'est pas journalise tant qu'on ne l'a pas demande");
                commandeVue.clear();
                if (journaliser) journaliser->setChecked(true);
                QCoreApplication::processEvents();
                verifier(commandeVue.contains(QLatin1String("PortHandles")) &&
                             commandeVue.contains(QLatin1String("'DataLogging', 'on'")),
                         "journaliser devient un SET_PARAM sur la poignee du port");
                verifier(attendre([&] { return !fenetre.occupe(); }, 20000),
                         "la journalisation passe");
                delete menu;
                commandeVue.clear();
                toile->nommerSignal(lienCorrecteur, QStringLiteral("commande"));
                QCoreApplication::processEvents();
                verifier(commandeVue.contains(QLatin1String("'Name', 'commande'")),
                         "nommer le signal aussi");
                verifier(attendre([&] { return !fenetre.occupe(); }, 20000),
                         "le nommage passe");
                verifier(attendre([&] {
                             QCoreApplication::processEvents();
                             return toile->nomDuSignal(lienCorrecteur) ==
                                        QLatin1String("commande") &&
                                    toile->signalJournalise(lienCorrecteur);
                         }, 20000),
                         "la toile montre le nom du signal et la marque du journal");
                bool ditDansExplorateur = false;
                for (int k = 0; k < simulink->explorateur()->topLevelItemCount(); ++k) {
                    QTreeWidgetItem* rubrique = simulink->explorateur()->topLevelItem(k);
                    for (int j = 0; j < rubrique->childCount(); ++j)
                        ditDansExplorateur = ditDansExplorateur ||
                            (rubrique->child(j)->text(0).contains(QLatin1String("commande")) &&
                             rubrique->child(j)->text(0).contains(
                                 QString::fromUtf8("journalis\u00e9")));
                }
                verifier(ditDansExplorateur, "l'explorateur dit le nom et le journal du lien");
                const int avantJournal = console->toPlainText().size();
                envoyer(fenetre, QStringLiteral(
                    "rJournal = sim(modeleDuBureau, 1); nomsJournal = "
                    "rJournal.logsout.getElementNames; disp(['JOURNAL ' nomsJournal{1}])"));
                verifier(attendre([&] { return !fenetre.occupe(); }, 20000),
                         "la simulation journalisee passe");
                verifier(console->toPlainText().mid(avantJournal).contains(
                             QLatin1String("JOURNAL commande")),
                         "et logsout porte le signal nomme");
            }

            // --- du schema au programme, et retour -------------------
            //
            // Deux chemins que la barre expose : « Enregistrer » ecrit le
            // .m qui rebatit le modele, « Generer le .m » celui qui fait
            // ce qu'il fait, et « Ouvrir » relit le premier. Les boutons
            // ne font que choisir un fichier ; c'est le chemin nomme qui
            // est eprouve ici.
            {
                QTemporaryDir bac;
                verifier(bac.isValid(), "un dossier d'essai pour les fichiers");
                const QString cheminModele = bac.filePath(QStringLiteral("copie.m"));
                const QString cheminProgramme = bac.filePath(QStringLiteral("calcul.m"));

                simulink->enregistrerVers(cheminModele);
                verifier(attendre([&] { return !fenetre.occupe(); }, 20000),
                         "l'enregistrement passe");
                verifier(QFile::exists(cheminModele), "le .m du modele est ecrit");
                QString contenu;
                {
                    QFile f(cheminModele);
                    if (f.open(QIODevice::ReadOnly | QIODevice::Text))
                        contenu = QString::fromUtf8(f.readAll());
                }
                verifier(contenu.contains(QLatin1String("new_system")) &&
                             contenu.contains(QLatin1String("add_block")),
                         "et il rebatit le modele, bloc par bloc");

                // Comme dans Simulink, un modele neuf part du solveur
                // automatique a pas variable. Le programme engendre integre
                // par Euler et demande, comme Simulink Coder, un pas fixe :
                // on choisit ode1 dans la barre, qui le pose sur le modele.
                verifier(simulink->choixSolveur()->currentText() ==
                             QLatin1String("VariableStepAuto"),
                         "la barre montre le solveur d'un modele neuf, VariableStepAuto");
                simulink->choixSolveur()->setCurrentIndex(
                    simulink->choixSolveur()->findText(QStringLiteral("ode1")));
                verifier(attendre([&] { return !fenetre.occupe(); }, 20000),
                         "le choix de ode1 passe");
                simulink->genererVers(cheminProgramme);
                verifier(attendre([&] { return !fenetre.occupe(); }, 20000),
                         "la generation passe");
                verifier(QFile::exists(cheminProgramme),
                         "le programme de simulation est ecrit");
                QString calcul;
                {
                    QFile f(cheminProgramme);
                    if (f.open(QIODevice::ReadOnly | QIODevice::Text))
                        calcul = QString::fromUtf8(f.readAll());
                }
                verifier(calcul.contains(QLatin1String("function resultat = calcul")),
                         "c'est une fonction, nommee d'apres son fichier");
                verifier(!calcul.contains(QLatin1String("add_block")) &&
                             !calcul.contains(QLatin1String("sim(")),
                         "elle ne rebatit rien et n'appelle pas SIM : elle calcule");
                verifier(calcul.contains(QLatin1String("for pas_k")),
                         "avec une boucle sur les instants");

                auto dansListe = [&](const QString& nom) {
                    QCoreApplication::processEvents();
                    for (int k = 0; k < simulink->listeModeles()->count(); ++k)
                        if (simulink->listeModeles()->item(k)->text() == nom) return true;
                    return false;
                };

                // Le retour. On efface d'abord le modele : sans cela, le
                // relire ne prouverait rien, puisqu'il serait deja la. Il
                // quitte la liste, puis le .m l'y ramene sous son propre
                // nom, avec ses cinq blocs redessines.
                envoyer(fenetre, QStringLiteral("clear modeleDuBureau"));
                verifier(attendre([&] { return !fenetre.occupe(); }), "le bureau est net");
                verifier(attendre([&] {
                             return !dansListe(QStringLiteral("modeleDuBureau"));
                         }, 20000),
                         "efface, le modele quitte la liste");
                simulink->ouvrirDepuis(cheminModele);
                verifier(attendre([&] { return !fenetre.occupe(); }, 20000),
                         "la relecture passe");
                verifier(attendre([&] {
                             return dansListe(QStringLiteral("modeleDuBureau"));
                         }, 20000),
                         "et le .m relu le ramene, sous son propre nom");
                // Efface, il avait emporte la selection avec lui : la
                // liste en porte un autre, et elle ne revient pas toute
                // seule. On le designe donc, comme on le ferait du doigt,
                // et la toile doit rendre le schema tel qu'il etait.
                for (int k = 0; k < simulink->listeModeles()->count(); ++k)
                    if (simulink->listeModeles()->item(k)->text() ==
                        QLatin1String("modeleDuBureau"))
                        simulink->listeModeles()->setCurrentRow(k);
                verifier(attendre([&] {
                             QCoreApplication::processEvents();
                             return simulink->toile()->modele() ==
                                        QLatin1String("modeleDuBureau") &&
                                    compter(QStringLiteral("Blocs")) == 5 &&
                                    compter(QStringLiteral("Liens")) == 5;
                         }, 20000),
                         "et le schema revient entier : cinq blocs, cinq liens");

                // Un chemin qui porte une apostrophe. Dans une chaine
                // MATLAB elle se double : sans cela la chaine se
                // refermerait au milieu du chemin, la commande serait
                // rejetee et le fichier ne serait jamais ecrit.
                const QString dossierAccentue =
                    bac.filePath(QString::fromUtf8("l'essai"));
                verifier(QDir().mkpath(dossierAccentue),
                         "un dossier dont le nom porte une apostrophe");
                const QString cheminApostrophe =
                    QDir(dossierAccentue).filePath(QStringLiteral("copie.m"));
                simulink->enregistrerVers(cheminApostrophe);
                verifier(attendre([&] { return !fenetre.occupe(); }, 20000),
                         "l'enregistrement y passe");
                verifier(QFile::exists(cheminApostrophe),
                         "et le fichier y est bien ecrit, apostrophe comprise");
            }

            // --- les reseaux physiques ------------------------------
            //
            // Un bloc de Simscape porte ses ports physiques sur ses bords :
            // tirer de l'un a l'autre les relie, et la connexion
            // s'inscrit dans le modele par ADD_LINE, sans sens.
            envoyer(fenetre, QStringLiteral(
                "modeleDuBureau = add_block(modeleDuBureau, 'resistor', 'Rb', "
                "'Position', [2 9 3 10]); "
                "modeleDuBureau = add_block(modeleDuBureau, 'capacitor', 'Cb', "
                "'Position', [5 9 6 10]);"));
            verifier(attendre([&] { return !fenetre.occupe(); }), "deux blocs physiques");
            verifier(attendre([&] {
                         QCoreApplication::processEvents();
                         return !toile->pointPhysiqueEcran(QStringLiteral("Cb"), 1).isNull();
                     }, 20000),
                     "leurs ports physiques sont sur la toile");
            verifier(toile->pointPhysiqueEcran(QStringLiteral("Rb"), 2).isNull(),
                     "un port qui n'existe pas n'a pas de place");
            commandeVue.clear();
            glisser(toile->pointPhysiqueEcran(QStringLiteral("Rb"), -1),
                    toile->pointPhysiqueEcran(QStringLiteral("Cb"), 1));
            verifier(commandeVue.contains(QLatin1String("add_line")) &&
                         commandeVue.contains(QLatin1String("'Rb/RConn1'")) &&
                         commandeVue.contains(QLatin1String("'Cb/LConn1'")),
                     "tirer d'un port physique a l'autre les relie");
            verifier(attendre([&] { return !fenetre.occupe(); }, 20000),
                     "la connexion passe");
            verifier(attendre([&] {
                         QCoreApplication::processEvents();
                         return compter(QStringLiteral("Connexions")) == 1;
                     }, 20000),
                     "et l'explorateur la compte");
            envoyer(fenetre, QStringLiteral(
                "modeleDuBureau = delete_block(delete_block(modeleDuBureau, 'Rb'), 'Cb');"));
            verifier(attendre([&] { return !fenetre.occupe(); }),
                     "les blocs physiques s'en vont");
            verifier(attendre([&] {
                         QCoreApplication::processEvents();
                         return compter(QStringLiteral("Connexions")) == -1;
                     }, 20000),
                     "et leur connexion avec eux");

            // --- la boite de reglages -------------------------------
            //
            // Le double-clic ouvre les parametres du bloc, comme dans
            // Simulink. Ce qu'on y ecrit ressort en SET_PARAM ; ce qu'on
            // n'a pas touche n'en sort pas, sans quoi on ecrirait dans le
            // modele des reglages que personne n'a demande de changer.
            {
                DialogueBloc boite(QStringLiteral("correcteur"),
                                   QStringLiteral("gain"),
                                   {QStringLiteral("Gain")}, {QStringLiteral("K")});
                verifier(boite.nomDemande() == QLatin1String("correcteur"),
                         "la boite montre le nom du bloc");
                verifier(boite.champReglage(QStringLiteral("Gain")) != nullptr &&
                             boite.champReglage(QStringLiteral("Gain"))->text() ==
                                 QLatin1String("K"),
                         "et la valeur de son reglage, expression comprise");
                verifier(boite.changements().isEmpty(),
                         "sans rien toucher, rien n'en ressort");
                boite.champReglage(QStringLiteral("Gain"))->setText(QStringLiteral("7"));
                verifier(boite.changements().size() == 1 &&
                             boite.changements()[0].second == QLatin1String("7"),
                         "un champ modifie ressort seul");
                boite.champNom()->setText(QStringLiteral("regulateur"));
                verifier(boite.nomDemande() == QLatin1String("regulateur"),
                         "et le nom demande est celui qu'on a ecrit");
            }
            {
                // Le code d'un bloc MATLAB Function tient sur plusieurs
                // lignes : il s'edite dans un texte, non dans un champ.
                const QString code = QStringLiteral("function y = f(u)\ny = 2 * u;");
                DialogueBloc boite(QStringLiteral("f"), QStringLiteral("matlabfunction"),
                                   {QStringLiteral("Script")}, {code});
                verifier(boite.texteReglage(QStringLiteral("Script")) != nullptr &&
                             boite.champReglage(QStringLiteral("Script")) == nullptr &&
                             boite.texteReglage(QStringLiteral("Script"))->toPlainText() == code,
                         "le code d'une MATLAB Function s'edite sur plusieurs lignes");
                boite.texteReglage(QStringLiteral("Script"))
                    ->setPlainText(QStringLiteral("function y = f(u)\ny = 3 * u';"));
                verifier(boite.changements().size() == 1 &&
                             boite.changements()[0].second.contains(QLatin1Char('\n')),
                         "et ressort avec ses retours a la ligne");
            }

            // Le chemin entier : double-clic, boite, commande. La boite est
            // modale ; un rendez-vous differe la remplit et la valide de
            // l'interieur de sa propre boucle d'evenements.
            commandeVue.clear();
            QStringList commandesVues;
            QMetaObject::Connection lien = QObject::connect(
                simulink, &FenetreSimulink::commandeDemandee,
                [&commandesVues](const QString& c) { commandesVues << c; });
            QTimer::singleShot(0, [&] {
                auto* ouverte = simulink->findChild<DialogueBloc*>(
                    QStringLiteral("dialogueBloc"));
                if (!ouverte) return;
                if (auto* champ = ouverte->champReglage(QStringLiteral("Gain")))
                    champ->setText(QStringLiteral("9"));
                ouverte->champNom()->setText(QStringLiteral("regulateur"));
                ouverte->accept();
            });
            QMetaObject::invokeMethod(simulink, "surBlocOuvert",
                                      Q_ARG(QString, QStringLiteral("correcteur")));
            QCoreApplication::processEvents();
            QObject::disconnect(lien);
            // Une seule commande, et non deux : la console refuse ce qu'on
            // lui envoie pendant qu'elle calcule, si bien que la seconde
            // se perdrait.
            verifier(commandesVues.size() == 1, "une seule commande part");
            if (commandesVues.size() == 1) {
                verifier(commandesVues[0].contains(QLatin1String("'Gain', '9'")),
                         "le reglage change y est");
                verifier(commandesVues[0].contains(QLatin1String("'Name', 'regulateur'")),
                         "le renommage aussi");
                verifier(commandesVues[0].indexOf(QLatin1String("'Gain'")) <
                             commandesVues[0].indexOf(QLatin1String("'Name'")),
                         "et le renommage vient apres, quand l'ancien nom designe "
                         "encore le bloc");
            }
            verifier(attendre([&] { return !fenetre.occupe(); }, 20000),
                     "les commandes passent");
            verifier(attendre([&] {
                         QCoreApplication::processEvents();
                         return !toile->cadreEcranDe(QStringLiteral("regulateur"))
                                     .isNull();
                     }, 20000),
                     "le bloc renomme parait sous son nouveau nom");
            envoyer(fenetre, QStringLiteral(
                "modeleDuBureau = set_param(modeleDuBureau, 'regulateur', "
                "'Name', 'correcteur');"));
            verifier(attendre([&] { return !fenetre.occupe(); }), "et on le remet");

            // --- choisir plusieurs blocs, et defaire ----------------
            //
            // Un rectangle trace sur le vide prend ce qu'il touche ; les
            // deplacer les deplace tous, « Suppr » les enleve tous. Et
            // Ctrl+Z rend l'etat d'avant, puisque chaque modification l'a
            // mis en reserve.
            const QRectF cadreConsigne = toile->cadreEcranDe(QStringLiteral("consigne"));
            const QRectF cadreEcart = toile->cadreEcranDe(QStringLiteral("ecart"));
            const QRectF englobant =
                cadreConsigne.united(cadreEcart).adjusted(-12, -12, 12, 12);
            glisser(englobant.topLeft(), englobant.bottomRight());
            verifier(toile->blocsChoisis().size() >= 2,
                     "un rectangle trace sur le vide prend ce qu'il touche");
            const QStringList lot = toile->blocsChoisis();
            verifier(lot.contains(QStringLiteral("consigne")) &&
                         lot.contains(QStringLiteral("ecart")),
                     "et il prend bien ceux qu'on visait");

            commandeVue.clear();
            const QPointF avantLot = toile->cadreEcranDe(QStringLiteral("consigne")).center();
            glisser(avantLot, avantLot + QPointF(0, -60));
            verifier(commandeVue.count(QLatin1String("'Position'")) >= 2,
                     "les deplacer les deplace tous, en une seule commande");
            verifier(attendre([&] { return !fenetre.occupe(); }, 20000),
                     "la commande passe");
            verifier(attendre([&] {
                         QCoreApplication::processEvents();
                         const QRectF apres =
                             toile->cadreEcranDe(QStringLiteral("ecart"));
                         return !apres.isNull() &&
                                apres.center().y() < cadreEcart.center().y() - 15;
                     }, 20000),
                     "et les deux ont bouge dans le modele");

            // Ctrl+Z rend l'etat d'avant.
            commandeVue.clear();
            QKeyEvent defaire(QEvent::KeyPress, Qt::Key_Z, Qt::ControlModifier);
            QCoreApplication::sendEvent(toile, &defaire);
            QCoreApplication::processEvents();
            verifier(commandeVue.contains(QLatin1String("matlibre_sl_pile('annuler'")),
                     "Ctrl+Z demande l'etat d'avant");
            verifier(attendre([&] { return !fenetre.occupe(); }, 20000),
                     "l'annulation passe");
            verifier(attendre([&] {
                         QCoreApplication::processEvents();
                         const QRectF revenu =
                             toile->cadreEcranDe(QStringLiteral("ecart"));
                         return !revenu.isNull() &&
                                std::abs(revenu.center().y() -
                                         cadreEcart.center().y()) < 6;
                     }, 20000),
                     "et les blocs reviennent ou ils etaient");

            // Ctrl+A prend tout.
            QKeyEvent tout(QEvent::KeyPress, Qt::Key_A, Qt::ControlModifier);
            QCoreApplication::sendEvent(toile, &tout);
            QCoreApplication::processEvents();
            verifier(toile->blocsChoisis().size() == 5, "Ctrl+A prend tous les blocs");
            QKeyEvent echap(QEvent::KeyPress, Qt::Key_Escape, Qt::NoModifier);
            QCoreApplication::sendEvent(toile, &echap);
            QCoreApplication::processEvents();
            verifier(toile->blocsChoisis().isEmpty(), "« Echap » lache tout");

            // Une capture de la fenetre Simulink, pour qu'un humain puisse
            // regarder ce qui a ete construit.
            if (const char* capture = std::getenv("MATLIBRE_CAPTURE")) {
                QString chemin = QString::fromLocal8Bit(capture);
                chemin.replace(QRegularExpression(QStringLiteral("\\.png$")),
                               QStringLiteral("-simulink.png"));
                simulink->resize(1180, 780);
                QCoreApplication::processEvents();
                QImage vue(simulink->size(), QImage::Format_ARGB32);
                vue.fill(Qt::white);
                simulink->render(&vue);
                vue.save(chemin);
                std::printf("  capture de Simulink ecrite dans %s\n",
                            chemin.toLocal8Bit().constData());
            }




            // « Simuler » et « Enregistrer » passent par la console, et le
            // releve reste dans l'espace de travail.
            QMetaObject::invokeMethod(simulink, "simuler");
            QCoreApplication::processEvents();
            verifier(commandeVue.startsWith(QLatin1String(
                         "matlibre_sl_pas('arreter', 'modeleDuBureau'); "
                         "matlibre_sl_pas('avancer', 'modeleDuBureau', 'morceau', [], ")),
                     "« Simuler » lance la simulation sur la duree affichee, par morceaux");
            verifier(attendre([&] {
                         QCoreApplication::processEvents();
                         return !fenetre.occupe() && !simulink->enLecture();
                     }, 60000),
                     "et la simulation aboutit");
            verifier(simulink->tempsSimule()->text() == QLatin1String("T=10"),
                     "la barre d'etat montre l'instant simule atteint, T=10");
            // Les Scopes du modele montrent le resultat, chacun dans sa
            // fenetre a son nom, comme dans Simulink.
            auto fenetreDuScope = [&]() -> FenetreFigure* {
                for (FenetreFigure* f : fenetre.findChildren<FenetreFigure*>())
                    if (f->isVisible() && f->windowTitle().endsWith(QLatin1String("oscillo")))
                        return f;
                return nullptr;
            };
            verifier(attendre([&] { return fenetreDuScope() != nullptr; }, 20000),
                     "la simulation ouvre la fenetre du Scope « oscillo »");
            if (FenetreFigure* f = fenetreDuScope()) {
                f->close();
                QCoreApplication::processEvents();
            }
            // Un double-clic sur le Scope la rouvre, sur la derniere
            // simulation ; ses parametres sont dans le menu du bloc.
            commandeVue.clear();
            emit simulink->toile()->blocOuvert(QStringLiteral("oscillo"));
            QCoreApplication::processEvents();
            verifier(commandeVue.contains(QLatin1String("matlibre_sl_oscillo(")),
                     "un double-clic sur un Scope demande ses courbes");
            verifier(attendre([&] { return !fenetre.occupe() && fenetreDuScope() != nullptr; },
                              20000),
                     "et sa fenetre se rouvre");
            if (FenetreFigure* f = fenetreDuScope()) {
                f->close();
                QCoreApplication::processEvents();
            }

            // Le solveur se choisit dans la barre, et c'est un reglage du
            // modele, comme dans Simulink : le choisir le pose sur le
            // modele par SET_PARAM, et SIM l'y lit.
            verifier(simulink->choixSolveur() != nullptr &&
                         simulink->choixSolveur()->count() >= 5 &&
                         simulink->choixSolveur()->findText(QStringLiteral("ode5")) >= 0,
                     "la barre offre les solveurs a pas fixe, ode5 compris");
            verifier(simulink->choixSolveur()->currentText() ==
                         QLatin1String("VariableStepAuto"),
                     "et montre celui du modele relu, VariableStepAuto comme dans Simulink");
            commandeVue.clear();
            simulink->choixSolveur()->setCurrentIndex(
                simulink->choixSolveur()->findText(QStringLiteral("ode4")));
            QCoreApplication::processEvents();
            verifier(commandeVue.contains(QLatin1String(
                         "modeleDuBureau = set_param(modeleDuBureau, 'Solver', 'ode4');")),
                     "choisir ode4 le pose sur le modele");
            verifier(attendre([&] { return !fenetre.occupe(); }, 30000),
                     "et la commande passe");
            commandeVue.clear();
            QMetaObject::invokeMethod(simulink, "simuler");
            QCoreApplication::processEvents();
            verifier(commandeVue.startsWith(QLatin1String(
                         "matlibre_sl_pas('arreter', 'modeleDuBureau'); "
                         "matlibre_sl_pas('avancer', 'modeleDuBureau', 'morceau', [], ")),
                     "le solveur n'a plus a etre donne : il est sur le modele");
            verifier(attendre([&] {
                         QCoreApplication::processEvents();
                         return !fenetre.occupe() && !simulink->enLecture();
                     }, 60000),
                     "et la simulation par ode4 aboutit");
            {
                const int avantSolveur = console->toPlainText().size();
                envoyer(fenetre, QStringLiteral("disp(get_param(modeleDuBureau, 'Solver'))"));
                verifier(attendre([&] { return !fenetre.occupe(); }, 30000) &&
                             console->toPlainText().mid(avantSolveur).contains(
                                 QLatin1String("ode4")),
                         "le modele porte bien ode4");
            }
            // Une fois le schema relu, la barre montre le reglage du modele.
            verifier(attendre([&] {
                         return simulink->choixSolveur()->currentText() ==
                                QLatin1String("ode4");
                     }, 20000),
                     "la barre suit le solveur du modele");

            // --- lancer, suspendre, avancer pas a pas, arreter -----------
            //
            // Simulink (« Step Through Simulations Using the Simulink
            // Editor ») : le premier « Step Forward » s'arrete a l'instant
            // initial, chacun des suivants avance d'un pas ; la barre d'etat
            // montre l'instant simule. (« View Signal Values Using Port
            // Value Labels ») : pendant la simulation, un clic sur un fil
            // pose son etiquette de valeur, qui dit « no data yet » jusqu'au
            // pas suivant.
            {
                ToileSimulink* t = simulink->toile();
                auto finie = [&] {
                    return attendre([&] {
                        QCoreApplication::processEvents();
                        return !fenetre.occupe() && !simulink->enLecture();
                    }, 60000);
                };
                auto temps = [&] { return simulink->tempsSimule()->text(); };
                verifier(simulink->findChild<QAction*>() != nullptr &&
                             simulink->actionArreter()->shortcut() ==
                                 QKeySequence(QStringLiteral("Ctrl+Shift+T")),
                         "« Arreter » repond a Ctrl+Maj+T, comme dans Simulink");
                verifier(simulink->actionPas()->isEnabled() && !simulink->actionPause()->isEnabled(),
                         "hors lecture : « Pas suivant » offert, « Pause » non");
                QMetaObject::invokeMethod(simulink, "pasSuivant");
                verifier(finie() && attendre([&] { return temps() == QLatin1String("T=0"); },
                                             20000),
                         "le premier pas s'arrete a l'instant initial : T=0");
                // Le pas : celui du modele, FixedStep, s'il en a un ; sinon
                // (StopTime - StartTime) / 50, ce que Simulink prend pour 'auto'.
                envoyer(fenetre, QStringLiteral(
                    "disp(['PAS ' num2str(get_param(modeleDuBureau, 'FixedStep'))])"));
                verifier(finie(), "le pas du modele se lit");
                const QString sortiePas = console->toPlainText();
                const int ouPas = sortiePas.lastIndexOf(QLatin1String("PAS "));
                const QString textePas = sortiePas.mid(ouPas + 4).section(QLatin1Char('\n'), 0, 0)
                                             .trimmed();
                const double pas = textePas == QLatin1String("auto") ? 0.2 : textePas.toDouble();
                QMetaObject::invokeMethod(simulink, "pasSuivant");
                verifier(finie() && attendre([&] {
                             return temps() == QStringLiteral("T=%1").arg(pas, 0, 'g', 6);
                         }, 20000),
                         qPrintable(QStringLiteral("le suivant avance d'un pas : T=%1 (%2)")
                                        .arg(pas).arg(temps())));
                const int fil = t->lienEntre(QStringLiteral("correcteur"), QStringLiteral("sortie"));
                verifier(fil >= 0, "le fil de correcteur a sortie");
                const QPointF surFil = t->pointSurLien(fil);
                QMouseEvent presse(QEvent::MouseButtonPress, surFil, t->mapToGlobal(surFil),
                                   Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
                QCoreApplication::sendEvent(t, &presse);
                QMouseEvent lache(QEvent::MouseButtonRelease, surFil, t->mapToGlobal(surFil),
                                  Qt::LeftButton, Qt::NoButton, Qt::NoModifier);
                QCoreApplication::sendEvent(t, &lache);
                verifier(t->etiquettes() == QStringList({QStringLiteral("correcteur:1")}) &&
                             t->texteEtiquette(QStringLiteral("correcteur:1")) ==
                                 QStringLiteral("pas encore de donnée"),
                         "un clic sur le fil pose son etiquette, sans valeur encore");
                QMetaObject::invokeMethod(simulink, "pasSuivant");
                verifier(finie() && attendre([&] {
                             return temps() == QStringLiteral("T=%1").arg(2 * pas, 0, 'g', 6);
                         }, 20000),
                         "un pas de plus");
                const QString valeur = t->texteEtiquette(QStringLiteral("correcteur:1"));
                bool chiffre = false;
                valeur.toDouble(&chiffre);
                verifier(chiffre, qPrintable(QStringLiteral(
                                      "l'etiquette montre la valeur du signal (%1)").arg(valeur)));
                if (const char* capture = std::getenv("MATLIBRE_CAPTURE_PAS"))
                    simulink->grab().save(QString::fromLocal8Bit(capture));
                // Lancer, puis suspendre : la simulation s'arrete entre deux
                // morceaux, et « Simuler » la reprend jusqu'au bout.
                QMetaObject::invokeMethod(simulink, "simuler");
                verifier(simulink->enLecture() && simulink->actionPause()->isEnabled(),
                         "« Simuler » reprend la lecture ; « Pause » est offert");
                const QString avantPause = temps();
                QMetaObject::invokeMethod(simulink, "mettreEnPause");
                // Le morceau parti avant la pause s'acheve ; aucun ne le suit.
                verifier(finie() && attendre([&] {
                             QCoreApplication::processEvents();
                             return temps() != avantPause;
                         }, 30000),
                         "« Pause » suspend la lecture apres le morceau en cours");
                bool nombreT = false;
                const double enPause = temps().mid(2).toDouble(&nombreT);
                verifier(nombreT && enPause > 2 * pas && enPause < 10,
                         qPrintable(QStringLiteral("en pause en cours de route (%1)").arg(temps())));
                QMetaObject::invokeMethod(simulink, "simuler");
                verifier(finie() && attendre([&] { return temps() == QLatin1String("T=10"); },
                                             20000),
                         "« Simuler » la mene jusqu'a StopTime");
                QMetaObject::invokeMethod(simulink, "arreterSimulation");
                verifier(attendre([&] {
                             QCoreApplication::processEvents();
                             return !fenetre.occupe() && temps().isEmpty();
                         }, 20000),
                         "« Arreter » l'abandonne : la barre ne montre plus d'instant");
                verifier(t->texteEtiquette(QStringLiteral("correcteur:1")) ==
                             QStringLiteral("pas encore de donnée"),
                         "et l'etiquette attend la prochaine simulation");
                // L'etiquette posee avant la simulation prend sa valeur au
                // premier pas, bien que l'instant y soit encore T=0.
                QMetaObject::invokeMethod(simulink, "pasSuivant");
                verifier(finie() && attendre([&] {
                             bool nombre = false;
                             t->texteEtiquette(QStringLiteral("correcteur:1")).toDouble(&nombre);
                             return temps() == QLatin1String("T=0") && nombre;
                         }, 20000),
                         "des le premier pas, a T=0, l'etiquette a sa valeur");
                t->basculerEtiquette(fil);
                verifier(t->etiquettes().isEmpty(), "l'etiquette s'ote");

                // Un geste fait pendant qu'un morceau calcule attend la
                // console, puis passe : il n'est pas perdu. Le nom tient sur
                // deux lignes, comme Simulink l'admet.
                auto porteBloc = [&](const QString& nom) {
                    for (const BlocSchema& b : simulink->schemaAffiche().blocs)
                        if (b.nom == nom) return true;
                    return false;
                };
                auto active = [&] { return simulink->schemaAffiche().simulation.active; };
                const QString deuxLignes = QStringLiteral("correcteur\nd'essai");
                QMetaObject::invokeMethod(simulink, "simuler");
                verifier(fenetre.occupe() && simulink->enLecture(), "un morceau calcule");
                QMetaObject::invokeMethod(simulink, "renommerBloc",
                                          Q_ARG(QString, QStringLiteral("correcteur")),
                                          Q_ARG(QString, deuxLignes));
                verifier(attendre([&] {
                             return !fenetre.occupe() && porteBloc(deuxLignes) && !active();
                         }, 30000),
                         "renommer pendant la lecture passe, et arrete la simulation");
                // Les autres gestes sur un nom de deux lignes.
                QMetaObject::invokeMethod(simulink, "grouperBlocs",
                                          Q_ARG(QStringList, QStringList({deuxLignes})));
                verifier(attendre([&] {
                             return !fenetre.occupe() && !porteBloc(deuxLignes) &&
                                    porteBloc(QStringLiteral("Subsystem"));
                         }, 30000),
                         "Ctrl+G sur un nom de deux lignes");
                QMetaObject::invokeMethod(simulink, "surAnnulation");
                verifier(attendre([&] { return !fenetre.occupe() && porteBloc(deuxLignes); }, 30000),
                         "et Ctrl+Z le rend");
                auto place = [&](const QString& nom) {
                    for (const BlocSchema& b : simulink->schemaAffiche().blocs)
                        if (b.nom == nom)
                            return QRectF(QPointF(b.gauche, b.haut), QPointF(b.droite, b.bas));
                    return QRectF();
                };
                const QRectF avantZone = place(deuxLignes);
                QMetaObject::invokeMethod(simulink, "poserZone",
                                          Q_ARG(QRectF, avantZone.adjusted(-1, -1, 1, 1)));
                verifier(attendre([&] {
                             return !fenetre.occupe() &&
                                    simulink->schemaAffiche().annotations.size() == 1;
                         }, 30000),
                         "une zone autour du bloc");
                if (!simulink->schemaAffiche().annotations.isEmpty()) {
                    const int id = simulink->schemaAffiche().annotations.first().id;
                    QMetaObject::invokeMethod(
                        simulink, "deplacerAnnotations", Q_ARG(QVector<int>, QVector<int>({id})),
                        Q_ARG(QVector<QRectF>, QVector<QRectF>({avantZone.adjusted(0, 0, 2, 2)})),
                        Q_ARG(QStringList, QStringList({deuxLignes})),
                        Q_ARG(QVector<QRectF>, QVector<QRectF>({avantZone.translated(1, 1)})));
                    verifier(attendre([&] {
                                 return !fenetre.occupe() &&
                                        qAbs(place(deuxLignes).left() - avantZone.left() - 1) < 1e-6;
                             }, 30000),
                             "une zone emporte un bloc au nom de deux lignes");
                    QMetaObject::invokeMethod(simulink, "retirerAnnotation", Q_ARG(int, id));
                }
                envoyer(fenetre, QStringLiteral(
                    "modeleDuBureau = add_block(modeleDuBureau, 'terminator', 'boutDeFil');"));
                verifier(attendre([&] {
                             return !fenetre.occupe() && porteBloc(QStringLiteral("boutDeFil"));
                         }, 30000),
                         "un Terminator a relier");
                const int liensAvant = simulink->schemaAffiche().liens.size();
                QMetaObject::invokeMethod(simulink, "surLiensDemandes",
                                          Q_ARG(QStringList, QStringList({deuxLignes})),
                                          Q_ARG(QString, QStringLiteral("boutDeFil")),
                                          Q_ARG(QVector<int>, QVector<int>({1})),
                                          Q_ARG(QVector<int>, QVector<int>({1})));
                verifier(attendre([&] {
                             return !fenetre.occupe() &&
                                    simulink->schemaAffiche().liens.size() == liensAvant + 1;
                         }, 30000),
                         "Ctrl+clic relie un bloc au nom de deux lignes");
                QMetaObject::invokeMethod(simulink, "surBlocsSupprimes",
                                          Q_ARG(QStringList,
                                                QStringList({QStringLiteral("boutDeFil")})));
                QMetaObject::invokeMethod(simulink, "renommerBloc", Q_ARG(QString, deuxLignes),
                                          Q_ARG(QString, QStringLiteral("correcteur")));
                verifier(attendre([&] {
                             return !fenetre.occupe() && porteBloc(QStringLiteral("correcteur")) &&
                                    !porteBloc(QStringLiteral("boutDeFil"));
                         }, 30000),
                         "deux gestes de suite passent tous les deux");

                // « Arreter » pendant la lecture arrete : ce n'est pas une
                // pause.
                QMetaObject::invokeMethod(simulink, "simuler");
                QMetaObject::invokeMethod(simulink, "arreterSimulation");
                // L'etat se lit dans le moteur : le schema affiche peut encore
                // etre celui d'avant.
                verifier(attendre([&] { return !fenetre.occupe(); }, 30000) &&
                             !simulink->enLecture(),
                         "« Arreter » pendant un morceau : la console se libere");
                envoyer(fenetre, QStringLiteral(
                    "etatDuBureau = matlibre_sl_pas('etat', 'modeleDuBureau'); "
                    "assert(~etatDuBureau.actif, 'arretee'); clear etatDuBureau; "
                    "disp('simulation arretee')"));
                verifier(attendre([&] {
                             return !fenetre.occupe() &&
                                    console->toPlainText().contains(
                                        QLatin1String("simulation arretee\n"));
                         }, 20000) && !active() && temps().isEmpty(),
                         "« Arreter » pendant un morceau arrete la simulation");

                // Ctrl+Z sur une simulation en pause l'arrete ; « Simuler » en
                // commence une autre, qui aboutit.
                QMetaObject::invokeMethod(simulink, "pasSuivant");
                verifier(finie() && attendre([&] { return active(); }, 20000), "en pause");
                QMetaObject::invokeMethod(simulink, "surAnnulation");
                verifier(attendre([&] { return !fenetre.occupe() && !active(); }, 20000),
                         "Ctrl+Z arrete la simulation en pause");
                QMetaObject::invokeMethod(simulink, "surRetablissement");

                // Une duree tapee pendant la pause vaut a la reprise.
                QMetaObject::invokeMethod(simulink, "simuler");
                QMetaObject::invokeMethod(simulink, "mettreEnPause");
                verifier(finie() && attendre([&] { return active(); }, 20000),
                         "la simulation d'apres Ctrl+Z avance");
                verifier(attendre([&] {
                             return simulink->statusBar()->currentMessage().startsWith(
                                 QStringLiteral("Simulation en pause à T="));
                         }, 20000),
                         "la barre d'etat dit l'instant de la pause");
                simulink->champDuree()->setText(QStringLiteral("3"));
                QMetaObject::invokeMethod(simulink, "simuler");
                verifier(finie() && attendre([&] { return temps() == QLatin1String("T=3"); }, 20000),
                         "la duree tapee en pause vaut a la reprise : T=3");
                verifier(simulink->schemaAffiche().configuration.value(
                             QStringLiteral("StopTime")) == QLatin1String("3"),
                         "et devient le StopTime du modele");
                simulink->champDuree()->setText(QStringLiteral("10"));

                // Une erreur de mise en place rend la main.
                envoyer(fenetre, QStringLiteral(
                    "pasDuBureau = get_param(modeleDuBureau, 'FixedStep'); modeleDuBureau = "
                    "set_param(modeleDuBureau, 'FixedStep', 'variableAbsente');"));
                verifier(finie(), "un pas donne par une variable absente");
                QMetaObject::invokeMethod(simulink, "simuler");
                verifier(finie() && attendre([&] {
                             return simulink->statusBar()->currentMessage().startsWith(
                                 QStringLiteral("Simulation interrompue"));
                         }, 20000),
                         "« Simuler » dit l'erreur");
                verifier(!simulink->enLecture() && simulink->actionPas()->isEnabled() &&
                             !simulink->actionPause()->isEnabled(),
                         "et rend les commandes");
                envoyer(fenetre, QStringLiteral(
                    "modeleDuBureau = set_param(modeleDuBureau, 'FixedStep', pasDuBureau); "
                    "autreModele = add_block(new_system('autreModele'), 'constant', 'c');"));
                verifier(finie(), "le pas est rendu, un autre modele nait");

                // Choisir un autre modele suspend la lecture : l'autre ne se
                // simule pas de lui-meme, et ses commandes sont libres.
                auto choisir = [&](const QString& nom) {
                    for (int k = 0; k < simulink->listeModeles()->count(); ++k)
                        if (simulink->listeModeles()->item(k)->text() == nom)
                            simulink->listeModeles()->setCurrentRow(k);
                };
                QMetaObject::invokeMethod(simulink, "simuler");
                choisir(QStringLiteral("autreModele"));
                verifier(!simulink->enLecture() && simulink->actionPas()->isEnabled(),
                         "un autre modele choisi : la lecture se suspend");
                verifier(attendre([&] {
                             return !fenetre.occupe() &&
                                    simulink->modeleAffiche() == QLatin1String("autreModele");
                         }, 30000) && !active(),
                         "et l'autre modele ne se simule pas");
                choisir(QStringLiteral("modeleDuBureau"));
                verifier(attendre([&] {
                             return !fenetre.occupe() && active() &&
                                    simulink->modeleAffiche() == QLatin1String("modeleDuBureau");
                         }, 30000) && !simulink->schemaAffiche().simulation.terminee,
                         "le premier attend, en pause");
                QMetaObject::invokeMethod(simulink, "arreterSimulation");
                envoyer(fenetre, QStringLiteral("clear autreModele pasDuBureau"));
                verifier(attendre([&] { return !fenetre.occupe() && !active(); }, 20000),
                         "et s'arrete");

                // Deux clics de suite sur « Pas suivant », sans simulation :
                // le second avance celle que le premier commence.
                QMetaObject::invokeMethod(simulink, "pasSuivant");
                QMetaObject::invokeMethod(simulink, "pasSuivant");
                verifier(finie() && attendre([&] {
                             return temps() == QStringLiteral("T=%1").arg(pas, 0, 'g', 6);
                         }, 20000),
                         "deux clics rapides sur « Pas suivant » font deux pas");
                // « Arreter » entre les deux : le second recommence.
                QMetaObject::invokeMethod(simulink, "pasSuivant");
                QMetaObject::invokeMethod(simulink, "arreterSimulation");
                QMetaObject::invokeMethod(simulink, "pasSuivant");
                verifier(finie() && attendre([&] { return temps() == QLatin1String("T=0"); },
                                             20000),
                         "apres « Arreter », un pas commence une simulation neuve");
                QMetaObject::invokeMethod(simulink, "arreterSimulation");
                verifier(finie(), "la console se libere");

                // La duree de la barre suit le modele meme quand elle a le
                // focus ; seul un texte en cours de frappe reste.
                // Trop etroite, la barre cacherait le champ, qui ne prendrait
                // pas le focus.
                const QSize tailleAvant = simulink->size();
                simulink->resize(2400, tailleAvant.height());
                verifier(attendre([&] {
                             simulink->activateWindow();
                             simulink->champDuree()->setFocus();
                             QCoreApplication::processEvents();
                             return simulink->champDuree()->hasFocus();
                         }),
                         "le champ de la duree a le focus");
                envoyer(fenetre, QStringLiteral(
                    "modeleDuBureau = set_param(modeleDuBureau, 'StopTime', '20');"));
                verifier(finie() && attendre([&] {
                             return simulink->champDuree()->text() == QLatin1String("20");
                         }),
                         "un StopTime change ailleurs se lit dans la barre, focus ou non");
                QKeyEvent un(QEvent::KeyPress, Qt::Key_1, Qt::NoModifier, QStringLiteral("1"));
                simulink->champDuree()->selectAll();
                QCoreApplication::sendEvent(simulink->champDuree(), &un);
                envoyer(fenetre, QStringLiteral(
                    "modeleDuBureau = set_param(modeleDuBureau, 'StopTime', '30');"));
                verifier(finie() && attendre([&] {
                             return simulink->schemaAffiche().configuration.value(
                                        QStringLiteral("StopTime")) == QLatin1String("30");
                         }) && simulink->champDuree()->text() == QLatin1String("1"),
                         "un texte en cours de frappe reste");
                simulink->champDuree()->setModified(false);
                simulink->toile()->setFocus();
                simulink->resize(tailleAvant);
                envoyer(fenetre, QStringLiteral(
                    "modeleDuBureau = set_param(modeleDuBureau, 'StopTime', '10');"));
                verifier(finie() && attendre([&] {
                             return simulink->champDuree()->text() == QLatin1String("10");
                         }),
                         "la duree revient a 10");

                // Le texte riche corrige dans l'editeur garde ses lignes et
                // ses signes.
                envoyer(fenetre, QStringLiteral(
                    "[modeleDuBureau, noteRiche] = matlibre_sl_annotations('ajouter', "
                    "modeleDuBureau, 'note', '<p>Gain &lt; 2</p><p>Phase &gt; 45</p>', "
                    "'Interpreter', 'rich'); clear noteRiche"));
                auto note = [&] {
                    const auto& a = simulink->schemaAffiche().annotations;
                    return a.isEmpty() ? QString() : a.last().texte;
                };
                verifier(finie() && attendre([&] {
                             return note() == QLatin1String("Gain < 2\nPhase > 45");
                         }),
                         "le texte riche se lit");
                if (!note().isEmpty()) {
                    const int id = simulink->schemaAffiche().annotations.last().id;
                    QMetaObject::invokeMethod(
                        simulink, "editerAnnotation", Q_ARG(int, id),
                        Q_ARG(QString, QStringLiteral("Gain < 2\nPhases > 45")));
                    verifier(finie() && attendre([&] {
                                 return note() == QLatin1String("Gain < 2\nPhases > 45");
                             }, 5000),
                             "une lettre corrigee, le reste demeure");
                    QMetaObject::invokeMethod(simulink, "retirerAnnotation", Q_ARG(int, id));
                    verifier(finie(), "la note s'en va");
                }

                // Un point d'arret dans une fonction que lance un rappel du
                // modele : « Simuler » reprend avec « Continuer » et va
                // jusqu'au bout.
                auto ecrireFichier = [](const QString& nom, const char* texte) {
                    QFile f(QDir::current().filePath(nom));
                    if (f.open(QIODevice::WriteOnly)) f.write(texte);
                };
                ecrireFichier(QStringLiteral("piegeFonction.m"),
                              "function piegeFonction\nlocale = 1;\nlocale = 2; "
                              "%#ok<NASGU>\nend\n");
                envoyer(fenetre, QStringLiteral(
                    "modeleDuBureau = set_param(modeleDuBureau, 'InitFcn', 'piegeFonction'); "
                    "dbstop('in', 'piegeFonction', 'at', 2)"));
                verifier(finie(), "un point d'arret dans un rappel");
                QMetaObject::invokeMethod(simulink, "simuler");
                verifier(attendre([&] { return fenetre.enPause(); }, 20000),
                         "le calcul s'arrete dans le rappel");
                for (int k = 0; k < 20; ++k) QCoreApplication::processEvents();
                verifier(simulink->enLecture() && simulink->listeModeles()->currentItem() &&
                             simulink->listeModeles()->currentItem()->text() ==
                                 QLatin1String("modeleDuBureau"),
                         "le modele reste choisi, et la lecture attend");
                QMetaObject::invokeMethod(&fenetre, "continuerExecution");
                verifier(attendre([&] { return !fenetre.enPause(); }, 20000) && finie() &&
                             attendre([&] { return temps() == QLatin1String("T=10"); }, 20000),
                         "« Continuer » : la simulation va jusqu'au bout");
                envoyer(fenetre, QStringLiteral(
                    "dbclear all, modeleDuBureau = set_param(modeleDuBureau, 'InitFcn', '');"));
                verifier(finie(), "le rappel est retire");

                // Un geste fait avant le point d'arret, un autre pendant :
                // ils passent dans l'ordre, a la reprise.
                ecrireFichier(QStringLiteral("piegeScript.m"),
                              "pause(0.5);\npieges = 1;\n");
                envoyer(fenetre, QStringLiteral("dbstop('in', 'piegeScript', 'at', 2)"));
                verifier(finie(), "un point d'arret dans un script");
                envoyer(fenetre, QStringLiteral("piegeScript"));
                QMetaObject::invokeMethod(simulink, "renommerBloc",
                                          Q_ARG(QString, QStringLiteral("correcteur")),
                                          Q_ARG(QString, QStringLiteral("milieu")));
                verifier(attendre([&] { return fenetre.enPause(); }, 20000),
                         "le script s'arrete");
                QMetaObject::invokeMethod(simulink, "renommerBloc",
                                          Q_ARG(QString, QStringLiteral("milieu")),
                                          Q_ARG(QString, QStringLiteral("dernier")));
                QMetaObject::invokeMethod(simulink, "renommerBloc",
                                          Q_ARG(QString, QStringLiteral("dernier")),
                                          Q_ARG(QString, QStringLiteral("tout dernier")));
                for (int k = 0; k < 20; ++k) QCoreApplication::processEvents();
                QMetaObject::invokeMethod(&fenetre, "continuerExecution");
                verifier(attendre([&] {
                             return !fenetre.enPause() && !fenetre.occupe() &&
                                    porteBloc(QStringLiteral("tout dernier"));
                         }, 20000),
                         "trois gestes autour d'un point d'arret passent dans l'ordre");
                QMetaObject::invokeMethod(simulink, "renommerBloc",
                                          Q_ARG(QString, QStringLiteral("tout dernier")),
                                          Q_ARG(QString, QStringLiteral("correcteur")));
                envoyer(fenetre, QStringLiteral("dbclear all, clear pieges"));
                verifier(attendre([&] {
                             return !fenetre.occupe() && porteBloc(QStringLiteral("correcteur"));
                         }, 20000),
                         "et le bloc retrouve son nom");

                // Le meme arret dans le rappel d'un bouton : aucune commande
                // n'occupe alors la console. Les gestes attendent aussi, et
                // passent un par un quand le rappel finit.
                auto leBouton = [&]() -> QPushButton* {
                    for (QPushButton* b : fenetre.findChildren<QPushButton*>())
                        if (b->text() == QLatin1String("Pieger")) return b;
                    return nullptr;
                };
                envoyer(fenetre, QStringLiteral(
                    "fpiege = figure(41); uicontrol(fpiege, 'String', 'Pieger', 'Callback', "
                    "@(varargin) piegeFonction); dbstop('in', 'piegeFonction', 'at', 2)"));
                verifier(finie() && attendre([&] {
                             return leBouton() != nullptr;
                         }),
                         "un bouton dont le rappel a un point d'arret");
                if (QPushButton* piege = leBouton()) piege->click();
                verifier(attendre([&] { return fenetre.enPause(); }, 20000),
                         "le rappel du bouton s'arrete");
                QMetaObject::invokeMethod(simulink, "renommerBloc",
                                          Q_ARG(QString, QStringLiteral("correcteur")),
                                          Q_ARG(QString, QStringLiteral("milieu")));
                QMetaObject::invokeMethod(simulink, "renommerBloc",
                                          Q_ARG(QString, QStringLiteral("milieu")),
                                          Q_ARG(QString, QStringLiteral("dernier")));
                for (int k = 0; k < 20; ++k) QCoreApplication::processEvents();
                QMetaObject::invokeMethod(&fenetre, "continuerExecution");
                verifier(attendre([&] {
                             return !fenetre.enPause() && !fenetre.occupe() &&
                                    porteBloc(QStringLiteral("dernier"));
                         }, 20000),
                         "deux gestes a l'arret d'un rappel passent dans l'ordre");
                QMetaObject::invokeMethod(simulink, "renommerBloc",
                                          Q_ARG(QString, QStringLiteral("dernier")),
                                          Q_ARG(QString, QStringLiteral("correcteur")));
                envoyer(fenetre, QStringLiteral("dbclear all, close(fpiege), clear fpiege"));
                verifier(attendre([&] {
                             return !fenetre.occupe() && porteBloc(QStringLiteral("correcteur"));
                         }, 20000),
                         "et le bloc retrouve encore son nom");
                QFile::remove(QDir::current().filePath(QStringLiteral("piegeFonction.m")));
                QFile::remove(QDir::current().filePath(QStringLiteral("piegeScript.m")));
                for (FenetreFigure* f : fenetre.findChildren<FenetreFigure*>())
                    if (f->isVisible() && f->windowTitle().endsWith(QLatin1String("oscillo")))
                        f->close();
                QCoreApplication::processEvents();
            }

            // Ctrl+E : les parametres de configuration. La boite montre
            // les reglages du modele, et ce qu'on y change part en un seul
            // SET_PARAM.
            {
                verifier(simulink->actionConfiguration() != nullptr &&
                             simulink->actionConfiguration()->shortcut() ==
                                 QKeySequence(QStringLiteral("Ctrl+E")),
                         "la configuration s'ouvre par Ctrl+E");
                QMap<QString, QString> valeurs;
                valeurs.insert(QStringLiteral("StartTime"), QStringLiteral("0"));
                valeurs.insert(QStringLiteral("StopTime"), QStringLiteral("10"));
                valeurs.insert(QStringLiteral("SolverType"), QStringLiteral("Fixed-step"));
                valeurs.insert(QStringLiteral("Solver"), QStringLiteral("ode1"));
                valeurs.insert(QStringLiteral("FixedStep"), QStringLiteral("0.01"));
                valeurs.insert(QStringLiteral("AlgebraicLoopMsg"), QStringLiteral("warning"));
                DialogueConfiguration boite(QStringLiteral("m"), valeurs,
                                            {QStringLiteral("ode1"), QStringLiteral("ode4")},
                                            {});
                verifier(boite.changements().isEmpty(), "sans rien toucher, rien ne part");
                verifier(boite.choixSolveur()->currentText() == QLatin1String("ode1"),
                         "la boite montre le solveur du modele");
                verifier(boite.champ(QStringLiteral("FixedStep"))->isEnabled() &&
                             !boite.champ(QStringLiteral("RelTol"))->isEnabled(),
                         "a pas fixe, le pas se regle et les tolerances non");
                boite.choixSolveur()->setCurrentIndex(
                    boite.choixSolveur()->findText(QStringLiteral("ode4")));
                boite.champ(QStringLiteral("StopTime"))->setText(QStringLiteral("5"));
                boite.liste(QStringLiteral("AlgebraicLoopMsg"))
                    ->setCurrentIndex(boite.liste(QStringLiteral("AlgebraicLoopMsg"))
                                          ->findText(QStringLiteral("error")));
                const auto changes = boite.changements();
                QStringList noms;
                for (const auto& c : changes) noms << c.first;
                verifier(noms == QStringList({QStringLiteral("StopTime"),
                                              QStringLiteral("Solver"),
                                              QStringLiteral("AlgebraicLoopMsg")}),
                         "les reglages touches ressortent, et eux seuls, dans l'ordre des volets");
                verifier(boite.volets()->count() == 3,
                         "trois volets : solveur, import/export des donnees, diagnostics");
            }
            {
                // Le pas variable : le type change la liste des solveurs et
                // les options qui valent — les tolerances, non le pas fixe.
                QMap<QString, QString> valeurs;
                valeurs.insert(QStringLiteral("SolverType"), QStringLiteral("Fixed-step"));
                valeurs.insert(QStringLiteral("Solver"), QStringLiteral("ode4"));
                valeurs.insert(QStringLiteral("RelTol"), QStringLiteral("0.001"));
                DialogueConfiguration boite(
                    QStringLiteral("m"), valeurs,
                    {QStringLiteral("ode1"), QStringLiteral("ode4")},
                    {QStringLiteral("ode45"), QStringLiteral("ode23"), QStringLiteral("ode23s")});
                boite.choixType()->setCurrentIndex(
                    boite.choixType()->findText(QStringLiteral("Variable-step")));
                verifier(boite.choixSolveur()->findText(QStringLiteral("ode45")) >= 0 &&
                             boite.choixSolveur()->findText(QStringLiteral("ode4")) < 0,
                         "a pas variable, la liste offre ode45 et plus ode4");
                verifier(!boite.champ(QStringLiteral("FixedStep"))->isEnabled() &&
                             boite.champ(QStringLiteral("RelTol"))->isEnabled() &&
                             boite.champ(QStringLiteral("MaxStep"))->isEnabled(),
                         "a pas variable, les tolerances se reglent et le pas fixe non");
                boite.choixSolveur()->setCurrentIndex(
                    boite.choixSolveur()->findText(QStringLiteral("ode23s")));
                boite.champ(QStringLiteral("RelTol"))->setText(QStringLiteral("1e-6"));
                QStringList noms;
                for (const auto& c : boite.changements()) noms << c.first;
                verifier(noms == QStringList({QStringLiteral("SolverType"),
                                              QStringLiteral("Solver"),
                                              QStringLiteral("RelTol")}),
                         "le type, le solveur et la tolerance ressortent ensemble");
            }
            {
                // Les options propres a un solveur ne se reglent que lui
                // choisi : l'ordre maximal d'ode15s, l'extrapolation
                // d'ode14x, les iterations de Newton d'ode14x et d'ode1be.
                QMap<QString, QString> valeurs;
                valeurs.insert(QStringLiteral("SolverType"), QStringLiteral("Variable-step"));
                valeurs.insert(QStringLiteral("Solver"), QStringLiteral("ode45"));
                valeurs.insert(QStringLiteral("MaxOrder"), QStringLiteral("5"));
                valeurs.insert(QStringLiteral("ExtrapolationOrder"), QStringLiteral("4"));
                valeurs.insert(QStringLiteral("NumberNewtonIterations"), QStringLiteral("1"));
                DialogueConfiguration boite(
                    QStringLiteral("m"), valeurs,
                    {QStringLiteral("ode4"), QStringLiteral("ode14x"), QStringLiteral("ode1be")},
                    {QStringLiteral("ode45"), QStringLiteral("ode15s")});
                verifier(!boite.champ(QStringLiteral("MaxOrder"))->isEnabled() &&
                             !boite.champ(QStringLiteral("ExtrapolationOrder"))->isEnabled(),
                         "avec ode45, ni l'ordre maximal ni l'extrapolation ne se reglent");
                boite.choixSolveur()->setCurrentIndex(
                    boite.choixSolveur()->findText(QStringLiteral("ode15s")));
                verifier(boite.champ(QStringLiteral("MaxOrder"))->isEnabled(),
                         "ode15s choisi, son ordre maximal se regle");
                boite.champ(QStringLiteral("MaxOrder"))->setText(QStringLiteral("2"));
                boite.choixType()->setCurrentIndex(
                    boite.choixType()->findText(QStringLiteral("Fixed-step")));
                boite.choixSolveur()->setCurrentIndex(
                    boite.choixSolveur()->findText(QStringLiteral("ode14x")));
                verifier(!boite.champ(QStringLiteral("MaxOrder"))->isEnabled() &&
                             boite.champ(QStringLiteral("ExtrapolationOrder"))->isEnabled() &&
                             boite.champ(QStringLiteral("NumberNewtonIterations"))->isEnabled(),
                         "ode14x choisi, l'extrapolation et les iterations se reglent");
                boite.choixSolveur()->setCurrentIndex(
                    boite.choixSolveur()->findText(QStringLiteral("ode1be")));
                verifier(!boite.champ(QStringLiteral("ExtrapolationOrder"))->isEnabled() &&
                             boite.champ(QStringLiteral("NumberNewtonIterations"))->isEnabled(),
                         "ode1be choisi, les iterations seules");
                QStringList noms;
                for (const auto& c : boite.changements()) noms << c.first;
                verifier(noms.contains(QStringLiteral("MaxOrder")) &&
                             noms.contains(QStringLiteral("Solver")),
                         "l'ordre maximal change ressort avec le solveur");
            }
            {
                // Le reste du volet Solveur de Simulink : la tolerance
                // absolue a l'echelle, la tolerance en temps des passages
                // par zero et la preservation de la forme a pas variable ;
                // le jacobien et la remise des solveurs implicites ; la
                // contrainte des periodes a pas fixe, et sa liste quand
                // elle est imposee.
                QMap<QString, QString> valeurs;
                valeurs.insert(QStringLiteral("SolverType"), QStringLiteral("Variable-step"));
                valeurs.insert(QStringLiteral("Solver"), QStringLiteral("ode45"));
                valeurs.insert(QStringLiteral("AutoScaleAbsTol"), QStringLiteral("on"));
                valeurs.insert(QStringLiteral("ConsecutiveZCsStepRelTol"),
                               QStringLiteral("10*128*eps"));
                valeurs.insert(QStringLiteral("SampleTimeConstraint"),
                               QStringLiteral("Unconstrained"));
                valeurs.insert(QStringLiteral("SampleTimeProperty"), QStringLiteral("[]"));
                DialogueConfiguration boite(
                    QStringLiteral("m"), valeurs, {QStringLiteral("ode4"), QStringLiteral("ode14x")},
                    {QStringLiteral("ode45"), QStringLiteral("ode15s"), QStringLiteral("ode23s")});
                verifier(boite.liste(QStringLiteral("AutoScaleAbsTol"))->isEnabled() &&
                             boite.liste(QStringLiteral("ShapePreserveControl"))->isEnabled() &&
                             boite.champ(QStringLiteral("ConsecutiveZCsStepRelTol"))->isEnabled() &&
                             !boite.liste(QStringLiteral("SampleTimeConstraint"))->isEnabled(),
                         "a pas variable : l'echelle de la tolerance et la tolerance en "
                         "temps se reglent, la contrainte des periodes non");
                verifier(!boite.liste(QStringLiteral("SolverJacobianMethodControl"))->isEnabled() &&
                             !boite.liste(QStringLiteral("SolverResetMethod"))->isEnabled(),
                         "ode45, explicite, n'a ni jacobien ni remise a regler");
                boite.choixSolveur()->setCurrentIndex(
                    boite.choixSolveur()->findText(QStringLiteral("ode15s")));
                verifier(boite.liste(QStringLiteral("SolverJacobianMethodControl"))->isEnabled() &&
                             boite.liste(QStringLiteral("SolverResetMethod"))->isEnabled(),
                         "ode15s choisi, son jacobien et sa remise se reglent");
                boite.choixSolveur()->setCurrentIndex(
                    boite.choixSolveur()->findText(QStringLiteral("ode23s")));
                verifier(boite.liste(QStringLiteral("SolverJacobianMethodControl"))->isEnabled() &&
                             !boite.liste(QStringLiteral("SolverResetMethod"))->isEnabled(),
                         "ode23s : le jacobien, sans remise");
                boite.liste(QStringLiteral("AutoScaleAbsTol"))
                    ->setCurrentIndex(boite.liste(QStringLiteral("AutoScaleAbsTol"))
                                          ->findText(QStringLiteral("off")));
                boite.choixType()->setCurrentIndex(
                    boite.choixType()->findText(QStringLiteral("Fixed-step")));
                verifier(boite.liste(QStringLiteral("SampleTimeConstraint"))->isEnabled() &&
                             !boite.champ(QStringLiteral("SampleTimeProperty"))->isEnabled() &&
                             !boite.liste(QStringLiteral("AutoScaleAbsTol"))->isEnabled(),
                         "a pas fixe : la contrainte des periodes se regle, sa liste pas "
                         "encore");
                boite.liste(QStringLiteral("SampleTimeConstraint"))
                    ->setCurrentIndex(boite.liste(QStringLiteral("SampleTimeConstraint"))
                                          ->findText(QStringLiteral("Specified")));
                verifier(boite.champ(QStringLiteral("SampleTimeProperty"))->isEnabled(),
                         "la contrainte Specified ouvre la liste des periodes imposees");
                boite.champ(QStringLiteral("SampleTimeProperty"))
                    ->setText(QStringLiteral("struct('SamplePeriod', {0.1, 0.2})"));
                QStringList noms;
                for (const auto& c : boite.changements()) noms << c.first;
                verifier(noms.contains(QStringLiteral("AutoScaleAbsTol")) &&
                             noms.contains(QStringLiteral("SampleTimeConstraint")) &&
                             noms.contains(QStringLiteral("SampleTimeProperty")) &&
                             !noms.contains(QStringLiteral("ConsecutiveZCsStepRelTol")),
                         "les reglages touches ressortent, et eux seuls");
            }
            {
                // odeN et daessc : la methode d'integration d'odeN ne se
                // regle qu'odeN choisi ; l'ordre maximal vaut pour daessc
                // comme pour ode15s.
                QMap<QString, QString> valeurs;
                valeurs.insert(QStringLiteral("SolverType"), QStringLiteral("Fixed-step"));
                valeurs.insert(QStringLiteral("Solver"), QStringLiteral("ode3"));
                valeurs.insert(QStringLiteral("ODENIntegrationMethod"), QStringLiteral("ode3"));
                valeurs.insert(QStringLiteral("MaxOrder"), QStringLiteral("5"));
                DialogueConfiguration boite(
                    QStringLiteral("m"), valeurs, {QStringLiteral("ode3"), QStringLiteral("odeN")},
                    {QStringLiteral("ode15s"), QStringLiteral("daessc")});
                QComboBox* methode = boite.liste(QStringLiteral("ODENIntegrationMethod"));
                verifier(methode && !methode->isEnabled() &&
                             methode->currentText() == QLatin1String("ode3"),
                         "la methode d'odeN s'affiche, et ne se regle pas avec ode3");
                boite.choixSolveur()->setCurrentIndex(
                    boite.choixSolveur()->findText(QStringLiteral("odeN")));
                verifier(methode && methode->isEnabled(), "odeN choisi, sa methode se regle");
                if (methode) methode->setCurrentIndex(methode->findText(QStringLiteral("ode5")));
                QStringList noms;
                for (const auto& c : boite.changements())
                    noms << c.first + QLatin1Char('=') + c.second;
                verifier(noms == QStringList({QStringLiteral("Solver=odeN"),
                                              QStringLiteral("ODENIntegrationMethod=ode5")}),
                         "odeN et sa methode ressortent ensemble");
                boite.choixType()->setCurrentIndex(
                    boite.choixType()->findText(QStringLiteral("Variable-step")));
                boite.choixSolveur()->setCurrentIndex(
                    boite.choixSolveur()->findText(QStringLiteral("daessc")));
                verifier(methode && !methode->isEnabled() &&
                             boite.champ(QStringLiteral("MaxOrder"))->isEnabled(),
                         "daessc choisi, son ordre maximal se regle, la methode d'odeN non");
            }
            {
                // Le journal des memoires partagees, comme celui des
                // signaux : son nom ne se regle que DSMLogging a « on ».
                QMap<QString, QString> valeurs;
                valeurs.insert(QStringLiteral("SolverType"), QStringLiteral("Fixed-step"));
                valeurs.insert(QStringLiteral("Solver"), QStringLiteral("ode4"));
                valeurs.insert(QStringLiteral("DSMLogging"), QStringLiteral("off"));
                valeurs.insert(QStringLiteral("DSMLoggingName"), QStringLiteral("dsmout"));
                DialogueConfiguration boite(QStringLiteral("m"), valeurs,
                                            {QStringLiteral("ode4")}, {QStringLiteral("ode45")});
                verifier(boite.liste(QStringLiteral("DSMLogging")) &&
                             !boite.champ(QStringLiteral("DSMLoggingName"))->isEnabled(),
                         "le journal des memoires eteint, son nom ne se regle pas");
                QComboBox* memoires = boite.liste(QStringLiteral("DSMLogging"));
                memoires->setCurrentIndex(memoires->findText(QStringLiteral("on")));
                verifier(boite.champ(QStringLiteral("DSMLoggingName"))->isEnabled(),
                         "le journal des memoires allume, son nom se regle");
                boite.champ(QStringLiteral("DSMLoggingName"))->setText(QStringLiteral("ecrits"));
                QStringList noms;
                for (const auto& c : boite.changements())
                    noms << c.first + QLatin1Char('=') + c.second;
                verifier(noms == QStringList({QStringLiteral("DSMLogging=on"),
                                              QStringLiteral("DSMLoggingName=ecrits")}),
                         "le journal des memoires ressort en deux reglages");
            }
            {
                // Le volet des donnees : un nom ne se regle que son
                // interrupteur a « on » ; les options de sortie ne valent
                // qu'a pas variable, le facteur d'affinage pour
                // RefineOutputTimes, les instants pour les deux autres.
                QMap<QString, QString> valeurs;
                valeurs.insert(QStringLiteral("SolverType"), QStringLiteral("Fixed-step"));
                valeurs.insert(QStringLiteral("Solver"), QStringLiteral("ode4"));
                valeurs.insert(QStringLiteral("SaveTime"), QStringLiteral("on"));
                valeurs.insert(QStringLiteral("TimeSaveName"), QStringLiteral("tout"));
                valeurs.insert(QStringLiteral("SaveState"), QStringLiteral("off"));
                valeurs.insert(QStringLiteral("StateSaveName"), QStringLiteral("xout"));
                valeurs.insert(QStringLiteral("LimitDataPoints"), QStringLiteral("off"));
                valeurs.insert(QStringLiteral("MaxDataPoints"), QStringLiteral("1000"));
                valeurs.insert(QStringLiteral("Decimation"), QStringLiteral("1"));
                valeurs.insert(QStringLiteral("OutputOption"),
                               QStringLiteral("RefineOutputTimes"));
                valeurs.insert(QStringLiteral("Refine"), QStringLiteral("1"));
                valeurs.insert(QStringLiteral("OutputTimes"), QStringLiteral("[]"));
                DialogueConfiguration boite(QStringLiteral("m"), valeurs,
                                            {QStringLiteral("ode4")}, {QStringLiteral("ode45")});
                verifier(boite.volets()->item(1)->text() ==
                             QStringLiteral("Import/Export des données"),
                         "le deuxieme volet est celui des donnees, comme dans Simulink");
                verifier(boite.changements().isEmpty(), "le volet des donnees ne change rien seul");
                verifier(boite.champ(QStringLiteral("TimeSaveName"))->isEnabled() &&
                             !boite.champ(QStringLiteral("StateSaveName"))->isEnabled() &&
                             !boite.champ(QStringLiteral("MaxDataPoints"))->isEnabled(),
                         "un nom ne se regle que son interrupteur a on");
                QComboBox* etatFinal = boite.liste(QStringLiteral("SaveFinalState"));
                verifier(!boite.liste(QStringLiteral("SaveOperatingPoint"))->isEnabled(),
                         "l'etat de fonctionnement ne se regle que l'etat final releve");
                etatFinal->setCurrentIndex(etatFinal->findText(QStringLiteral("on")));
                verifier(boite.liste(QStringLiteral("SaveOperatingPoint"))->isEnabled(),
                         "l'etat final releve, l'etat de fonctionnement se regle");
                etatFinal->setCurrentIndex(etatFinal->findText(QStringLiteral("off")));
                verifier(!boite.liste(QStringLiteral("OutputOption"))->isEnabled() &&
                             !boite.champ(QStringLiteral("Refine"))->isEnabled() &&
                             !boite.champ(QStringLiteral("OutputTimes"))->isEnabled(),
                         "a pas fixe, les options de sortie ne valent pas");
                QComboBox* etats = boite.liste(QStringLiteral("SaveState"));
                etats->setCurrentIndex(etats->findText(QStringLiteral("on")));
                verifier(boite.champ(QStringLiteral("StateSaveName"))->isEnabled(),
                         "les etats releves, leur nom se regle");
                boite.champ(QStringLiteral("StateSaveName"))->setText(QStringLiteral("etats"));
                boite.choixType()->setCurrentIndex(
                    boite.choixType()->findText(QStringLiteral("Variable-step")));
                QComboBox* options = boite.liste(QStringLiteral("OutputOption"));
                verifier(options->isEnabled() &&
                             boite.champ(QStringLiteral("Refine"))->isEnabled() &&
                             !boite.champ(QStringLiteral("OutputTimes"))->isEnabled(),
                         "a pas variable, RefineOutputTimes : le facteur d'affinage se regle");
                options->setCurrentIndex(
                    options->findText(QStringLiteral("SpecifiedOutputTimes")));
                verifier(!boite.champ(QStringLiteral("Refine"))->isEnabled() &&
                             boite.champ(QStringLiteral("OutputTimes"))->isEnabled(),
                         "SpecifiedOutputTimes : les instants se reglent, l'affinage non");
                boite.champ(QStringLiteral("OutputTimes"))->setText(QStringLiteral("[0.5 1]"));
                QStringList noms;
                for (const auto& c : boite.changements())
                    noms << c.first + QLatin1Char('=') + c.second;
                verifier(noms == QStringList({QStringLiteral("SolverType=Variable-step"),
                                              QStringLiteral("Solver=ode45"),
                                              QStringLiteral("SaveState=on"),
                                              QStringLiteral("StateSaveName=etats"),
                                              QStringLiteral("OutputOption=SpecifiedOutputTimes"),
                                              QStringLiteral("OutputTimes=[0.5 1]")}),
                         "les reglages des donnees ressortent, dans l'ordre des volets");
            }
            {
                // Les diagnostics du solveur ne valent qu'a pas variable ;
                // ceux des donnees toujours.
                QMap<QString, QString> valeurs;
                valeurs.insert(QStringLiteral("SolverType"), QStringLiteral("Fixed-step"));
                valeurs.insert(QStringLiteral("Solver"), QStringLiteral("ode4"));
                valeurs.insert(QStringLiteral("MaxConsecutiveZCs"), QStringLiteral("1000"));
                valeurs.insert(QStringLiteral("MaxConsecutiveZCsMsg"), QStringLiteral("error"));
                valeurs.insert(QStringLiteral("SignalInfNanChecking"), QStringLiteral("none"));
                valeurs.insert(QStringLiteral("IntegerOverflowMsg"), QStringLiteral("warning"));
                DialogueConfiguration boite(QStringLiteral("m"), valeurs,
                                            {QStringLiteral("ode4")}, {QStringLiteral("ode45")});
                verifier(!boite.champ(QStringLiteral("MaxConsecutiveZCs"))->isEnabled() &&
                             !boite.liste(QStringLiteral("MaxConsecutiveZCsMsg"))->isEnabled() &&
                             !boite.liste(QStringLiteral("ZeroCrossAlgorithm"))->isEnabled() &&
                             boite.liste(QStringLiteral("EnableMultiTasking"))->isEnabled() &&
                             boite.liste(QStringLiteral("MultiTaskRateTransMsg")) != nullptr &&
                             boite.liste(QStringLiteral("InheritedTsInSrcMsg")) != nullptr &&
                             boite.liste(QStringLiteral("SigSpecEnsureSampleTimeMsg")) !=
                                 nullptr &&
                             boite.liste(QStringLiteral("WriteAfterWriteMsg")) != nullptr &&
                             boite.liste(QStringLiteral("BusObjectLabelMismatch")) != nullptr &&
                             boite.liste(QStringLiteral("ParameterOverflowMsg"))->isEnabled() &&
                             boite.liste(QStringLiteral("ParameterPrecisionLossMsg")) != nullptr &&
                             boite.liste(QStringLiteral("SignalInfNanChecking"))->isEnabled() &&
                             boite.liste(QStringLiteral("SignalRangeChecking"))->isEnabled(),
                         "a pas fixe, les diagnostics du solveur ne valent pas, ceux des "
                         "donnees si");
                verifier(boite.liste(QStringLiteral("IntegerOverflowMsg"))->currentText() ==
                             QLatin1String("warning"),
                         "le repli des entiers s'affiche a son reglage");
                boite.choixType()->setCurrentIndex(
                    boite.choixType()->findText(QStringLiteral("Variable-step")));
                verifier(boite.champ(QStringLiteral("MaxConsecutiveZCs"))->isEnabled() &&
                             boite.liste(QStringLiteral("MaxConsecutiveZCsMsg"))->isEnabled() &&
                             boite.liste(QStringLiteral("ZeroCrossAlgorithm"))->isEnabled() &&
                             !boite.liste(QStringLiteral("EnableMultiTasking"))->isEnabled() &&
                             boite.champ(QStringLiteral("ZcThreshold"))->isEnabled(),
                         "a pas variable, les passages par zero de suite se reglent");
                QComboBox* infini = boite.liste(QStringLiteral("SignalInfNanChecking"));
                infini->setCurrentIndex(infini->findText(QStringLiteral("error")));
                boite.champ(QStringLiteral("MaxConsecutiveZCs"))->setText(QStringLiteral("50"));
                QStringList noms;
                for (const auto& c : boite.changements())
                    noms << c.first + QLatin1Char('=') + c.second;
                verifier(noms == QStringList({QStringLiteral("SolverType=Variable-step"),
                                              QStringLiteral("Solver=ode45"),
                                              QStringLiteral("MaxConsecutiveZCs=50"),
                                              QStringLiteral("SignalInfNanChecking=error")}),
                         "les diagnostics changes ressortent, dans l'ordre des volets");
            }
            verifier(simulink->choixSolveur()->findText(QStringLiteral("ode45")) >= 0,
                     "la barre offre aussi les solveurs a pas variable");
            {
                // Le chemin entier : Ctrl+E, la boite, la commande.
                QStringList commandesConfig;
                QMetaObject::Connection lienConfig = QObject::connect(
                    simulink, &FenetreSimulink::commandeDemandee,
                    [&commandesConfig](const QString& c) { commandesConfig << c; });
                QTimer::singleShot(0, [&] {
                    auto* ouverte = simulink->findChild<DialogueConfiguration*>(
                        QStringLiteral("dialogueConfiguration"));
                    if (!ouverte) return;
                    ouverte->champ(QStringLiteral("StopTime"))->setText(QStringLiteral("4"));
                    ouverte->choixSolveur()->setCurrentIndex(
                        ouverte->choixSolveur()->findText(QStringLiteral("ode1")));
                    ouverte->accept();
                });
                QMetaObject::invokeMethod(simulink, "ouvrirConfiguration");
                QCoreApplication::processEvents();
                QObject::disconnect(lienConfig);
                verifier(commandesConfig.size() == 1 &&
                             commandesConfig.first().contains(QLatin1String(
                                 "modeleDuBureau = set_param(modeleDuBureau, 'StopTime', "
                                 "'4', 'Solver', 'ode1');")),
                         "la boite part en un seul SET_PARAM");
                verifier(attendre([&] { return !fenetre.occupe(); }, 30000),
                         "et la commande passe");
                verifier(attendre([&] {
                             return simulink->champDuree()->text() == QLatin1String("4");
                         }, 20000),
                         "la duree de la barre suit le StopTime du modele");
                // On remet la duree d'origine, pour la suite du test.
                envoyer(fenetre, QStringLiteral(
                    "modeleDuBureau = set_param(modeleDuBureau, 'StopTime', 10);"));
                verifier(attendre([&] { return !fenetre.occupe(); }, 30000) &&
                             attendre([&] {
                                 return simulink->champDuree()->text() == QLatin1String("10");
                             }, 20000),
                         "et elle revient avec lui");
            }
            // « Enregistrer », « Generer le .m » et « Ouvrir » demandent
            // un fichier avant d'agir : les invoquer ici ouvrirait une
            // boite modale qui ne se refermerait jamais. Ce qu'ils font
            // une fois le fichier choisi est eprouve plus haut, par
            // ENREGISTRERVERS, GENERERVERS et OUVRIRDEPUIS ; ce qui reste
            // a verifier, c'est que la barre les expose et qu'ils sont
            // offerts des qu'un modele est choisi.
            QStringList titresBarre;
            for (QToolBar* barre : simulink->findChildren<QToolBar*>())
                for (QAction* action : barre->actions())
                    if (action->isEnabled()) titresBarre << action->text();
            verifier(titresBarre.contains(QString::fromUtf8("Enregistrer")) &&
                         titresBarre.contains(QString::fromUtf8("Générer le .m")) &&
                         titresBarre.contains(QString::fromUtf8("Ouvrir")),
                     "la barre offre l'aller, le programme et le retour");
            envoyer(fenetre, QStringLiteral("clear modeleDuBureau pasUnModele; close all"));
            verifier(attendre([&] { return !fenetre.occupe(); }), "le bureau est rendu net");
            QCoreApplication::processEvents();
            bool subsiste = false;
            for (int k = 0; k < simulink->listeModeles()->count(); ++k)
                if (simulink->listeModeles()->item(k)->text() ==
                    QLatin1String("modeleDuBureau"))
                    subsiste = true;
            verifier(!subsiste,
                     "efface de l'espace de travail, le modele quitte la liste");

            // --- descendre dans un sous-systeme --------------------
            //
            // Un sous-systeme n'est pas un bloc qu'on regle : c'est un
            // schema qu'on ouvre. Le double-clic y descend, la barre en
            // remonte, et ce qu'on modifie dedans revient s'y poser --
            // en une seule commande, sans quoi la console en perdrait
            // la moitie.
            envoyer(fenetre, QStringLiteral(
                "sousBureau = add_block(new_system('sousBureau'), 'inport', 'e', "
                "'Port', 1); "
                "sousBureau = add_block(sousBureau, 'gain', 'interne', 'Gain', 2); "
                "sousBureau = add_block(sousBureau, 'outport', 's', 'Port', 1); "
                "sousBureau = add_line(add_line(sousBureau, 'e', 'interne'), "
                "'interne', 's'); "
                "modeleEmboite = add_block(new_system('modeleEmboite'), 'constant', "
                "'source', 'Value', 4); "
                "modeleEmboite = add_block(modeleEmboite, 'subsystem', 'boite', "
                "'Model', sousBureau); "
                "modeleEmboite = add_block(modeleEmboite, 'scope', 'oscillo'); "
                "modeleEmboite = add_line(modeleEmboite, 'source', 'boite', 1); "
                "modeleEmboite = add_line(modeleEmboite, 'boite', 'oscillo'); "
                "clear sousBureau"));
            verifier(attendre([&] { return !fenetre.occupe(); }, 20000),
                     "le modele a sous-systeme est cree");
            for (int k = 0; k < simulink->listeModeles()->count(); ++k)
                if (simulink->listeModeles()->item(k)->text() ==
                    QLatin1String("modeleEmboite"))
                    simulink->listeModeles()->setCurrentRow(k);
            verifier(attendre([&] {
                         QCoreApplication::processEvents();
                         return simulink->modeleAffiche() ==
                                    QLatin1String("modeleEmboite") &&
                                compter(QStringLiteral("Blocs")) == 3;
                     }, 20000),
                     "la toile montre le sous-systeme comme un bloc, non son contenu");
            verifier(simulink->cheminOuvert().isEmpty(),
                     "et l'on est en surface");

            // Le double-clic descend.
            QMetaObject::invokeMethod(simulink, "surBlocOuvert",
                                      Q_ARG(QString, QStringLiteral("boite")));
            QCoreApplication::processEvents();
            verifier(simulink->cheminOuvert() == QLatin1String("boite"),
                     "un double-clic sur le sous-systeme y descend");
            verifier(simulink->ancreAffichee() ==
                         QLatin1String("modeleEmboite/boite"),
                     "et le schema demande porte le chemin");
            verifier(attendre([&] {
                         QCoreApplication::processEvents();
                         return simulink->modeleAffiche() ==
                                    QLatin1String("modeleEmboite/boite") &&
                                compter(QStringLiteral("Blocs")) == 3 &&
                                compter(QStringLiteral("Liens")) == 2;
                     }, 20000),
                     "la toile porte le schema du dedans");
            const QPointF viseInterne = viser(QStringLiteral("interne"));
            verifier(!viseInterne.isNull(),
                     "on y voit le bloc que le sous-systeme abrite");

            // Ce qu'on modifie dedans revient s'y poser. Un clic sans
            // deplacement choisit le bloc, « Suppr » le retire.
            commandeVue.clear();
            glisser(viseInterne, viseInterne);
            verifier(toile->blocsChoisis() == QStringList{QStringLiteral("interne")},
                     "un clic dedans choisit le bloc interieur");
            verifier(commandeVue.isEmpty(),
                     "et choisir n'ecrit rien : un clic qui ne deplace pas le bloc "
                     "ne touche pas au modele");
            {
                QKeyEvent suppr(QEvent::KeyPress, Qt::Key_Delete, Qt::NoModifier);
                QCoreApplication::sendEvent(toile, &suppr);
                QCoreApplication::processEvents();
            }
            verifier(commandeVue.count(QLatin1String("matlibre_sl_travail")) >= 3 &&
                         commandeVue.contains(
                             QLatin1String("matlibre_sl_dedans(modeleEmboite, "
                                           "'boite')")) &&
                         commandeVue.contains(
                             QLatin1String("matlibre_sl_remplacer(modeleEmboite, "
                                           "'boite'")),
                     "un geste dedans sort le sous-systeme, le modifie et le repose");
            verifier(!commandeVue.contains(QLatin1Char('\n')),
                     "et cela tient en une seule commande");
            verifier(attendre([&] { return !fenetre.occupe(); }, 20000),
                     "la commande passe");
            verifier(attendre([&] {
                         QCoreApplication::processEvents();
                         return compter(QStringLiteral("Blocs")) == 2;
                     }, 20000),
                     "le bloc a bien disparu du sous-systeme");

            // Et l'on remonte.
            QMetaObject::invokeMethod(simulink, "surRemontee");
            QCoreApplication::processEvents();
            verifier(simulink->cheminOuvert().isEmpty(), "« Remonter » ramene en surface");
            verifier(attendre([&] {
                         QCoreApplication::processEvents();
                         return simulink->modeleAffiche() ==
                                    QLatin1String("modeleEmboite") &&
                                compter(QStringLiteral("Blocs")) == 3;
                     }, 20000),
                     "et la toile reprend le schema du dessus, intact");

            // --- un sous-systeme masque ----------------------------
            //
            // Masque, le sous-systeme se regle comme un bloc : le
            // double-clic ouvre la boite de ses variables de masque, et
            // Ctrl+U regarde dessous.
            envoyer(fenetre, QStringLiteral(
                "modeleEmboite = set_param(modeleEmboite, 'boite', 'Mask', 'on', "
                "'MaskVariables', 'K=@1;', 'MaskValueString', '3');"));
            verifier(attendre([&] { return !fenetre.occupe(); }, 20000),
                     "le sous-systeme se masque");
            verifier(attendre([&] {
                         QCoreApplication::processEvents();
                         for (const BlocSchema& b : simulink->schemaAffiche().blocs)
                             if (b.nom == QLatin1String("boite")) return b.masque;
                         return false;
                     }, 20000),
                     "et le schema le sait masque");
            QStringList reglagesMasque;
            QString valeurMasque;
            commandesVues.clear();
            lien = QObject::connect(
                simulink, &FenetreSimulink::commandeDemandee,
                [&commandesVues](const QString& c) { commandesVues << c; });
            QTimer::singleShot(0, [&] {
                auto* ouverte = simulink->findChild<DialogueBloc*>(
                    QStringLiteral("dialogueBloc"));
                if (!ouverte) return;
                if (auto* champ = ouverte->champReglage(QStringLiteral("K"))) {
                    valeurMasque = champ->text();
                    champ->setText(QStringLiteral("5"));
                }
                ouverte->accept();
            });
            QMetaObject::invokeMethod(simulink, "surBlocOuvert",
                                      Q_ARG(QString, QStringLiteral("boite")));
            QCoreApplication::processEvents();
            QObject::disconnect(lien);
            verifier(simulink->cheminOuvert().isEmpty(),
                     "le double-clic sur un sous-systeme masque n'y descend pas");
            verifier(valeurMasque == QLatin1String("3"),
                     "il ouvre la boite de ses variables de masque");
            verifier(commandesVues.size() == 1 &&
                         commandesVues[0].contains(QLatin1String("'K', '5'")),
                     "et la valeur changee part en SET_PARAM");
            verifier(attendre([&] { return !fenetre.occupe(); }, 20000),
                     "la commande passe");
            // Le masque dessine l'icône du bloc, et présente sa boîte : ses
            // libellés, ses menus, sans ses paramètres cachés.
            envoyer(fenetre, QStringLiteral(
                "modeleEmboite = set_param(modeleEmboite, 'boite', "
                "'MaskVariables', 'K=@1;mode=@2;sec=@3;', 'MaskValueString', '5|vite|1', "
                "'MaskPrompts', {'Gain du bloc', 'Mode', 'Secret'}, "
                "'MaskStyles', {'edit', 'popup(lent|vite)', 'edit'}, "
                "'MaskVisibilities', {'on', 'on', 'off'}, 'MaskType', 'Essai', "
                "'MaskDescription', 'Pour voir', 'MaskIconUnits', 'normalized', "
                "'MaskDisplay', 'patch([0 1 1 0], [0 0 1 1], [1 0 0]); "
                "color(''blue''); plot([0 1], [.1 .1]); disp(sprintf(''K=%d'', K))');"));
            verifier(attendre([&] { return !fenetre.occupe(); }, 20000),
                     "le masque prend une icone");
            const BlocSchema* masqueVu = nullptr;
            verifier(attendre([&] {
                         QCoreApplication::processEvents();
                         masqueVu = nullptr;
                         for (const BlocSchema& b : simulink->schemaAffiche().blocs)
                             if (b.nom == QLatin1String("boite") && !b.icone.elements.isEmpty())
                                 masqueVu = &b;
                         return masqueVu != nullptr;
                     }, 20000),
                     "l'icone arrive au schema");
            if (masqueVu) {
                verifier(masqueVu->icone.elements.size() == 3 &&
                             masqueVu->icone.elements[2].texte == QLatin1String("K=5"),
                         "avec les variables du masque");
                verifier(masqueVu->parametresNoms == QStringList({QStringLiteral("K"),
                                                                  QStringLiteral("mode")}) &&
                             masqueVu->parametresChoix[1] == QLatin1String("lent|vite"),
                         "la boite n'a que les parametres visibles, un menu avec ses choix");
            }
            {
                auto* toile = simulink->toile();
                const QImage vue = toile->grab().toImage();
                const double finesse = vue.devicePixelRatio();
                const QPointF centre = viser(QStringLiteral("boite"));
                auto couleurEn = [&](double dx, double dy) {
                    return QColor(vue.pixel(int((centre.x() + dx) * finesse),
                                            int((centre.y() + dy) * finesse)));
                };
                verifier(couleurEn(-14, -10) == QColor(255, 0, 0),
                         "la toile peint l'icone du masque");
            }
            QString titreMasque, libelleMasque, descriptionMasque;
            bool menuMasque = false;
            QTimer::singleShot(0, [&] {
                auto* ouverte = simulink->findChild<DialogueBloc*>(
                    QStringLiteral("dialogueBloc"));
                if (!ouverte) return;
                if (auto* e = ouverte->findChild<QLabel*>(QStringLiteral("enteteBloc")))
                    titreMasque = e->text();
                if (auto* e = ouverte->findChild<QLabel*>(QStringLiteral("descriptionMasque")))
                    descriptionMasque = e->text();
                for (auto* e : ouverte->findChildren<QLabel*>())
                    if (e->toolTip() == QLatin1String("K")) libelleMasque = e->text();
                menuMasque = ouverte->listeReglage(QStringLiteral("mode")) != nullptr;
                ouverte->reject();
            });
            QMetaObject::invokeMethod(simulink, "surBlocOuvert",
                                      Q_ARG(QString, QStringLiteral("boite")));
            QCoreApplication::processEvents();
            verifier(titreMasque == QLatin1String("Essai (masque)") &&
                         descriptionMasque == QLatin1String("Pour voir"),
                     "la boite dit le type du masque et sa description");
            verifier(libelleMasque == QLatin1String("Gain du bloc") && menuMasque,
                     "et montre les libelles et les menus");
            // Tous ses paramètres cachés, elle n'en montre aucun : ni ceux-là,
            // ni les réglages internes du sous-système.
            envoyer(fenetre, QStringLiteral(
                "modeleEmboite = set_param(modeleEmboite, 'boite', "
                "'MaskVisibilities', {'off', 'off', 'off'});"));
            verifier(attendre([&] { return !fenetre.occupe(); }, 20000) &&
                         attendre([&] {
                             QCoreApplication::processEvents();
                             for (const BlocSchema& b : simulink->schemaAffiche().blocs)
                                 if (b.nom == QLatin1String("boite"))
                                     return b.masque && b.parametresNoms.isEmpty();
                             return false;
                         }, 20000),
                     "un masque peut cacher tous ses parametres");
            bool boiteVue = false, reglageVu = false;
            QTimer::singleShot(0, [&] {
                auto* ouverte = simulink->findChild<DialogueBloc*>(
                    QStringLiteral("dialogueBloc"));
                if (!ouverte) return;
                boiteVue = true;
                for (auto* e : ouverte->findChildren<QLabel*>())
                    reglageVu = reglageVu || e->text().contains(QLatin1String("MaskVariables")) ||
                                e->toolTip().contains(QLatin1String("MaskVariables")) ||
                                e->toolTip() == QLatin1String("K");
                ouverte->reject();
            });
            QMetaObject::invokeMethod(simulink, "surBlocOuvert",
                                      Q_ARG(QString, QStringLiteral("boite")));
            QCoreApplication::processEvents();
            verifier(boiteVue && !reglageVu, "et sa boite n'en montre alors aucun");
            const QPointF viseBoite = viser(QStringLiteral("boite"));
            glisser(viseBoite, viseBoite);
            simulink->actionSousMasque()->trigger();
            QCoreApplication::processEvents();
            verifier(simulink->cheminOuvert() == QLatin1String("boite"),
                     "Ctrl+U regarde sous le masque");
            QMetaObject::invokeMethod(simulink, "surRemontee");
            QCoreApplication::processEvents();
            verifier(simulink->cheminOuvert().isEmpty(), "et l'on remonte");
            envoyer(fenetre, QStringLiteral("clear modeleEmboite"));
            verifier(attendre([&] { return !fenetre.occupe(); }), "le bureau est net");
        }
    }

    // La coche « Afficher le ruban » dit si le ruban est visible : elle
    // partait decochee, ruban affiche.
    {
        auto* action = fenetre.findChild<QAction*>(QStringLiteral("afficherRuban"));
        verifier(action != nullptr && action->isChecked(),
                 "« Afficher le ruban » est coche quand le ruban est visible");
        if (action) {
            action->trigger();
            verifier(!action->isChecked(), "decocher l'entree le masque");
            action->trigger();
            verifier(action->isChecked(), "et la recocher le rend");
        }
    }

    // Un onglet modifie ne se ferme pas sans qu'on l'ait dit : la croix
    // de l'onglet le supprimait, et le travail avec. « Annuler » le garde,
    // « Ne pas enregistrer » le ferme.
    {
        fenetre.ouvrirNouveauScript();
        QTabWidget* onglets = nullptr;
        for (auto* t : fenetre.findChildren<QTabWidget*>())
            if (qobject_cast<Editeur*>(t->currentWidget())) onglets = t;
        verifier(onglets != nullptr, "les onglets de l'editeur se trouvent");
        if (onglets) {
            QPointer<Editeur> editeur = qobject_cast<Editeur*>(onglets->currentWidget());
            editeur->insertPlainText(QStringLiteral("x = 1;"));
            verifier(editeur->document()->isModified(), "l'editeur est modifie");
            // Repond a la boite de dialogue des qu'elle paraît.
            auto repondre = [](QMessageBox::StandardButton bouton) {
                auto* minuteur = new QTimer;
                minuteur->setInterval(10);
                QObject::connect(minuteur, &QTimer::timeout, [minuteur, bouton] {
                    auto* boite = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
                    if (!boite || !boite->button(bouton)) return;
                    minuteur->stop();
                    minuteur->deleteLater();
                    boite->button(bouton)->click();
                });
                minuteur->start();
            };
            const int avant = onglets->count();
            repondre(QMessageBox::Cancel);
            emit onglets->tabCloseRequested(onglets->indexOf(editeur));
            verifier(!editeur.isNull() && onglets->count() == avant,
                     "« Annuler » garde l'onglet modifie");
            repondre(QMessageBox::Discard);
            emit onglets->tabCloseRequested(onglets->indexOf(editeur));
            verifier(editeur.isNull(), "« Ne pas enregistrer » ferme l'onglet");
        }
    }

    // --- l'editeur de variables ---------------------------------------------
    {
        EditeurVariables* editeurV = fenetre.editeurVariables();
        auto calme = [&] { return attendre([&] { return !fenetre.occupe(); }, 20000); };
        auto executer = [&](const char* commande) {
            envoyer(fenetre, QString::fromUtf8(commande));
            calme();
        };
        // Change une case comme le fait une saisie, et attend la fin.
        auto taper = [&](OngletVariable* o, int i, int j, const char* texte) {
            const bool envoye = o->modele()->setData(o->modele()->index(i, j),
                                                     QString::fromUtf8(texte), Qt::EditRole);
            calme();
            return envoye;
        };
        auto montre = [&](OngletVariable* o, int i, int j) {
            return o->modele()->index(i, j).data().toString();
        };
        auto choisir = [&](OngletVariable* o, int i1, int j1, int i2, int j2) {
            o->table()->selectionModel()->select(
                QItemSelection(o->modele()->index(i1, j1), o->modele()->index(i2, j2)),
                QItemSelectionModel::ClearAndSelect);
            o->table()->selectionModel()->setCurrentIndex(o->modele()->index(i1, j1),
                                                          QItemSelectionModel::NoUpdate);
        };
        // Verifie une condition ecrite en MATLAB, par ce que la console dit.
        auto vrai = [&](const char* condition) {
            executer("clc");
            executer((std::string("if ") + condition + ", disp('OUIOUI'), end").c_str());
            return attendre([&] {
                return console->toPlainText().contains(QLatin1String("\nOUIOUI"));
            }, 1500);
        };

        executer("clear; Mv = [1.5 2; 3 4]; Sv = struct('a', {{1, 'deux'}}, 'b', 5); "
                 "Tv = table([1;2], [\"x\";\"y\"], 'VariableNames', {'n','t'}); "
                 "Cv = {1, 'mot'; [1 2 3], zeros(20)}; Tx = [\"un\" \"deux\"]; "
                 "Nd = zeros(2,2,3); Nd(:,:,3) = 7;");
        const int rang = ligneDe(QStringLiteral("Mv"));
        verifier(rang >= 0, "la variable est dans l'espace de travail");
        emit variables->itemDoubleClicked(variables->item(rang, 0));
        OngletVariable* o = editeurV->onglet(QStringLiteral("Mv"));
        verifier(o != nullptr && editeurV->isVisible(),
                 "un double-clic l'ouvre dans l'editeur de variables");
        verifier(attendre([&] { return o->modele()->vue().existe; }) &&
                     montre(o, 0, 0) == QLatin1String("1.5000") &&
                     montre(o, 1, 1) == QLatin1String("4"),
                 "ses valeurs se lisent dans les cases");
        verifier(o->modele()->rowCount() > 2 && montre(o, 5, 5).isEmpty(),
                 "une marge vide l'entoure");
        verifier(taper(o, 0, 1, "pi") && vrai("isequal(Mv, [1.5 pi; 3 4])"),
                 "une expression tapee dans une case change l'element");
        verifier(attendre([&] { return montre(o, 0, 1) == QLatin1String("3.1416"); }),
                 "et la case montre la nouvelle valeur");
        verifier(o->modele()->index(0, 1).data(Qt::EditRole).toString().toDouble() ==
                     3.141592653589793,
                 "la saisie repart de tous les chiffres");
        verifier(!taper(o, 1, 1, "4"), "retaper la meme valeur n'envoie rien");
        taper(o, 3, 2, "9");
        verifier(vrai("isequal(size(Mv), [4 3]) && Mv(4,3) == 9 && Mv(3,1) == 0"),
                 "ecrire hors du tableau l'agrandit, avec des zeros");
        choisir(o, 0, 0, 0, 0);
        o->insererLigne(true);
        calme();
        verifier(vrai("isequal(size(Mv), [5 3]) && all(Mv(2,:) == 0) && Mv(3,1) == 3"),
                 "une ligne s'insere en dessous");
        choisir(o, 1, 0, 1, 0);
        o->supprimerLignes();
        calme();
        choisir(o, 0, 2, 0, 2);
        o->supprimerColonnes();
        calme();
        verifier(vrai("isequal(Mv, [1.5 pi; 3 4; 0 0; 0 0])"), "lignes et colonnes se suppriment");
        choisir(o, 2, 0, 3, 0);
        o->supprimerLignes();
        calme();
        choisir(o, 0, 0, 0, 0);
        o->insererColonne(false);
        calme();
        o->transposer();
        calme();
        verifier(vrai("isequal(Mv, [0 0; 1.5 3; pi 4])"),
                 "une colonne s'insere, et la matrice se transpose");
        choisir(o, 1, 0, 2, 1);
        o->copier();
        verifier(QGuiApplication::clipboard()->text() ==
                     QLatin1String("1.5\t3\n3.141592653589793\t4"),
                 "la selection se copie comme dans un tableur");
        choisir(o, 0, 1, 0, 1);
        QGuiApplication::clipboard()->setText(QStringLiteral("5\t1,5\r\n6\t7\r\n"));
        o->coller();
        calme();
        verifier(vrai("isequal(Mv, [0 5 1.5; 1.5 6 7; pi 4 0])"),
                 "un bloc se colle, virgules decimales comprises");
        choisir(o, 0, 1, 1, 1);
        o->effacerContenu();
        calme();
        verifier(vrai("isequal(Mv(:,2), [0;0;4])"), "Suppr met des zeros");

        // Une structure : une ligne par champ, et une cellule s'ouvre a part.
        executer("openvar Sv");
        verifier(attendre([&] {
                     auto* s = editeurV->onglet(QStringLiteral("Sv"));
                     return s && s->modele()->vue().existe;
                 }),
                 "openvar ouvre une variable");
        o = editeurV->onglet(QStringLiteral("Sv"));
        if (o) {
            verifier(montre(o, 1, 0) == QLatin1String("b") && montre(o, 1, 1) == QLatin1String("5"),
                     "les champs ont leur ligne");
            taper(o, 1, 1, "'texte'");
            verifier(vrai("strcmp(Sv.b, 'texte')"), "la valeur d'un champ se change");
            emit o->table()->doubleClicked(o->modele()->index(0, 1));
            OngletVariable* dedans = editeurV->onglet(QStringLiteral("Sv.a"));
            verifier(dedans && attendre([&] { return dedans->modele()->vue().existe; }) &&
                         montre(dedans, 0, 1) == QLatin1String("'deux'"),
                     "un champ s'ouvre dans son onglet");
            if (dedans) {
                taper(dedans, 0, 2, "[1 2]");
                verifier(vrai("isequal(Sv.a, {1, 'deux', [1 2]})"),
                         "et s'ecrit dans la structure");
                editeurV->monter();
                verifier(editeurV->ongletCourant() == o, "Monter revient a la structure");
            }
            o->ajouterChamp(QStringLiteral("neuf"));
            calme();
            verifier(vrai("isfield(Sv, 'neuf') && isempty(Sv.neuf)"), "un champ s'ajoute");
        }
        verifier(EditeurVariables::parent(QStringLiteral("A{2}.b(3)")) ==
                         QLatin1String("A{2}.b") &&
                     EditeurVariables::parent(QStringLiteral("s.('un (nom')")) ==
                         QLatin1String("s") &&
                     EditeurVariables::parent(QStringLiteral("A")).isEmpty(),
                 "le parent d'une expression se trouve");

        // Une table, des chaines, des cellules, une page.
        auto ouvrir = [&](const char* nom) {
            fenetre.ouvrirVariable(QString::fromUtf8(nom));
            OngletVariable* t = editeurV->onglet(QString::fromUtf8(nom));
            attendre([&] { return t && t->modele()->vue().existe; });
            return t;
        };
        o = ouvrir("Tv");
        verifier(o->modele()->headerData(1, Qt::Horizontal, Qt::DisplayRole).toString() ==
                         QLatin1String("t") && montre(o, 1, 1) == QLatin1String("y"),
                 "une table montre ses variables");
        taper(o, 0, 0, "8");
        taper(o, 1, 1, "dit \"oui\"");
        verifier(vrai("isequal(Tv.n, [8;2]) && Tv.t(2) == \"dit \"\"oui\"\"\""),
                 "ses cases se changent, selon leur classe");
        choisir(o, 0, 0, 0, 0);
        o->supprimerLignes();
        calme();
        verifier(vrai("height(Tv) == 1 && Tv.n == 2"), "une ligne de table se supprime");
        o = ouvrir("Tx");
        taper(o, 0, 1, "l'autre");
        verifier(vrai("isequal(Tx, [\"un\" \"l'autre\"])"), "un texte se tape sans guillemets");
        o = ouvrir("Cv");
        verifier(!(o->modele()->flags(o->modele()->index(1, 1)) & Qt::ItemIsEditable) &&
                     montre(o, 1, 1) == QLatin1String("<20x20 double>"),
                 "une grande cellule ne se retape pas");
        taper(o, 1, 0, "{}");
        verifier(vrai("isequal(Cv{2,1}, {}) && iscell(Cv{2,1})"), "une petite, si");
        o = ouvrir("Nd");
        auto* page = o->findChild<QSpinBox*>();
        verifier(page != nullptr && page->maximum() == 3, "un tableau 3-D a un choix de page");
        if (page) {
            page->setValue(3);
            verifier(attendre([&] { return montre(o, 0, 0) == QLatin1String("7"); }),
                     "la page change ce qu'on voit");
            taper(o, 1, 0, "5");
            verifier(vrai("Nd(2,1,3) == 5 && Nd(2,1,1) == 0"), "et la ou l'on ecrit");
        }
        executer("clear Nd");
        verifier(!o->modele()->vue().existe, "une variable effacee le dit dans son onglet");
        editeurV->nouvelleVariable();
        calme();
        verifier(vrai("isequal(unnamed, 0)") && editeurV->ongletCourant()->expression() ==
                                                    QLatin1String("unnamed"),
                 "une variable neuve se cree et s'ouvre");
        executer("Sp = sparse(3); Fn = @(x) x + 1; Vd = datetime(2020,1,2); Ob = struct('q', {1,2,3});");
        o = ouvrir("Sp");
        verifier(o->modele()->rowCount() == 0 && !o->modele()->vue().message.isEmpty(),
                 "un tableau creux ne se montre pas");
        o = ouvrir("Fn");
        verifier(o->modele()->vue().message.contains(QLatin1String("x+1")),
                 "une poignee de fonction montre son texte");
        o = ouvrir("Vd");
        verifier(montre(o, 0, 0).contains(QLatin1String("2020")), "une date se lit");
        o = ouvrir("Ob");
        taper(o, 1, 0, "20");
        verifier(vrai("isequal([Ob.q], [1 20 3])"), "un tableau de structures se change");

        // Dates, durees, lignes de caracteres, variables de table a
        // plusieurs colonnes : la case se retouche telle qu'elle se lit.
        executer("Vm = hours([1 2.5]); Ch = ['ab '; 'cde']; "
                 "Tm = table([1;2], [1 2;3 4], [Vd; Vd], timetable(Vd+(1:2)', [7;8]), "
                 "'VariableNames', {'n','m','d','tt'});");
        o = ouvrir("Vd");
        verifier(o->modele()->index(0, 0).data(Qt::EditRole).toString() ==
                     QLatin1String("datetime(2020,1,2)"),
                 "une date se retouche comme une expression");
        taper(o, 0, 0, "datetime(2020,1,5)");
        verifier(vrai("isequal(Vd, datetime(2020,1,5))"), "et se change");
        taper(o, 0, 0, "03-Feb-2021");
        verifier(vrai("isequal(Vd, datetime(2021,2,3))"), "une date se tape aussi telle quelle");
        o = ouvrir("Vm");
        verifier(o->modele()->index(0, 1).data(Qt::EditRole).toString() ==
                     QLatin1String("hours(2.5)"),
                 "une duree garde son unite");
        taper(o, 0, 0, "01:30:00");
        verifier(vrai("isequal(Vm, hours([1.5 2.5]))"), "une duree se tape en heures et minutes");
        o = ouvrir("Ch");
        taper(o, 0, 0, "xy");
        verifier(vrai("isequal(Ch, ['xy '; 'cde'])"), "une ligne plus courte se complete");
        taper(o, 1, 0, "l'aube");
        verifier(vrai("isequal(Ch, ['xy    '; 'l''aube'])"), "une plus longue elargit le tableau");
        executer("Ch = ['ab '; 'cde'];");
        o = ouvrir("Ch");
        choisir(o, 0, 0, 0, 0);
        QGuiApplication::clipboard()->setText(QStringLiteral("abcdef\nxy"));
        o->coller();
        calme();
        verifier(vrai("isequal(Ch, ['abcdef'; 'xy    '])"),
                 "un collage de lignes inegales donne a toutes la meme longueur");
        // Une date et une duree se tapent dans le format ou elles se lisent,
        // et se copient telles qu'elles se lisent.
        executer("Vj = datetime(2020,1,2); Vj.Format = 'dd/MM/yyyy'; "
                 "Vk = hours([1 2]); Vk.Format = 'hh:mm';");
        o = ouvrir("Vj");
        taper(o, 0, 0, "03/01/2020");
        verifier(vrai("isequal(Vj, datetime(2020,1,3))"), "le jour d'abord, comme le format");
        choisir(o, 0, 0, 0, 0);
        o->copier();
        verifier(QGuiApplication::clipboard()->text() == QLatin1String("03/01/2020"),
                 "une date se copie telle qu'elle se lit");
        executer("Vj(1,2) = datetime(2021,1,1);");
        o = ouvrir("Vj");
        choisir(o, 0, 1, 0, 1);
        o->coller();
        calme();
        verifier(vrai("isequal(Vj(2), datetime(2020,1,3))"), "et se recolle juste");
        o = ouvrir("Vk");
        taper(o, 0, 0, "03:00");
        verifier(vrai("isequal(Vk, hours([3 2]))"), "03:00 vaut trois heures en hh:mm");
        o = ouvrir("Tm");
        verifier(o->modele()->columnCount() == 5 && montre(o, 0, 4).contains(
                                                        QLatin1String("timetable")),
                 "une variable d'objets n'empeche pas de voir la table");
        taper(o, 1, 2, "9");
        taper(o, 0, 3, "datetime(2022,3,4)");
        verifier(vrai("isequal(Tm.m, [1 2;3 9]) && isequal(Tm.d(1), datetime(2022,3,4))"),
                 "chaque colonne d'une variable s'ecrit a sa place");

        // Copier et Coller du menu visent l'onglet qu'on voit.
        o = ouvrir("Mv");
        choisir(o, 0, 0, 0, 0);
        QGuiApplication::clipboard()->setText(QStringLiteral("77"));
        for (QAction* a : fenetre.findChildren<QAction*>())
            if (a->shortcut() == QKeySequence(QKeySequence::Paste)) a->trigger();
        calme();
        verifier(vrai("Mv(1,1) == 77") && !editeur->toPlainText().contains(QLatin1String("77")),
                 "Coller va dans la variable, non dans le script cache");

        // Le pas a pas finit avec le script : il n'entre pas dans les
        // methodes que le releve de l'espace de travail execute.
        {
            QFile f(QDir::current().filePath(QStringLiteral("pasFinal.m")));
            if (f.open(QIODevice::WriteOnly)) f.write("pf = 1;\npf = 2;\n");
        }
        executer("rehash; dbstop in pasFinal at 2");
        envoyer(fenetre, QStringLiteral("pasFinal"));
        verifier(attendre([&] { return fenetre.enPause(); }), "le script s'arrete");
        QMetaObject::invokeMethod(&fenetre, "entrerDedans");
        verifier(attendre([&] { return !fenetre.enPause() && !fenetre.occupe(); }, 8000),
                 "le pas a pas ne s'arrete pas dans la taille d'une table");
        if (fenetre.enPause()) {
            QMetaObject::invokeMethod(&fenetre, "continuerExecution");
            calme();
        }
        executer("dbclear all");

        // Deux gestes de suite pendant un calcul : ils attendent leur tour.
        fenetre.ouvrirVariable(QStringLiteral("Mv"));
        o = editeurV->onglet(QStringLiteral("Mv"));
        envoyer(fenetre, QStringLiteral("pause(0.3)"));
        o->modele()->setData(o->modele()->index(0, 0), QStringLiteral("11"), Qt::EditRole);
        o->modele()->setData(o->modele()->index(1, 0), QStringLiteral("22"), Qt::EditRole);
        attendre([&] { return !fenetre.occupe() && montre(o, 1, 0) == QLatin1String("22"); });
        verifier(vrai("Mv(1,1) == 11 && Mv(2,1) == 22"),
                 "deux saisies pendant un calcul passent l'une apres l'autre");

        // --- l'espace de travail ---------------------------------------
        verifier(variables->isColumnHidden(5) && !variables->isColumnHidden(3),
                 "les statistiques sont cachees au depart");
        fenetre.montrerColonneEspace(5, true);
        fenetre.montrerColonneEspace(8, true);
        fenetre.montrerColonneEspace(4, true);
        executer("St = [4 NaN 2]; Sm = [1 2 6];");
        const int rSt = ligneDe(QStringLiteral("St")), rSm = ligneDe(QStringLiteral("Sm"));
        verifier(rSm >= 0 && variables->item(rSm, 5)->text() == QLatin1String("1") &&
                     variables->item(rSm, 8)->text() == QLatin1String("3") &&
                     variables->item(rSm, 4)->text() == QLatin1String("24"),
                 "Min, Moyenne et Octets se lisent");
        verifier(rSt >= 0 && variables->item(rSt, 5)->text() == QLatin1String("2") &&
                     variables->item(rSt, 8)->text() == QLatin1String("NaN"),
                 "un NaN ne compte pas pour min, et rend la moyenne NaN");
        for (int j : {4, 5, 8}) fenetre.montrerColonneEspace(j, false);
        fenetre.renommerVariable(QStringLiteral("Sm"), QStringLiteral("Sn"));
        calme();
        verifier(vrai("exist('Sn') == 1 && exist('Sm') == 0"), "une variable se renomme");
        fenetre.renommerVariable(QStringLiteral("Sn"), QStringLiteral("1x"));
        verifier(vrai("exist('Sn') == 1"), "un nom refuse ne change rien");
        // La liste change pendant la saisie d'un nom : la saisie garde la
        // variable qu'elle visait.
        variables->editItem(variables->item(ligneDe(QStringLiteral("Sn")), 0));
        auto* saisieNom = variables->findChild<QLineEdit*>();
        verifier(saisieNom != nullptr, "le nom se change sur place");
        if (saisieNom) {
            saisieNom->setText(QStringLiteral("Sz"));
            executer("Aa1 = 1; Aa2 = 2;");
            QKeyEvent entree(QEvent::KeyPress, Qt::Key_Return, Qt::NoModifier);
            QCoreApplication::sendEvent(saisieNom, &entree);
            QCoreApplication::processEvents();
            calme();
            verifier(vrai("isequal(Sz, [1 2 6]) && exist('Sn') == 0"),
                     "et c'est la bonne variable qui change de nom");
            fenetre.renommerVariable(QStringLiteral("Sz"), QStringLiteral("Sn"));
            calme();
        }
        // Une ligne courante qui n'est plus choisie ne se supprime pas.
        variables->selectRow(ligneDe(QStringLiteral("Aa1")));
        variables->selectionModel()->setCurrentIndex(
            variables->model()->index(ligneDe(QStringLiteral("Aa2")), 0),
            QItemSelectionModel::NoUpdate);
        fenetre.supprimerVariables();
        calme();
        verifier(vrai("exist('Aa1') == 0 && exist('Aa2') == 1"),
                 "seule la selection se supprime");
        variables->selectRow(ligneDe(QStringLiteral("Sn")));
        fenetre.dupliquerVariables();
        calme();
        verifier(vrai("isequal(SnCopy, Sn)"), "elle se duplique");
        variables->selectRow(ligneDe(QStringLiteral("SnCopy")));
        fenetre.supprimerVariables();
        calme();
        verifier(vrai("exist('SnCopy') == 0"), "et se supprime");
        auto* ongletsV = editeurV->findChild<QTabWidget*>(QStringLiteral("ongletsVariables"));
        while (ongletsV && ongletsV->count() > 0) emit ongletsV->tabCloseRequested(0);
        QCoreApplication::processEvents();
        verifier(!editeurV->isVisible(), "le dernier onglet ferme rend la place a l'editeur");
    }

    // --- les scripts neufs, et les fichiers modifies ailleurs ----------------
    {
        QTabWidget* onglets = nullptr;
        for (auto* t : fenetre.findChildren<QTabWidget*>())
            if (qobject_cast<Editeur*>(t->currentWidget())) onglets = t;
        fenetre.ouvrirNouveauScript();
        const QString premier = onglets->tabText(onglets->currentIndex());
        fenetre.ouvrirNouveauScript();
        const QString second = onglets->tabText(onglets->currentIndex());
        verifier(premier.startsWith(QLatin1String("Untitled")) &&
                     second.startsWith(QLatin1String("Untitled")) && premier != second,
                 "deux scripts neufs ont deux noms");
        auto* neuf = qobject_cast<Editeur*>(onglets->currentWidget());
        neuf->insertPlainText(QStringLiteral("x"));
        verifier(onglets->tabText(onglets->currentIndex()) == second + QLatin1Char('*'),
                 "une etoile marque ce qui n'est pas enregistre");
        neuf->undo();
        verifier(onglets->tabText(onglets->currentIndex()) == second, "elle part avec la modification");

        const QString chemin = QDir::current().filePath(QStringLiteral("ailleurs.m"));
        auto ecrireAilleurs = [&](const char* texte) {
            QFile f(chemin);
            if (f.open(QIODevice::WriteOnly)) f.write(texte);
        };
        // Repond a la prochaine boite par le bouton qui porte TEXTE.
        int questions = 0;
        auto repondre = [&](const char* texte) {
            auto* minuteur = new QTimer;
            minuteur->setInterval(10);
            const QString voulu = QString::fromUtf8(texte);
            QObject::connect(minuteur, &QTimer::timeout, [minuteur, voulu, &questions] {
                auto* boite = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
                if (!boite) return;
                for (QAbstractButton* b : boite->buttons())
                    if (b->text().remove(QLatin1Char('&')).startsWith(voulu)) {
                        minuteur->stop();
                        minuteur->deleteLater();
                        ++questions;
                        b->click();
                        return;
                    }
            });
            minuteur->start();
        };
        ecrireAilleurs("a = 1;\nb = 2;\n");
        fenetre.ouvrirFichier(chemin);
        QPointer<Editeur> e = qobject_cast<Editeur*>(onglets->currentWidget());
        e->moveCursor(QTextCursor::End);
        ecrireAilleurs("a = 1;\nb = 3;\n");
        verifier(attendre([&] { return e->toPlainText().contains(QLatin1String("b = 3")); }) &&
                     !e->document()->isModified() && e->textCursor().blockNumber() == 2,
                 "un fichier modifie ailleurs se recharge, curseur en place");
        e->insertPlainText(QStringLiteral("c = 4;"));
        repondre("Garder");
        ecrireAilleurs("autre = 1;\n");
        verifier(attendre([&] { return questions == 1; }) &&
                     e->toPlainText().contains(QLatin1String("c = 4;")),
                 "avec des modifications en attente, MatLibre demande avant");
        QMetaObject::invokeMethod(&fenetre, "enregistrer");
        QFile lu(chemin);
        verifier(questions == 1 && lu.open(QIODevice::ReadOnly) && lu.readAll().contains("c = 4;"),
                 "garder sa version vaut aussi pour l'enregistrement");
        lu.close();
        // L'ecriture precedente a son propre signal : on le laisse passer.
        attendre([] { return false; }, 500);
        e->insertPlainText(QStringLiteral("d = 5;"));
        ecrireAilleurs("autre = 2;\n");
        repondre("Recharger");
        QMetaObject::invokeMethod(&fenetre, "enregistrer");
        verifier(questions == 2 && e->toPlainText() == QLatin1String("autre = 2;\n"),
                 "enregistrer par-dessus un fichier change demande, et peut recharger");
        attendre([] { return false; }, 500);
        QFile::remove(chemin);
        fenetre.verifierFichiersOuverts();
        verifier(e->document()->isModified() && e->toPlainText().contains(QLatin1String("autre")),
                 "un fichier supprime laisse son texte a enregistrer");
        e->document()->setModified(false);
        envoyer(fenetre, QStringLiteral("edit"));
        attendre([&] { return !fenetre.occupe(); });
        verifier(attendre([&] {
                     return onglets->tabText(onglets->currentIndex())
                         .startsWith(QLatin1String("Untitled"));
                 }),
                 "edit ouvre un script neuf");
        ecrireAilleurs("z = 1;\n");
        e->definirFichier(QString());
        envoyer(fenetre, QStringLiteral("edit ailleurs"));
        verifier(attendre([&] {
                     return onglets->tabText(onglets->currentIndex()) ==
                            QLatin1String("ailleurs.m");
                 }),
                 "edit f ouvre le fichier");
        const int ouverts = onglets->count();
        fenetre.ouvrirNouveauScript();
        attendre([&] { return !fenetre.occupe(); });
        envoyer(fenetre, QStringLiteral("edit ./ailleurs.m"));
        verifier(attendre([&] {
                     return onglets->tabText(onglets->currentIndex()) ==
                            QLatin1String("ailleurs.m");
                 }) && onglets->count() == ouverts + 1,
                 "et pas deux fois le meme");
    }

    std::printf("--- inspecteur de donnees ---\n");
    verifierInspecteur(fenetre, console);

    std::printf("--- editeur de masque ---\n");
    verifierEditeurMasque(fenetre, console);

    std::printf(echecs == 0 ? "bureau : toutes les verifications passent (%d)\n"
                            : "bureau : %d ECHEC(S) sur %d\n",
                echecs == 0 ? verifications : echecs,
                echecs == 0 ? 0 : verifications);
    return echecs == 0 ? 0 : 1;
}
