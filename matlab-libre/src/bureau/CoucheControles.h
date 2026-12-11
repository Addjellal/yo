// CoucheControles.h — les uicontrol d'une figure en vrais widgets Qt.
//
// La figure du moteur (Graphique.h, struct Controle) dit ce qu'il faut
// montrer ; cette couche crée les widgets correspondants par-dessus la
// vue qui peint les axes, les tient à jour, et renvoie les gestes de
// l'utilisateur (EvenementControle) sans rien écrire elle-même dans le
// modèle : c'est le fil de calcul qui les applique, puis lance le rappel.
//
// Le geste de l'utilisateur prévaut : un widget n'est réécrit que lorsque
// le programme a touché au contrôle (sa révision a changé), et jamais
// pendant qu'on le manipule — un curseur tenu, un champ en cours de frappe.
#pragma once

#include <QObject>
#include <QPointer>
#include <QSet>
#include <QWidget>
#include <cstdint>
#include <map>

#include "matlibre/Controles.h"

class CoucheControles : public QObject {
    Q_OBJECT
public:
    CoucheControles(QWidget* hote, QObject* parent = nullptr);

    // Met les widgets d'accord avec la figure : crée, règle, retire.
    void appliquer(const matlibre::Figure& figure);
    // Le widget d'un contrôle (les tests le cliquent), nul s'il n'y en a pas.
    QWidget* widget(int identifiant) const;
    bool vide() const { return entrees_.empty(); }

signals:
    void evenement(const matlibre::EvenementControle& e);

protected:
    bool eventFilter(QObject* objet, QEvent* evenement) override;

private:
    struct Entree {
        QPointer<QWidget> widget;
        matlibre::Controle modele;
        std::uint64_t revisionVue = ~0ULL;
        // Un champ dont l'utilisateur a changé le texte sans le valider.
        bool modifie = false;
    };

    QWidget* creer(const matlibre::Controle& c, QWidget* parent);
    void brancher(int identifiant, QWidget* w, matlibre::GenreControle genre);
    void poserValeurs(Entree& e);
    void poserApparence(Entree& e);
    void disposer();
    QWidget* parentDe(const matlibre::Controle& c) const;
    void oublier(QWidget* w);
    QRect zoneInterieure(QWidget* conteneur) const;
    bool manipule(const Entree& e) const;
    void envoyerTexte(int identifiant);
    void envoyerValeur(int identifiant, const std::vector<double>& valeur,
                       bool doubleClic = false);

    QWidget* hote_;
    int figure_ = 0;
    std::map<int, Entree> entrees_;
    // Les widgets « inactive » : visibles, mais qui avalent souris et
    // clavier sans rien faire.
    QSet<QObject*> inactifs_;
};
