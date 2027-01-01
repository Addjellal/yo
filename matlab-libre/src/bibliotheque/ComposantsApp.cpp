// ComposantsApp.cpp — les composants d'une fenêtre d'application : ce que
// créent « uifigure », « uibutton », « uilabel », « uieditfield »,
// « uigridlayout »...
//
// Une fenêtre d'application est une figure comme les autres (Figure,
// application = true) et un composant un contrôle comme les autres
// (Controle, Graphique.h) : la figure les porte, le bureau les montre, et
// Controles.cpp les supprime, les parcourt et lance leurs rappels. Ici, ce
// qui leur est propre : leurs propriétés, la place que leur donne une
// grille, et ce que fait un geste de l'utilisateur.
//
// Les propriétés, leurs valeurs par défaut et les événements suivent les
// pages de MathWorks (matlab.ui.control.*, matlab.ui.container.*).
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <limits>
#include <map>
#include <numeric>
#include <set>
#include <string>
#include <vector>

#include "ControlesInternes.h"
#include "matlibre/Bibliotheque.h"
#include "matlibre/Erreur.h"
#include "matlibre/Interpreteur.h"
#include "matlibre/Toile.h"

namespace matlibre {

using namespace controles;

bool estComposantApp(GenreControle g) { return g >= GenreControle::AppBouton; }

namespace {

#define FONCTION(nom) \
    std::vector<Valeur> nom(Interpreteur& it, Arguments args, int nargout)

const double INFINI = std::numeric_limits<double>::infinity();
const double FOND_APP[3] = {245 / 255.0, 245 / 255.0, 245 / 255.0};
const double BLANC[3] = {1, 1, 1}, NOIR[3] = {0, 0, 0};

// --- la table des composants -----------------------------------------------

#define PROPRIETES_COMMUNES \
    " BeingDeleted BusyAction ContextMenu CreateFcn DeleteFcn HandleVisibility" \
    " InnerPosition Interruptible Layout OuterPosition Parent Position Tag Type UserData" \
    " Visible"
#define PROPRIETES_TEXTE " FontAngle FontColor FontName FontSize FontWeight"
#define PROPRIETES_GESTE " Enable Tooltip"
#define PROPRIETES_ECHELLE \
    " Limits MajorTickLabels MajorTickLabelsMode MajorTicks MajorTicksMode MinorTicks" \
    " MinorTicksMode"

#define PROPRIETES_OUTIL \
    "BeingDeleted BusyAction CData ClickedCallback ContextMenu CreateFcn DeleteFcn Enable" \
    " HandleVisibility HitTest Icon Interruptible Parent Separator Tag Tooltip Type UserData" \
    " Visible"

struct ModeleApp {
    GenreControle genre;
    const char* variante;
    const char* type;
    const char* classe;
    double position[4];
    const char* proprietes;
};

const ModeleApp MODELES[] = {
    {GenreControle::AppBouton, "", "uibutton", "matlab.ui.control.Button",
     {100, 100, 100, 22},
     "BackgroundColor ButtonPushedFcn HorizontalAlignment Icon IconAlignment Interpreter Label"
     " Text VerticalAlignment WordWrap" PROPRIETES_TEXTE PROPRIETES_GESTE PROPRIETES_COMMUNES},
    {GenreControle::AppBascule, "", "uistatebutton", "matlab.ui.control.StateButton",
     {100, 100, 100, 22},
     "BackgroundColor HorizontalAlignment Icon IconAlignment Interpreter Label Text Value"
     " ValueChangedFcn VerticalAlignment WordWrap" PROPRIETES_TEXTE PROPRIETES_GESTE
         PROPRIETES_COMMUNES},
    {GenreControle::AppEtiquette, "", "uilabel", "matlab.ui.control.Label",
     {100, 100, 31, 22},
     "BackgroundColor HorizontalAlignment Interpreter Text VerticalAlignment WordWrap"
     PROPRIETES_TEXTE PROPRIETES_GESTE PROPRIETES_COMMUNES},
    {GenreControle::AppSaisie, "", "uieditfield", "matlab.ui.control.EditField",
     {100, 100, 100, 22},
     "BackgroundColor CharacterLimits Editable HorizontalAlignment InputType Label Placeholder"
     " Value ValueChangedFcn ValueChangingFcn" PROPRIETES_TEXTE PROPRIETES_GESTE
         PROPRIETES_COMMUNES},
    {GenreControle::AppNombre, "", "uinumericeditfield", "matlab.ui.control.NumericEditField",
     {100, 100, 100, 22},
     "AllowEmpty BackgroundColor Editable HorizontalAlignment Label Limits LowerLimitInclusive"
     " Placeholder RoundFractionalValues UpperLimitInclusive Value ValueChangedFcn"
     " ValueDisplayFormat" PROPRIETES_TEXTE PROPRIETES_GESTE PROPRIETES_COMMUNES},
    {GenreControle::AppCase, "", "uicheckbox", "matlab.ui.control.CheckBox",
     {100, 100, 84, 22},
     "Label Text Value ValueChangedFcn WordWrap" PROPRIETES_TEXTE PROPRIETES_GESTE
         PROPRIETES_COMMUNES},
    {GenreControle::AppDeroulante, "", "uidropdown", "matlab.ui.control.DropDown",
     {100, 100, 100, 22},
     "BackgroundColor ClickedFcn DropDownOpeningFcn Editable Items ItemsData Label Placeholder"
     " StyleConfigurations Value ValueChangedFcn ValueIndex" PROPRIETES_TEXTE PROPRIETES_GESTE
         PROPRIETES_COMMUNES},
    {GenreControle::AppListe, "", "uilistbox", "matlab.ui.control.ListBox",
     {100, 100, 100, 74},
     "BackgroundColor ClickedFcn DoubleClickedFcn Items ItemsData Label Multiselect"
     " StyleConfigurations Value ValueChangedFcn ValueIndex" PROPRIETES_TEXTE PROPRIETES_GESTE
         PROPRIETES_COMMUNES},
    {GenreControle::AppCurseur, "slider", "uislider", "matlab.ui.control.Slider",
     {100, 100, 150, 3},
     "Orientation Step StepMode Value ValueChangedFcn ValueChangingFcn" PROPRIETES_ECHELLE
         PROPRIETES_TEXTE PROPRIETES_GESTE PROPRIETES_COMMUNES},
    {GenreControle::AppCurseur, "range", "uirangeslider", "matlab.ui.control.RangeSlider",
     {100, 100, 150, 3},
     "Orientation Step StepMode Value ValueChangedFcn ValueChangingFcn" PROPRIETES_ECHELLE
         PROPRIETES_TEXTE PROPRIETES_GESTE PROPRIETES_COMMUNES},
    {GenreControle::AppMolette, "", "uiknob", "matlab.ui.control.Knob",
     {100, 100, 60, 60},
     "Label Value ValueChangedFcn ValueChangingFcn" PROPRIETES_ECHELLE PROPRIETES_TEXTE
         PROPRIETES_GESTE PROPRIETES_COMMUNES},
    {GenreControle::AppSelecteur, "", "uidiscreteknob", "matlab.ui.control.DiscreteKnob",
     {100, 100, 60, 60},
     "Items ItemsData Label Value ValueChangedFcn ValueIndex" PROPRIETES_TEXTE
         PROPRIETES_GESTE PROPRIETES_COMMUNES},
    {GenreControle::AppToupie, "", "uispinner", "matlab.ui.control.Spinner",
     {100, 100, 100, 22},
     "AllowEmpty BackgroundColor Editable HorizontalAlignment Label Limits LowerLimitInclusive"
     " Placeholder RoundFractionalValues Step UpperLimitInclusive Value ValueChangedFcn"
     " ValueChangingFcn ValueDisplayFormat" PROPRIETES_TEXTE PROPRIETES_GESTE
         PROPRIETES_COMMUNES},
    {GenreControle::AppZoneTexte, "", "uitextarea", "matlab.ui.control.TextArea",
     {100, 100, 150, 60},
     "BackgroundColor Editable HorizontalAlignment Label Placeholder Value ValueChangedFcn"
     " ValueChangingFcn WordWrap" PROPRIETES_TEXTE PROPRIETES_GESTE PROPRIETES_COMMUNES},
    {GenreControle::AppInterrupteur, "slider", "uiswitch", "matlab.ui.control.Switch",
     {100, 100, 45, 20},
     "Items ItemsData Label Orientation Value ValueChangedFcn ValueIndex" PROPRIETES_TEXTE
         PROPRIETES_GESTE PROPRIETES_COMMUNES},
    {GenreControle::AppInterrupteur, "rocker", "uirockerswitch",
     "matlab.ui.control.RockerSwitch", {100, 100, 20, 45},
     "Items ItemsData Label Orientation Value ValueChangedFcn ValueIndex" PROPRIETES_TEXTE
         PROPRIETES_GESTE PROPRIETES_COMMUNES},
    {GenreControle::AppInterrupteur, "toggle", "uitoggleswitch",
     "matlab.ui.control.ToggleSwitch", {100, 100, 20, 45},
     "Items ItemsData Label Orientation Value ValueChangedFcn ValueIndex" PROPRIETES_TEXTE
         PROPRIETES_GESTE PROPRIETES_COMMUNES},
    {GenreControle::AppRadio, "", "uiradiobutton", "matlab.ui.control.RadioButton",
     {100, 100, 91, 22},
     "Group Interpreter Label Text Value WordWrap" PROPRIETES_TEXTE PROPRIETES_GESTE
         PROPRIETES_COMMUNES},
    {GenreControle::AppBoutonBascule, "", "uitogglebutton", "matlab.ui.control.ToggleButton",
     {100, 100, 100, 22},
     "BackgroundColor Group HorizontalAlignment Icon IconAlignment Interpreter Label Text Value"
     " VerticalAlignment WordWrap" PROPRIETES_TEXTE PROPRIETES_GESTE PROPRIETES_COMMUNES},
    {GenreControle::AppGrille, "", "uigridlayout", "matlab.ui.container.GridLayout",
     {0, 0, 0, 0},
     "BackgroundColor Children ColumnSpacing ColumnWidth Padding RowHeight RowSpacing"
     " Scrollable" PROPRIETES_COMMUNES},
    {GenreControle::AppOnglets, "", "uitabgroup", "matlab.ui.container.TabGroup",
     {20, 20, 260, 221},
     "AutoResizeChildren ButtonDownFcn Children SelectedTab SelectionChangedFcn SizeChangedFcn"
     " TabLocation Tooltip Units" PROPRIETES_COMMUNES},
    {GenreControle::AppOnglet, "", "uitab", "matlab.ui.container.Tab",
     {0, 0, 0, 0},
     "AutoResizeChildren BackgroundColor BeingDeleted BusyAction ButtonDownFcn Children"
     " ContextMenu CreateFcn DeleteFcn ForegroundColor HandleVisibility InnerPosition"
     " Interruptible OuterPosition Parent Position Scrollable SizeChangedFcn Tag Title Tooltip"
     " Type Units UserData"},
    {GenreControle::AppAxes, "", "axes", "matlab.ui.control.UIAxes",
     {10, 10, 400, 300},
     "BackgroundColor BeingDeleted ContextMenu DeleteFcn HandleVisibility InnerPosition Layout"
     " OuterPosition Parent Position Tag TightInset Type Units Visible"},
    {GenreControle::AppJauge, "circular", "uigauge", "matlab.ui.control.Gauge",
     {100, 100, 120, 120},
     "BackgroundColor ScaleColorLimits ScaleColors ScaleDirection Value" PROPRIETES_ECHELLE
         PROPRIETES_TEXTE PROPRIETES_GESTE PROPRIETES_COMMUNES},
    {GenreControle::AppJauge, "linear", "uilineargauge", "matlab.ui.control.LinearGauge",
     {100, 100, 120, 40},
     "BackgroundColor Orientation ScaleColorLimits ScaleColors Value" PROPRIETES_ECHELLE
         PROPRIETES_TEXTE PROPRIETES_GESTE PROPRIETES_COMMUNES},
    {GenreControle::AppJauge, "ninetydegree", "uininetydegreegauge",
     "matlab.ui.control.NinetyDegreeGauge", {100, 100, 90, 90},
     "BackgroundColor Orientation ScaleColorLimits ScaleColors ScaleDirection Value"
     PROPRIETES_ECHELLE PROPRIETES_TEXTE PROPRIETES_GESTE PROPRIETES_COMMUNES},
    {GenreControle::AppJauge, "semicircular", "uisemicirculargauge",
     "matlab.ui.control.SemicircularGauge", {100, 100, 120, 65},
     "BackgroundColor Orientation ScaleColorLimits ScaleColors ScaleDirection Value"
     PROPRIETES_ECHELLE PROPRIETES_TEXTE PROPRIETES_GESTE PROPRIETES_COMMUNES},
    {GenreControle::AppVoyant, "", "uilamp", "matlab.ui.control.Lamp",
     {100, 100, 20, 20},
     "Color" PROPRIETES_GESTE PROPRIETES_COMMUNES},
    {GenreControle::AppTableau, "", "uitable", "matlab.ui.control.Table",
     {20, 20, 300, 300},
     "BackgroundColor ButtonDownFcn CellEditCallback CellSelectionCallback ClickedFcn"
     " ColumnEditable ColumnFormat ColumnName ColumnRearrangeable ColumnSortable ColumnWidth"
     " Data DisplayData DisplayDataChangedFcn DisplaySelection DoubleClickedFcn"
     " FontAngle FontName FontSize FontUnits FontWeight ForegroundColor"
     " KeyPressFcn KeyReleaseFcn Multiselect RowName RowStriping Selection"
     " SelectionChangedFcn SelectionType StyleConfigurations Units"
     PROPRIETES_GESTE PROPRIETES_COMMUNES},
    {GenreControle::AppArbre, "tree", "uitree", "matlab.ui.container.Tree",
     {20, 20, 100, 300},
     "BackgroundColor Children ClickedFcn DoubleClickedFcn Editable Multiselect"
     " NodeCollapsedFcn NodeExpandedFcn NodeTextChangedFcn SelectedNodes SelectionChangedFcn"
     " StyleConfigurations" PROPRIETES_TEXTE PROPRIETES_GESTE PROPRIETES_COMMUNES},
    {GenreControle::AppArbre, "checkbox", "uicheckboxtree", "matlab.ui.container.CheckBoxTree",
     {20, 20, 150, 300},
     "BackgroundColor CheckedNodes CheckedNodesChangedFcn Children ClickedFcn DoubleClickedFcn"
     " Editable NodeCollapsedFcn NodeExpandedFcn NodeTextChangedFcn SelectedNodes"
     " SelectionChangedFcn StyleConfigurations" PROPRIETES_TEXTE PROPRIETES_GESTE
         PROPRIETES_COMMUNES},
    {GenreControle::AppNoeud, "", "uitreenode", "matlab.ui.container.TreeNode",
     {0, 0, 0, 0},
     "BeingDeleted BusyAction Children ContextMenu CreateFcn DeleteFcn HandleVisibility Icon"
     " Interruptible NodeData Parent Tag Text Type UserData"},
    {GenreControle::AppDate, "", "uidatepicker", "matlab.ui.control.DatePicker",
     {100, 100, 150, 22},
     "BackgroundColor DisabledDates DisabledDaysOfWeek DisplayFormat Editable Label Limits"
     " Placeholder Value ValueChangedFcn" PROPRIETES_TEXTE PROPRIETES_GESTE
         PROPRIETES_COMMUNES},
    {GenreControle::AppCouleur, "", "uicolorpicker", "matlab.ui.control.ColorPicker",
     {100, 100, 38, 22},
     "BackgroundColor Icon Label Value ValueChangedFcn" PROPRIETES_GESTE PROPRIETES_COMMUNES},
    {GenreControle::AppImage, "", "uiimage", "matlab.ui.control.Image",
     {100, 100, 100, 100},
     "AltText BackgroundColor HorizontalAlignment ImageClickedFcn ImageSource Label ScaleMethod"
     " URL VerticalAlignment" PROPRIETES_GESTE PROPRIETES_COMMUNES},
    {GenreControle::AppLien, "", "uihyperlink", "matlab.ui.control.Hyperlink",
     {100, 100, 70, 22},
     "BackgroundColor HorizontalAlignment HyperlinkClickedFcn Label Text URL VerticalAlignment"
     " VisitedColor WordWrap" PROPRIETES_TEXTE PROPRIETES_GESTE PROPRIETES_COMMUNES},
    {GenreControle::AppBarre, "", "uitoolbar", "matlab.ui.container.Toolbar", {0, 0, 0, 0},
     "BackgroundColor BeingDeleted BusyAction Children ContextMenu CreateFcn DeleteFcn"
     " HandleVisibility HitTest Interruptible Parent Tag Type UserData Visible"},
    {GenreControle::AppOutil, "", "uipushtool", "matlab.ui.container.toolbar.PushTool",
     {0, 0, 0, 0}, PROPRIETES_OUTIL},
    {GenreControle::AppOutilBascule, "", "uitoggletool",
     "matlab.ui.container.toolbar.ToggleTool", {0, 0, 0, 0},
     PROPRIETES_OUTIL " OffCallback OnCallback State"},
    {GenreControle::AppMenu, "", "uimenu", "matlab.ui.container.Menu", {0, 0, 0, 0},
     "Accelerator BeingDeleted BusyAction Checked Children ContextMenu CreateFcn DeleteFcn"
     " Enable ForegroundColor HandleVisibility Interruptible MenuSelectedFcn Parent Separator"
     " Tag Text Tooltip Type UserData Visible"},
    {GenreControle::AppContexte, "", "uicontextmenu", "matlab.ui.container.ContextMenu",
     {0, 0, 0, 0},
     "BeingDeleted BusyAction Children ContextMenuOpeningFcn CreateFcn DeleteFcn"
     " HandleVisibility Interruptible Parent Tag Type UserData"},
    {GenreControle::AppDialogue, "progress", "uiprogressdlg", "matlab.ui.dialog.ProgressDialog",
     {0, 0, 0, 0},
     "CancelRequested CancelText Cancelable Icon Indeterminate Interpreter Message"
     " ShowPercentage Title Value"},
    {GenreControle::AppDialogue, "", "uialert", "matlab.ui.dialog.Dialog", {0, 0, 0, 0}, ""},
};

const ModeleApp& modeleDe(const Controle& c) {
    for (const auto& m : MODELES)
        if (m.genre == c.genre && (!*m.variante || c.app.variante == m.variante)) return m;
    return MODELES[0];
}

std::vector<std::string> motsDe(const char* texte) {
    std::vector<std::string> mots;
    std::string mot;
    for (const char* p = texte;; ++p) {
        if (*p && *p != ' ') { mot += *p; continue; }
        if (!mot.empty()) mots.push_back(mot);
        mot.clear();
        if (!*p) break;
    }
    return mots;
}

// Le nom d'une propriété tel que MATLAB l'écrit, ou vide si le composant ne
// l'a pas.
std::string nomPropriete(const Controle& c, const std::string& nom) {
    for (const auto& mot : motsDe(modeleDe(c).proprietes))
        if (memeNom(nom, mot.c_str())) return mot;
    // « TooltipString — Tooltip (not recommended) » (page PushTool).
    if (estOutil(c.genre) && memeNom(nom, "TooltipString")) return "Tooltip";
    return estMenu(c.genre) ? ancienNomMenu(c.genre, nom) : "";
}

[[noreturn]] void refuser(const std::string& nom, const std::string& attendu) {
    erreur("MATLAB:hg:InvalidProperty",
           "Invalid value for '" + nom + "' property: " + attendu);
}

[[noreturn]] void lectureSeule(const std::string& nom, const std::string& suite = "") {
    erreur("MATLAB:hg:propswch:PropertyReadOnly",
           "Unable to set the '" + nom + "' property: it is read-only." + suite);
}

// --- les textes ----------------------------------------------------------

Valeur celluleTextes(const std::vector<std::string>& textes, bool colonne) {
    const int n = (int)textes.size();
    Valeur v = n == 0 ? Valeur::celluleDims({0, 0})
                      : Valeur::celluleDims(colonne ? Dims{n, 1} : Dims{1, n});
    for (std::size_t k = 0; k < textes.size(); ++k) v.cellules[k] = Valeur::texte(textes[k]);
    return v;
}

}  // namespace

namespace controles {

// Les textes d'un tableau : une chaîne, une cellule de textes, un tableau
// de chaînes, un tableau catégoriel (par ses valeurs).
std::vector<std::string> textesDe(Interpreteur& it, const Valeur& v, const std::string& nom) {
    if (v.classe == Classe::Objet && v.nomObjet == "categorical") {
        auto r = it.appeler("cellstr", {v}, 1);
        if (!r.empty()) return lignesDe(r[0], GenreControle::Saisie);
    }
    if (v.estCellule()) {
        for (const auto& e : v.cellules)
            if (!e.estTexte() && !(e.estChaine() && e.nelem() == 1) && !e.estVide())
                refuser(nom, "specify text.");
    } else if (!v.estTexte() && !v.estChaine() && !v.estVide()) {
        refuser(nom, "specify a character vector, a cell array of character vectors, or a "
                     "string array.");
    }
    return lignesDe(v, GenreControle::Saisie);
}

}  // namespace controles

namespace controles {

std::string choix(const Valeur& v, const std::string& nom,
                  const std::vector<const char*>& permis) {
    const std::string t = minuscules(texteOuErreur(v, nom));
    std::string liste;
    for (const char* p : permis) {
        if (t == p) return t;
        liste += (liste.empty() ? "'" : ", '") + std::string(p) + "'";
    }
    refuser(nom, "specify " + liste + ".");
}

std::string couleurOuErreur(const Valeur& v, const std::string& nom, bool aucune) {
    std::string couleur = couleurDepuisValeur(v);
    if (couleur.empty() || (couleur == "none" && !aucune))
        erreur("MATLAB:hg:ColorSpec_InvalidSpec",
               "Invalid color specification for property '" + nom + "'.");
    if (couleur.size() == 4 && couleur[0] == '#')   // '#F80' vaut '#FF8800'
        couleur = std::string("#") + couleur[1] + couleur[1] + couleur[2] + couleur[2] +
                  couleur[3] + couleur[3];
    return couleur;
}

const Valeur* autreValeur(const Figure& f, int identifiant, const char* nom) {
    if (!f.valeursInterface) return nullptr;
    auto v = f.valeursInterface->controles.find(identifiant);
    if (v == f.valeursInterface->controles.end()) return nullptr;
    auto a = v->second.autres.find(nom);
    return a == v->second.autres.end() ? nullptr : &a->second;
}

}  // namespace controles

namespace {

// --- les éléments d'une liste -----------------------------------------------

bool estListe(GenreControle g) {
    return g == GenreControle::AppDeroulante || g == GenreControle::AppListe ||
           g == GenreControle::AppInterrupteur || g == GenreControle::AppSelecteur;
}

bool estNumerique(GenreControle g) {
    return g == GenreControle::AppNombre || g == GenreControle::AppToupie;
}

// L'élément K (compté à partir de zéro) d'un vecteur : MATLAB le rendrait
// par v(k), ou v{k} pour une cellule.
Valeur elementVecteur(Interpreteur& it, const Valeur& v, std::size_t k) {
    std::vector<Valeur> rang = {Valeur::scalaire((double)k + 1)};
    return it.indexer(v, rang, v.estCellule() ? '{' : '(');
}

bool egales(Interpreteur& it, const Valeur& a, const Valeur& b) {
    const bool texteA = a.estTexte() || (a.estChaine() && a.nelem() == 1);
    const bool texteB = b.estTexte() || (b.estChaine() && b.nelem() == 1);
    if (texteA && texteB) return a.versTexte() == b.versTexte();
    auto r = it.appeler("isequal", {a, b}, 1);
    return !r.empty() && r[0].vrai();
}

// Le nombre d'éléments que l'utilisateur voit : un ItemsData plus court
// qu'Items n'en présente que les premiers (page DropDown, ItemsData).
std::size_t nombrePresentes(const Controle& c) {
    return c.app.presents < 0 ? c.chaine.size()
                              : std::min(c.chaine.size(), (std::size_t)c.app.presents);
}

// Value pour le rang K : l'élément d'ItemsData s'il y en a, sinon le texte.
Valeur valeurDuRang(Interpreteur& it, const Figure& f, const Controle& c, double rang) {
    const std::size_t k = (std::size_t)rang - 1;
    const Valeur* donnees = autreValeur(f, c.identifiant, "ItemsData");
    if (donnees && !donnees->estVide() && k < donnees->nelem())
        return elementVecteur(it, *donnees, k);
    return Valeur::texte(k < c.chaine.size() ? c.chaine[k] : std::string());
}

// Value d'une liste : l'élément choisi ; pour une zone de liste à choix
// multiple, la rangée de ceux qui le sont ; {} quand rien ne l'est.
Valeur valeurListe(Interpreteur& it, const Figure& f, const Controle& c) {
    if (c.app.saisieLibre) return Valeur::texte(c.app.texteLibre);
    if (c.valeur.empty())
        return c.genre == GenreControle::AppListe ? Valeur::celluleDims({0, 0})
                                                  : Valeur::texte("");
    if (!c.app.multiple) return valeurDuRang(it, f, c, c.valeur[0]);
    std::vector<Valeur> choisis;
    for (double r : c.valeur) choisis.push_back(valeurDuRang(it, f, c, r));
    const Valeur* donnees = autreValeur(f, c.identifiant, "ItemsData");
    if (donnees && !donnees->estVide() && !donnees->estCellule()) {
        auto r = it.appeler("horzcat", choisis, 1);
        if (!r.empty()) return r[0];
    }
    return Valeur::celluleLigne(choisis);
}

Valeur rangsListe(const Controle& c) {
    if (c.app.saisieLibre || c.valeur.empty()) return Valeur::vide();
    return c.valeur.size() == 1 ? Valeur::scalaire(c.valeur[0]) : Valeur::ligne(c.valeur);
}

// Le rang de l'élément V, 0 s'il n'y est pas.
int rangDe(Interpreteur& it, const Figure& f, const Controle& c, const Valeur& v) {
    for (std::size_t k = 0; k < nombrePresentes(c); ++k)
        if (egales(it, valeurDuRang(it, f, c, (double)k + 1), v)) return (int)k + 1;
    return 0;
}

// Après un changement d'Items ou d'ItemsData : ce qui était choisi le reste
// s'il y est encore, sinon le premier élément l'est (« By default, Value is
// the first element in Items »).
void recalerListe(Controle& c, const std::vector<std::string>& choisis, bool parRang) {
    const std::size_t n = nombrePresentes(c);
    std::vector<double> rangs;
    if (parRang) {
        for (double r : c.valeur)
            if (r <= (double)n) rangs.push_back(r);
    } else {
        for (const auto& t : choisis)
            for (std::size_t k = 0; k < n; ++k)
                if (c.chaine[k] == t) { rangs.push_back((double)k + 1); break; }
    }
    if (rangs.empty() && !c.app.saisieLibre && n > 0) rangs = {1};
    c.valeur = rangs;
}

// --- les nombres -----------------------------------------------------------

std::string rogner(const std::string& s) {
    std::size_t a = 0, b = s.size();
    while (a < b && s[a] == ' ') ++a;
    while (b > a && s[b - 1] == ' ') --b;
    return s.substr(a, b - a);
}

// Le texte d'un champ numérique : sprintf(ValueDisplayFormat, Value).
void formaterNombre(Interpreteur& it, Controle& c) {
    if (c.valeur.empty()) {
        c.chaine = {""};
        return;
    }
    auto r = it.appeler("sprintf", {Valeur::texte(c.app.format), Valeur::scalaire(c.valeur[0])},
                        1);
    c.chaine = {r.empty() ? std::string() : rogner(r[0].versTexte())};
}

bool dansLimites(const Controle& c, double v) {
    if (std::isnan(v)) return false;
    const bool bas = c.app.basInclus ? v >= c.minimum : v > c.minimum;
    const bool haut = c.app.hautInclus ? v <= c.maximum : v < c.maximum;
    return bas && haut;
}

// L'arrondi de RoundFractionalValues, tenu dans les limites.
double arrondir(const Controle& c, double v) {
    if (!c.app.arrondi || !std::isfinite(v)) return v;
    double r = std::floor(v + 0.5);
    if (!dansLimites(c, r) && r < c.minimum + (c.app.basInclus ? 0 : 1e-12))
        r = std::ceil(c.minimum) + (!c.app.basInclus && std::ceil(c.minimum) == c.minimum);
    if (!dansLimites(c, r)) {
        r = std::floor(c.maximum);
        if (!c.app.hautInclus && r == c.maximum) r -= 1;
    }
    return r;
}

// Après un changement de Limits ou de leurs bornes : « MATLAB sets Value to
// the lowest value within the new range » (page NumericEditField). Une borne
// exclue n'est pas une valeur de la plage : le nombre le plus proche l'est.
void ramenerDansLimites(Controle& c) {
    if (c.valeur.empty()) return;
    double v = std::min(std::max(c.valeur[0], c.minimum), c.maximum);
    if (!c.app.basInclus && v <= c.minimum) v = std::nextafter(c.minimum, c.maximum);
    if (!c.app.hautInclus && v >= c.maximum) v = std::nextafter(c.maximum, c.minimum);
    c.valeur[0] = v;
    if (!c.app.arrondi) return;
    const double r = arrondir(c, v);
    if (dansLimites(c, r)) {
        c.valeur[0] = r;
        return;
    }
    // « If the limits are configured such that there is no valid integer in
    // the range, then MATLAB sets the RoundFractionalValues property value
    // back to 'off' and displays an error message » (même page).
    c.app.arrondi = false;
    refuser("RoundFractionalValues", "there is no integer within 'Limits'.");
}

// --- l'échelle d'un curseur ou d'une jauge ---------------------------------

// Les étiquettes d'une suite de graduations : assez de chiffres pour que
// deux voisines ne s'écrivent pas pareil (2000000, 2000020...).
std::vector<std::string> etiquettesDe(const std::vector<double>& graduations) {
    double plusGrand = 0, pas = 0;
    for (std::size_t k = 0; k < graduations.size(); ++k) {
        plusGrand = std::max(plusGrand, std::fabs(graduations[k]));
        const double ecart = k ? std::fabs(graduations[k] - graduations[k - 1]) : 0;
        if (ecart > 0 && (pas == 0 || ecart < pas)) pas = ecart;
    }
    int chiffres = 5;
    if (pas > 0)
        chiffres = std::min(15, std::max(5, (int)std::ceil(std::log10(plusGrand / pas)) + 2));
    std::vector<std::string> textes;
    for (double v : graduations) {
        char tampon[40];
        std::snprintf(tampon, sizeof tampon, "%.*g", chiffres, v);
        textes.push_back(tampon);
    }
    return textes;
}

void recalculerEchelle(Controle& c) {
    // [0 10 20 ... 100] et [0 2.5 5 ... 100] autour d'un bouton rotatif (page
    // Knob), [0 20 ... 100] et [0 4 8 ... 100] ailleurs.
    const bool molette = c.genre == GenreControle::AppMolette;
    const int combien = molette ? 10 : 5, parties = molette ? 4 : 5;
    if (c.app.graduations.empty() || !c.app.graduationsManuelles) {
        if (!c.app.graduationsManuelles)
            c.app.graduations = graduationsAxe(c.minimum, c.maximum, combien, false);
    }
    if (!c.app.petitesManuelles) {
        // Cinq intervalles entre deux graduations : [0 4 8 ... 100] entre 0,
        // 20, ... 100 (page Slider, MinorTicks).
        c.app.petitesGraduations.clear();
        const auto g = graduationsAxe(c.minimum, c.maximum, combien, false);
        if (g.size() >= 2) {
            const double pas = (g[1] - g[0]) / parties;
            const double premier = std::ceil((c.minimum - g[0]) / pas - 1e-9);
            for (int k = 0; k < 1000; ++k) {
                const double t = g[0] + (premier + k) * pas;
                if (t > c.maximum + 1e-9 * (c.maximum - c.minimum)) break;
                c.app.petitesGraduations.push_back(t);
            }
        }
    }
    if (!c.app.etiquettesManuelles) {
        c.app.etiquettesGraduations = etiquettesDe(c.app.graduations);
    }
    if (!c.app.pasManuel) c.app.pas = (c.maximum - c.minimum) / 1000;
}

// --- la mesure d'un texte --------------------------------------------------

// La largeur d'un texte en pixels, à peu près : les chasses d'Helvetica (en
// millièmes de la taille). Le fil de calcul n'a pas de police à mesurer, et
// Position doit dire la même chose avec ou sans fenêtre.
double largeurTexte(const std::string& texte, double taille, bool gras) {
    static const short chasses[95] = {
        278, 278, 355, 556, 556, 889, 667, 191, 333, 333, 389, 584, 278, 333, 278, 278,
        556, 556, 556, 556, 556, 556, 556, 556, 556, 556, 278, 278, 584, 584, 584, 556,
        1015, 667, 667, 722, 722, 667, 611, 778, 722, 278, 500, 667, 556, 833, 722, 778,
        667, 778, 722, 667, 611, 722, 667, 944, 667, 667, 611, 278, 278, 278, 469, 556,
        333, 556, 556, 500, 556, 556, 278, 556, 556, 222, 222, 500, 222, 833, 556, 556,
        556, 556, 333, 500, 278, 556, 500, 722, 500, 500, 500, 334, 260, 334, 584};
    double somme = 0;
    for (unsigned char o : texte) {
        if (o >= 32 && o < 127) somme += chasses[o - 32];
        else if (o >= 0xC0) somme += 556;   // un caractère accentué ou autre
    }
    return somme * taille / 1000 * (gras ? 1.08 : 1.0);
}

double hauteurLigne(double taille) { return std::ceil(1.25 * taille); }

struct Taille {
    double largeur = 0, hauteur = 0;
};

using Enfants = std::map<int, std::vector<const Controle*>>;

const std::vector<const Controle*>& enfantsDe(const Enfants& enfants, int identifiant) {
    static const std::vector<const Controle*> aucun;
    auto e = enfants.find(identifiant);
    return e == enfants.end() ? aucun : e->second;
}

Taille tailleNaturelle(const Controle& c, const Enfants& enfants);

// Le nombre de cases d'une grille : ce que disent RowHeight et ColumnWidth,
// ou plus si un enfant est posé au-delà.
void nombreCases(const Controle& grille, const std::vector<const Controle*>& enfants,
                 int& lignes, int& colonnes) {
    lignes = (int)grille.app.lignes.size();
    colonnes = (int)grille.app.colonnes.size();
    for (const Controle* e : enfants) {
        lignes = std::max(lignes, e->app.rangee[1]);
        colonnes = std::max(colonnes, e->app.colonne[1]);
    }
}

// La taille de chaque piste. DISPO négatif : la taille naturelle, où une
// piste élastique se mesure sur son contenu.
std::vector<double> taillesPistes(const std::vector<PisteGrille>& pistes, int n, double dispo,
                                  double espace, const std::vector<double>& contenu) {
    std::vector<double> t((std::size_t)n, 0.0);
    double prises = espace * std::max(0, n - 1), parts = 0;
    for (int k = 0; k < n; ++k) {
        const PisteGrille p =
            k < (int)pistes.size() ? pistes[(std::size_t)k] : PisteGrille{};
        if (p.genre == 'p') t[(std::size_t)k] = p.valeur;
        else if (p.genre == 'f' || dispo < 0) t[(std::size_t)k] = contenu[(std::size_t)k];
        else { parts += p.valeur; continue; }
        prises += t[(std::size_t)k];
    }
    if (dispo >= 0 && parts > 0) {
        const double libre = std::max(0.0, dispo - prises);
        for (int k = 0; k < n; ++k) {
            const PisteGrille p =
                k < (int)pistes.size() ? pistes[(std::size_t)k] : PisteGrille{};
            if (p.genre == 'x') t[(std::size_t)k] = libre * p.valeur / parts;
        }
    }
    return t;
}

// La taille que demandent les composants qui n'occupent qu'une piste. Un
// composant étalé sur plusieurs pistes ne compte pas : la page GridLayout ne
// dit pas à laquelle il donnerait sa taille.
void contenuGrille(const std::vector<const Controle*>& liste, const Enfants& enfants,
                   int lignes, int colonnes, std::vector<double>& hauteurs,
                   std::vector<double>& largeurs) {
    hauteurs.assign((std::size_t)lignes, 0.0);
    largeurs.assign((std::size_t)colonnes, 0.0);
    for (const Controle* e : liste) {
        if (e->app.rangee[0] <= 0 || e->app.colonne[0] <= 0) continue;
        const Taille t = tailleNaturelle(*e, enfants);
        if (e->app.rangee[0] == e->app.rangee[1]) {
            double& h = hauteurs[(std::size_t)e->app.rangee[0] - 1];
            h = std::max(h, t.hauteur);
        }
        if (e->app.colonne[0] == e->app.colonne[1]) {
            double& l = largeurs[(std::size_t)e->app.colonne[0] - 1];
            l = std::max(l, t.largeur);
        }
    }
}

Taille tailleNaturelle(const Controle& c, const Enfants& enfants) {
    const double police = c.taillePolice;
    const bool gras = c.graisse == "bold";
    double texte = 0;
    for (const auto& l : c.chaine) texte = std::max(texte, largeurTexte(l, police, gras));
    const double lignes = (double)std::max<std::size_t>(1, c.chaine.size());
    const double hauteur = lignes * hauteurLigne(police) + 7;
    const double* defaut = nullptr;
    if (estComposantApp(c.genre)) defaut = modeleDe(c).position;
    switch (c.genre) {
        case GenreControle::AppLien:
        case GenreControle::AppEtiquette: return {std::ceil(texte) + 1, hauteur};
        case GenreControle::AppBouton:
        case GenreControle::AppBascule:
        case GenreControle::AppBoutonBascule: return {std::ceil(texte) + 16, hauteur};
        case GenreControle::AppCase: return {std::ceil(texte) + 25, hauteur};
        case GenreControle::AppRadio: return {std::ceil(texte) + 21, hauteur};
        case GenreControle::AppSaisie:
        case GenreControle::AppNombre:
        case GenreControle::AppToupie: return {100, hauteurLigne(police) + 7};
        case GenreControle::AppDeroulante:
            return {std::max(100.0, std::ceil(texte) + 30), hauteurLigne(police) + 7};
        // Le bouton rotatif et ses étiquettes tout autour.
        case GenreControle::AppMolette:
        case GenreControle::AppSelecteur: {
            double large = 0;
            for (const auto& l : c.genre == GenreControle::AppMolette
                                     ? c.app.etiquettesGraduations : c.chaine)
                large = std::max(large, largeurTexte(l, police, gras));
            return {60 + 2 * (std::ceil(large) + 14), 60 + 2 * (hauteurLigne(police) + 10)};
        }
        // Le curseur et ses graduations, l'interrupteur et ses deux textes.
        case GenreControle::AppCurseur:
            return c.app.orientation == "vertical" ? Taille{45, 150} : Taille{150, 45};
        case GenreControle::AppInterrupteur:
            return c.app.orientation == "vertical"
                       ? Taille{std::max(20.0, std::ceil(texte)), 45 + 2 * hauteur}
                       : Taille{45 + 2 * std::ceil(texte) + 12, std::max(20.0, hauteur)};
        case GenreControle::AppGrille: {
            const auto& liste = enfantsDe(enfants, c.identifiant);
            int m, n;
            nombreCases(c, liste, m, n);
            std::vector<double> hauteurs, largeurs;
            contenuGrille(liste, enfants, m, n, hauteurs, largeurs);
            Taille t{c.app.marges[0] + c.app.marges[2], c.app.marges[1] + c.app.marges[3]};
            t.largeur += c.app.espaceColonnes * std::max(0, n - 1);
            t.hauteur += c.app.espaceLignes * std::max(0, m - 1);
            for (double l : taillesPistes(c.app.colonnes, n, -1, 0, largeurs)) t.largeur += l;
            for (double h : taillesPistes(c.app.lignes, m, -1, 0, hauteurs)) t.hauteur += h;
            return t;
        }
        case GenreControle::Panneau:
        case GenreControle::GroupeBoutons:
        case GenreControle::AppOnglets:
        case GenreControle::AppOnglet: {
            Taille t;
            for (const Controle* e : enfantsDe(enfants, c.identifiant)) {
                if (e->genre == GenreControle::AppGrille ||
                    e->genre == GenreControle::AppOnglet) {
                    const Taille g = tailleNaturelle(*e, enfants);
                    t.largeur = std::max(t.largeur, g.largeur);
                    t.hauteur = std::max(t.hauteur, g.hauteur);
                } else if (e->unites == "pixels") {
                    t.largeur = std::max(t.largeur, e->position[0] + e->position[2]);
                    t.hauteur = std::max(t.hauteur, e->position[1] + e->position[3]);
                }
            }
            if (c.genre == GenreControle::AppOnglet) return t;
            if (t.largeur <= 0 || t.hauteur <= 0) return {260, 221};
            const RectangleApp zone = zoneConteneur(c, 1000, 1000);
            return {t.largeur + 1000 - zone.largeur, t.hauteur + 1000 - zone.hauteur};
        }
        default: break;
    }
    return defaut ? Taille{defaut[2], defaut[3]} : Taille{c.position[2], c.position[3]};
}

// Quelles barres faut-il à un contenu ? Une barre prend de la place, ce qui
// peut demander l'autre. MESURE donne la taille du contenu, connaissant ce
// qui reste à voir.
template <class Mesure>
VueDefilement poserBarres(double largeur, double hauteur, bool permis, Mesure mesure) {
    VueDefilement v;
    v.largeur = largeur;
    v.hauteur = hauteur;
    Taille contenu = mesure(largeur, hauteur);
    if (!permis || largeur <= 2 * BARRE_DEFILEMENT || hauteur <= 2 * BARRE_DEFILEMENT) return v;
    for (int tour = 0; tour < 2; ++tour) {
        v.verticale = v.verticale || contenu.hauteur > v.hauteur + 0.5;
        v.horizontale = v.horizontale || contenu.largeur > v.largeur + 0.5;
        v.largeur = largeur - (v.verticale ? BARRE_DEFILEMENT : 0);
        v.hauteur = hauteur - (v.horizontale ? BARRE_DEFILEMENT : 0);
        contenu = mesure(v.largeur, v.hauteur);
    }
    v.bas = hauteur - v.hauteur;
    v.xMax = std::max(0.0, contenu.largeur - v.largeur);
    v.yMax = std::max(0.0, contenu.hauteur - v.hauteur);
    return v;
}

void arreterVue(VueDefilement& v, const EtatDefilement& etat) {
    v.x = std::min(std::max(etat.x, 0.0), v.xMax);
    v.y = std::min(std::max(etat.y, v.yMin), v.yMax);
}

void poserEnfants(const Controle* parent, double largeur, double hauteur,
                  const Enfants& enfants, std::map<int, RectangleApp>& places,
                  const EtatDefilement& etat, std::map<int, VueDefilement>* vues) {
    const auto& liste = enfantsDe(enfants, parent ? parent->identifiant : 0);
    VueDefilement vue;
    if (parent && parent->genre == GenreControle::AppGrille) {
        const DonneesApp& g = parent->app;
        int m, n;
        nombreCases(*parent, liste, m, n);
        std::vector<double> contenuH, contenuL;
        contenuGrille(liste, enfants, m, n, contenuH, contenuL);
        std::vector<double> hauteurs, largeurs;
        const double margesL = g.marges[0] + g.marges[2], margesH = g.marges[1] + g.marges[3];
        vue = poserBarres(largeur, hauteur, etat.permis && !liste.empty(),
                          [&](double l, double h) {
            hauteurs = taillesPistes(g.lignes, m, std::max(0.0, h - margesH), g.espaceLignes,
                                     contenuH);
            largeurs = taillesPistes(g.colonnes, n, std::max(0.0, l - margesL),
                                     g.espaceColonnes, contenuL);
            return Taille{std::accumulate(largeurs.begin(), largeurs.end(), margesL) +
                              g.espaceColonnes * std::max(0, n - 1),
                          std::accumulate(hauteurs.begin(), hauteurs.end(), margesH) +
                              g.espaceLignes * std::max(0, m - 1)};
        });
        // Une grille se remplit depuis le haut : ses dernières rangées
        // passent sous le bord du conteneur, où y est négatif (page scroll).
        const double debord = vue.yMax;
        vue.yMax = vue.bas;
        vue.yMin = vue.bas - debord;
        auto etendue = [](const std::vector<double>& t, const int cases[2], double espace,
                          double& debut, double& longueur) {
            debut = longueur = 0;
            for (int k = 1; k < cases[0]; ++k) debut += t[(std::size_t)k - 1] + espace;
            for (int k = cases[0]; k <= cases[1]; ++k) longueur += t[(std::size_t)k - 1];
            if (longueur > 0) longueur += espace * (cases[1] - cases[0]);
        };
        for (const Controle* e : liste) {
            RectangleApp r;
            if (e->app.rangee[0] > 0 && e->app.colonne[0] > 0) {
                double haut;
                etendue(largeurs, e->app.colonne, g.espaceColonnes, r.x, r.largeur);
                etendue(hauteurs, e->app.rangee, g.espaceLignes, haut, r.hauteur);
                r.x += g.marges[0];
                r.y = hauteur - g.marges[3] - haut - r.hauteur;
            }
            places[e->identifiant] = r;
        }
    } else {
        for (const Controle* e : liste) {
            RectangleApp r;
            if (e->genre == GenreControle::AppGrille || e->genre == GenreControle::AppOnglet ||
                e->genre == GenreControle::AppDialogue) {
                r.largeur = largeur;
                r.hauteur = hauteur;
            } else {
                double p[4];
                positionPixels(*e, largeur, hauteur, p);
                r.x = p[0];
                r.y = p[1];
                r.largeur = p[2];
                r.hauteur = p[3];
            }
            places[e->identifiant] = r;
        }
        // « The child components in the container must occupy a larger area
        // than the container can display at one time » (page Panel). « If the
        // container contains a grid layout manager, the Scrollable property
        // of the container has no effect ».
        bool grille = false;
        Taille etendue;
        for (const Controle* e : liste) {
            grille = grille || e->genre == GenreControle::AppGrille;
            if (!e->visible || e->genre == GenreControle::AppDialogue) continue;
            const RectangleApp r = places[e->identifiant];
            etendue.largeur = std::max(etendue.largeur, r.x + r.largeur);
            etendue.hauteur = std::max(etendue.hauteur, r.y + r.hauteur);
        }
        vue = poserBarres(largeur, hauteur, etat.permis && !grille,
                          [&](double, double) { return etendue; });
    }
    if (vues) {
        arreterVue(vue, etat);
        (*vues)[parent ? parent->identifiant : 0] = vue;
    }
    for (const Controle* e : liste)
        if (estConteneur(e->genre)) {
            const RectangleApp r = places[e->identifiant];
            const RectangleApp zone = zoneConteneur(*e, r.largeur, r.hauteur);
            poserEnfants(e, zone.largeur, zone.hauteur, enfants, places, e->app.defilement,
                         vues);
        }
}

}  // namespace

RectangleApp zoneConteneur(const Controle& c, double largeur, double hauteur) {
    RectangleApp z;
    z.largeur = largeur;
    z.hauteur = hauteur;
    if (c.genre == GenreControle::Panneau || c.genre == GenreControle::GroupeBoutons) {
        // Un trait tout autour, et le titre au-dessus.
        z.x = z.y = 1;
        z.largeur -= 2;
        z.hauteur -= 2;
        if (!c.titre.empty()) z.hauteur -= hauteurLigne(c.taillePolice) + 6;
    } else if (c.genre == GenreControle::AppOnglets) {
        const double haut = 25, cote = 75;
        z.x = z.y = 1;
        z.largeur -= 2;
        z.hauteur -= 2;
        const std::string& ou = c.app.placeOnglets;
        if (ou == "left" || ou == "right") z.largeur -= cote;
        else z.hauteur -= haut;
        if (ou == "left") z.x += cote;
        if (ou == "bottom") z.y += haut;
    }
    z.largeur = std::max(0.0, z.largeur);
    z.hauteur = std::max(0.0, z.hauteur);
    return z;
}

std::map<int, RectangleApp> disposerControles(const std::vector<Controle>& controles,
                                              double largeur, double hauteur,
                                              const EtatDefilement* fenetre,
                                              std::map<int, VueDefilement>* vues) {
    Enfants enfants;
    for (const auto& c : controles) enfants[c.parent].push_back(&c);
    std::map<int, RectangleApp> places;
    poserEnfants(nullptr, largeur, hauteur, enfants, places,
                 fenetre ? *fenetre : EtatDefilement(), vues);
    return places;
}

bool zoneInterieure(const Figure& f, int identifiant, double largeur, double hauteur,
                    RectangleApp& zone) {
    zone = RectangleApp();
    zone.largeur = largeur;
    zone.hauteur = hauteur;
    // Des parents vers le conteneur.
    std::vector<const Controle*> chaine;
    for (int id = identifiant; id != 0;) {
        const Controle* c = trouverControle(f, id);
        if (!c) return true;
        chaine.push_back(c);
        id = c->parent;
    }
    std::map<int, RectangleApp> places;
    std::map<int, VueDefilement> vues;
    if (f.application)
        places = disposerControles(f.controles, largeur, hauteur, &f.defilement, &vues);
    bool visible = true;
    for (auto c = chaine.rbegin(); c != chaine.rend(); ++c) {
        RectangleApp r = zone;   // relatif au conteneur qui précède
        r.x = r.y = 0;
        const Controle* parent = c == chaine.rbegin() ? nullptr : *(c - 1);
        if (f.application) {
            const auto place = places.find((*c)->identifiant);
            r = place == places.end() ? RectangleApp() : place->second;
        } else if ((*c)->genre != GenreControle::AppOnglet) {   // une page remplit son groupe
            double p[4];
            positionPixels(**c, zone.largeur, zone.hauteur, p);
            r = {p[0], p[1], p[2], p[3]};
        }
        const RectangleApp z = zoneConteneur(**c, r.largeur, r.hauteur);
        if (f.application) {   // ce que montre celui qui le porte
            const VueDefilement v = vues[(*c)->parent];
            r.x -= v.x;
            r.y -= v.y - v.bas;
        }
        zone = {zone.x + r.x + z.x, zone.y + r.y + z.y, z.largeur, z.hauteur};
        visible = visible && (*c)->visible;
        if (parent && parent->genre == GenreControle::AppOnglets &&
            parent->selection != (*c)->identifiant)
            visible = false;
    }
    return visible;
}

namespace controles {

bool estBoutonApp(GenreControle g) {
    return g == GenreControle::AppRadio || g == GenreControle::AppBoutonBascule;
}

const char* classeApp(const Controle& c) { return modeleDe(c).classe; }

const char* nomCourtApp(const Controle& c) {
    const char* classe = modeleDe(c).classe;
    const char* court = classe;
    for (const char* p = classe; *p; ++p)
        if (*p == '.') court = p + 1;
    return court;
}

std::vector<std::string> proprietesApp(const Controle& c) {
    auto noms = motsDe(modeleDe(c).proprietes);
    std::sort(noms.begin(), noms.end());
    return noms;
}

std::vector<const char*> proprietesVueApp(const Controle& c) {
    // Ce que MATLAB montre d'un composant (pages uibutton, uieditfield...) :
    // sa valeur, son rappel, sa place.
    switch (c.genre) {
        case GenreControle::AppBouton: return {"Text", "Icon", "ButtonPushedFcn", "Position"};
        case GenreControle::AppBascule:
            return {"Text", "Value", "Icon", "ValueChangedFcn", "Position"};
        case GenreControle::AppEtiquette:
            return {"Text", "HorizontalAlignment", "VerticalAlignment", "WordWrap", "Position"};
        case GenreControle::AppSaisie:
            return {"Value", "Placeholder", "ValueChangedFcn", "ValueChangingFcn", "Position"};
        case GenreControle::AppNombre: return {"Value", "Limits", "ValueChangedFcn", "Position"};
        case GenreControle::AppCase:
            return {"Value", "Text", "ValueChangedFcn", "Position"};
        case GenreControle::AppDeroulante:
        case GenreControle::AppInterrupteur:
        case GenreControle::AppSelecteur:
            return {"Value", "Items", "ItemsData", "ValueChangedFcn", "Position"};
        case GenreControle::AppListe:
            return {"Value", "Items", "ItemsData", "Multiselect", "ValueChangedFcn", "Position"};
        case GenreControle::AppCurseur:
            return {"Value", "Limits", "MajorTicks", "Orientation", "ValueChangedFcn",
                    "ValueChangingFcn", "Position"};
        case GenreControle::AppMolette:
            return {"Value", "Limits", "MajorTicks", "ValueChangedFcn", "ValueChangingFcn",
                    "Position"};
        case GenreControle::AppToupie:
            return {"Value", "Limits", "Step", "ValueDisplayFormat", "ValueChangedFcn",
                    "ValueChangingFcn", "Position"};
        case GenreControle::AppZoneTexte: return {"Value", "ValueChangedFcn", "Position"};
        case GenreControle::AppRadio:
        case GenreControle::AppBoutonBascule: return {"Value", "Text", "Position"};
        case GenreControle::AppGrille:
            return {"RowHeight", "ColumnWidth", "RowSpacing", "ColumnSpacing", "Padding"};
        case GenreControle::AppOnglets:
            return {"SelectedTab", "SelectionChangedFcn", "Position", "Units"};
        case GenreControle::AppOnglet: return {"Title", "BackgroundColor", "Position", "Units"};
        case GenreControle::AppJauge:
            return {"Value", "Limits", "MajorTicks", "ScaleColors", "ScaleColorLimits",
                    "Position"};
        case GenreControle::AppVoyant: return {"Color", "Position"};
        case GenreControle::AppTableau:
            return {"ColumnName", "ColumnEditable", "CellEditCallback", "Position", "Units"};
        case GenreControle::AppArbre:
            if (c.app.variante == "checkbox")
                return {"CheckedNodes", "SelectedNodes", "CheckedNodesChangedFcn", "Position"};
            return {"SelectedNodes", "SelectionChangedFcn", "Position"};
        case GenreControle::AppNoeud: return {"Text", "Icon", "NodeData"};
        case GenreControle::AppMenu: return {"Text", "MenuSelectedFcn", "Accelerator"};
        case GenreControle::AppContexte: return {"ContextMenuOpeningFcn", "Children"};
        case GenreControle::AppBarre: return {"Children", "Visible"};
        case GenreControle::AppOutil: return {"Icon", "Tooltip", "ClickedCallback"};
        case GenreControle::AppOutilBascule:
            return {"State", "Icon", "Tooltip", "ClickedCallback", "OnCallback", "OffCallback"};
        case GenreControle::AppDate:
            return {"Value", "DisplayFormat", "Limits", "ValueChangedFcn", "Position"};
        case GenreControle::AppCouleur:
            return {"Value", "Icon", "ValueChangedFcn", "Position"};
        case GenreControle::AppImage: return {"ImageSource", "ImageClickedFcn", "Position"};
        case GenreControle::AppLien:
            return {"Text", "URL", "HyperlinkClickedFcn", "Position"};
        case GenreControle::AppDialogue:
            return {"Value", "Message", "Title", "Indeterminate", "Cancelable"};
        default: return {"Position"};
    }
}

// --- la grille ---------------------------------------------------------------

bool estEnfantDeGrille(const Figure& f, const Controle& c) {
    const Controle* p = c.parent ? trouverControle(f, c.parent) : nullptr;
    return p && p->genre == GenreControle::AppGrille;
}

void exigerParentApp(GenreControle genre, const Controle* parent) {
    const bool onglets = parent && parent->genre == GenreControle::AppOnglets;
    if ((genre == GenreControle::AppOnglet) != onglets)
        erreur("MATLAB:hg:InvalidParent",
               onglets ? "A TabGroup can only be the parent of a Tab."
                       : "The parent of a Tab must be a TabGroup.");
    if ((genre == GenreControle::AppNoeud) != (parent && estDansArbre(parent->genre)))
        erreur("MATLAB:hg:InvalidParent",
               genre == GenreControle::AppNoeud
                   ? "The parent of a TreeNode must be a Tree or another TreeNode."
                   : "A Tree can only be the parent of a TreeNode.");
    const bool menus = parent && estMenu(parent->genre);
    if (genre == GenreControle::AppMenu ? parent && !menus : menus)
        erreur("MATLAB:hg:InvalidParent",
               menus ? "A Menu or a ContextMenu can only be the parent of a Menu."
                     : "The parent of a Menu must be a Figure, a Menu, or a ContextMenu.");
    if (genre == GenreControle::AppContexte && parent)
        erreur("MATLAB:hg:InvalidParent", "The parent of a ContextMenu must be a Figure.");
    const bool barre = parent && parent->genre == GenreControle::AppBarre;
    if (estOutil(genre) != barre)
        erreur("MATLAB:hg:InvalidParent",
               barre ? "A Toolbar can only be the parent of a PushTool or a ToggleTool."
                     : "The parent of a PushTool or a ToggleTool must be a Toolbar.");
    if (genre == GenreControle::AppBarre && parent)
        erreur("MATLAB:hg:InvalidParent", "The parent of a Toolbar must be a Figure.");
    const bool groupe = parent && parent->genre == GenreControle::GroupeBoutons;
    if (genre == GenreControle::AppArbre && groupe)
        erreur("MATLAB:hg:InvalidParent",
               "The parent of a Tree must be a Figure created with uifigure, a Tab, a Panel, "
               "or a GridLayout.");
    if (genre == GenreControle::AppGrille && groupe)
        erreur("MATLAB:hg:InvalidParent",
               "The parent of a GridLayout must be a Figure created with uifigure, a Tab, a "
               "Panel, or another GridLayout.");
}

void accueillirApp(Figure& f, int identifiant) {
    Controle* c = trouverControle(f, identifiant);
    if (!c) return;
    if (c->genre == GenreControle::AppNoeud) {
        accueillirNoeud(f, identifiant);
        return;
    }
    if (estMenu(c->genre) || estDeBarre(c->genre)) {
        accueillirMenu(f, identifiant);
        return;
    }
    c->app.rangee[0] = c->app.rangee[1] = c->app.colonne[0] = c->app.colonne[1] = 0;
    Controle* p = c->parent ? trouverControle(f, c->parent) : nullptr;
    if (!p) return;
    if (p->genre == GenreControle::AppOnglets) {
        // « the first Tab that you add to the TabGroup » (page TabGroup,
        // SelectedTab).
        if (p->selection == 0) p->selection = identifiant;
        ++p->revision;
        return;
    }
    if (p->genre != GenreControle::AppGrille) return;
    // La première case libre, de gauche à droite puis de haut en bas.
    const int n = std::max(1, (int)p->app.colonnes.size());
    std::set<std::pair<int, int>> prises;
    for (const auto& e : f.controles) {
        if (e.parent != p->identifiant || e.identifiant == identifiant) continue;
        for (int i = e.app.rangee[0]; i > 0 && i <= e.app.rangee[1]; ++i)
            for (int j = e.app.colonne[0]; j > 0 && j <= e.app.colonne[1]; ++j)
                prises.insert({i, j});
    }
    int ligne = 1, colonne = 1;
    while (prises.count({ligne, colonne}))
        if (++colonne > n) {
            colonne = 1;
            ++ligne;
        }
    c->app.rangee[0] = c->app.rangee[1] = ligne;
    c->app.colonne[0] = c->app.colonne[1] = colonne;
    // « adding more components to a fully populated grid changes the size of
    // the grid to accommodate the new components » (page GridLayout). La page
    // ne dit pas la hauteur de la rangée ajoutée : '1x', comme par défaut.
    while ((int)p->app.lignes.size() < ligne) p->app.lignes.push_back({});
    ++p->revision;
    ++c->revision;
}

Valeur lireLayout(const Figure& f, const Controle& c) {
    Valeur v = Valeur::structureVide();
    auto cases = [](const int b[2]) {
        return b[0] == b[1] ? Valeur::scalaire(b[0])
                            : Valeur::ligne({(double)b[0], (double)b[1]});
    };
    if (estEnfantDeGrille(f, c)) {
        v.poserChamp("Row", cases(c.app.rangee));
        v.poserChamp("Column", cases(c.app.colonne));
        v.nomObjet = "matlab.ui.layout.GridLayoutOptions";
    } else {
        // Hors d'une grille : « empty LayoutOptions array ».
        v.dims = {0, 0};
        v.nomObjet = "matlab.ui.layout.LayoutOptions";
    }
    v.classe = Classe::Objet;
    return v;
}

void ecrireLayout(Figure& f, Controle& c, const Valeur& v) {
    if (!estEnfantDeGrille(f, c))
        erreur("MATLAB:hg:InvalidProperty",
               "Unable to set the 'Layout' property: the parent of the object is not a "
               "GridLayout.");
    if (!(v.classe == Classe::Objet || v.estStructure()) || !v.aChamp("Row") ||
        !v.aChamp("Column"))
        refuser("Layout", "specify a GridLayoutOptions object.");
    int neuves[2][2];
    const char* noms[2] = {"Row", "Column"};
    for (int k = 0; k < 2; ++k) {
        const auto x = vecteur(v.champ(noms[k]), noms[k]);
        bool bon = x.size() == 1 || x.size() == 2;
        for (double t : x) bon = bon && t >= 1 && t == std::floor(t) && t < 10000;
        if (!bon || x.back() < x.front())
            refuser(noms[k], "specify a positive integer, or a vector [first last] of "
                             "increasing positive integers.");
        neuves[k][0] = (int)x.front();
        neuves[k][1] = (int)x.back();
    }
    for (int k = 0; k < 2; ++k) {
        c.app.rangee[k] = neuves[0][k];
        c.app.colonne[k] = neuves[1][k];
    }
    ++c.revision;
    Controle* p = trouverControle(f, c.parent);
    while ((int)p->app.lignes.size() < c.app.rangee[1]) p->app.lignes.push_back({});
    while ((int)p->app.colonnes.size() < c.app.colonne[1]) p->app.colonnes.push_back({});
    ++p->revision;
}

// La place d'un « uiaxes » en pixels de son parent : R, le contour, BOITE et
// TEXTES (TightInset). L'axe se mesure seul, dans une figure à sa taille :
// une page cachée n'a pas de place dans la sienne.
void placeUiaxes(const Figure& f, const Controle& c, RectangleApp& r, double boite[4],
                 double textes[4]) {
    if (estEnfantDeGrille(f, c)) {
        const auto places = disposerControles(f.controles, f.largeur, f.hauteur);
        const auto place = places.find(c.identifiant);
        r = place == places.end() ? RectangleApp() : place->second;
    } else {
        double pl, ph, p[4];
        tailleParent(f, c, pl, ph);
        positionPixels(c, pl, ph, p);
        r = {p[0], p[1], p[2], p[3]};
    }
    std::fill(textes, textes + 4, 0.0);
    boite[0] = r.x;
    boite[1] = r.y;
    boite[2] = r.largeur;
    boite[3] = r.hauteur;
    for (const auto& a : f.axes) {
        if (!a || a->identifiant != c.identifiant) continue;
        Axes seul(*a);
        seul.positionManuelle = true;
        seul.posGauche = seul.posBas = 0;
        seul.posLargeur = seul.posHauteur = 1;
        Figure cadre;
        cadre.largeur = std::max(1, (int)std::lround(r.largeur));
        cadre.hauteur = std::max(1, (int)std::lround(r.hauteur));
        const PlaceAxe p = placeAxe(cadre, seul);
        // Les marges, non les fractions : le cadre est un entier de pixels.
        for (int k = 0; k < 2; ++k) {
            const double etendue = k ? cadre.hauteur : cadre.largeur;
            boite[k] += p.boite[k] * etendue;
            boite[k + 2] -= (1 - p.boite[k + 2]) * etendue;
            textes[k] = p.textes[k] * etendue;
            textes[k + 2] = p.textes[k + 2] * etendue;
        }
        return;
    }
}

Valeur positionApp(const Figure& f, const Controle& c, bool interieure) {
    if (interieure && c.genre == GenreControle::AppAxes) {
        RectangleApp r;
        double b[4], t[4], pl, ph, fx, fy;
        placeUiaxes(f, c, r, b, t);
        tailleParent(f, c, pl, ph);
        facteursUnite(c.unites, pl, ph, fx, fy);
        if (!(fx > 0) || !(fy > 0)) fx = fy = 1;
        return Valeur::ligne({b[0] / fx, b[1] / fy, b[2] / fx, b[3] / fy});
    }
    const bool conteneur = c.genre == GenreControle::Panneau ||
                           c.genre == GenreControle::GroupeBoutons ||
                           c.genre == GenreControle::AppOnglets;
    const bool calculee = estEnfantDeGrille(f, c) || c.genre == GenreControle::AppGrille ||
                          c.genre == GenreControle::AppOnglet;
    if (!calculee && !(conteneur && interieure))
        return Valeur::ligne({c.position[0], c.position[1], c.position[2], c.position[3]});
    const auto places = disposerControles(f.controles, f.largeur, f.hauteur);
    auto place = places.find(c.identifiant);
    RectangleApp r = place == places.end() ? RectangleApp() : place->second;
    if (conteneur && interieure) {
        const RectangleApp z = zoneConteneur(c, r.largeur, r.hauteur);
        r = {r.x + z.x, r.y + z.y, z.largeur, z.hauteur};
    } else if (c.genre == GenreControle::AppGrille || c.genre == GenreControle::AppOnglet) {
        // Un pixel de marge : la première position est (1,1) dans MATLAB.
        r.x += 1;
        r.y += 1;
    }
    double pl, ph, fx, fy;
    tailleParent(f, c, pl, ph);
    facteursUnite(c.unites, pl, ph, fx, fy);
    if (!(fx > 0) || !(fy > 0)) fx = fy = 1;
    return Valeur::ligne({r.x / fx, r.y / fy, r.largeur / fx, r.hauteur / fy});
}

void actualiserAxesApp(Figure& f) {
    bool aucun = true;
    for (const auto& a : f.axes)
        if (a && a->application) aucun = false;
    if (aucun || f.largeur <= 0 || f.hauteur <= 0) return;
    const auto places = disposerControles(f.controles, f.largeur, f.hauteur);
    for (const auto& a : f.axes) {
        if (!a || !a->application) continue;
        const Controle* c = trouverControle(f, a->identifiant);
        auto place = places.find(a->identifiant);
        if (!c || place == places.end()) continue;
        RectangleApp r = place->second, zone;
        // Un axe caché, ou dans un onglet qu'on ne voit pas, n'a pas de place :
        // l'export ne le dessine pas.
        const bool visible = zoneInterieure(f, c->parent, f.largeur, f.hauteur, zone);
        r.x += zone.x;
        r.y += zone.y;
        if (!visible || !c->visible) r.largeur = r.hauteur = 0;
        a->positionManuelle = true;
        a->posGauche = r.x / f.largeur;
        a->posBas = r.y / f.hauteur;
        a->posLargeur = r.largeur / f.largeur;
        a->posHauteur = r.hauteur / f.hauteur;
    }
}

}  // namespace controles

namespace {

std::vector<PisteGrille> pistesDe(const Valeur& v, const std::string& nom) {
    std::vector<PisteGrille> pistes;
    auto nombre = [&](double x) {
        if (!(x >= 0) || !std::isfinite(x))
            refuser(nom, "a size in pixels must be a nonnegative number.");
        pistes.push_back({'p', x});
    };
    auto texte = [&](const std::string& brut) {
        const std::string t = minuscules(rogner(brut));
        if (t == "fit") {
            pistes.push_back({'f', 0});
            return;
        }
        char* fin = nullptr;
        const double x = std::strtod(t.c_str(), &fin);
        if (t.size() < 2 || t.back() != 'x' || fin != t.c_str() + t.size() - 1 || !(x > 0) ||
            !std::isfinite(x))
            refuser(nom, "specify 'fit', a number of pixels, or a weight such as '1x'.");
        pistes.push_back({'x', x});
    };
    if (v.estCellule()) {
        for (const auto& e : v.cellules) {
            if (e.estTexte() || e.estChaine()) texte(e.versTexte());
            else nombre(scalaireOuErreur(e, nom));
        }
    } else if (v.estChaine()) {
        for (const auto& t : v.chaines) texte(t);
    } else if (v.estTexte()) {
        texte(v.versTexte());
    } else {
        for (double x : vecteur(v, nom)) nombre(x);
    }
    return pistes;
}

Valeur valeurPistes(const std::vector<PisteGrille>& pistes) {
    std::vector<Valeur> v;
    for (const auto& p : pistes) {
        if (p.genre == 'p') v.push_back(Valeur::scalaire(p.valeur));
        else if (p.genre == 'f') v.push_back(Valeur::texte("fit"));
        else v.push_back(Valeur::texte(nombreCourt(p.valeur) + "x"));
    }
    return v.empty() ? Valeur::celluleDims({0, 0}) : Valeur::celluleLigne(v);
}

}  // namespace

namespace controles {

// --- lire une propriété ------------------------------------------------------

bool lireApp(Interpreteur& it, const Figure& f, const Controle& c, const std::string& demande,
             Valeur& sortie) {
    const std::string nom = nomPropriete(c, demande);
    if (nom.empty())
        erreur("MATLAB:hg:InvalidProperty", "Unrecognized property '" + demande +
                                                "' for class '" + nomCourtApp(c) + "'.");
    const ValeursControle* vals = nullptr;
    if (f.valeursInterface) {
        auto v = f.valeursInterface->controles.find(c.identifiant);
        if (v != f.valeursInterface->controles.end()) vals = &v->second;
    }
    auto rendre = [&sortie](Valeur v) {
        sortie = std::move(v);
        return true;
    };
    if (nom == "Type") return rendre(Valeur::texte(modeleDe(c).type));
    if (nom == "Parent") {
        const Controle* p = c.parent ? trouverControle(f, c.parent) : nullptr;
        return rendre(p ? poigneeControle(f.numero, *p) : poigneeFigure(f.numero));
    }
    if (estDansArbre(c.genre) && lireArbre(f, c, nom, sortie)) return true;
    if (c.genre == GenreControle::AppDate && lireDate(it, c, nom, sortie)) return true;
    if (c.genre == GenreControle::AppCouleur && lireCouleur(c, nom, sortie)) return true;
    if (estMenu(c.genre) && lireMenu(f, c, nom, sortie)) return true;
    if (estDeBarre(c.genre) && lireBarre(f, c, nom, sortie)) return true;
    if (estImageOuLien(c.genre) && lireImageLien(c, nom, sortie)) return true;
    if (estProgres(c) && lireProgres(it, f, c, nom, sortie)) return true;
    if (nom == "StyleConfigurations") return rendre(lireStyles(it, f, c));
    if (c.genre == GenreControle::AppTableau && lireTableau(it, f, c, nom, sortie)) return true;
    if (nom == "Children") {
        // Les onglets, dans l'ordre où ils se présentent ; ce que porte une
        // grille, du premier au dernier (l'exemple « Find All Visible UI
        // Components » de la page isInScrollView).
        return rendre(enfantsDuConteneur(f, c.identifiant,
                                         c.genre == GenreControle::AppOnglets ||
                                             c.genre == GenreControle::AppGrille));
    }
    if (nom == "Position" || nom == "InnerPosition" || nom == "OuterPosition")
        return rendre(positionApp(f, c, nom == "InnerPosition"));
    if (nom == "TightInset") {
        RectangleApp r;
        double b[4], t[4], pl, ph, fx, fy;
        placeUiaxes(f, c, r, b, t);
        tailleParent(f, c, pl, ph);
        facteursUnite(c.unites, pl, ph, fx, fy);
        if (!(fx > 0) || !(fy > 0)) fx = fy = 1;
        return rendre(Valeur::ligne({t[0] / fx, t[1] / fy, t[2] / fx, t[3] / fy}));
    }
    if (nom == "Units") return rendre(Valeur::texte(c.unites));
    if (nom == "Layout") return rendre(lireLayout(f, c));
    if (nom == "Visible") return rendre(marche(c.visible));
    if (nom == "Enable") return rendre(Valeur::texte(c.actif));
    if (nom == "Tag") return rendre(Valeur::texte(c.etiquette));
    if (nom == "UserData") return rendre(vals ? vals->donneesUtilisateur : Valeur::vide());
    if (nom == "BeingDeleted") return rendre(marche(false));
    if (nom == "DeleteFcn")
        return rendre(vals && !vals->rappelSuppression.estVide() ? vals->rappelSuppression
                                                                 : Valeur::texte(""));
    if (nom == "BackgroundColor") {
        if (c.couleurFond == "none" ||
            (c.couleurFond.empty() && c.genre == GenreControle::AppEtiquette))
            return rendre(Valeur::texte("none"));
        const bool champ = c.genre == GenreControle::AppSaisie || estNumerique(c.genre) ||
                           c.genre == GenreControle::AppListe ||
                           c.genre == GenreControle::AppZoneTexte ||
                           c.genre == GenreControle::AppJauge ||
                           c.genre == GenreControle::AppTableau ||
                           c.genre == GenreControle::AppArbre ||
                           c.genre == GenreControle::AppDate;
        return rendre(tripletDe(c.couleurFond, champ ? BLANC : FOND_APP));
    }
    if (nom == "FontColor" || nom == "ForegroundColor")
        return rendre(tripletDe(c.couleurTexte, NOIR));
    if (nom == "Color") {
        static const double vert[3] = {0, 1, 0};
        return rendre(tripletDe(c.app.couleur, vert));
    }
    if (nom == "FontSize") return rendre(Valeur::scalaire(c.taillePolice));
    if (nom == "FontWeight") return rendre(Valeur::texte(c.graisse));
    if (nom == "HorizontalAlignment") return rendre(Valeur::texte(c.alignement));
    if (nom == "VerticalAlignment") return rendre(Valeur::texte(c.app.alignementVertical));
    if (nom == "WordWrap") return rendre(marche(c.app.retourLigne));
    if (nom == "Editable") return rendre(marche(c.app.editable));
    if (nom == "Multiselect") return rendre(marche(c.app.multiple));
    if (nom == "Placeholder") return rendre(Valeur::texte(c.app.indication));
    if (nom == "Interpreter") return rendre(Valeur::texte(c.app.interprete));
    if (nom == "Title") return rendre(Valeur::texte(c.titre));
    if (nom == "Text") {
        if (vals && !vals->chaine.estVide()) return rendre(vals->chaine);
        return rendre(Valeur::texte(c.chaine.empty() ? std::string() : c.chaine[0]));
    }
    if (nom == "Items")
        return rendre(celluleTextes(c.chaine, false));
    if (nom == "ItemsData") {
        const Valeur* d = autreValeur(f, c.identifiant, "ItemsData");
        return rendre(d ? *d : Valeur::vide());
    }
    if (nom == "ValueIndex") return rendre(rangsListe(c));
    if (nom == "Value") {
        if (estListe(c.genre)) return rendre(valeurListe(it, f, c));
        if (c.genre == GenreControle::AppSaisie)
            return rendre(Valeur::texte(c.chaine.empty() ? std::string() : c.chaine[0]));
        if (c.genre == GenreControle::AppZoneTexte)
            return rendre(celluleTextes(c.chaine.empty() ? std::vector<std::string>{""}
                                                         : c.chaine, true));
        if (c.valeur.empty()) return rendre(Valeur::vide());
        if (c.genre == GenreControle::AppBascule || c.genre == GenreControle::AppCase ||
            estBoutonApp(c.genre))
            return rendre(Valeur::booleen(c.valeur[0] != 0));
        if (c.valeur.size() == 2) return rendre(Valeur::ligne(c.valeur));
        return rendre(Valeur::scalaire(c.valeur[0]));
    }
    if (nom == "Limits") return rendre(Valeur::ligne({c.minimum, c.maximum}));
    if (nom == "LowerLimitInclusive") return rendre(marche(c.app.basInclus));
    if (nom == "UpperLimitInclusive") return rendre(marche(c.app.hautInclus));
    if (nom == "RoundFractionalValues") return rendre(marche(c.app.arrondi));
    if (nom == "AllowEmpty") return rendre(marche(c.app.videPermis));
    if (nom == "ValueDisplayFormat") return rendre(Valeur::texte(c.app.format));
    if (nom == "Step") return rendre(Valeur::scalaire(c.app.pas));
    if (nom == "StepMode") return rendre(Valeur::texte(c.app.pasManuel ? "manual" : "auto"));
    if (nom == "CharacterLimits")
        return rendre(Valeur::ligne({c.app.caracteres[0],
                                     c.app.caracteres[1] > 0 ? c.app.caracteres[1] : INFINI}));
    if (nom == "ScaleDirection")
        return rendre(Valeur::texte(c.app.antihoraire ? "counterclockwise" : "clockwise"));
    if (nom == "Orientation") return rendre(Valeur::texte(c.app.orientation));
    if (nom == "MajorTicks") return rendre(c.app.graduations.empty()
                                               ? Valeur::vide()
                                               : Valeur::ligne(c.app.graduations));
    if (nom == "MinorTicks") return rendre(c.app.petitesGraduations.empty()
                                               ? Valeur::vide()
                                               : Valeur::ligne(c.app.petitesGraduations));
    if (nom == "MajorTickLabels")
        return rendre(celluleTextes(c.app.etiquettesGraduations, false));
    if (nom == "MajorTicksMode")
        return rendre(Valeur::texte(c.app.graduationsManuelles ? "manual" : "auto"));
    if (nom == "MinorTicksMode")
        return rendre(Valeur::texte(c.app.petitesManuelles ? "manual" : "auto"));
    if (nom == "MajorTickLabelsMode")
        return rendre(Valeur::texte(c.app.etiquettesManuelles ? "manual" : "auto"));
    if (nom == "ScaleColorLimits") {
        const std::size_t n = c.app.bornesCouleurs.size() / 2;
        if (!n) return rendre(Valeur::vide());
        Valeur v = Valeur::matrice((int)n, 2);
        for (std::size_t k = 0; k < n; ++k) {
            v.re[k] = c.app.bornesCouleurs[2 * k];
            v.re[k + n] = c.app.bornesCouleurs[2 * k + 1];
        }
        return rendre(v);
    }
    if (nom == "RowHeight") return rendre(valeurPistes(c.app.lignes));
    if (nom == "ColumnWidth" && c.genre == GenreControle::AppGrille)
        return rendre(valeurPistes(c.app.colonnes));
    if (nom == "RowSpacing") return rendre(Valeur::scalaire(c.app.espaceLignes));
    if (nom == "ColumnSpacing") return rendre(Valeur::scalaire(c.app.espaceColonnes));
    if (nom == "Padding")
        return rendre(Valeur::ligne({c.app.marges[0], c.app.marges[1], c.app.marges[2],
                                     c.app.marges[3]}));
    if (nom == "TabLocation") return rendre(Valeur::texte(c.app.placeOnglets));
    if (nom == "SelectedTab") {
        const Controle* choisi = c.selection ? trouverControle(f, c.selection) : nullptr;
        return rendre(choisi ? poigneeControle(f.numero, *choisi) : Valeur::vide());
    }
    if (nom == "Group") {
        const Controle* p = c.parent ? trouverControle(f, c.parent) : nullptr;
        return rendre(p && p->genre == GenreControle::GroupeBoutons
                          ? poigneeControle(f.numero, *p) : Valeur::vide());
    }
    // Le reste se garde tel qu'on l'a donné.
    if (vals) {
        auto a = vals->autres.find(nom);
        if (a != vals->autres.end()) return rendre(a->second);
    }
    static const std::map<std::string, const char*> defauts = {
        {"BusyAction", "queue"},      {"HandleVisibility", "on"}, {"Interruptible", "on"},
        {"FontAngle", "normal"},      {"FontName", "Helvetica"},  {"FontUnits", "pixels"},
        {"IconAlignment", "left"},    {"InputType", "text"},      {"Scrollable", "off"},
        {"AutoResizeChildren", "on"}, {"Tooltip", ""},
        {"Icon", ""},                 {"ColumnWidth", "auto"},    {"RowStriping", "on"},
        {"ColumnName", "numbered"},   {"RowName", "numbered"},    {"ImageSource", ""}};
    if (nom == "ContextMenu") return rendre(poigneeVide());
    auto d = defauts.find(nom);
    if (d != defauts.end()) return rendre(Valeur::texte(d->second));
    // Page CheckBox : « ValueChangedFcn — [] (default) » ; ailleurs, ''.
    if (nom.size() > 3 && nom.compare(nom.size() - 3, 3, "Fcn") == 0 &&
        c.genre != GenreControle::AppCase)
        return rendre(Valeur::texte(""));
    return rendre(Valeur::vide());
}

}  // namespace controles

namespace {

// Un bouton radio ou bascule. Dans un groupe, un seul vaut 1 : choisir
// celui-ci relâche les autres ; relâcher le bouton choisi choisit le
// premier du groupe, ou le deuxième si c'était lui (page RadioButton).
void ecrireChoix(Figure& f, Controle& c, bool choisi) {
    Controle* groupe = c.parent ? trouverControle(f, c.parent) : nullptr;
    if (!groupe || groupe->genre != GenreControle::GroupeBoutons) {
        c.valeur = {choisi ? 1.0 : 0.0};
        return;
    }
    if (choisi) {
        choisirDansGroupe(f, *groupe, c.identifiant);
        return;
    }
    if (groupe->selection != c.identifiant) return;
    int remplacant = 0;
    for (const auto& e : f.controles)
        if (e.parent == groupe->identifiant && estBoutonApp(e.genre) &&
            e.identifiant != c.identifiant) {
            remplacant = e.identifiant;
            break;
        }
    // Seul dans son groupe, il reste choisi : la page n'en dit rien.
    if (remplacant) choisirDansGroupe(f, *groupe, remplacant);
}

void ecrireValeurListe(Interpreteur& it, const Figure& f, Controle& c, const Valeur& v) {
    const bool deroulante = c.genre == GenreControle::AppDeroulante;
    const char* attendu = "it must be an element of 'Items', or of 'ItemsData' when "
                          "'ItemsData' is not empty.";
    if (c.genre == GenreControle::AppListe && v.estVide() && !v.estTexte()) {
        c.valeur.clear();
        return;
    }
    if (c.app.multiple) {
        std::vector<double> rangs;
        const Valeur* donnees = autreValeur(f, c.identifiant, "ItemsData");
        const bool plusieurs = v.estCellule() || (v.estChaine() && v.nelem() > 1) ||
                               (donnees && !donnees->estVide() && !v.estTexte());
        const std::size_t n = plusieurs ? v.nelem() : 1;
        for (std::size_t k = 0; k < n; ++k) {
            const int r = rangDe(it, f, c, plusieurs ? elementVecteur(it, v, k) : v);
            if (!r) refuser("Value", attendu);
            rangs.push_back(r);
        }
        std::sort(rangs.begin(), rangs.end());
        rangs.erase(std::unique(rangs.begin(), rangs.end()), rangs.end());
        c.valeur = rangs;
        return;
    }
    // Une cellule d'un seul élément vaut cet élément, pour une zone de liste.
    const Valeur voulue = c.genre == GenreControle::AppListe && v.estCellule() && v.nelem() == 1
                              ? v.cellules[0] : v;
    const int r = rangDe(it, f, c, voulue);
    if (r) {
        c.valeur = {(double)r};
        c.app.saisieLibre = false;
        return;
    }
    if (deroulante && c.app.editable &&
        (v.estTexte() || (v.estChaine() && v.nelem() == 1) || v.estVide())) {
        c.app.saisieLibre = true;
        c.app.texteLibre = v.estVide() ? std::string() : v.versTexte();
        c.valeur.clear();
        return;
    }
    refuser("Value", attendu);
}

void ecrireValeur(Interpreteur& it, Figure& f, Controle& c, const Valeur& v) {
    switch (c.genre) {
        case GenreControle::AppDeroulante:
        case GenreControle::AppListe:
        case GenreControle::AppInterrupteur:
        case GenreControle::AppSelecteur: ecrireValeurListe(it, f, c, v); return;
        case GenreControle::AppBascule:
        case GenreControle::AppCase:
        case GenreControle::AppRadio:
        case GenreControle::AppBoutonBascule: {
            const double x = scalaireOuErreur(v, "Value");
            if (x != 0 && x != 1) refuser("Value", "specify true or false.");
            if (estBoutonApp(c.genre)) ecrireChoix(f, c, x != 0);
            else c.valeur = {x};
            return;
        }
        case GenreControle::AppSaisie: {
            const std::string t = v.estVide() ? std::string() : texteOuErreur(v, "Value");
            std::size_t longueur = 0;
            for (unsigned char o : t) longueur += (o & 0xC0) != 0x80;
            if ((double)longueur < c.app.caracteres[0] ||
                (c.app.caracteres[1] > 0 && (double)longueur > c.app.caracteres[1]))
                refuser("Value", "its length is outside of 'CharacterLimits'.");
            c.chaine = {t};
            return;
        }
        case GenreControle::AppZoneTexte: {
            c.chaine = textesDe(it, v, "Value");
            if (c.chaine.empty()) c.chaine = {""};
            return;
        }
        case GenreControle::AppNombre:
        case GenreControle::AppToupie:
            if (v.estVide() && c.app.videPermis) {
                c.valeur.clear();
            } else {
                const double x = scalaireOuErreur(v, "Value");
                if (!dansLimites(c, x))
                    refuser("Value", "it must be a scalar within 'Limits'.");
                c.valeur = {arrondir(c, x)};
            }
            formaterNombre(it, c);
            return;
        case GenreControle::AppMolette:
        case GenreControle::AppCurseur: {
            if (c.app.variante == "range") {
                const auto deux = vecteur(v, "Value");
                if (deux.size() != 2 || !dansLimites(c, deux[0]) || !dansLimites(c, deux[1]))
                    refuser("Value", "specify a two-element numeric array within 'Limits'.");
                c.valeur = deux;
                return;
            }
            const double x = scalaireOuErreur(v, "Value");
            if (!dansLimites(c, x)) refuser("Value", "it must be a scalar within 'Limits'.");
            c.valeur = {x};
            return;
        }
        default: {   // une jauge : son aiguille s'arrête au bout de l'échelle
            const double x = scalaireOuErreur(v, "Value");
            if (!std::isfinite(x)) refuser("Value", "it must be a finite scalar.");
            c.valeur = {x};
        }
    }
}

// La Value d'un champ de nombre dans ses nouvelles limites, et son texte.
void ramenerNombre(Interpreteur& it, Controle& c) {
    try {
        ramenerDansLimites(c);
    } catch (...) {
        formaterNombre(it, c);
        throw;
    }
    formaterNombre(it, c);
}

void ecrireLimites(Interpreteur& it, Controle& c, const Valeur& v) {
    const auto x = vecteur(v, "Limits");
    const bool echelle = c.genre == GenreControle::AppCurseur ||
                         c.genre == GenreControle::AppMolette ||
                         c.genre == GenreControle::AppJauge;
    if (x.size() != 2 || std::isnan(x[0]) || std::isnan(x[1]) ||
        (echelle ? !(x[0] < x[1]) || !std::isfinite(x[0]) || !std::isfinite(x[1])
                 : x[0] > x[1]))
        refuser("Limits", "specify a two-element increasing numeric array.");
    c.minimum = x[0];
    c.maximum = x[1];
    if (echelle) recalculerEchelle(c);
    if (c.genre == GenreControle::AppJauge || c.valeur.empty()) return;
    if (!estNumerique(c.genre)) {
        for (double& valeur : c.valeur)
            valeur = std::min(std::max(valeur, c.minimum), c.maximum);
        return;
    }
    ramenerNombre(it, c);
}

std::vector<double> graduationsDe(const Valeur& v, const std::string& nom) {
    auto x = v.estVide() ? std::vector<double>() : vecteur(v, nom);
    for (double t : x)
        if (!std::isfinite(t)) refuser(nom, "specify a vector of finite numbers.");
    std::sort(x.begin(), x.end());
    x.erase(std::unique(x.begin(), x.end()), x.end());
    return x;
}

}  // namespace

namespace controles {

// --- écrire une propriété ----------------------------------------------------

void ecrireApp(Interpreteur& it, Figure& f, int identifiant, const std::string& demande,
               const Valeur& v) {
    Controle* c = trouverControle(f, identifiant);
    if (!c) erreur("MATLAB:class:InvalidHandle", "Invalid or deleted object.");
    const std::string nom = nomPropriete(*c, demande);
    if (nom.empty())
        erreur("MATLAB:hg:InvalidProperty", "Unrecognized property '" + demande +
                                                "' for class '" + nomCourtApp(*c) + "'.");
    const bool rangeable = estMenu(c->genre) || c->genre == GenreControle::AppBarre;
    if (nom == "Type" || (nom == "Children" && !rangeable) || nom == "BeingDeleted" ||
        nom == "Group" || nom == "TightInset" || nom == "StyleConfigurations")
        lectureSeule(nom);
    ValeursControle& vals = valeursDe(f, identifiant);
    ++c->revision;
    if (c->genre == GenreControle::AppNoeud) signalerArbre(f, identifiant);
    if (estProgres(*c)) { ecrireProgres(it, f, *c, nom, v); return; }
    if (c->genre == GenreControle::AppArbre && ecrireArbre(f, identifiant, nom, v)) return;
    if (c->genre == GenreControle::AppDate && ecrireDate(it, f, *c, nom, v)) return;
    if (c->genre == GenreControle::AppCouleur && ecrireCouleur(it, f, *c, nom, v)) return;
    if (estMenu(c->genre) && ecrireMenu(f, identifiant, nom, v)) return;
    if (estDeBarre(c->genre) && ecrireBarre(it, f, identifiant, nom, v)) return;
    if (estImageOuLien(c->genre) && ecrireImageLien(it, f, *c, nom, v)) return;
    if (c->genre == GenreControle::AppTableau && ecrireTableau(it, f, identifiant, nom, v))
        return;
    if (nom == "ContextMenu") {
        vals.autres[nom] = menuContexteOuErreur(v);
        c->app.menuContexte = !vals.autres[nom].estVide();
        return;
    }
    if (nom == "Position" || nom == "InnerPosition" || nom == "OuterPosition") {
        if (estEnfantDeGrille(f, *c))
            lectureSeule(nom, " The grid layout places the object: set its Layout property.");
        if (c->genre == GenreControle::AppGrille || c->genre == GenreControle::AppOnglet)
            lectureSeule(nom);
        const auto x = vecteur(v, nom);
        if (x.size() != 4)
            erreur("MATLAB:hg:shaped_arrays", "Position must have four elements.");
        for (int k = 0; k < 4; ++k) c->position[k] = x[(std::size_t)k];
        if (nom == "InnerPosition" && c->genre == GenreControle::AppAxes) {
            // Le contour qui donne cette boîte : ses marges varient peu avec
            // sa taille, quelques pas suffisent.
            for (int tour = 0; tour < 12; ++tour) {
                const Valeur b = positionApp(f, *c, true);
                double ecart = 0;
                for (std::size_t k = 0; k < 4; ++k) {
                    c->position[k] += x[k] - b.re[k];
                    ecart = std::max(ecart, std::fabs(x[k] - b.re[k]));
                }
                if (ecart < 1e-9) break;
            }
        }
        if (nom == "InnerPosition" && c->genre == GenreControle::AppOnglets) {
            // La zone des pages, sans la barre ni le trait : Position est
            // plus grande d'autant.
            double pl, ph, fx, fy;
            tailleParent(f, *c, pl, ph);
            facteursUnite(c->unites, pl, ph, fx, fy);
            const RectangleApp z = zoneConteneur(*c, 1000, 1000);
            if (fx > 0 && fy > 0) {
                c->position[0] -= z.x / fx;
                c->position[1] -= z.y / fy;
                c->position[2] += (1000 - z.largeur) / fx;
                c->position[3] += (1000 - z.hauteur) / fy;
            }
        }
        return;
    }
    if (nom == "Units") {
        const std::string unite = minuscules(texteOuErreur(v, nom));
        if (!uniteConnue(unite)) refuser(nom, "unknown unit '" + unite + "'.");
        double pl, ph, r[4], fx, fy;
        tailleParent(f, *c, pl, ph);
        positionPixels(*c, pl, ph, r);
        facteursUnite(unite, pl, ph, fx, fy);
        c->unites = unite;
        if (fx > 0 && fy > 0) {
            c->position[0] = r[0] / fx;
            c->position[1] = r[1] / fy;
            c->position[2] = r[2] / fx;
            c->position[3] = r[3] / fy;
        }
        return;
    }
    if (nom == "Layout") { ecrireLayout(f, *c, v); return; }
    if (nom == "Parent") { changerParent(f, *c, v); return; }
    if (nom == "Visible") { c->visible = lireMarche(v, nom); return; }
    if (nom == "Enable") { c->actif = lireMarche(v, nom) ? "on" : "off"; return; }
    if (nom == "Tag") { c->etiquette = texteOuErreur(v, nom); return; }
    if (nom == "Scrollable") {
        c->app.defilement.permis = lireMarche(v, nom);
        vals.autres[nom] = marche(c->app.defilement.permis);
        return;
    }
    if (nom == "UserData") { vals.donneesUtilisateur = v; return; }
    if (nom == "DeleteFcn") { vals.rappelSuppression = rappelOuErreur(v, nom); return; }
    if (nom == "BackgroundColor") {
        c->couleurFond = couleurOuErreur(v, nom, c->genre == GenreControle::AppEtiquette);
        return;
    }
    if (nom == "FontColor" || nom == "ForegroundColor") {
        c->couleurTexte = couleurOuErreur(v, nom);
        return;
    }
    if (nom == "Color") { c->app.couleur = couleurOuErreur(v, nom); return; }
    if (nom == "FontSize") {
        const double t = scalaireOuErreur(v, nom);
        if (!(t > 0) || !std::isfinite(t)) refuser(nom, "it must be a positive number.");
        c->taillePolice = t;
        return;
    }
    if (nom == "FontWeight") { c->graisse = choix(v, nom, {"normal", "bold"}); return; }
    if (nom == "HorizontalAlignment") {
        c->alignement = choix(v, nom, {"left", "center", "right"});
        return;
    }
    if (nom == "VerticalAlignment") {
        c->app.alignementVertical = choix(v, nom, {"top", "center", "bottom"});
        return;
    }
    if (nom == "WordWrap") { c->app.retourLigne = lireMarche(v, nom); return; }
    if (nom == "Editable") {
        c->app.editable = lireMarche(v, nom);
        if (!c->app.editable && c->app.saisieLibre) {
            c->app.saisieLibre = false;
            recalerListe(*c, {}, false);
        }
        return;
    }
    if (nom == "Placeholder") { c->app.indication = texteOuErreur(v, nom); return; }
    if (nom == "Interpreter") {
        c->app.interprete = choix(v, nom, {"none", "tex", "latex", "html"});
        return;
    }
    if (nom == "Title") {
        const auto t = textesDe(it, v, nom);
        c->titre = t.empty() ? std::string() : t[0];
        return;
    }
    if (nom == "Text") {
        c->chaine = textesDe(it, v, nom);
        if (c->chaine.empty()) c->chaine = {""};
        vals.chaine = c->chaine.size() == 1 ? Valeur::texte(c->chaine[0])
                                            : celluleTextes(c->chaine, true);
        return;
    }
    if (nom == "Items") {
        const auto textes = textesDe(it, v, nom);
        if (c->genre == GenreControle::AppInterrupteur && textes.size() != 2)
            refuser(nom, "specify two elements.");
        if (c->genre == GenreControle::AppSelecteur && textes.size() < 2)
            refuser(nom, "specify at least two elements.");
        std::vector<std::string> choisis;
        for (double r : c->valeur)
            if (r >= 1 && r <= (double)c->chaine.size())
                choisis.push_back(c->chaine[(std::size_t)r - 1]);
        c->chaine = textes;
        const Valeur* d = autreValeur(f, identifiant, "ItemsData");
        recalerListe(*c, choisis, d && !d->estVide());
        return;
    }
    if (nom == "ItemsData") {
        vals.autres["ItemsData"] = v;
        c->app.presents = v.estVide() ? -1 : (int)v.nelem();
        recalerListe(*c, {}, true);
        return;
    }
    if (nom == "ValueIndex") {
        const auto x = v.estVide() ? std::vector<double>() : vecteur(v, nom);
        for (double r : x)
            if (!(r >= 1) || r != std::floor(r) || r > (double)nombrePresentes(*c))
                refuser(nom, "specify the index of an element of 'Items'.");
        const bool vide = x.empty() && (c->genre == GenreControle::AppListe ||
                                        (c->genre == GenreControle::AppDeroulante &&
                                         c->app.editable));
        if ((x.empty() && !vide) || (x.size() > 1 && !c->app.multiple))
            refuser(nom, "specify the index of an element of 'Items'.");
        c->valeur = x;
        c->app.saisieLibre = x.empty() && c->genre == GenreControle::AppDeroulante;
        c->app.texteLibre.clear();
        return;
    }
    if (nom == "Multiselect") {
        c->app.multiple = lireMarche(v, nom);
        if (!c->app.multiple && c->valeur.size() > 1) c->valeur.resize(1);
        return;
    }
    if (nom == "Value") { ecrireValeur(it, f, *c, v); return; }
    if (nom == "Limits") { ecrireLimites(it, *c, v); return; }
    if (nom == "LowerLimitInclusive") {
        c->app.basInclus = lireMarche(v, nom);
        ramenerNombre(it, *c);
        return;
    }
    if (nom == "UpperLimitInclusive") {
        c->app.hautInclus = lireMarche(v, nom);
        ramenerNombre(it, *c);
        return;
    }
    if (nom == "RoundFractionalValues") {
        c->app.arrondi = lireMarche(v, nom);
        if (!c->valeur.empty()) {
            const double r = arrondir(*c, c->valeur[0]);
            if (c->app.arrondi && !dansLimites(*c, r)) {
                c->app.arrondi = false;
                refuser(nom, "there is no integer within 'Limits'.");
            }
            c->valeur = {r};
            formaterNombre(it, *c);
        }
        return;
    }
    if (nom == "AllowEmpty") {
        c->app.videPermis = lireMarche(v, nom);
        if (!c->app.videPermis && c->valeur.empty()) {
            c->valeur = {std::min(std::max(0.0, c->minimum), c->maximum)};
            formaterNombre(it, *c);
        }
        return;
    }
    if (nom == "ValueDisplayFormat") {
        c->app.format = texteOuErreur(v, nom);
        formaterNombre(it, *c);
        return;
    }
    if (nom == "Step") {
        const double pas = scalaireOuErreur(v, nom);
        if (!(pas > 0) || !std::isfinite(pas)) refuser(nom, "it must be a positive number.");
        c->app.pas = pas;
        c->app.pasManuel = true;
        return;
    }
    if (nom == "CharacterLimits") {
        const auto x = vecteur(v, nom);
        if (x.size() != 2 || !(x[0] >= 0) || !(x[1] >= x[0]) || x[1] == 0)
            refuser(nom, "specify a two-element array of increasing nonnegative numbers.");
        c->app.caracteres[0] = x[0];
        c->app.caracteres[1] = std::isfinite(x[1]) ? x[1] : 0;
        // La page EditField : une Value hors des nouvelles bornes devient ''.
        const std::string t = c->chaine.empty() ? std::string() : c->chaine[0];
        std::size_t longueur = 0;
        for (unsigned char o : t) longueur += (o & 0xC0) != 0x80;
        if ((double)longueur < x[0] || (double)longueur > x[1]) c->chaine = {""};
        return;
    }
    if (nom == "InputType") {
        vals.autres[nom] = Valeur::texte(
            choix(v, nom, {"text", "letters", "digits", "alphanumerics"}));
        return;
    }
    if (nom == "Orientation") {
        std::vector<const char*> permis = {"horizontal", "vertical"};
        if (c->app.variante == "ninetydegree")
            permis = {"northwest", "northeast", "southwest", "southeast"};
        if (c->app.variante == "semicircular") permis = {"north", "south", "east", "west"};
        const std::string o = choix(v, nom, permis);
        // Un curseur ou un interrupteur qu'on tourne échange ses côtés.
        if (o != c->app.orientation && permis.size() == 2)
            std::swap(c->position[2], c->position[3]);
        c->app.orientation = o;
        return;
    }
    if (nom == "ScaleDirection") {
        c->app.antihoraire =
            choix(v, nom, {"clockwise", "counterclockwise"}) == "counterclockwise";
        return;
    }
    if (nom == "MajorTicks" || nom == "MinorTicks") {
        const auto x = graduationsDe(v, nom);
        if (nom == "MajorTicks") {
            c->app.graduations = x;
            c->app.graduationsManuelles = true;
        } else {
            c->app.petitesGraduations = x;
            c->app.petitesManuelles = true;
        }
        recalculerEchelle(*c);
        return;
    }
    if (nom == "MajorTickLabels") {
        c->app.etiquettesGraduations = textesDe(it, v, nom);
        c->app.etiquettesManuelles = true;
        return;
    }
    if (nom == "MajorTicksMode" || nom == "MinorTicksMode" || nom == "MajorTickLabelsMode" ||
        nom == "StepMode") {
        const bool manuel = choix(v, nom, {"auto", "manual"}) == "manual";
        (nom == "MajorTicksMode"   ? c->app.graduationsManuelles
         : nom == "MinorTicksMode" ? c->app.petitesManuelles
         : nom == "StepMode"       ? c->app.pasManuel
                                   : c->app.etiquettesManuelles) = manuel;
        recalculerEchelle(*c);
        return;
    }
    if (nom == "ScaleColors") {
        std::vector<std::string> couleurs;
        if (v.estNumerique() && !v.estVide()) {
            const int n = v.nlignes();
            if (v.ncolonnes() != 3) refuser(nom, "specify an n-by-3 array of RGB triplets.");
            for (int k = 0; k < n; ++k)
                couleurs.push_back(couleurOuErreur(
                    Valeur::ligne({v.re[(std::size_t)k], v.re[(std::size_t)(k + n)],
                                   v.re[(std::size_t)(k + 2 * n)]}), nom));
        } else if (!v.estVide()) {
            for (std::size_t k = 0; k < (v.estTexte() ? 1 : v.nelem()); ++k)
                couleurs.push_back(couleurOuErreur(
                    v.estTexte() ? v : elementVecteur(it, v, k), nom));
        }
        c->app.couleursEchelle = couleurs;
        vals.autres[nom] = v;
        return;
    }
    if (nom == "ScaleColorLimits") {
        const auto x = v.estVide() ? std::vector<double>() : vecteur(v, nom);
        if (!x.empty() && v.ncolonnes() != 2) refuser(nom, "specify an n-by-2 array.");
        const std::size_t n = x.size() / 2;
        std::vector<double> bornes;
        for (std::size_t k = 0; k < n; ++k) {
            if (!(x[k] < x[k + n]))
                refuser(nom, "the first element of each row must be less than the second.");
            bornes.push_back(x[k]);
            bornes.push_back(x[k + n]);
        }
        c->app.bornesCouleurs = bornes;
        return;
    }
    if (nom == "RowHeight" || (nom == "ColumnWidth" && c->genre == GenreControle::AppGrille)) {
        auto pistes = pistesDe(v, nom);
        auto& anciennes = nom == "RowHeight" ? c->app.lignes : c->app.colonnes;
        // Une piste où il reste un composant ne disparaît pas (page
        // GridLayout : « does not change until you move those components out
        // of that row »).
        int occupees = 0;
        for (const auto& e : f.controles)
            if (e.parent == identifiant)
                occupees = std::max(occupees, nom == "RowHeight" ? e.app.rangee[1]
                                                                 : e.app.colonne[1]);
        for (std::size_t k = pistes.size(); (int)k < occupees; ++k)
            pistes.push_back(k < anciennes.size() ? anciennes[k] : PisteGrille{});
        anciennes = pistes;
        return;
    }
    if (nom == "RowSpacing" || nom == "ColumnSpacing") {
        const double e = scalaireOuErreur(v, nom);
        if (!(e >= 0) || !std::isfinite(e)) refuser(nom, "it must be a nonnegative number.");
        (nom == "RowSpacing" ? c->app.espaceLignes : c->app.espaceColonnes) = e;
        return;
    }
    if (nom == "Padding") {
        const auto x = vecteur(v, nom);
        if (x.size() != 4 && x.size() != 1)
            refuser(nom, "specify a vector [left bottom right top].");
        for (std::size_t k = 0; k < 4; ++k) {
            const double m = x.size() == 1 ? x[0] : x[k];
            if (!(m >= 0) || !std::isfinite(m)) refuser(nom, "margins must be nonnegative.");
            c->app.marges[k] = m;
        }
        return;
    }
    if (nom == "TabLocation") {
        c->app.placeOnglets = choix(v, nom, {"top", "bottom", "left", "right"});
        return;
    }
    if (nom == "SelectedTab") {
        const Controle* onglet =
            estPoigneeControle(v) && (int)v.champ("NumeroFigure").scal() == f.numero
                ? trouverControle(f, (int)v.champ("NumeroControle").scal())
                : nullptr;
        if (!onglet || onglet->parent != identifiant)
            refuser(nom, "specify a Tab of the TabGroup.");
        c->selection = onglet->identifiant;
        return;
    }
    if (nom == "Tooltip") {
        const auto lignes = textesDe(it, v, nom);
        c->infobulle.clear();
        for (std::size_t k = 0; k < lignes.size(); ++k)
            c->infobulle += (k ? "\n" : "") + lignes[k];
        vals.autres[nom] = lignes.size() > 1 ? v : Valeur::texte(c->infobulle);
        return;
    }
    if (nom == "Icon") {
        poserIcone(it, *c, v, nom);
        vals.autres[nom] = v;
        return;
    }
    if (nom.size() > 3 && (nom.compare(nom.size() - 3, 3, "Fcn") == 0 ||
                           nom.find("Callback") != std::string::npos)) {
        vals.autres[nom] = rappelOuErreur(v, nom);
        return;
    }
    vals.autres[nom] = v;
}

// --- les gestes --------------------------------------------------------------

void lancerRappelApp(Interpreteur& it, int figure, int identifiant, const char* rappel,
                     const Valeur& source, const Valeur& donnees) {
    auto f = it.figures.find(figure);
    if (f == it.figures.end() || !f->second) return;
    const Valeur* r = autreValeur(*f->second, identifiant, rappel);
    if (!r || r->estVide()) return;
    const Valeur copie = *r;
    const Controle* c = trouverControle(*f->second, identifiant);
    lancerRappel(it, copie, source, donnees, figure,
                 std::string(c ? nomCourtApp(*c) : "") + " " + rappel);
}

}  // namespace controles

namespace {

// Un nombre tapé dans un champ : un seul nombre réel, sinon NaN. Une
// expression comme « 1 + 2 » est refusée (page NumericEditField).
double nombreTape(Interpreteur& it, const std::string& texte) {
    const std::string t = rogner(texte);
    if (t.empty()) return std::nan("");
    auto r = it.appeler("str2double", {Valeur::texte(t)}, 1);
    if (r.empty() || r[0].estComplexe() || !r[0].estScalaire()) return std::nan("");
    return r[0].scal();
}

// La valeur que le geste donne au composant, écrite dans C. Faux s'il ne
// change rien, ou si MATLAB la refuserait : le composant revient alors à ce
// qu'il montrait.
bool appliquerGeste(Interpreteur& it, Figure& f, Controle& c, const EvenementControle& e,
                    bool& editee) {
    editee = false;
    switch (c.genre) {
        case GenreControle::AppBascule:
        case GenreControle::AppCase: {
            const double x = !e.valeur.empty() && e.valeur[0] != 0 ? 1 : 0;
            if (c.valeur.size() == 1 && c.valeur[0] == x) return false;
            c.valeur = {x};
            return true;
        }
        case GenreControle::AppSaisie: {
            if (!c.app.editable || e.texte.empty()) return false;
            const std::string& t = e.texte[0];
            if (!c.chaine.empty() && c.chaine[0] == t) return false;
            std::size_t longueur = 0;
            for (unsigned char o : t) longueur += (o & 0xC0) != 0x80;
            if ((double)longueur < c.app.caracteres[0] ||
                (c.app.caracteres[1] > 0 && (double)longueur > c.app.caracteres[1]))
                return false;
            const Valeur* type = autreValeur(f, c.identifiant, "InputType");
            const std::string permis = type ? type->versTexte() : "text";
            if (permis != "text")
                for (unsigned char o : t) {
                    const bool lettre = std::isalpha(o) || o >= 0x80, chiffre = std::isdigit(o);
                    if (!((lettre && permis != "digits") || (chiffre && permis != "letters")))
                        return false;
                }
            c.chaine = {t};
            return true;
        }
        case GenreControle::AppZoneTexte: {
            if (!c.app.editable) return false;
            const auto lignes = e.texte.empty() ? std::vector<std::string>{""} : e.texte;
            if (lignes == c.chaine) return false;
            c.chaine = lignes;
            return true;
        }
        case GenreControle::AppNombre:
        case GenreControle::AppToupie: {
            if (e.aTexte && !c.app.editable) return false;
            std::vector<double> neuve;
            if (e.aTexte && rogner(e.texte.empty() ? "" : e.texte[0]).empty()) {
                if (!c.app.videPermis) return false;
            } else {
                double x = e.aTexte ? nombreTape(it, e.texte[0])
                                    : (e.valeur.empty() ? std::nan("") : e.valeur[0]);
                x = arrondir(c, x);
                if (!dansLimites(c, x)) return false;
                neuve = {x};
            }
            if (neuve == c.valeur) return false;
            c.valeur = neuve;
            formaterNombre(it, c);
            return true;
        }
        case GenreControle::AppMolette: {
            if (e.valeur.empty() || std::isnan(e.valeur[0])) return false;
            const double x = std::min(std::max(e.valeur[0], c.minimum), c.maximum);
            if (c.valeur.size() == 1 && c.valeur[0] == x) return false;
            c.valeur = {x};
            return true;
        }
        case GenreControle::AppCurseur: {
            const std::size_t pouces = c.app.variante == "range" ? 2 : 1;
            if (e.valeur.size() < pouces) return false;
            std::vector<double> neuve;
            for (std::size_t k = 0; k < pouces; ++k) {
                if (std::isnan(e.valeur[k])) return false;
                // Le pouce s'arrête aux pas de Step, comptés depuis le minimum.
                const double x = c.minimum + std::floor((e.valeur[k] - c.minimum) / c.app.pas +
                                                        0.5) * c.app.pas;
                // 3 * 0.1 doit donner 0.3, non 0.30000000000000004. L'arrondi
                // d'abord : après, il pourrait dépasser une borne comme pi.
                char arrondi[40];
                std::snprintf(arrondi, sizeof arrondi, "%.12g", x);
                neuve.push_back(std::min(std::max(std::strtod(arrondi, nullptr), c.minimum),
                                         c.maximum));
            }
            std::sort(neuve.begin(), neuve.end());   // les pouces ne se croisent pas
            if (c.valeur == neuve) return false;
            c.valeur = neuve;
            return true;
        }
        case GenreControle::AppDeroulante:
        case GenreControle::AppListe:
        case GenreControle::AppInterrupteur:
        case GenreControle::AppSelecteur: {
            const std::size_t n = nombrePresentes(c);
            if (e.aTexte) {
                if (c.genre != GenreControle::AppDeroulante || !c.app.editable) return false;
                const std::string t = e.texte.empty() ? std::string() : e.texte[0];
                std::size_t k = 0;
                while (k < n && c.chaine[k] != t) ++k;
                if (k < n) {
                    if (!c.app.saisieLibre && c.valeur == std::vector<double>{(double)k + 1})
                        return false;
                    c.valeur = {(double)k + 1};
                    c.app.saisieLibre = false;
                    return true;
                }
                if (c.app.saisieLibre && c.app.texteLibre == t) return false;
                c.app.saisieLibre = editee = true;
                c.app.texteLibre = t;
                c.valeur.clear();
                return true;
            }
            for (double r : e.valeur)
                if (!(r >= 1) || r > (double)n || r != std::floor(r)) return false;
            if (e.valeur.empty() && c.genre != GenreControle::AppListe) return false;
            std::vector<double> rangs = e.valeur;
            if (!c.app.multiple && rangs.size() > 1) rangs.resize(1);
            if (rangs == c.valeur && !c.app.saisieLibre) return false;
            c.valeur = rangs;
            c.app.saisieLibre = false;
            return true;
        }
        case GenreControle::AppDate: return gesteDate(it, c, e);
        case GenreControle::AppCouleur: return gesteCouleur(c, e);
        default: return false;
    }
}

Valeur valeurCourante(Interpreteur& it, const Figure& f, const Controle& c) {
    Valeur v;
    lireApp(it, f, c, "Value", v);
    return v;
}

// La boîte d'uialert ou d'uiconfirm se ferme sur le bouton RANG : elle quitte
// la figure, la réponse se range pour qui l'attend, et CloseFcn part.
void conclureDialogue(Interpreteur& it, int numero, int identifiant, int rang, bool retirer) {
    auto trouve = it.figures.find(numero);
    if (trouve == it.figures.end() || !trouve->second) return;
    const std::shared_ptr<Figure> f = trouve->second;
    const Controle* c = trouverControle(*f, identifiant);
    if (!c) return;
    ValeursControle& vals = valeursDe(*f, identifiant);
    if (vals.autres.count("Conclue")) return;
    vals.autres["Conclue"] = Valeur::booleen(true);
    if (rang < 1 || rang > (int)c->chaine.size()) rang = c->app.boutonAnnuler;
    const std::string option = c->chaine.empty() ? "" : c->chaine[(std::size_t)rang - 1];
    const Valeur rappel = vals.rappel;
    Valeur donnees = Valeur::structureVide();
    const Valeur source = poigneeFigure(numero);
    donnees.poserChamp("Source", source);
    const bool question = c->app.variante == "confirm";
    donnees.poserChamp("EventName", Valeur::texte(question ? "ConfirmDialogClosed"
                                                           : "AlertDialogClosed"));
    donnees.poserChamp("DialogTitle", Valeur::texte(c->titre));
    if (question) {
        donnees.poserChamp("SelectedOptionIndex", Valeur::scalaire(rang));
        donnees.poserChamp("SelectedOption", Valeur::texte(option));
    }
    valeursDe(*f).autres["MatLibreReponse" + std::to_string(identifiant)] =
        Valeur::texte(option);
    if (retirer) supprimerControle(it, numero, identifiant);
    lancerRappel(it, rappel, source, donnees, numero, "Figure CloseFcn");
}

}  // namespace

namespace controles {

// Comme celui d'errordlg, il ne doit pas se perdre.
void ecrireDialogueConsole(Interpreteur& it, const Controle& c) {
    if (it.crochetAttenteInterface) return;
    if (!c.titre.empty()) it.sortie() << "--- " << c.titre << " ---\n";
    for (const auto& l : c.app.message) it.sortie() << l << "\n";
    it.sortie().flush();
}

void adieuApp(Interpreteur& it, int figure, int identifiant) {
    auto trouve = it.figures.find(figure);
    if (trouve == it.figures.end() || !trouve->second) return;
    const std::shared_ptr<Figure> f = trouve->second;
    const Controle* c = trouverControle(*f, identifiant);
    if (!c) return;
    if (c->genre == GenreControle::AppContexte) {
        oublierMenu(it, figure, identifiant);
    } else if (c->genre == GenreControle::AppDialogue) {
        if (!estProgres(*c)) conclureDialogue(it, figure, identifiant, 0, false);
    } else if (c->genre == GenreControle::AppAxes) {
        for (std::size_t k = 0; k < f->axes.size(); ++k)
            if (f->axes[k] && f->axes[k]->identifiant == identifiant) {
                f->axes.erase(f->axes.begin() + (long)k);
                if (f->axeCourant >= (int)f->axes.size() || (int)k < f->axeCourant)
                    f->axeCourant = std::max(0, f->axeCourant - 1);
                break;
            }
    }
}

void executerEvenementApp(Interpreteur& it, const EvenementControle& e) {
    auto trouve = it.figures.find(e.figure);
    if (trouve == it.figures.end() || !trouve->second) return;
    const std::shared_ptr<Figure> f = trouve->second;
    Controle* c = trouverControle(*f, e.controle);
    if (!c) return;
    // Un parent grisé grise ce qu'il porte.
    for (const Controle* p = c; p; p = p->parent ? trouverControle(*f, p->parent) : nullptr)
        if (p->actif != "on") return;
    if (estProgres(*c)) {
        executerEvenementProgres(it, *f, e);
        return;
    }
    if (c->genre == GenreControle::AppDialogue) {
        conclureDialogue(it, e.figure, e.controle, e.valeur.empty() ? 0 : (int)e.valeur[0],
                         true);
        return;
    }
    if (estMenu(c->genre)) {
        executerEvenementMenu(it, f, e);
        return;
    }
    const int identifiant = c->identifiant;
    const Valeur source = poigneeControle(e.figure, *c);
    valeursDe(*f).autres["CurrentObject"] = source;
    f->typeSelection = e.doubleClic ? "open" : "normal";
    if (c->genre == GenreControle::AppArbre) {
        executerEvenementArbre(it, f, e);
        return;
    }
    if (c->genre == GenreControle::AppTableau) {
        executerEvenementTableau(it, f, e);
        return;
    }
    if (estDeBarre(c->genre)) {
        executerEvenementBarre(it, f, e);
        return;
    }
    if (estImageOuLien(c->genre)) {
        executerEvenementImageLien(it, f, e);
        return;
    }
    if (c->genre == GenreControle::AppBouton) {
        lancerRappelApp(it, e.figure, identifiant, "ButtonPushedFcn", source,
                        donneesEvenement("matlab.ui.eventdata.ButtonPushedData", source,
                                         "ButtonPushed"));
        return;
    }
    if (e.enCours) {
        // « The Value property of the Slider object is not updated until the
        // user releases the slider thumb » (page Slider) : le modèle reste
        // tel quel, seul l'événement porte la valeur de passage.
        Controle essai = *c;
        bool editee = false;
        Valeur v;
        if (c->genre == GenreControle::AppSaisie) {
            v = Valeur::texte(e.texte.empty() ? std::string() : e.texte[0]);
        } else if (c->genre == GenreControle::AppZoneTexte) {
            v = celluleTextes(e.texte, true);
        } else {
            // Revenu à Value sans lâcher, c'est encore un changement : de NaN,
            // toute valeur permise en est un.
            essai.valeur = {std::nan("")};
            if (!appliquerGeste(it, *f, essai, e, editee)) return;
            v = valeurCourante(it, *f, essai);
        }
        Valeur donnees = donneesEvenement("matlab.ui.eventdata.ValueChangingData", source,
                                          "ValueChanging");
        donnees.poserChamp("Value", v);
        lancerRappelApp(it, e.figure, identifiant, "ValueChangingFcn", source, donnees);
        return;
    }
    if (estBoutonApp(c->genre) || c->genre == GenreControle::AppOnglets) {
        // Le groupe répond, non le bouton : SelectionChangedFcn, avec
        // l'ancien et le nouveau choix.
        const bool onglets = c->genre == GenreControle::AppOnglets;
        Controle* groupe = onglets ? c : (c->parent ? trouverControle(*f, c->parent) : nullptr);
        if (!groupe || (!onglets && groupe->genre != GenreControle::GroupeBoutons)) {
            // Hors d'un groupe, un bouton n'a pas de rappel à lui.
            const double x = c->genre == GenreControle::AppRadio
                                 ? 1.0 : (c->valeur.size() == 1 && c->valeur[0] != 0 ? 0.0 : 1.0);
            c->valeur = {x};
            ++c->revision;
            return;
        }
        const int voulu = onglets ? (e.valeur.empty() ? 0 : (int)e.valeur[0]) : identifiant;
        const Controle* neuf = trouverControle(*f, voulu);
        ++c->revision;
        if (!neuf || neuf->parent != groupe->identifiant || groupe->selection == voulu) return;
        const Controle* avant =
            groupe->selection ? trouverControle(*f, groupe->selection) : nullptr;
        const Valeur ancien = avant ? poigneeControle(e.figure, *avant) : Valeur::vide();
        const Valeur nouveau = poigneeControle(e.figure, *neuf);
        if (onglets) {
            groupe->selection = voulu;
            actualiserAxesApp(*f);
        } else choisirDansGroupe(*f, *groupe, voulu);
        const Valeur poigneeGroupe = poigneeControle(e.figure, *groupe);
        Valeur donnees = donneesEvenement("matlab.ui.eventdata.SelectionChangedData",
                                          poigneeGroupe, "SelectionChanged");
        donnees.poserChamp("OldValue", ancien);
        donnees.poserChamp("NewValue", nouveau);
        Valeur rappel;
        if (onglets) {
            const Valeur* r = autreValeur(*f, identifiant, "SelectionChangedFcn");
            if (r) rappel = *r;
        } else {
            rappel = valeursDe(*f, groupe->identifiant).rappelSelection;
        }
        lancerRappel(it, rappel, poigneeGroupe, donnees, e.figure,
                     onglets ? "TabGroup SelectionChangedFcn"
                             : "ButtonGroup SelectionChangedFcn");
        return;
    }
    if (!e.aValeur && !e.aTexte) return;
    if (nomPropriete(*c, "Value").empty()) return;
    const Valeur avant = valeurCourante(it, *f, *c);
    const Valeur rangsAvant = rangsListe(*c);
    bool editee = false;
    const bool change = appliquerGeste(it, *f, *c, e, editee);
    // La révision change même quand la valeur est refusée : la fenêtre
    // réécrit alors ce que le composant montrait.
    ++c->revision;
    if (change) {
        Valeur donnees = donneesEvenement("matlab.ui.eventdata.ValueChangedData", source,
                                          "ValueChanged");
        donnees.poserChamp("Value", valeurCourante(it, *f, *c));
        donnees.poserChamp("PreviousValue", avant);
        if (c->genre == GenreControle::AppDeroulante)
            donnees.poserChamp("Edited", Valeur::booleen(editee));
        if (estListe(c->genre)) {
            donnees.poserChamp("ValueIndex", rangsListe(*c));
            donnees.poserChamp("PreviousValueIndex", rangsAvant);
        }
        lancerRappelApp(it, e.figure, identifiant, "ValueChangedFcn", source, donnees);
    }
}

EvenementControle gesteApp(Interpreteur& it, const Figure& f, const Controle& c,
                           const std::vector<Valeur>& args) {
    if (estDansArbre(c.genre)) return gesteArbre(f, c, args);
    if (c.genre == GenreControle::AppTableau) return gesteTableau(f, c, args);
    EvenementControle e;
    e.figure = f.numero;
    e.controle = c.identifiant;
    e.enCours = args.size() > 1;   // 'changing'
    if (args.empty()) {
        // Un clic : une case ou un bouton d'état bascule.
        e.aValeur = true;
        e.valeur = {c.valeur.size() == 1 && c.valeur[0] != 0 ? 0.0 : 1.0};
        return e;
    }
    const Valeur& v = args[0];
    if (c.genre == GenreControle::AppDate && v.classe == Classe::Objet) {
        e.aValeur = true;
        e.valeur = joursChoisis(it, v);
        return e;
    }
    if (c.genre == GenreControle::AppCouleur) {
        e.aValeur = true;
        e.valeur = tripletApp(v, "Value");
        return e;
    }
    if (c.genre == GenreControle::AppOnglets && estPoigneeControle(v)) {
        e.aValeur = true;
        e.valeur = {v.champ("NumeroControle").scal()};
    } else if (v.estTexte() || v.estChaine() || v.estCellule()) {
        e.aTexte = true;
        e.texte = lignesDe(v, GenreControle::Saisie);
        if (e.texte.empty()) e.texte = {""};
    } else {
        e.aValeur = true;
        e.valeur = vecteur(v, "Value");
    }
    return e;
}

}  // namespace controles

namespace {

// --- création ------------------------------------------------------------------

std::shared_ptr<Figure> nouvelleFenetre(Interpreteur& it) {
    // Page uifigure et page Figure (uifigure) : 560 sur 420, fond clair,
    // sans menu ni barre, poignée cachée.
    auto f = std::make_shared<Figure>();
    f->numero = numeroCacheLibre(it);
    f->application = true;
    f->titreNumero = false;
    f->sansMenu = true;
    f->sansOutils = true;
    f->couleur = "#F5F5F5";
    f->largeur = 560;
    f->hauteur = 420;
    it.figures[f->numero] = f;
    ValeursInterface& vals = valeursDe(*f);
    vals.autres["HandleVisibility"] = Valeur::texte("off");
    vals.autres["IntegerHandle"] = Valeur::texte("off");
    vals.autres["MenuBar"] = Valeur::texte("none");
    vals.autres["ToolBar"] = Valeur::texte("none");
    return f;
}

std::string nomArgument(const Valeur& v) {
    if (!(v.estTexte() || v.estChaine()))
        erreur("MATLAB:hg:PairedArgs", "Invalid parameter/value pair arguments.");
    return v.versTexte();
}

FONCTION(fnUifigure) {
    (void)nargout;
    if (args.size() % 2 != 0)
        erreur("MATLAB:hg:PairedArgs", "Invalid parameter/value pair arguments.");
    auto f = nouvelleFenetre(it);
    const Valeur poignee = poigneeFigure(f->numero);
    try {
        for (std::size_t k = 0; k + 1 < args.size(); k += 2)
            it.ecrireProprieteObjet(poignee, nomArgument(args[k]), args[k + 1]);
    } catch (...) {
        it.figures.erase(f->numero);
        throw;
    }
    // HandleVisibility 'on' ou 'callback' : la fenêtre qu'on vient de créer
    // est la figure courante, comme toute figure visible.
    if (minuscules(valeursDe(*f).autres["HandleVisibility"].versTexte()) == "on")
        it.figureCourante = f->numero;
    return {poignee};
}

// Les styles qu'une fonction accepte en argument, et le composant que chacun
// crée ; le premier est celui par défaut.
struct StyleApp {
    const char* fonction;
    const char* style;
    const char* type;
};
const StyleApp STYLES[] = {
    {"uibutton", "push", "uibutton"},
    {"uibutton", "state", "uistatebutton"},
    {"uieditfield", "text", "uieditfield"},
    {"uieditfield", "numeric", "uinumericeditfield"},
    {"uiswitch", "slider", "uiswitch"},
    {"uiswitch", "rocker", "uirockerswitch"},
    {"uiswitch", "toggle", "uitoggleswitch"},
    {"uislider", "slider", "uislider"},
    {"uislider", "range", "uirangeslider"},
    {"uiknob", "continuous", "uiknob"},
    {"uiknob", "discrete", "uidiscreteknob"},
    {"uitree", "tree", "uitree"},
    {"uitree", "checkbox", "uicheckboxtree"},
    {"uigauge", "circular", "uigauge"},
    {"uigauge", "linear", "uilineargauge"},
    {"uigauge", "ninetydegree", "uininetydegreegauge"},
    {"uigauge", "semicircular", "uisemicirculargauge"},
};

const ModeleApp& modeleDuType(const std::string& type) {
    for (const auto& m : MODELES)
        if (type == m.type || (type == "uiaxes" && m.genre == GenreControle::AppAxes)) return m;
    erreur("MatLibre:interface:Composant", "Composant inconnu : " + type);
}

// Le contrôle neuf, réglé comme MATLAB règle le composant par défaut.
Controle composantNeuf(Interpreteur& it, const ModeleApp& m) {
    Controle c;
    c.genre = m.genre;
    c.app.variante = m.variante;
    for (int k = 0; k < 4; ++k) c.position[k] = m.position[k];
    c.taillePolice = 12;   // en pixels
    c.alignement = "left";
    c.valeur = {0};
    c.app.editable = true;
    switch (m.genre) {
        case GenreControle::AppBouton: c.chaine = {"Button"}; c.alignement = "center"; break;
        case GenreControle::AppBascule:
            c.chaine = {"State Button"};
            c.alignement = "center";
            break;
        case GenreControle::AppBoutonBascule:
            c.chaine = {"Toggle Button"};
            c.alignement = "center";
            break;
        case GenreControle::AppRadio: c.chaine = {"Radio Button"}; break;
        case GenreControle::AppEtiquette: c.chaine = {"Label"}; break;
        case GenreControle::AppOutil:
        case GenreControle::AppOutilBascule:
        case GenreControle::AppImage: c.alignement = "center"; break;
        case GenreControle::AppLien: c.chaine = {"Hyperlink"}; break;
        case GenreControle::AppCase: c.chaine = {"Check Box"}; break;
        case GenreControle::AppSaisie: c.chaine = {""}; break;
        case GenreControle::AppZoneTexte: c.chaine = {""}; c.app.retourLigne = true; break;
        case GenreControle::AppNombre:
        case GenreControle::AppToupie:
            c.minimum = -INFINI;
            c.maximum = INFINI;
            c.alignement = "right";
            formaterNombre(it, c);
            break;
        case GenreControle::AppDeroulante:
            c.chaine = {"Option 1", "Option 2", "Option 3", "Option 4"};
            c.valeur = {1};
            c.app.editable = false;
            break;
        case GenreControle::AppListe:
            c.chaine = {"Item 1", "Item 2", "Item 3", "Item 4"};
            c.valeur = {1};
            break;
        case GenreControle::AppInterrupteur:
            c.chaine = {"Off", "On"};
            c.valeur = {1};
            if (c.app.variante != "slider") c.app.orientation = "vertical";
            break;
        case GenreControle::AppSelecteur:
            c.chaine = {"Off", "Low", "Medium", "High"};
            c.valeur = {1};
            break;
        case GenreControle::AppMolette:
        case GenreControle::AppCurseur:
        case GenreControle::AppJauge:
            c.maximum = 100;
            if (c.app.variante == "range") c.valeur = {0, 100};
            if (c.app.variante == "ninetydegree") c.app.orientation = "northwest";
            if (c.app.variante == "semicircular") c.app.orientation = "north";
            recalculerEchelle(c);
            break;
        case GenreControle::AppGrille:
            c.app.lignes.assign(2, {});
            c.app.colonnes.assign(2, {});
            break;
        case GenreControle::AppOnglet: c.titre = "Tab"; break;
        case GenreControle::AppArbre:
            c.valeur.clear();
            c.app.editable = false;
            break;
        case GenreControle::AppNoeud: c.chaine = {"Tree Node"}; break;
        case GenreControle::AppDate: preparerDate(c); break;
        case GenreControle::AppCouleur: preparerCouleur(c); break;
        case GenreControle::AppTableau: preparerTableau(c); break;
        case GenreControle::AppMenu: c.chaine = {""}; break;
        case GenreControle::AppContexte: c.visible = false; break;
        case GenreControle::AppDialogue: preparerProgres(c); break;
        default: break;
    }
    return c;
}

// L'ordre où écrire les propriétés données à la création : ce qui dit
// quelles valeurs sont permises d'abord, la valeur ensuite. MATLAB accepte
// « uidropdown('Value','b','Items',{'a','b'}) » dans un ordre ou l'autre.
int rangEcriture(const std::string& nom) {
    // State d'abord : à la création, il n'y a pas encore de rappel à lancer.
    static const char* premiers[] = {"State", "Data", "SelectionType", "Orientation",
                                     "DisplayFormat", "Editable", "Multiselect", "AllowEmpty",
                                     "Items", "ItemsData", "CharacterLimits", "Limits",
                                     "LowerLimitInclusive", "UpperLimitInclusive"};
    static const char* derniers[] = {"RoundFractionalValues", "Value", "ValueIndex",
                                     "Selection"};
    int rang = 0;
    for (const char* p : premiers) {
        if (memeNom(nom, p)) return rang;
        ++rang;
    }
    const int autres = rang;
    for (const char* p : derniers)
        if (memeNom(nom, p)) return ++rang;
        else ++rang;
    return autres;
}

// La fenêtre F où uialert, uiconfirm ou uiprogressdlg pose sa boîte.
std::shared_ptr<Figure> figureDialogue(Interpreteur& it, const Valeur& v,
                                       const std::string& fonction) {
    std::shared_ptr<Figure> f;
    if (v.classe == Classe::Objet && v.nelem() == 1 && estPoigneeFigure(elementPoignee(v, 0))) {
        auto trouve = it.figures.find((int)v.champ("NumeroFigure").scal());
        if (trouve == it.figures.end() || !trouve->second)
            erreur("MATLAB:class:InvalidHandle", "Invalid or deleted object.");
        f = trouve->second;
    }
    if (!f || !f->application)
        erreur("MatLibre:dialog:InvalidFigure",
               "The first input of " + fonction + " must be a figure created with uifigure.");
    return f;
}

Valeur creerComposant(Interpreteur& it, const std::string& fonction,
                      const std::vector<Valeur>& args) {
    // Une boîte est à sa fenêtre : Parent n'est pas une de ses propriétés.
    const bool boite = fonction == "uiprogressdlg";
    if (boite) figureDialogue(it, args.empty() ? Valeur::vide() : args[0], fonction);
    std::shared_ptr<Figure> f;
    int parent = 0;
    std::size_t debut = 0;
    // Ce que la création ouvre d'elle-même, fenêtre ou groupe d'onglets,
    // s'en va si elle échoue : une erreur ne laisse pas de fenêtre vide.
    struct Defaire {
        Interpreteur& it;
        int courante, figure = 0;
        bool garder = false;
        ~Defaire() {
            if (garder || !figure) return;
            it.figures.erase(figure);
            it.figureCourante = it.figures.count(courante) ? courante : figureSuivante(it);
        }
    } defaire{it, it.figureCourante};
    auto prendreParent = [&](const Valeur& v) {
        if (!lireParent(it, v, f, parent))
            erreur("MATLAB:hg:InvalidParent", "Invalid parent for " + fonction + ".");
    };
    if (!args.empty() && !(args[0].estTexte() || args[0].estChaine())) {
        prendreParent(args[0]);
        debut = 1;
    }
    // uitreenode(PARENT,FRERE,PLACE).
    int frere = 0;
    bool avant = false;
    if (fonction == "uitreenode" && f && debut < args.size() &&
        !(args[debut].estTexte() || args[debut].estChaine())) {
        exigerParentApp(GenreControle::AppNoeud,
                        parent ? trouverControle(*f, parent) : nullptr);
        frere = noeudFrere(*f, parent, args[debut++]);
        if ((args.size() - debut) % 2 != 0) avant = placeAvant(args[debut++]);
    }
    std::string type = fonction;
    // Un argument de trop : le style, avant les couples nom-valeur. Pour la
    // grille, sa taille.
    std::vector<double> tailleGrille;
    const bool impair = (args.size() - debut) % 2 != 0;
    if (impair && fonction == "uigridlayout" && args[debut].estNumerique()) {
        tailleGrille = vecteur(args[debut++], "size");
        if (tailleGrille.size() != 2 || !(tailleGrille[0] >= 1) || !(tailleGrille[1] >= 1) ||
            tailleGrille[0] != std::floor(tailleGrille[0]) ||
            tailleGrille[1] != std::floor(tailleGrille[1]))
            erreur("MATLAB:hg:InvalidProperty",
                   "The size of the grid must be a vector [m n] of positive integers.");
    } else if (impair) {
        const std::string style = minuscules(nomArgument(args[debut]));
        bool connu = false;
        for (const auto& s : STYLES)
            if (fonction == s.fonction && style == s.style) {
                type = s.type;
                connu = true;
            }
        if (!connu)
            erreur("MATLAB:hg:PairedArgs", "Invalid parameter/value pair arguments.");
        ++debut;
    }
    for (std::size_t k = debut; k + 1 < args.size(); k += 2)
        if (memeNom(nomArgument(args[k]), "Parent") && !boite) prendreParent(args[k + 1]);
    const ModeleApp& modele = modeleDuType(type);
    int groupeNeuf = 0;
    const bool ordinaire = modele.genre == GenreControle::AppOnglets ||
                           modele.genre == GenreControle::AppOnglet ||
                           modele.genre == GenreControle::AppTableau || estMenu(modele.genre) ||
                           estDeBarre(modele.genre);
    if (!f) {
        // Sans parent, uitab, uitabgroup, uitable, les menus et les barres
        // d'outils vont dans la figure courante ; les autres créent leur
        // fenêtre.
        const std::size_t avant = it.figures.size();
        f = ordinaire ? figureCourante(it) : nouvelleFenetre(it);
        if (it.figures.size() > avant) defaire.figure = f->numero;
        if (modele.genre == GenreControle::AppOnglet ||
            modele.genre == GenreControle::AppNoeud) {
            const Valeur groupe = creerComposant(
                it, modele.genre == GenreControle::AppNoeud ? "uitree" : "uitabgroup",
                {poigneeFigure(f->numero)});
            prendreParent(groupe);
            groupeNeuf = parent;
        }
        if (estOutil(modele.genre)) {
            // La barre de la figure courante, ou une neuve (page uipushtool).
            for (const auto& c : f->controles)
                if (c.genre == GenreControle::AppBarre && !parent) parent = c.identifiant;
            if (!parent) {
                prendreParent(creerComposant(it, "uitoolbar", {poigneeFigure(f->numero)}));
                groupeNeuf = parent;
            }
        }
    }
    if (!f->application && !ordinaire)
        erreur("MATLAB:ui:uifigure:UnsupportedAppDesignerFunctionality",
               "Functionality not supported with figures created with the figure function: "
               "create the figure with uifigure to use " + fonction + ".");
    exigerParentApp(modele.genre, parent ? trouverControle(*f, parent) : nullptr);
    Controle neuf = composantNeuf(it, modele);
    neuf.identifiant = f->prochainIdentifiant++;
    neuf.parent = parent;
    if (!f->application && modele.genre == GenreControle::AppOnglets) {
        // Dans une figure ordinaire, le groupe se mesure en fractions de son
        // parent et l'occupe.
        neuf.unites = "normalized";
        neuf.position[0] = neuf.position[1] = 0;
        neuf.position[2] = neuf.position[3] = 1;
    }
    if (!tailleGrille.empty()) {
        neuf.app.lignes.assign((std::size_t)tailleGrille[0], {});
        neuf.app.colonnes.assign((std::size_t)tailleGrille[1], {});
    }
    const int numero = f->numero, identifiant = neuf.identifiant;
    f->controles.push_back(neuf);
    valeursDe(*f, identifiant);
    if (modele.genre == GenreControle::AppAxes) {
        auto a = std::make_shared<Axes>();
        a->identifiant = identifiant;
        a->application = true;
        a->suiteTrace = "replacechildren";   // page uiaxes, NextPlot
        a->ordreCouleurs = f->ordreCouleurs;
        a->unites = "pixels";
        f->axes.push_back(a);
        f->axeCourant = (int)f->axes.size() - 1;
    }
    accueillirApp(*f, identifiant);
    if (frere) rangerNoeud(*f, identifiant, frere, avant);
    const Valeur poignee = poigneeControle(numero, neuf);
    std::vector<std::size_t> ordre;
    for (std::size_t k = debut; k + 1 < args.size(); k += 2)
        if (!memeNom(args[k].versTexte(), "Parent") || boite) ordre.push_back(k);
    std::stable_sort(ordre.begin(), ordre.end(), [&](std::size_t a, std::size_t b) {
        return rangEcriture(args[a].versTexte()) < rangEcriture(args[b].versTexte());
    });
    try {
        for (std::size_t k : ordre)
            it.ecrireProprieteObjet(poignee, args[k].versTexte(), args[k + 1]);
    } catch (...) {
        supprimerControle(it, numero, identifiant);
        if (groupeNeuf) supprimerControle(it, numero, groupeNeuf);
        throw;
    }
    defaire.garder = true;
    // Le premier bouton d'un groupe y est choisi, et vaut 1.
    if (estBoutonApp(modele.genre) && parent != 0) {
        Controle* groupe = trouverControle(*f, parent);
        if (groupe && groupe->genre == GenreControle::GroupeBoutons && groupe->selection == 0)
            choisirDansGroupe(*f, *groupe, identifiant);
    }
    actualiserAxesApp(*f);
    if (boite) ouvrirProgres(it, *f, *trouverControle(*f, identifiant));
    return poignee;
}

FONCTION(fnUicomposant) {
    (void)nargout;
    exigerArguments(args, 1, 1000, "matlibre_uicomposant");
    std::vector<Valeur> reste(args.begin() + 1, args.end());
    return {creerComposant(it, args[0].versTexte(), reste)};
}

// matlibre_focus(C) : le composant C reçoit le clavier (page focus). Un
// conteneur, un texte, un cadran n'ont rien à en faire.
FONCTION(fnFocus) {
    (void)nargout;
    exigerArguments(args, 1, 1, "focus");
    const Valeur& p = args[0];
    if (p.nelem() != 1 || !estPoigneeControle(p))
        erreur("MatLibre:focus:InvalidComponent", "Specify a single UI component.");
    const Designe d = designe(it, p);
    const Controle& c = *d.controle;
    switch (c.genre) {
        case GenreControle::AppBouton: case GenreControle::AppBascule:
        case GenreControle::AppSaisie: case GenreControle::AppNombre:
        case GenreControle::AppCase: case GenreControle::AppDeroulante:
        case GenreControle::AppListe: case GenreControle::AppCurseur:
        case GenreControle::AppToupie: case GenreControle::AppZoneTexte:
        case GenreControle::AppInterrupteur: case GenreControle::AppRadio:
        case GenreControle::AppBoutonBascule: case GenreControle::AppTableau:
        case GenreControle::AppArbre: case GenreControle::AppDate:
        case GenreControle::AppMolette: case GenreControle::AppSelecteur:
        case GenreControle::AppLien: case GenreControle::AppCouleur: break;
        default:
            erreur("MatLibre:focus:NotFocusable", std::string("The component of class '") +
                                                      nomCourtApp(c) + "' is not focusable.");
    }
    if (it.crochetFocus && c.visible && c.actif == "on")
        it.crochetFocus(it, d.figure->numero, c.identifiant);
    return {};
}

// --- uialert, uiconfirm --------------------------------------------------------

// matlibre_dialogue_app(GENRE, F, MESSAGE, TITRE, OPTIONS, DEFAUT, ANNULER,
// ICONE, MODALE, INTERPRETE, FERMETURE, ATTENDRE) : la boîte de uialert
// (GENRE 'alert') et de uiconfirm ('confirm'), posée dans la fenêtre F. Avec
// ATTENDRE, rend le texte du bouton choisi quand la boîte se ferme.
FONCTION(fnDialogueApp) {
    (void)nargout;
    exigerArguments(args, 12, 12, "matlibre_dialogue_app");
    const std::string genre = args[0].versTexte();
    const std::string fonction = genre == "confirm" ? "uiconfirm" : "uialert";
    const std::shared_ptr<Figure> f = figureDialogue(it, args[1], fonction);
    const bool attendre = args[11].vrai();
    if (attendre && !it.crochetAttenteInterface)
        erreur("MatLibre:dialog:NoDisplay",
               "This dialog box needs the MatLibre desktop: there is no window to show it in.");
    Controle c;
    c.identifiant = f->prochainIdentifiant++;
    c.genre = GenreControle::AppDialogue;
    c.app.variante = genre;
    c.app.message = textesDe(it, args[2], "message");
    c.titre = texteOuErreur(args[3], "title");
    for (auto& o : c.titre)
        if (o == '\n' || o == '\t') o = ' ';
    c.chaine = textesDe(it, args[4], "Options");
    c.app.boutonDefaut = (int)args[5].scal();
    c.app.boutonAnnuler = (int)args[6].scal();
    c.icone = args[7].estTexte() || args[7].estChaine() ? args[7].versTexte() : "";
    c.app.modale = args[8].vrai();
    c.app.interprete = args[9].versTexte();
    c.taillePolice = 12;
    const int identifiant = c.identifiant;
    f->controles.push_back(c);
    valeursDe(*f, identifiant).rappel = rappelOuErreur(args[10], "CloseFcn");
    ecrireDialogueConsole(it, c);
    if (!attendre) return {Valeur::vide()};
    const int numero = f->numero;
    it.crochetAttenteInterface(it, [&it, numero, identifiant] {
        auto encore = it.figures.find(numero);
        return encore == it.figures.end() || !encore->second ||
               !trouverControle(*encore->second, identifiant);
    }, -1);
    const auto reponse =
        valeursDe(*f).autres.find("MatLibreReponse" + std::to_string(identifiant));
    if (reponse == valeursDe(*f).autres.end())
        return {Valeur::texte(c.chaine[(std::size_t)std::max(1, c.app.boutonAnnuler) - 1])};
    const Valeur r = reponse->second;
    valeursDe(*f).autres.erase(reponse);
    return {r};
}

}  // namespace

void enregistrerComposantsApp(Interpreteur& it) {
    it.enregistrer("matlibre_uifigure", fnUifigure, "interface",
                   "matlibre_uifigure  (interne) La fenetre d'application ; voir UIFIGURE.");
    it.enregistrer("matlibre_focus", fnFocus, "interface",
                   "matlibre_focus  Donne le clavier a un composant.");
    it.enregistrer("matlibre_uicomposant", fnUicomposant, "interface",
                   "matlibre_uicomposant  (interne) Un composant d'application, par le nom de "
                   "sa fonction.");
    it.enregistrer("matlibre_dialogue_app", fnDialogueApp, "interface",
                   "matlibre_dialogue_app  (interne) La boite de UIALERT et de UICONFIRM.");
}

}  // namespace matlibre
