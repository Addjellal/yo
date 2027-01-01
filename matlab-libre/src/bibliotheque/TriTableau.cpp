// TriTableau.cpp — « uitable » : ses lignes triées et ses colonnes déplacées
// par l'utilisateur, et l'événement DisplayDataChangedData.
//
// Data n'y change pas. DonneesApp garde l'ordre de ce qu'on voit, en rangs de
// Data ; Selection, Indices et Row comptent dans Data, ce qui commence par
// « Display » compte à l'écran (page Table Properties de MathWorks).
#include <algorithm>
#include <string>
#include <vector>

#include "ControlesInternes.h"
#include "matlibre/Erreur.h"
#include "matlibre/Interpreteur.h"

namespace matlibre {
namespace controles {

namespace {

// Pour chaque rang de Data, sa place à l'écran.
std::vector<double> placesVues(const std::vector<int>& ordre) {
    std::vector<double> places(ordre.size());
    for (std::size_t k = 0; k < ordre.size(); ++k)
        places[(std::size_t)ordre[k] - 1] = (double)k + 1;
    return places;
}

double place(const std::vector<double>& places, double rang) {
    return rang >= 1 && rang <= (double)places.size() ? places[(std::size_t)rang - 1] : rang;
}

bool naturel(const std::vector<int>& ordre) {
    for (std::size_t k = 0; k < ordre.size(); ++k)
        if (ordre[k] != (int)k + 1) return false;
    return true;
}

Valeur enRangs(const std::vector<int>& ordre) {
    return Valeur::ligne(std::vector<double>(ordre.begin(), ordre.end()));
}

// Les noms d'en-tête, dans l'ordre de l'écran ; 'numbered' reste ce qu'il est.
Valeur nomsVus(Interpreteur& it, const Figure& f, const Controle& c, const char* nom) {
    const auto& ordre = nom[0] == 'R' ? c.app.ordreLignes : c.app.ordreColonnes;
    Valeur noms;
    lireTableau(it, f, c, nom, noms);
    if (ordre.empty() || noms.estTexte() || noms.estVide()) return noms;
    const auto textes = textesDe(it, noms, nom);
    // Sans nom, une colonne en a un vide ; les noms de trop restent à la fin.
    std::vector<Valeur> vus;
    for (int r : ordre)
        vus.push_back(Valeur::texte((std::size_t)r <= textes.size()
                                        ? textes[(std::size_t)r - 1] : std::string()));
    for (std::size_t k = ordre.size(); k < textes.size(); ++k)
        vus.push_back(Valeur::texte(textes[k]));
    Valeur v = Valeur::celluleDims({(int)vus.size(), 1});
    for (std::size_t k = 0; k < vus.size(); ++k) v.cellules[k] = vus[k];
    return v;
}

}  // namespace

double ligneVue(const Controle& c, double ligne) {
    return place(placesVues(c.app.ordreLignes), ligne);
}

double colonneVue(const Controle& c, double colonne) {
    return place(placesVues(c.app.ordreColonnes), colonne);
}

double rangDonnee(const std::vector<int>& ordre, double vu) {
    return vu >= 1 && vu <= (double)ordre.size() ? ordre[(std::size_t)vu - 1] : vu;
}

std::vector<double> selectionVue(const Controle& c, const std::vector<double>& s,
                                 const std::string& type) {
    if (c.app.ordreLignes.empty() && c.app.ordreColonnes.empty()) return s;
    const auto lignes = placesVues(c.app.ordreLignes), colonnes = placesVues(c.app.ordreColonnes);
    std::vector<double> vue;
    if (type != "cell") {
        for (double r : s) vue.push_back(place(type == "row" ? lignes : colonnes, r));
        std::sort(vue.begin(), vue.end());
        return vue;
    }
    std::vector<std::pair<double, double>> cases;
    for (std::size_t k = 0; k + 1 < s.size(); k += 2)
        cases.push_back({place(lignes, s[k]), place(colonnes, s[k + 1])});
    std::sort(cases.begin(), cases.end());
    for (const auto& p : cases) vue.insert(vue.end(), {p.first, p.second});
    return vue;
}

Valeur donneesVues(Interpreteur& it, const Controle& c, const Valeur& data) {
    if (data.estVide() || (c.app.ordreLignes.empty() && c.app.ordreColonnes.empty())) return data;
    auto r = it.appeler("matlibre_tableau_vue",
                        {data, enRangs(c.app.ordreLignes), enRangs(c.app.ordreColonnes)}, 1);
    return r.empty() ? data : r[0];
}

void oublierTri(Controle& c) {
    c.app.ordreLignes.clear();
    c.app.ordreColonnes.clear();
    c.app.colonneTriee = 0;
}

void reglerTri(Interpreteur& it, Figure& f, int identifiant) {
    Controle* c = trouverControle(f, identifiant);
    // ColumnName peut donner des colonnes de plus à Data.
    if (c->app.ordreColonnes.size() != c->app.colonnesTableur.size())
        c->app.ordreColonnes.clear();
    const Valeur* demande = autreValeur(f, identifiant, "ColumnSortable");
    const Valeur* data = autreValeur(f, identifiant, "Data");
    std::vector<double> possibles;
    bool une = false;
    if (demande) une = std::any_of(demande->re.begin(), demande->re.end(),
                                   [](double x) { return x != 0; });
    if (une && data && !data->estVide()) {
        const Valeur d = *demande;
        auto r = it.appeler("matlibre_tableau_triables", {*data}, 1);
        c = trouverControle(f, identifiant);
        if (!c) return;
        if (!r.empty()) possibles.assign(r[0].re.begin(), r[0].re.end());
        for (std::size_t j = 0; j < possibles.size() && j < c->app.colonnesTableur.size(); ++j) {
            ColonneTableau& col = c->app.colonnesTableur[j];
            const bool permise = d.nelem() == 1 || (j < d.re.size() && d.re[j] != 0);
            col.melangee = permise && possibles[j] == 0 && c->app.colonneTriee == (int)j + 1;
            possibles[j] = permise && (possibles[j] != 0 || col.melangee);
        }
    }
    auto& colonnes = c->app.colonnesTableur;
    for (std::size_t j = 0; j < colonnes.size(); ++j) {
        colonnes[j].triable = j < possibles.size() && possibles[j] != 0;
        colonnes[j].melangee = colonnes[j].triable && colonnes[j].melangee;
    }
}

void direVueChangee(Interpreteur& it, const std::shared_ptr<Figure>& f, int identifiant,
                    const char* geste, double colonne, const Valeur& choixAvant) {
    const Controle* c = trouverControle(*f, identifiant);
    if (!c) return;
    const Valeur source = poigneeControle(f->numero, *c);
    Valeur vue = donneesEvenement("matlab.ui.eventdata.DisplayDataChangedData", source,
                                  "DisplayDataChanged");
    Valeur variable = Valeur::texte(""), choix;
    const Valeur* data = autreValeur(*f, identifiant, "Data");
    if (data && data->classe == Classe::Objet && data->nomObjet == "table") {
        const auto noms = lignesDe(data->champ("NomsVariables"), GenreControle::Saisie);
        if (colonne <= (double)noms.size())
            variable = Valeur::texte(noms[(std::size_t)colonne - 1]);
    }
    lireTableau(it, *f, *c, "DisplaySelection", choix);
    vue.poserChamp("DisplayRowName", nomsVus(it, *f, *c, "RowName"));
    vue.poserChamp("DisplayColumnName", nomsVus(it, *f, *c, "ColumnName"));
    vue.poserChamp("Interaction", Valeur::texte(geste));
    vue.poserChamp("InteractionColumn", Valeur::scalaire(colonne));
    vue.poserChamp("InteractionDisplayColumn", Valeur::scalaire(colonneVue(*c, colonne)));
    vue.poserChamp("InteractionVariable", variable);
    vue.poserChamp("DisplaySelection", choix);
    vue.poserChamp("PreviousDisplaySelection", choixAvant);
    lancerRappelApp(it, f->numero, identifiant, "DisplayDataChangedFcn", source, vue);
}

void trierTableau(Interpreteur& it, const std::shared_ptr<Figure>& f, int identifiant,
                  const EvenementControle& e) {
    Controle* c = trouverControle(*f, identifiant);
    ++c->revision;
    const double j = e.valeur.empty() ? 0 : e.valeur[0];
    const Valeur* data = autreValeur(*f, identifiant, "Data");
    if (!(j >= 1) || j > (double)c->app.colonnesTableur.size() || !data ||
        !c->app.colonnesTableur[(std::size_t)j - 1].triable)
        return;
    Valeur avant;
    lireTableau(it, *f, *c, "DisplaySelection", avant);
    // Croissant, décroissant, puis comme dans Data.
    const bool meme = c->app.colonneTriee == (int)j;
    const int triee = c->app.colonneTriee;
    const bool melangee = triee >= 1 && c->app.colonnesTableur[(std::size_t)triee - 1].melangee;
    std::vector<int> ordre;
    if (meme && (c->app.triDescendant || melangee)) {
        c->app.colonneTriee = 0;
    } else {
        auto r = it.appeler("matlibre_tableau_ordre",
                            {*data, Valeur::scalaire(j), Valeur::booleen(meme)}, 1);
        c = trouverControle(*f, identifiant);
        if (!c || r.empty() || r[0].nelem() != (std::size_t)c->app.lignesTableau) return;
        for (double x : r[0].re) ordre.push_back((int)x);
        c->app.colonneTriee = (int)j;
        c->app.triDescendant = meme;
    }
    c->app.ordreLignes = naturel(ordre) ? std::vector<int>{} : ordre;
    if (melangee) reglerTri(it, *f, identifiant);   // elle ne se trie plus
    direVueChangee(it, f, identifiant, "sort", j, avant);
}

void deplacerColonne(Interpreteur& it, const std::shared_ptr<Figure>& f, int identifiant,
                     const EvenementControle& e) {
    Controle* c = trouverControle(*f, identifiant);
    ++c->revision;
    const int n = c->app.colonnesTableau;
    if (!c->app.deplacable || e.valeur.size() != 2) return;
    const double de = e.valeur[0], vers = e.valeur[1];
    if (!(de >= 1 && de <= n && vers >= 1 && vers <= n) || de == vers) return;
    Valeur avant;
    lireTableau(it, *f, *c, "DisplaySelection", avant);
    std::vector<int> ordre = c->app.ordreColonnes;
    if (ordre.empty())
        for (int j = 1; j <= n; ++j) ordre.push_back(j);
    const int colonne = ordre[(std::size_t)de - 1];
    ordre.erase(ordre.begin() + (std::ptrdiff_t)de - 1);
    ordre.insert(ordre.begin() + (std::ptrdiff_t)vers - 1, colonne);
    c->app.ordreColonnes = naturel(ordre) ? std::vector<int>{} : ordre;
    direVueChangee(it, f, identifiant, "rearrange", colonne, avant);
}

}  // namespace controles
}  // namespace matlibre
