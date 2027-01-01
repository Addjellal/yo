// ProgresApp.cpp — « uiprogressdlg » : la boîte qui montre où en est un calcul.
//
// Elle est, comme celles d'« uialert » et d'« uiconfirm », un AppDialogue posé
// sur toute la fenêtre, mais le programme en garde la poignée. Ses exemples
// n'appellent pas « drawnow » dans leur boucle : ce qu'on y écrit part aussitôt
// au bureau, et CancelRequested voit le clic sans attendre que les gestes soient
// traités. Aucun rappel ne s'exécute pour autant.
//
// Les propriétés suivent la page ProgressDialog de MathWorks.
#include <string>

#include "ControlesInternes.h"
#include "matlibre/Erreur.h"
#include "matlibre/Interpreteur.h"

namespace matlibre {

bool estProgres(const Controle& c) {
    return c.genre == GenreControle::AppDialogue && c.app.variante == "progress";
}

namespace controles {

namespace {

// Posée quand la boîte est entière : ses premières propriétés ne partent pas
// une à une.
const char* const MONTREE = "Montree";

[[noreturn]] void refuser(const std::string& nom, const std::string& attendu) {
    erreur("MATLAB:hg:InvalidProperty",
           "Invalid value for '" + nom + "' property: " + attendu);
}

void ecrireIcone(Interpreteur& it, Controle& c, const Valeur& v) {
    if (v.estTexte() || v.estChaine() || v.estVide()) {
        const std::string nom = v.estVide() ? std::string() : v.versTexte();
        std::string icone = nom;
        bool connue = nom.empty();
        for (const char* p : {"question", "info", "success", "warning", "error"})
            if (memeNom(nom, p)) {
                icone = p;
                connue = true;
            }
        if (!connue) {
            icone = fichierImage(it, nom);
            if (icone.empty())
                refuser("Icon", "specify 'question', 'info', 'success', 'warning', 'error', "
                                "or an image file.");
        }
        c.icone = icone;
        c.app.pixels.reset();
        return;
    }
    c.app.pixels = pixelsOuErreur(v, "Icon");
    c.icone.clear();
}

}  // namespace

void preparerProgres(Controle& c) {
    c.valeur = {0};
    c.app.message = {};
    c.chaine = {"Cancel"};
}

bool lireProgres(Interpreteur& it, const Figure& f, const Controle& c, const std::string& nom,
                 Valeur& sortie) {
    if (nom == "Value") sortie = Valeur::scalaire(c.valeur.empty() ? 0 : c.valeur[0]);
    else if (nom == "Cancelable") sortie = marche(c.app.annulable);
    else if (nom == "CancelText") sortie = Valeur::texte(c.chaine.empty() ? "" : c.chaine[0]);
    else if (nom == "Indeterminate") sortie = marche(c.app.indetermine);
    else if (nom == "ShowPercentage") sortie = marche(c.app.pourcentage);
    else if (nom == "CancelRequested")
        sortie = Valeur::booleen(
            c.app.annulation ||
            (c.app.annulable && it.crochetProgres &&
             it.crochetProgres(it, f.numero, c.identifiant, nullptr)));
    else if (nom == "Message" && !autreValeur(f, c.identifiant, "Message"))
        sortie = Valeur::texte("");
    else return false;
    return true;
}

void ecrireProgres(Interpreteur& it, Figure& f, Controle& c, const std::string& nom,
                   const Valeur& v) {
    ValeursControle& vals = valeursDe(f, c.identifiant);
    if (nom == "CancelRequested")
        erreur("MATLAB:hg:propswch:PropertyReadOnly",
               "Unable to set the 'CancelRequested' property: it is read-only.");
    if (nom == "Value") {
        const double x = scalaireOuErreur(v, nom);
        if (!(x >= 0 && x <= 1)) refuser(nom, "specify a number between 0 and 1.");
        c.valeur = {x};
    } else if (nom == "Message") {
        c.app.message = textesDe(it, v, nom);
        vals.autres[nom] = v.estCellule() || v.nelem() > 1
                               ? v
                               : Valeur::texte(v.estVide() ? "" : v.versTexte());
    } else if (nom == "Title") {
        c.titre = texteOuErreur(v, nom);
    } else if (nom == "CancelText") {
        c.chaine = {texteOuErreur(v, nom)};
    } else if (nom == "Cancelable") {
        c.app.annulable = lireMarche(v, nom);
    } else if (nom == "Indeterminate") {
        c.app.indetermine = lireMarche(v, nom);
    } else if (nom == "ShowPercentage") {
        c.app.pourcentage = lireMarche(v, nom);
    } else if (nom == "Interpreter") {
        c.app.interprete = choix(v, nom, {"none", "tex", "latex", "html"});
    } else if (nom == "Icon") {
        ecrireIcone(it, c, v);
        vals.autres[nom] = v.estVide() ? Valeur::texte("") : v;
    }
    if (it.crochetProgres && vals.autres.count(MONTREE))
        it.crochetProgres(it, f.numero, c.identifiant, &c);
}

void ouvrirProgres(Interpreteur& it, Figure& f, const Controle& c) {
    valeursDe(f, c.identifiant).autres[MONTREE] = Valeur::booleen(true);
    ecrireDialogueConsole(it, c);
    if (it.crochetMontrerFigures) it.crochetMontrerFigures(it);
}

void executerEvenementProgres(Interpreteur& it, Figure& f, const EvenementControle& e) {
    Controle* c = trouverControle(f, e.controle);
    if (!c) return;
    // « press Ctrl+C while the dialog box has focus. Then, click the close
    // button » : la boîte s'en va, annulable ou non.
    if (e.action == "close") supprimerControle(it, f.numero, e.controle);
    else if (c->app.annulable) c->app.annulation = true;
}

}  // namespace controles
}  // namespace matlibre
