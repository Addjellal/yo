// Mosaiques.cpp — les dispositions en tuiles : tiledlayout, nexttile, l'objet
// TiledChartLayout et ses propriétés, et le titre commun de sgtitle. La place
// des tuiles se calcule dans PlaceMosaiques.cpp.
#include "Mosaiques.h"

#include <algorithm>
#include <cmath>
#include <functional>

#include "matlibre/Bibliotheque.h"
#include "matlibre/Controles.h"
#include "matlibre/Erreur.h"
#include "AspectTextes.h"
#include "ControlesInternes.h"
#include "ObjetsTraces.h"

namespace matlibre {
namespace {

const char* CLASSE_TUILE = "matlab.graphics.layout.TiledChartLayoutOptions";

using controles::memeNom;
using Sorte = ElementMosaique::Sorte;

std::string enBas(std::string s) {
    for (auto& c : s) c = (char)std::tolower((unsigned char)c);
    return s;
}

bool estMot(const Valeur& v) { return v.estTexte() || (v.estChaine() && v.nelem() == 1); }

[[noreturn]] void refuser(const std::string& nom, const std::string& attendu) {
    erreur("MATLAB:hg:InvalidProperty",
           "Error setting property '" + nom + "'. Value must be " + attendu + ".");
}

[[noreturn]] void refuserLecture(const std::string& nom) {
    erreur("MATLAB:class:SetProhibited",
           "Unable to set the '" + nom +
               "' property of class 'TiledChartLayout' because it is read-only.");
}

std::string motParmi(const std::string& nom, const Valeur& v,
                     std::initializer_list<const char*> permis) {
    const std::string s = estMot(v) ? enBas(v.versTexte()) : std::string();
    std::string liste;
    for (const char* p : permis) {
        if (s == p) return s;
        liste += std::string(liste.empty() ? "'" : ", '") + p + "'";
    }
    refuser(nom, "one of: " + liste);
}

// Des entiers strictement positifs, COMBIEN en tout.
bool entiers(const Valeur& v, std::size_t combien, int* sortie) {
    if (!v.estNumerique() || v.nelem() != combien) return false;
    for (std::size_t k = 0; k < combien; ++k) {
        const double x = v.nelem() == 1 ? v.scal() : v.re[k];
        if (!(x >= 1) || x != std::floor(x) || x > 10000) return false;
        sortie[k] = (int)x;
    }
    return true;
}

Valeur poigneeCadre(const char* classe, int figure, int identifiant) {
    Valeur v = Valeur::structureVide();
    v.poserChamp("NumeroFigure", Valeur::scalaire(figure));
    v.poserChamp("NumeroAxe", Valeur::scalaire(identifiant));
    v.classe = Classe::Objet;
    v.nomObjet = classe;
    return v;
}

Valeur aucunObjet() {
    Valeur v = Valeur::structureVide();
    v.classe = Classe::Objet;
    v.nomObjet = "matlab.graphics.GraphicsPlaceholder";
    v.dims = {0, 0};
    return v;
}

std::shared_ptr<Figure> figureDe(Interpreteur& it, const Valeur& p) {
    const auto f = it.figures.find((int)p.champ("NumeroFigure", 0).scal());
    if (f == it.figures.end() || !f->second)
        erreur("MATLAB:class:InvalidHandle", "Invalid or deleted object.");
    return f->second;
}

std::shared_ptr<Axes> cadreDesigne(Interpreteur& it, const Valeur& p) {
    if (auto a = cadreDe(*figureDe(it, p), (int)p.champ("NumeroAxe", 0).scal())) return a;
    erreur("MATLAB:class:InvalidHandle", "Invalid or deleted object.");
}

Valeur poigneeAxeRange(const Figure& f, int identifiant) {
    return poigneeCadre(classeAxes(f, identifiant), f.numero, identifiant);
}

// Le parent d'une mosaïque ou d'un titre commun.
Valeur parentDuCadre(const Figure& f, const Axes& a) {
    if (a.mosaique) return poigneeMosaique(f.numero, a.mosaique);
    if (const Controle* c = a.conteneur ? trouverControle(f, a.conteneur) : nullptr)
        return controles::poigneeControle(f.numero, *c);
    return controles::poigneeFigure(f.numero);
}

// Vrai si A est M ou l'une de celles qui la portent.
bool estDessous(const Figure& f, int m, int a) {
    for (int tour = 0; m && tour < 100; ++tour) {
        if (m == a) return true;
        const auto mere = mosaiqueDe(f, m);
        m = mere ? mere->mosaique : 0;
    }
    return false;
}

// Tout ce que porte une mosaïque suit son conteneur.
void suivreConteneur(Figure& f, int mosaique, int conteneur) {
    for (const auto& a : f.axes)
        if (a && a->mosaique == mosaique) a->conteneur = conteneur;
    for (const auto& m : f.mosaiques)
        if (m && m->mosaique == mosaique) {
            m->conteneur = conteneur;
            suivreConteneur(f, m->identifiant, conteneur);
        }
}

std::shared_ptr<Mosaique> nouvelleMosaique(Figure& f) {
    auto m = std::make_shared<Mosaique>();
    m->identifiant = f.prochainIdentifiant++;
    m->cadre = true;
    f.mosaiques.push_back(m);
    return m;
}

bool estParent(const Valeur& v) {
    return v.classe == Classe::Objet && v.nelem() == 1 &&
           (controles::estPoigneeFigure(v) || controles::estPoigneeControle(v) ||
            estPoigneeMosaique(v));
}

}  // namespace

bool estPoigneeMosaique(const Valeur& v) {
    return v.classe == Classe::Objet && v.nomObjet == CLASSE_MOSAIQUE;
}

bool estPoigneeTitreCommun(const Valeur& v) {
    return v.classe == Classe::Objet && v.nomObjet == CLASSE_TITRE_COMMUN;
}

Valeur poigneeMosaique(int figure, int identifiant) {
    return poigneeCadre(CLASSE_MOSAIQUE, figure, identifiant);
}

Valeur poigneeTitreCommun(int figure, int identifiant) {
    return poigneeCadre(CLASSE_TITRE_COMMUN, figure, identifiant);
}

std::shared_ptr<Mosaique> mosaiqueDesignee(Interpreteur& it, const Valeur& p) {
    if (auto m = mosaiqueDe(*figureDe(it, p), (int)p.champ("NumeroAxe", 0).scal())) return m;
    erreur("MATLAB:class:InvalidHandle", "Invalid or deleted object.");
}

std::vector<int> enfantsMosaique(const Figure& f, const Mosaique& m) {
    std::vector<int> enfants;
    for (const ElementMosaique& e : elementsMosaique(f, m.identifiant))
        if (e.sorte == Sorte::Axe || e.sorte == Sorte::Mosaique) enfants.push_back(e.identifiant);
    // Le dernier créé en tête ; puis l'ordre qu'un programme a donné, sous ce
    // qui est venu depuis.
    std::sort(enfants.begin(), enfants.end(), std::greater<int>());
    auto rang = [&](int e) {
        const auto ou = std::find(m.ordre.begin(), m.ordre.end(), e);
        return ou == m.ordre.end() ? (std::ptrdiff_t)-1 : ou - m.ordre.begin();
    };
    std::stable_sort(enfants.begin(), enfants.end(),
                     [&](int a, int b) { return rang(a) < rang(b); });
    return enfants;
}

bool proprieteDeCadre(const std::string& nom) {
    static const char* const noms[] = {
        "Position", "InnerPosition", "OuterPosition", "PositionConstraint", "Units", "Title",
        "Subtitle", "XLabel", "YLabel", "Visible", "UserData", "Tag", "HandleVisibility",
        "CreateFcn", "DeleteFcn", "Interruptible", "BusyAction", "BeingDeleted"};
    return std::any_of(std::begin(noms), std::end(noms),
                       [&](const char* n) { return memeNom(nom, n); });
}

Valeur lireTuile(int mosaique, const Tuile& tuile, bool emprise) {
    Valeur v = Valeur::structureVide();
    v.classe = Classe::Objet;
    if (!mosaique) {
        // « empty LayoutOptions array »
        v.dims = {0, 0};
        v.nomObjet = "matlab.ui.layout.LayoutOptions";
        return v;
    }
    v.nomObjet = CLASSE_TUILE;
    v.poserChamp("Tile", tuile.bord.empty() ? Valeur::scalaire(tuile.numero)
                                            : Valeur::texte(tuile.bord));
    if (emprise)
        v.poserChamp("TileSpan",
                     Valeur::ligne({(double)tuile.emprise[0], (double)tuile.emprise[1]}));
    return v;
}

void ecrireTuile(const Figure& f, int mosaique, Tuile& tuile, const Valeur& v, bool emprise) {
    const auto m = mosaique ? mosaiqueDe(f, mosaique) : nullptr;
    // « this property is empty and has no effect »
    if (!m) return;
    if (!(v.classe == Classe::Objet || v.estStructure()) || v.nelem() != 1 || !v.aChamp("Tile"))
        refuser("Layout", "a TiledChartLayoutOptions object");
    Tuile neuve;
    const Valeur numero = v.champ("Tile");
    if (estMot(numero)) {
        neuve.bord = motParmi("Tile", numero, {"north", "south", "east", "west"});
    } else if (!entiers(numero, 1, &neuve.numero)) {
        refuser("Tile", "a positive integer, 'north', 'south', 'east', or 'west'");
    }
    if (emprise && v.aChamp("TileSpan") && !entiers(v.champ("TileSpan"), 2, neuve.emprise))
        refuser("TileSpan", "a two-element vector of positive integers");
    if (m->arrangement == "fixed" && neuve.bord.empty() &&
        !tuileDansGrille(*m, neuve, {m->lignes, m->colonnes}))
        erreur("MatLibre:tiledlayout:TileOutOfGrid", "The tile does not fit in the layout.");
    tuile = neuve;
}

bool lireMosaique(Interpreteur& it, const Valeur& p, const std::string& nom, Valeur& sortie) {
    const auto f = figureDe(it, p);
    const auto m = mosaiqueDesignee(it, p);
    if (memeNom(nom, "Type")) sortie = Valeur::texte("tiledlayout");
    else if (memeNom(nom, "GridSize")) {
        const std::array<int, 2> g = grilleMosaique(*f, *m);
        sortie = Valeur::ligne({(double)g[0], (double)g[1]});
    }
    else if (memeNom(nom, "TileArrangement")) sortie = Valeur::texte(m->arrangement);
    else if (memeNom(nom, "TileSpacing")) sortie = Valeur::texte(m->espacement);
    else if (memeNom(nom, "Padding")) sortie = Valeur::texte(m->marge);
    else if (memeNom(nom, "TileIndexing"))
        sortie = Valeur::texte(m->parColonnes ? "columnmajor" : "rowmajor");
    else if (memeNom(nom, "GridSizeChangedFcn")) {
        const auto r = m->communes.autres.find("gridsizechangedfcn");
        sortie = r == m->communes.autres.end() ? Valeur::texte("") : r->second;
    }
    else if (memeNom(nom, "Layout")) sortie = lireTuile(m->mosaique, m->tuile, true);
    else if (memeNom(nom, "Parent")) sortie = parentDuCadre(*f, *m);
    else if (memeNom(nom, "Children")) {
        std::vector<Valeur> enfants;
        for (int e : enfantsMosaique(*f, *m)) enfants.push_back(poigneeAxeRange(*f, e));
        sortie = controles::tableauPoignees(enfants);
    }
    else return false;
    return true;
}

bool ecrireMosaique(Interpreteur& it, const Valeur& p, const std::string& nom, const Valeur& v) {
    const auto f = figureDe(it, p);
    const auto m = mosaiqueDesignee(it, p);
    if (memeNom(nom, "GridSize")) {
        int g[2];
        if (!entiers(v, 2, g)) refuser("GridSize", "a two-element vector of positive integers");
        // « You can set this property only when all the tiles in the layout
        // are empty » ; l'écrire « sets the TileArrangement property to
        // 'fixed' ».
        if (!elementsMosaique(*f, m->identifiant).empty())
            erreur("MatLibre:tiledlayout:NotEmpty",
                   "Unable to set GridSize when TiledChartLayout is not empty");
        m->lignes = g[0];
        m->colonnes = g[1];
        m->arrangement = "fixed";
        annoncerGrilles(it, f->numero);
    } else if (memeNom(nom, "TileArrangement") || memeNom(nom, "Type")) {
        refuserLecture(memeNom(nom, "Type") ? "Type" : "TileArrangement");
    } else if (memeNom(nom, "TileSpacing")) {
        const std::string e =
            motParmi("TileSpacing", v, {"loose", "compact", "tight", "none", "normal"});
        m->espacement = e == "normal" ? "loose" : e;
    } else if (memeNom(nom, "Padding")) {
        const std::string e =
            motParmi("Padding", v, {"loose", "compact", "tight", "normal", "none"});
        m->marge = e == "normal" ? "loose" : e == "none" ? "tight" : e;
    } else if (memeNom(nom, "TileIndexing")) {
        m->parColonnes = motParmi("TileIndexing", v, {"rowmajor", "columnmajor"}) == "columnmajor";
        annoncerGrilles(it, f->numero);
    } else if (memeNom(nom, "GridSizeChangedFcn")) {
        m->communes.autres["gridsizechangedfcn"] =
            controles::rappelOuErreur(v, "GridSizeChangedFcn");
    } else if (memeNom(nom, "Layout")) {
        ecrireTuile(*f, m->mosaique, m->tuile, v, true);
        annoncerGrilles(it, f->numero);
    } else if (memeNom(nom, "Parent")) {
        int conteneur = 0, mere = 0;
        const auto autre = conteneurDonne(it, v, conteneur, &mere);
        if (autre != f)
            erreur("MATLAB:hg:InvalidProperty",
                   "Moving a layout to another figure is not supported. Use COPYOBJ, then DELETE.");
        if (mere && estDessous(*f, mere, m->identifiant))
            erreur("MATLAB:hg:InvalidProperty", "A layout cannot be its own parent.");
        const TaillesConteneurs avant = taillesConteneurs(*f);
        if (mere != m->mosaique) m->tuile = Tuile();
        m->mosaique = mere;
        m->conteneur = conteneur;
        suivreConteneur(*f, m->identifiant, conteneur);
        garderPlacesFixes(*f, avant);
        annoncerGrilles(it, f->numero);
    } else if (memeNom(nom, "Children")) {
        // « reorder the children by setting the property to a permutation of
        // itself »
        std::vector<int> demandes, avant = enfantsMosaique(*f, *m);
        for (std::size_t k = 0; v.classe == Classe::Objet && k < v.nelem(); ++k)
            if (v.aChamp("NumeroAxe")) demandes.push_back((int)v.champ("NumeroAxe", k).scal());
        std::vector<int> tries = demandes;
        std::sort(tries.begin(), tries.end());
        std::sort(avant.begin(), avant.end());
        if (tries != avant)
            erreur("MATLAB:hg:InvalidProperty",
                   "Children can only be set to a permutation of itself.");
        m->ordre = demandes;
    } else {
        return false;
    }
    return true;
}

// Page « sgtitle Text Properties » : ni Position, ni Units, ni Rotation.
bool lireTitreCommun(Interpreteur& it, const Valeur& p, const std::string& nom, Valeur& sortie) {
    const auto f = figureDe(it, p);
    const auto t = cadreDesigne(it, p);
    const double impose = texteAxeDe(*t, "title").aspect.taille;
    if (memeNom(nom, "Type")) sortie = Valeur::texte("subplottext");
    else if (memeNom(nom, "Parent")) sortie = parentDuCadre(*f, *t);
    else if (memeNom(nom, "Children")) sortie = aucunObjet();
    else if (memeNom(nom, "FontSizeMode")) sortie = Valeur::texte(impose > 0 ? "manual" : "auto");
    else if (memeNom(nom, "FontSize") && !(impose > 0))
        sortie = Valeur::scalaire(
            13 / pointsParUnite(texteAxeDe(*t, "title").aspect.unitesPolice, *f, *t));
    else if (memeNom(nom, "VerticalAlignment") || memeNom(nom, "Rotation") ||
             memeNom(nom, "Position") || memeNom(nom, "Units") || memeNom(nom, "Clipping"))
        return false;
    else return lireTexteAxe(*f, *t, "title", nom, sortie);
    return true;
}

bool ecrireTitreCommun(Interpreteur& it, const Valeur& p, const std::string& nom,
                       const Valeur& v) {
    const auto f = figureDe(it, p);
    const auto t = cadreDesigne(it, p);
    if (memeNom(nom, "Type") || memeNom(nom, "Children"))
        erreur("MATLAB:class:SetProhibited",
               "Unable to set '" + nom + "', because it is read-only.");
    if (memeNom(nom, "FontSizeMode")) {
        AspectTexte& a = t->textes["title"].aspect;
        if (motParmi("FontSizeMode", v, {"auto", "manual"}) == "auto") a.taille = 0;
        else if (!(a.taille > 0)) a.taille = 13;
        return true;
    }
    if (memeNom(nom, "VerticalAlignment") || memeNom(nom, "Rotation") ||
        memeNom(nom, "Position") || memeNom(nom, "Units") || memeNom(nom, "Clipping"))
        return false;
    return ecrireTexteAxe(*f, *t, "title", nom, v);
}

void supprimerCadre(Interpreteur& it, int figure, int identifiant) {
    auto vivante = [&]() -> std::shared_ptr<Figure> {
        const auto f = it.figures.find(figure);
        return f == it.figures.end() ? nullptr : f->second;
    };
    std::shared_ptr<Figure> f = vivante();
    if (!f) return;
    if (const auto m = mosaiqueDe(*f, identifiant)) {
        // Ses enfants d'abord. Un rappel peut tout changer : on relit.
        for (int e : enfantsMosaique(*f, *m)) {
            f = vivante();
            if (!f) return;
            if (crochetSupprimerGraphique)
                crochetSupprimerGraphique(it, poigneeAxeRange(*f, e));
        }
    }
    f = vivante();
    const auto a = f ? cadreDe(*f, identifiant) : nullptr;
    if (!a) return;
    prevenirSuppression(it, figure, a);
    f = vivante();
    if (!f) return;
    auto retirer = [&](auto& liste) {
        liste.erase(std::remove_if(liste.begin(), liste.end(),
                                   [&](const auto& x) {
                                       return x && x->identifiant == identifiant;
                                   }),
                    liste.end());
    };
    retirer(f->mosaiques);
    retirer(f->titresCommuns);
}

int copierMosaique(const Figure& de, const Mosaique& m, Figure& f, int conteneur, int mosaique,
                   bool rappels) {
    auto sansRappels = [&](Communes& c) {
        if (!rappels)
            for (const char* nom : {"createfcn", "deletefcn", "gridsizechangedfcn"})
                c.autres.erase(nom);
    };
    // Les copies n'entrent dans la figure qu'à la fin : posées dans une fille
    // de la source, elles s'y copieraient elles-mêmes.
    std::vector<std::shared_ptr<Mosaique>> mosaiques;
    std::vector<std::shared_ptr<Axes>> axes;
    std::function<int(const Mosaique&, int)> copier = [&](const Mosaique& source, int mere) {
        auto copie = std::make_shared<Mosaique>(source);
        const int numero = copie->identifiant = f.prochainIdentifiant++;
        copie->conteneur = conteneur;
        copie->mosaique = mere;
        copie->ordre.clear();
        sansRappels(copie->communes);
        mosaiques.push_back(copie);
        for (const ElementMosaique& e : elementsMosaique(de, source.identifiant)) {
            if (e.sorte == Sorte::Mosaique) {
                if (const auto fille = mosaiqueDe(de, e.identifiant)) copier(*fille, numero);
            } else if (e.sorte == Sorte::Axe) {
                auto axe = std::make_shared<Axes>(*cadreDe(de, e.identifiant));
                axe->identifiant = f.prochainIdentifiant++;
                axe->conteneur = conteneur;
                axe->mosaique = numero;
                sansRappels(axe->communes);
                for (Serie& s : axe->series) sansRappels(s.communes);
                axes.push_back(axe);
            }
        }
        return numero;
    };
    const int numero = copier(m, mosaique);
    // Chez une autre mère, elle prend la première tuile, comme un axe.
    if (&de != &f || mosaique != m.mosaique) mosaiques.front()->tuile = Tuile();
    f.mosaiques.insert(f.mosaiques.end(), mosaiques.begin(), mosaiques.end());
    f.axes.insert(f.axes.end(), axes.begin(), axes.end());
    return numero;
}

void annoncerGrilles(Interpreteur& it, int figure) {
    const auto trouvee = it.figures.find(figure);
    if (trouvee == it.figures.end() || !trouvee->second) return;
    const auto f = trouvee->second;
    const auto mosaiques = f->mosaiques;
    for (const auto& m : mosaiques) {
        if (!m || !mosaiqueDe(*f, m->identifiant)) continue;
        const std::array<int, 2> g = grilleMosaique(*f, *m);
        const double avant[2] = {(double)m->grilleVue[0], (double)m->grilleVue[1]};
        if (g[0] == m->grilleVue[0] && g[1] == m->grilleVue[1]) continue;
        std::copy(g.begin(), g.end(), m->grilleVue);
        const auto rappel = m->communes.autres.find("gridsizechangedfcn");
        if (rappel == m->communes.autres.end() || rappel->second.estVide()) continue;
        const Valeur source = poigneeMosaique(figure, m->identifiant);
        Valeur donnees = controles::donneesEvenement("matlab.graphics.eventdata.GridSizeChanged",
                                                     source, "GridSizeChanged");
        donnees.poserChamp("OldGridSize", Valeur::ligne({avant[0], avant[1]}));
        donnees.poserChamp("NewGridSize", Valeur::ligne({(double)g[0], (double)g[1]}));
        const Valeur fonction = rappel->second;
        controles::lancerRappel(it, fonction, source, donnees, figure,
                                "TiledChartLayout GridSizeChangedFcn");
    }
}

namespace {

#define FONCTION(nom) \
    std::vector<Valeur> nom(Interpreteur& it, Arguments args, int nargout)

// tiledlayout(m,n), tiledlayout(arrangement), tiledlayout, chacune avec un
// parent en tête et des propriétés par paires.
FONCTION(fnTiledlayout) {
    std::size_t k = 0;
    Valeur parent;
    bool parentDonne = false;
    if (!args.empty() && args[0].classe == Classe::Objet) {
        if (!estParent(args[0]))
            erreur("MATLAB:hg:InvalidParent",
                   "The parent of a layout must be a Figure, Panel, Tab, or TiledChartLayout "
                   "object.");
        parent = args[k++];
        parentDonne = true;
    }
    // « creates a layout in the "flow" configuration » sans argument.
    std::string arrangement = "flow";
    int grille[2] = {1, 1};
    if (k < args.size() && args[k].estNumerique()) {
        if (k + 1 >= args.size() || !entiers(args[k], 1, &grille[0]) ||
            !entiers(args[k + 1], 1, &grille[1]))
            erreur("MatLibre:tiledlayout:InvalidGridSize",
                   "Specify the number of rows and columns as positive integers.");
        arrangement = "fixed";
        k += 2;
    } else if (k < args.size() && estMot(args[k])) {
        const std::string mot = enBas(args[k].versTexte());
        if (mot == "flow" || mot == "vertical" || mot == "horizontal") {
            arrangement = mot;
            ++k;
        } else if ((args.size() - k) % 2) {
            erreur("MatLibre:tiledlayout:InvalidArrangement",
                   "The tile arrangement must be 'flow', 'vertical', or 'horizontal'.");
        }
    }
    if ((args.size() - k) % 2)
        erreur("MATLAB:hg:PairedArgs", "Invalid parameter/value pair arguments.");
    for (std::size_t q = k; q < args.size(); q += 2) {
        if (!estMot(args[q]))
            erreur("MATLAB:hg:InvalidProperty", "Invalid parameter/value pair arguments.");
        if (enBas(args[q].versTexte()) == "parent") {
            parent = args[q + 1];
            parentDonne = true;
        }
    }
    int conteneur = 0, mere = 0;
    const auto f = parentDonne ? conteneurDonne(it, parent, conteneur, &mere)
                               : figureCourante(it);
    it.figureCourante = f->numero;
    // « If the current figure contains an existing layout or axes, MATLAB
    // replaces it with a new layout. » Ce qu'elle remplace ne part qu'une
    // fois la neuve réglée : une propriété refusée n'efface rien.
    std::vector<int> partent;
    if (!mere) {
        for (const auto& m : f->mosaiques)
            if (m && !m->mosaique && m->conteneur == conteneur)
                partent.push_back(m->identifiant);
        for (const auto& a : f->axes)
            if (a && !a->mosaique && !a->application && a->conteneur == conteneur)
                partent.push_back(a->identifiant);
    }
    const auto m = nouvelleMosaique(*f);
    m->lignes = m->grilleVue[0] = grille[0];
    m->colonnes = m->grilleVue[1] = grille[1];
    m->arrangement = arrangement;
    m->conteneur = conteneur;
    m->mosaique = mere;
    const Valeur poignee = poigneeMosaique(f->numero, m->identifiant);
    try {
        for (std::size_t q = k; q < args.size(); q += 2)
            if (enBas(args[q].versTexte()) != "parent")
                it.ecrireProprieteObjet(poignee, args[q].versTexte(), args[q + 1]);
    } catch (...) {
        f->mosaiques.erase(std::remove(f->mosaiques.begin(), f->mosaiques.end(), m),
                           f->mosaiques.end());
        throw;
    }
    for (int p : partent) crochetSupprimerGraphique(it, poigneeAxeRange(*f, p));
    if (nargout <= 0) return {};
    return {poignee};
}

// La mosaïque où NEXTTILE avance sans qu'on la nomme : « the tiled chart
// layout that is in the current figure ». S'il y en a plusieurs, celle de
// l'axe courant, sinon la dernière créée. Celle que MATLIBRE_TUILE_PARTAGEE
// pose dans une tuile (« bode », « plotmatrix ») n'est à personne : NEXTTILE
// avance dans celle qui la porte.
std::shared_ptr<Mosaique> mosaiqueCourante(const Figure& f) {
    std::shared_ptr<Mosaique> m;
    if (f.axeCourant >= 0 && f.axeCourant < (int)f.axes.size())
        if (const auto& a = f.axes[(std::size_t)f.axeCourant]; a && a->mosaique)
            m = mosaiqueDe(f, a->mosaique);
    if (!m && !f.mosaiques.empty()) m = f.mosaiques.back();
    while (m && m->mosaique && m->communes.marque == "matlibre_tuile_partagee")
        m = mosaiqueDe(f, m->mosaique);
    return m;
}

void rendreCourant(Interpreteur& it, Figure& f, int axe) {
    it.figureCourante = f.numero;
    for (std::size_t k = 0; k < f.axes.size(); ++k)
        if (f.axes[k] && f.axes[k]->identifiant == axe) f.axeCourant = (int)k;
}

// nexttile, nexttile(span), nexttile(tuile), nexttile(tuile,span), chacune
// avec une mosaïque en tête.
FONCTION(fnNexttile) {
    std::size_t k = 0;
    std::shared_ptr<Figure> f;
    std::shared_ptr<Mosaique> m;
    if (!args.empty() && args[0].classe == Classe::Objet) {
        if (!estPoigneeMosaique(args[0]))
            erreur("MatLibre:nexttile:InvalidTarget",
                   "The first argument must be a TiledChartLayout object.");
        m = mosaiqueDesignee(it, args[0]);
        f = figureDe(it, args[0]);
        k = 1;
    }
    Tuile tuile;
    bool donnee = false, etendue = false;
    if (k < args.size() && args[k].nelem() == 2 && args[k].estNumerique()) {
        etendue = true;   // nexttile(span)
    } else if (k < args.size()) {
        donnee = true;
        if (estMot(args[k]))
            tuile.bord = motParmi("Tile", args[k], {"north", "south", "east", "west"});
        else if (!entiers(args[k], 1, &tuile.numero))
            erreur("MatLibre:nexttile:InvalidTile",
                   "The tile location must be a positive integer, 'north', 'south', 'east', or "
                   "'west'.");
        ++k;
        etendue = k < args.size();
    }
    if (etendue && !entiers(args[k++], 2, tuile.emprise))
        erreur("MatLibre:nexttile:InvalidSpan",
               "The span must be a two-element vector of positive integers.");
    if (k < args.size()) erreur("MATLAB:TooManyInputs", "Too many input arguments.");
    if (!m) {
        f = figureCourante(it);
        m = mosaiqueCourante(*f);
    }
    if (!m) {
        // « If there is no layout, creates a new layout and configures it
        // using the 'flow' tile arrangement »
        const Valeur neuve = it.appeler("tiledlayout", {Valeur::texte("flow")}, 1).at(0);
        f = figureCourante(it);
        m = mosaiqueDesignee(it, neuve);
    }

    if (!donnee) {
        tuile.numero = tuileLibre(*f, *m, tuile.emprise);
        if (!tuile.numero)
            erreur("MatLibre:nexttile:NoSpace", "The layout does not have sufficient space.");
    } else {
        if (m->arrangement == "fixed" && tuile.bord.empty() &&
            !tuileDansGrille(*m, tuile, {m->lignes, m->colonnes}))
            erreur("MatLibre:nexttile:TileOutOfGrid", "The tile does not fit in the layout.");
        // Une tuile hors de cette grille tombe après toutes les autres.
        const std::array<int, 2> grille = grilleMosaique(*f, *m);
        std::vector<ElementMosaique> partent;
        for (const ElementMosaique& e : elementsMosaique(*f, m->identifiant)) {
            // « If the tile contains axes, makes them the current axes » : le
            // même coin, et la même étendue quand on la donne.
            const bool meme = tuile.bord.empty()
                                  ? e.tuile.bord.empty() && e.tuile.numero == tuile.numero &&
                                        (!etendue ||
                                         std::equal(tuile.emprise, tuile.emprise + 2,
                                                    e.tuile.emprise))
                                  : e.tuile.bord == tuile.bord;
            if (meme && e.sorte == Sorte::Axe) {
                rendreCourant(it, *f, e.identifiant);
                if (nargout <= 0) return {};
                return {poigneeAxesCourants(it)};
            }
            if (meme || tuilesSeTouchent(*m, e.tuile, tuile, grille)) partent.push_back(e);
        }
        // « nexttile replaces the existing object »
        for (const ElementMosaique& e : partent) {
            const auto a = cadreDe(*f, e.identifiant);
            if (!a) continue;
            if (e.sorte == Sorte::Barre) a->barreCouleurs = false;
            else if (e.sorte == Sorte::Legende) a->legendeVisible = false;
            else crochetSupprimerGraphique(it, poigneeAxeRange(*f, e.identifiant));
        }
        // Un rappel DeleteFcn a pu emporter la disposition, ou la figure.
        const auto vivante = it.figures.find(f->numero);
        if (vivante == it.figures.end() || vivante->second != f ||
            !mosaiqueDe(*f, m->identifiant))
            erreur("MATLAB:class:InvalidHandle", "Invalid or deleted object.");
    }
    const auto a = ajouterAxes(*f);
    a->conteneur = m->conteneur;
    a->mosaique = m->identifiant;
    a->tuile = tuile;
    rendreCourant(it, *f, a->identifiant);
    const Valeur poignee = poigneeAxeRange(*f, a->identifiant);
    annoncerGrilles(it, f->numero);
    if (nargout <= 0) return {};
    return {poignee};
}

// sgtitle(txt), sgtitle(cible,txt), avec des propriétés par paires.
FONCTION(fnSgtitle) {
    std::size_t k = 0;
    int conteneur = 0;
    std::shared_ptr<Figure> f;
    if (!args.empty() && args[0].classe == Classe::Objet) {
        if (!controles::estPoigneeFigure(args[0]) && !controles::estPoigneeControle(args[0]))
            erreur("MatLibre:sgtitle:InvalidTarget",
                   "The target must be a Figure, Panel, or Tab object.");
        f = conteneurDonne(it, args[k++], conteneur);
    } else {
        f = figureCourante(it);
    }
    if (k >= args.size()) erreur("MATLAB:minrhs", "Not enough input arguments.");
    const Valeur texte = args[k++];
    if ((args.size() - k) % 2)
        erreur("MATLAB:hg:PairedArgs", "Invalid parameter/value pair arguments.");
    // Un seul titre par conteneur : le nouveau remplace la chaîne de l'ancien,
    // comme TITLE.
    auto t = titreCommun(*f, conteneur);
    const bool neuf = !t;
    if (neuf) {
        t = std::make_shared<Axes>();
        t->identifiant = f->prochainIdentifiant++;
        t->cadre = true;
        t->conteneur = conteneur;
        f->titresCommuns.push_back(t);
    }
    const Valeur poignee = poigneeTitreCommun(f->numero, t->identifiant);
    try {
        t->titre = texteEnLignes(texte, t->enLignes["title"]);
        for (; k < args.size(); k += 2)
            it.ecrireProprieteObjet(poignee, args[k].versTexte(), args[k + 1]);
    } catch (...) {
        if (neuf)
            f->titresCommuns.erase(
                std::remove(f->titresCommuns.begin(), f->titresCommuns.end(), t),
                f->titresCommuns.end());
        throw;
    }
    if (nargout <= 0) return {};
    return {poignee};
}

}  // namespace

void enregistrerMosaiques(Interpreteur& it) {
    it.enregistrer("tiledlayout", fnTiledlayout, "graphique",
                   "tiledlayout  Disposition en tuiles pour plusieurs axes.");
    it.enregistrer("nexttile", fnNexttile, "graphique",
                   "nexttile  Axe dans la tuile suivante d'une disposition.");
    it.enregistrer("sgtitle", fnSgtitle, "graphique",
                   "sgtitle  Titre commun aux axes d'une figure.");
}

}  // namespace matlibre
