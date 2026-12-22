// BoitesDialogue.cpp — les boîtes modales de MATLAB en vraies boîtes Qt.
#include "BoitesDialogue.h"

#include <QClipboard>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <memory>

namespace {

// questdlg : la question et ses boutons. Le bouton par défaut répond à
// Entrée ; un défaut qui ne nomme aucun bouton laisse Entrée sans effet ;
// Échap et la croix rendent '' (annulé), comme MATLAB.
using Rendre = std::function<void(const ReponseDialogue&)>;

// Ouvre la boîte, modale pour toute l'application, et rend la réponse que
// REPONSE tire d'elle à sa fermeture, acceptée ou non.
void ouvrir(QDialog* boite, Rendre rendre, std::function<ReponseDialogue(bool)> reponse) {
    boite->setAttribute(Qt::WA_DeleteOnClose);
    boite->setWindowModality(Qt::ApplicationModal);
    QObject::connect(boite, &QDialog::finished, boite, [rendre, reponse](int resultat) {
        rendre(reponse(resultat == QDialog::Accepted));
    });
    boite->show();
}

void question(QWidget* parent, const DemandeDialogue& d, Rendre rendre) {
    auto* boite = new QDialog(parent);
    boite->setObjectName(QStringLiteral("questdlg"));
    boite->setWindowTitle(d.titre.trimmed());
    auto* disposition = new QVBoxLayout(boite);
    auto* texte = new QLabel(d.textes.join(QLatin1Char('\n')));
    texte->setWordWrap(true);
    disposition->addWidget(texte);
    auto* rangee = new QHBoxLayout;
    rangee->addStretch();
    auto choisi = std::make_shared<QString>();
    for (const QString& libelle : d.boutons) {
        auto* b = new QPushButton(libelle);
        b->setAutoDefault(false);
        if (libelle == d.defaut) b->setDefault(true);
        QObject::connect(b, &QPushButton::clicked, boite, [boite, choisi, libelle] {
            *choisi = libelle;
            boite->accept();
        });
        rangee->addWidget(b);
    }
    rangee->addStretch();
    disposition->addLayout(rangee);
    ouvrir(boite, rendre, [choisi](bool accepte) {
        ReponseDialogue r;
        if (accepte && !choisi->isEmpty()) {
            r.annule = false;
            r.textes << *choisi;
        }
        return r;
    });
}

// inputdlg : une invite au-dessus de chaque champ ; un champ de plus d'une
// ligne est un éditeur multiligne.
void saisie(QWidget* parent, const DemandeDialogue& d, Rendre rendre) {
    auto* boite = new QDialog(parent);
    boite->setObjectName(QStringLiteral("inputdlg"));
    boite->setWindowTitle(d.titre);
    auto* disposition = new QVBoxLayout(boite);
    std::vector<QWidget*> champs;
    for (int k = 0; k < d.textes.size(); ++k) {
        disposition->addWidget(new QLabel(d.textes[k]));
        const QString defaut = k < d.valeurs.size() ? d.valeurs[k] : QString();
        const double lignes = k < d.lignes.size() ? d.lignes[k] : 1;
        if (lignes > 1) {
            auto* e = new QPlainTextEdit(defaut);
            e->setFixedHeight((int)(lignes * e->fontMetrics().lineSpacing()) + 12);
            champs.push_back(e);
            disposition->addWidget(e);
        } else {
            auto* e = new QLineEdit(defaut);
            e->setMinimumWidth(260);
            champs.push_back(e);
            disposition->addWidget(e);
        }
    }
    auto* boutons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    QObject::connect(boutons, &QDialogButtonBox::accepted, boite, &QDialog::accept);
    QObject::connect(boutons, &QDialogButtonBox::rejected, boite, &QDialog::reject);
    disposition->addWidget(boutons);
    ouvrir(boite, rendre, [champs](bool accepte) {
        ReponseDialogue r;
        if (!accepte) return r;
        r.annule = false;
        for (QWidget* w : champs) {
            if (auto* l = qobject_cast<QLineEdit*>(w)) r.textes << l->text();
            else r.textes << static_cast<QPlainTextEdit*>(w)->toPlainText();
        }
        return r;
    });
}

// listdlg : la liste, Select all en mode multiple, OK et Cancel aux
// libellés donnés ; un double-clic vaut OK.
void liste(QWidget* parent, const DemandeDialogue& d, Rendre rendre) {
    auto* boite = new QDialog(parent);
    boite->setObjectName(QStringLiteral("listdlg"));
    boite->setWindowTitle(d.titre);
    auto* disposition = new QVBoxLayout(boite);
    if (!d.invite.isEmpty()) disposition->addWidget(new QLabel(d.invite));
    auto* l = new QListWidget;
    l->addItems(d.textes);
    l->setSelectionMode(d.multiple ? QAbstractItemView::ExtendedSelection
                                   : QAbstractItemView::SingleSelection);
    for (double i : d.initiales)
        if (i >= 1 && i <= l->count()) l->item((int)i - 1)->setSelected(true);
    if (d.taille.size() == 2) l->setFixedSize((int)d.taille[0], (int)d.taille[1]);
    QObject::connect(l, &QListWidget::itemDoubleClicked, boite, &QDialog::accept);
    disposition->addWidget(l);
    auto* rangee = new QHBoxLayout;
    if (d.multiple) {
        auto* tout = new QPushButton(QStringLiteral("Select all"));
        tout->setAutoDefault(false);
        QObject::connect(tout, &QPushButton::clicked, l, &QListWidget::selectAll);
        rangee->addWidget(tout);
    }
    rangee->addStretch();
    auto* annuler = new QPushButton(d.boutons.size() > 1 ? d.boutons[1]
                                                         : QStringLiteral("Cancel"));
    auto* ok = new QPushButton(d.boutons.size() > 0 ? d.boutons[0] : QStringLiteral("OK"));
    ok->setDefault(true);
    QObject::connect(annuler, &QPushButton::clicked, boite, &QDialog::reject);
    QObject::connect(ok, &QPushButton::clicked, boite, &QDialog::accept);
    rangee->addWidget(annuler);
    rangee->addWidget(ok);
    disposition->addLayout(rangee);
    ouvrir(boite, rendre, [l](bool accepte) {
        ReponseDialogue r;
        if (!accepte) return r;
        r.annule = false;
        for (int k = 0; k < l->count(); ++k)
            if (l->item(k)->isSelected()) r.indices << k + 1;
        return r;
    });
}

// uigetfile, uiputfile, uigetdir : la boîte de fichiers de Qt.
void fichier(QWidget* parent, const DemandeDialogue& d, Rendre rendre) {
    auto* boite = new QFileDialog(parent, d.titre);
    boite->setObjectName(QStringLiteral("uigetfile"));
    QString dossier = d.dossier.isEmpty() ? QDir::currentPath() : d.dossier;
    boite->setDirectory(dossier);
    QStringList filtres;
    for (int k = 0; k < d.motifs.size(); ++k) {
        QString motifs = d.motifs[k];
        motifs.replace(QLatin1Char(';'), QLatin1Char(' '));
        const QString description = d.descriptions.value(k);
        filtres << (description.contains(QLatin1Char('(')) && description.contains(motifs)
                        ? description
                        : QStringLiteral("%1 (%2)").arg(description, motifs));
    }
    if (d.genre == QLatin1String("dossier")) {
        boite->setFileMode(QFileDialog::Directory);
        boite->setOption(QFileDialog::ShowDirsOnly, true);
    } else {
        if (!filtres.isEmpty()) boite->setNameFilters(filtres);
        if (d.genre == QLatin1String("enregistrer")) {
            boite->setAcceptMode(QFileDialog::AcceptSave);
            boite->setFileMode(QFileDialog::AnyFile);
        } else {
            boite->setFileMode(d.multiple ? QFileDialog::ExistingFiles
                                          : QFileDialog::ExistingFile);
        }
        if (!d.nom.isEmpty()) boite->selectFile(d.nom);
    }
    ouvrir(boite, rendre, [boite, filtres](bool accepte) {
        ReponseDialogue r;
        if (!accepte || boite->selectedFiles().isEmpty()) return r;
        r.annule = false;
        for (const QString& chemin : boite->selectedFiles())
            r.textes << QDir::toNativeSeparators(QFileInfo(chemin).absoluteFilePath());
        const int rang = filtres.indexOf(boite->selectedNameFilter());
        r.indices << (rang >= 0 ? rang + 1 : 1);
        return r;
    });
}

}  // namespace

void ouvrirDialogue(QWidget* parent, const DemandeDialogue& d, Rendre rendre) {
    // CLIPBOARD : le presse-papiers n'est qu'au fil graphique.
    if (d.genre == QLatin1String("copier") || d.genre == QLatin1String("coller")) {
        ReponseDialogue r;
        r.annule = false;
        if (d.genre == QLatin1String("copier"))
            QGuiApplication::clipboard()->setText(d.valeurs.value(0));
        else
            r.textes << QGuiApplication::clipboard()->text();
        rendre(r);
        return;
    }
    if (d.genre == QLatin1String("question")) question(parent, d, rendre);
    else if (d.genre == QLatin1String("saisie")) saisie(parent, d, rendre);
    else if (d.genre == QLatin1String("liste")) liste(parent, d, rendre);
    else fichier(parent, d, rendre);
}
