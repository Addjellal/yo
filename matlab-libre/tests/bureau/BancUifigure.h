// BancUifigure.h — de quoi piloter une fenetre d'« uifigure » au bureau,
// sans ecran : une fenetre principale, sa console, et des gestes de souris
// et de clavier.
//
// MATLIBRE_CAPTURES=dossier y ecrit une image de chaque fenetre.
#pragma once

#include <QApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QTemporaryDir>
#include <QTimer>
#include <cstdio>
#include <cstdlib>

#include "ConsoleCommandes.h"
#include "FenetreFigure.h"
#include "FenetrePrincipale.h"
#include "VueFigure.h"

class Banc {
public:
    Banc() {
        if (travail_.isValid()) QDir::setCurrent(travail_.path());
        principale_.resize(1000, 700);
        principale_.show();
        console_ = principale_.findChild<ConsoleCommandes*>();
        verifier(console_ != nullptr, "la fenetre de commandes existe");
    }
    bool pret() const { return console_ != nullptr; }
    ConsoleCommandes* console() const { return console_; }

    void verifier(bool condition, const char* quoi) {
        ++verifications_;
        std::printf("  %s %s\n", condition ? "ok  " : "ECHEC", quoi);
        if (!condition) ++echecs_;
    }

    template <typename Condition>
    static bool attendre(Condition condition, int millisecondes = 8000) {
        QElapsedTimer chrono;
        chrono.start();
        while (!condition() && chrono.elapsed() < millisecondes) {
            QEventLoop boucle;
            QTimer::singleShot(5, &boucle, &QEventLoop::quit);
            boucle.exec();
        }
        return condition();
    }

    // Vrai si aucun programme ne tourne.
    bool libre() const { return !principale_.occupe(); }

    void envoyer(const char* commande) {
        const bool libre = attendre([&] { return !principale_.occupe(); }, 30000);
        if (!libre) verifier(false, "le bureau est libre");
        principale_.envoyerCommande(QString::fromUtf8(commande));
    }
    // Ce que la console a ecrit, compte depuis le debut : les rappels y
    // ecrivent un mot que l'on attend.
    bool ecrit(const char* mot, int millisecondes = 8000) {
        return attendre(
            [&] { return console_->toPlainText().contains(QString::fromUtf8(mot)); },
            millisecondes);
    }
    // Combien de lignes ecrites commencent par MOT (celles des commandes
    // commencent par leur invite).
    int fois(const char* mot) const {
        return (int)console_->toPlainText().count(QLatin1Char('\n') + QString::fromUtf8(mot));
    }

    FenetreFigure* fenetre(const char* titre) const {
        for (FenetreFigure* f : principale_.findChildren<FenetreFigure*>())
            if (f->windowTitle() == QString::fromUtf8(titre) && !f->isHidden()) return f;
        return nullptr;
    }
    // Le widget d'un composant, par son Tag.
    static QWidget* widget(FenetreFigure* f, const char* etiquette) {
        if (f)
            for (QWidget* w : f->vue()->findChildren<QWidget*>())
                if (w->property("etiquette").toString() == QLatin1String(etiquette)) return w;
        return nullptr;
    }
    static void capturer(QWidget* f, const char* nom) {
        const char* dossier = std::getenv("MATLIBRE_CAPTURES");
        if (f && dossier)
            f->grab().save(QStringLiteral("%1/%2.png").arg(QString::fromLocal8Bit(dossier),
                                                           QLatin1String(nom)));
    }

    static void souris(QWidget* w, QEvent::Type type, const QPointF& ou,
                       Qt::MouseButton bouton = Qt::LeftButton,
                       Qt::KeyboardModifiers avec = Qt::NoModifier) {
        const bool bouge = type == QEvent::MouseMove;
        QMouseEvent e(type, ou, w->mapToGlobal(ou), bouge ? Qt::NoButton : bouton,
                      type == QEvent::MouseButtonRelease ? Qt::NoButton
                                                         : Qt::MouseButtons(bouton), avec);
        QCoreApplication::sendEvent(w, &e);
    }
    static void cliquer(QWidget* w, const QPointF& ou,
                        Qt::KeyboardModifiers avec = Qt::NoModifier) {
        souris(w, QEvent::MouseButtonPress, ou, Qt::LeftButton, avec);
        souris(w, QEvent::MouseButtonRelease, ou, Qt::LeftButton, avec);
    }
    static void doubleCliquer(QWidget* w, const QPointF& ou) {
        cliquer(w, ou);
        souris(w, QEvent::MouseButtonDblClick, ou);
        souris(w, QEvent::MouseButtonRelease, ou);
    }
    static void touche(QWidget* w, int cle, const QString& texte = QString()) {
        QKeyEvent presse(QEvent::KeyPress, cle, Qt::NoModifier, texte);
        QCoreApplication::sendEvent(w, &presse);
    }

    // Le bilan, rendu au systeme.
    int conclure(const char* nom) {
        const QString tout = console_->toPlainText();
        verifier(!tout.contains(QLatin1String("Error")), "aucune erreur dans la console");
        if (echecs_) std::printf("%s\n", qPrintable(tout.right(3000)));
        if (echecs_ == 0)
            std::printf("%s : toutes les verifications passent (%d)\n", nom, verifications_);
        else
            std::printf("%s : %d ECHEC(S) sur %d\n", nom, echecs_, verifications_);
        return echecs_ == 0 ? 0 : 1;
    }

private:
    QTemporaryDir travail_;
    FenetrePrincipale principale_;
    ConsoleCommandes* console_ = nullptr;
    int echecs_ = 0, verifications_ = 0;
};
