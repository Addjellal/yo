// BarresApp.cpp — « uitoolbar », « uipushtool » et « uitoggletool » : les
// barres d'outils qu'un programme pose dans une figure, ordinaire ou
// d'application.
//
// Comme un menu, une barre est un contrôle sans place ni widget dans la
// figure : le bureau en fait des QToolBar (BarresFigure.cpp). Un outil
// bascule garde son état dans « valeur » ; son rang parmi ses frères est dans
// app.rang, comme celui d'un menu.
//
// Les propriétés suivent les pages Toolbar, PushTool et ToggleTool de
// MathWorks.
#include <algorithm>
#include <string>

#include "ControlesInternes.h"
#include "matlibre/Erreur.h"
#include "matlibre/Interpreteur.h"

namespace matlibre {

using namespace controles;

namespace {

// L'image d'un outil : celle d'Icon, sinon celle de CData (« If the Icon and
// CData properties are both set, then the CData property is ignored »). La
// première se réduit pour tenir, la seconde se coupe en son centre.
void choisirImage(Interpreteur& it, Figure& f, Controle& c) {
    const Valeur* icone = autreValeur(f, c.identifiant, "Icon");
    const Valeur* cdata = autreValeur(f, c.identifiant, "CData");
    const bool lui = icone && !icone->estVide();
    c.app.miseEchelle = lui ? "scaledown" : "none";
    poserIcone(it, c, lui ? *icone : cdata ? *cdata : Valeur::vide(), lui ? "Icon" : "CData");
}

void lancer(Interpreteur& it, int figure, int identifiant, const char* rappel) {
    auto f = it.figures.find(figure);
    if (f == it.figures.end() || !f->second) return;
    const Controle* c = trouverControle(*f->second, identifiant);
    if (!c) return;   // un rappel d'avant l'a supprimé
    const Valeur source = poigneeControle(figure, *c);
    lancerRappelApp(it, figure, identifiant, rappel, source,
                    donneesEvenement("matlab.ui.eventdata.ActionData", source, "Action"));
}

}  // namespace

namespace controles {

bool estOutil(GenreControle g) {
    return g == GenreControle::AppOutil || g == GenreControle::AppOutilBascule;
}

bool estDeBarre(GenreControle g) { return g == GenreControle::AppBarre || estOutil(g); }

bool lireBarre(const Figure& f, const Controle& c, const std::string& nom, Valeur& sortie) {
    if (nom == "State") sortie = marche(!c.valeur.empty() && c.valeur[0] != 0);
    else if (nom == "Separator") sortie = marche(c.app.separateur);
    else if (nom == "HitTest" || nom.find("Callback") != std::string::npos) {
        const Valeur* v = autreValeur(f, c.identifiant, nom.c_str());
        sortie = v ? *v : Valeur::texte(nom == "HitTest" ? "on" : "");
    } else return false;
    return true;
}

bool ecrireBarre(Interpreteur& it, Figure& f, int identifiant, const std::string& nom,
                 const Valeur& v) {
    Controle* c = trouverControle(f, identifiant);
    if (nom == "Children") {
        reordonnerEnfants(f, identifiant, v);
        return true;
    }
    if (nom == "Separator") { c->app.separateur = lireMarche(v, nom); return true; }
    if (nom == "Icon" || nom == "CData") {
        Controle essai = *c;   // une image refusée ne change rien
        poserIcone(it, essai, v, nom);
        valeursDe(f, identifiant).autres[nom] =
            v.estTexte() || v.estChaine() ? Valeur::texte(v.versTexte()) : v;
        choisirImage(it, f, *c);
        return true;
    }
    if (nom == "HitTest") {
        valeursDe(f, identifiant).autres[nom] = marche(lireMarche(v, nom));
        return true;
    }
    if (nom == "State") {
        const double etat = lireMarche(v, nom) ? 1 : 0;
        if (!c->valeur.empty() && c->valeur[0] == etat) return true;
        c->valeur = {etat};
        // « Changing the state causes the appropriate OnCallback or
        // OffCallback function to execute » (page ToggleTool, State).
        lancer(it, f.numero, identifiant, etat != 0 ? "OnCallback" : "OffCallback");
        return true;
    }
    return false;
}

void executerEvenementBarre(Interpreteur& it, const std::shared_ptr<Figure>& f,
                            const EvenementControle& e) {
    Controle* c = trouverControle(*f, e.controle);
    if (!c || !estOutil(c->genre)) return;
    const int identifiant = c->identifiant;
    if (c->genre == GenreControle::AppOutilBascule) {
        // Le geste est la dernière écriture : la fenêtre se remet d'accord,
        // même si un rappel a écrit dans l'outil pendant qu'on cliquait.
        ++c->revision;
        const double etat = !e.valeur.empty() && e.valeur[0] != 0 ? 1 : 0;
        if (c->valeur.empty() || c->valeur[0] != etat) {
            c->valeur = {etat};
            lancer(it, e.figure, identifiant, etat != 0 ? "OnCallback" : "OffCallback");
        }
    }
    lancer(it, e.figure, identifiant, "ClickedCallback");
}

}  // namespace controles

}  // namespace matlibre
