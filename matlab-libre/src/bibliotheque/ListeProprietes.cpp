// ListeProprietes.cpp — « get » et « set » sous toutes leurs formes : la
// liste des propriétés d'un objet graphique, celle des valeurs d'une
// propriété, plusieurs objets et plusieurs noms à la fois (pages get et set).
// Lire ou écrire une propriété d'un objet reste l'affaire des « get » et
// « set » de Controles.cpp et de PoigneesGraphiques.cpp, qu'on appelle ici.
#include <algorithm>
#include <map>
#include <mutex>
#include <string>
#include <vector>

#include "matlibre/Bibliotheque.h"
#include "matlibre/Erreur.h"
#include "matlibre/Graphique.h"
#include "matlibre/Interpreteur.h"
#include "matlibre/Operations.h"
#include "ControlesInternes.h"

namespace matlibre {
namespace {

#define FONCTION(nom) \
    std::vector<Valeur> nom(Interpreteur& it, Arguments args, int nargout)

Builtin precedentGet = nullptr, precedentSet = nullptr;

// Les propriétés des pages « ... Properties », sous leur nom de MATLAB, avec
// les valeurs de celles qui n'en ont que quelques-unes ; « ! » : lecture
// seule. Un objet a celles que « get » lui connaît.
struct Propriete {
    const char* nom;
    const char* valeurs;
};
const char MARCHE[] = "on|off";
const char MODE[] = "auto|manual";
const char TRAITS[] = "-|--|:|-.|none";
const char INTERPRETES[] = "tex|latex|none";
const char ECLAIRAGES[] = "flat|gouraud|none";
const Propriete PROPRIETES[] = {
    {"ALim", ""}, {"AffectAutoLimits", MARCHE}, {"AlignVertexCenters", MARCHE},
    {"Alignment", "tail|center|head"}, {"Alpha", ""}, {"AlphaData", ""},
    {"AlphaDataMapping", "none|scaled|direct"}, {"Alphamap", ""}, {"AmbientLightColor", ""},
    {"AmbientStrength", ""}, {"Annotation", ""}, {"AutoScale", MARCHE},
    {"AutoScaleFactor", ""}, {"AutoUpdate", MARCHE}, {"BackFaceLighting", "reverselit|unlit|lit"},
    {"BackgroundColor", ""}, {"BarLayout", "grouped|stacked"}, {"BarWidth", ""},
    {"BaseValue", ""}, {"BeingDeleted", "!"}, {"BinCounts", ""}, {"BinCountsMode", MODE},
    {"BinEdges", ""}, {"BinLimits", ""}, {"BinLimitsMode", MODE},
    {"BinMethod", "auto|scott|fd|integers|sturges|sqrt"}, {"BinWidth", ""}, {"Box", MARCHE},
    {"BusyAction", "queue|cancel"}, {"ButtonDownFcn", ""}, {"CData", ""},
    {"CDataMapping", "scaled|direct"}, {"CLim", ""}, {"CLimMode", MODE},
    {"CameraPosition", ""}, {"CameraTarget", ""}, {"CameraUpVector", ""},
    {"CameraViewAngle", ""}, {"CapSize", ""}, {"Children", "!"}, {"Clipping", MARCHE},
    {"CloseRequestFcn", ""}, {"Color", ""}, {"ColorOrder", ""}, {"ColorOrderIndex", ""},
    {"Colormap", ""}, {"ContextMenu", ""}, {"ContourMatrix", "!"}, {"CreateFcn", ""},
    {"CurrentAxes", ""}, {"CurrentCharacter", ""}, {"CurrentFigure", ""},
    {"CurrentObject", ""}, {"CurrentPoint", ""}, {"Curvature", ""}, {"Data", ""},
    {"DataAspectRatio", ""}, {"DataAspectRatioMode", MODE},
    {"DeleteFcn", ""}, {"DiffuseStrength", ""},
    {"Direction", "normal|reverse"}, {"DisplayName", ""}, {"DisplayStyle", "bar|stairs"},
    {"DockControls", MARCHE}, {"EdgeAlpha", ""}, {"EdgeColor", ""}, {"EdgeLighting", ECLAIRAGES},
    {"Extent", "!"}, {"FaceAlpha", ""}, {"FaceColor", ""}, {"FaceLighting", ECLAIRAGES},
    {"FaceNormals", ""}, {"FaceVertexCData", ""}, {"Faces", ""}, {"Fill", MARCHE},
    {"FontAngle", "normal|italic"}, {"FontName", ""}, {"FontSize", ""}, {"FontSizeMode", MODE},
    {"FontUnits", "points|inches|centimeters|normalized|pixels"},
    {"FontWeight", "normal|bold"}, {"Function", ""}, {"GridAlpha", ""}, {"GridColor", ""},
    {"GridLineStyle", TRAITS}, {"GridSize", ""}, {"GridSizeChangedFcn", ""},
    {"HandleVisibility", "on|off|callback"}, {"HitTest", MARCHE},
    {"Horizontal", MARCHE}, {"HorizontalAlignment", "left|center|right"},
    {"InnerPosition", ""}, {"IntegerHandle", MARCHE}, {"InterceptAxis", "x|y"}, {"Interpreter", INTERPRETES},
    {"Interruptible", MARCHE}, {"InvertHardcopy", MARCHE}, {"KeyPressFcn", ""},
    {"KeyReleaseFcn", ""}, {"Label", ""}, {"LabelColor", ""},
    {"LabelHorizontalAlignment", "right|left|center"},
    {"LabelOrientation", "aligned|horizontal"},
    {"LabelVerticalAlignment", "top|middle|bottom"}, {"Layer", "bottom|top"}, {"Layout", ""},
    {"LevelList", ""}, {"LevelListMode", MODE}, {"LevelStep", ""}, {"Limits", ""},
    {"LineStyle", TRAITS}, {"LineWidth", ""}, {"Location", ""}, {"Margin", ""},
    {"Marker", "o|+|*|.|x|_|\x01|square|diamond|^|v|>|<|pentagram|hexagram|none"},
    {"MarkerEdgeAlpha", ""}, {"MarkerEdgeColor", ""}, {"MarkerFaceAlpha", ""},
    {"MarkerFaceColor", ""}, {"MarkerSize", ""}, {"MaxHeadSize", ""},
    {"MaximumNumPoints", ""}, {"MenuBar", "figure|none"}, {"MeshDensity", ""},
    {"MonitorPositions", "!"}, {"Name", ""}, {"NextPlot", "add|replacechildren|replaceall|replace"},
    {"NextSeriesIndex", "!"},
    {"Normalization", "count|probability|percentage|countdensity|cumcount|pdf|cdf"},
    {"NumBins", ""}, {"NumColumns", ""}, {"Number", "!"}, {"NumberTitle", MARCHE},
    {"Orientation", "vertical|horizontal"}, {"OuterPosition", ""},
    {"Padding", "loose|compact|tight"}, {"Parent", ""},
    {"PickableParts", "visible|all|none"}, {"PlotBoxAspectRatio", ""},
    {"PlotBoxAspectRatioMode", MODE}, {"Pointer", ""},
    {"Position", ""}, {"PositionConstraint", "outerposition|innerposition"}, {"Resize", MARCHE}, {"Rotation", ""}, {"ScaleFactor", "!"},
    {"ScreenPixelsPerInch", "!"}, {"ScreenSize", "!"}, {"Selected", MARCHE},
    {"SelectionHighlight", MARCHE}, {"SelectionType", "!"}, {"SeriesIndex", ""},
    {"ShowArrowHead", MARCHE}, {"ShowEmptyBins", MARCHE}, {"ShowText", MARCHE},
    {"SizeChangedFcn", ""}, {"SizeData", ""}, {"SpecularColorReflectance", ""},
    {"SpecularExponent", ""}, {"SpecularStrength", ""}, {"String", ""},
    {"Style", "infinite|local"}, {"Subtitle", ""}, {"Tag", ""},
    {"TickLabelInterpreter", INTERPRETES}, {"TickLabels", ""}, {"Ticks", ""},
    {"TightInset", "!"}, {"TileArrangement", "!"}, {"TileIndexing", "rowmajor|columnmajor"},
    {"TileSpacing", "loose|compact|tight|none"}, {"Title", ""},
    {"TitleHorizontalAlignment", "center|left|right"}, {"ToolBar", "auto|figure|none"},
    {"Type", "!"}, {"UData", ""}, {"Units", ""}, {"UserData", ""}, {"VData", ""}, {"Value", ""},
    {"Values", "!"}, {"VertexNormals", ""}, {"VertexNormalsMode", MODE},
    {"VerticalAlignment", "middle|top|bottom|baseline|cap"}, {"Vertices", ""}, {"View", ""},
    {"Visible", MARCHE}, {"WData", ""}, {"WindowButtonDownFcn", ""},
    {"WindowButtonMotionFcn", ""}, {"WindowButtonUpFcn", ""}, {"WindowKeyPressFcn", ""},
    {"WindowKeyReleaseFcn", ""}, {"WindowScrollWheelFcn", ""}, {"WindowState", ""},
    {"WindowStyle", ""}, {"XBinEdges", ""}, {"XBinLimits", ""}, {"XBinLimitsMode", MODE},
    {"XData", ""}, {"XDir", "normal|reverse"}, {"XEndPoints", "!"}, {"XFunction", ""},
    {"XGrid", MARCHE}, {"XLabel", ""}, {"XLim", ""}, {"XLimMode", MODE},
    {"XNegativeDelta", ""}, {"XPositiveDelta", ""}, {"XRange", ""}, {"XRangeMode", MODE},
    {"XScale", "linear|log"}, {"XTick", ""}, {"XTickLabel", ""}, {"XTickLabelMode", MODE},
    {"XTickLabelRotation", ""}, {"XTickMode", MODE}, {"YAxisLocation", "left|right"},
    {"YBinEdges", ""}, {"YBinLimits", ""}, {"YBinLimitsMode", MODE}, {"YData", ""},
    {"YDir", "normal|reverse"}, {"YEndPoints", "!"}, {"YFunction", ""}, {"YGrid", MARCHE},
    {"YLabel", ""}, {"YLim", ""}, {"YLimMode", MODE}, {"YNegativeDelta", ""},
    {"YPositiveDelta", ""}, {"YRange", ""}, {"YRangeMode", MODE}, {"YScale", "linear|log"},
    {"YTick", ""}, {"YTickLabel", ""}, {"YTickLabelMode", MODE}, {"YTickLabelRotation", ""},
    {"YTickMode", MODE}, {"ZData", ""}, {"ZFunction", ""}, {"ZGrid", MARCHE}, {"ZLabel", ""},
    {"ZLim", ""}, {"ZLimMode", MODE}, {"ZTick", ""}, {"ZTickLabel", ""},
    {"ZTickLabelMode", MODE}, {"ZTickLabelRotation", ""}, {"ZTickMode", MODE}};

// Où la sorte d'objet (Type) change la réponse.
const std::map<std::string, const char*> PARTICULIERES{
    {"histogram2.DisplayStyle", "bar3|tile"},
    {"histogram2.BinMethod", "auto|scott|fd|integers"},
    {"text.Units", "data|normalized|inches|centimeters|characters|points|pixels"},
    {"axes.Units", "normalized|inches|centimeters|points|pixels"},
    {"uicontrol.Style", "pushbutton|togglebutton|checkbox|radiobutton|edit|text|slider|listbox|"
                        "popupmenu"},
    {"figure.NextPlot", "new|add|replace|replacechildren"},
    {"colorbar.Limits", "!"},
    {"axes.Children", ""},
    {"tiledlayout.Children", ""},
    {"figure.Children", ""}};

std::vector<std::string> mots(const std::string& liste) {
    std::vector<std::string> r;
    if (liste.empty() || liste == "!") return r;
    std::size_t debut = 0;
    for (;;) {
        const std::size_t fin = liste.find('|', debut);
        std::string mot = liste.substr(debut, fin == std::string::npos ? fin : fin - debut);
        if (mot == "\x01") mot = "|";   // le marqueur « | »
        r.push_back(mot);
        if (fin == std::string::npos) return r;
        debut = fin + 1;
    }
}

Valeur colonneDeTextes(const std::vector<std::string>& textes) {
    if (textes.empty()) return Valeur::celluleDims({0, 0});
    Valeur c = Valeur::celluleDims({(int)textes.size(), 1});
    for (std::size_t k = 0; k < textes.size(); ++k) c.cellules[k] = Valeur::texte(textes[k]);
    return c;
}

// Un objet graphique, un contrôle, ou un tableau qui en contient.
bool estGraphique(const Valeur& h) {
    if (h.classe != Classe::Objet) return false;
    return h.nelem() == 0 ? h.nomObjet == "matlab.graphics.GraphicsPlaceholder"
                          : estPoigneeGraphique(h) || controles::estPoigneeControle(h) ||
                                controles::estPoigneeFigure(h) || h.aChamp("ClasseElement");
}

Valeur lire(Interpreteur& it, const Valeur& h, const std::string& nom) {
    std::vector<Valeur> demande{h, Valeur::texte(nom)};
    auto r = precedentGet(it, demande, 1);
    return r.empty() ? Valeur::vide() : r[0];
}

// Les propriétés de H, dans l'ordre alphabétique, et leurs valeurs.
Valeur toutes(Interpreteur& it, const Valeur& h) {
    if (controles::estPoigneeControle(h)) {
        std::vector<Valeur> demande{h};
        return precedentGet(it, demande, 1).at(0);
    }
    Valeur s = Valeur::structureVide();
    for (const Propriete& p : PROPRIETES) {
        Valeur v;
        bool lue = false;
        try {
            lue = crochetLirePropriete && crochetLirePropriete(it, h, p.nom, v);
        } catch (const ErreurMatlab&) {
        }
        if (lue) s.poserChamp(p.nom, v);
    }
    return s;
}

const char* valeursPermises(const std::string& type, const std::string& nom) {
    // Les données d'un tracé de fonction sont calculées.
    if (type.find("function") != std::string::npos && nom.size() == 5 &&
        nom.compare(1, 4, "Data") == 0)
        return "!";
    const auto propre = PARTICULIERES.find(type + "." + nom);
    if (propre != PARTICULIERES.end()) return propre->second;
    for (const Propriete& p : PROPRIETES)
        if (nom == p.nom) return p.valeurs;
    return "";
}

[[noreturn]] void refuserPlusieurs() {
    erreur("MATLAB:hg:SingleObject", "h must be a single object.");
}

FONCTION(fnGet) {
    if (args.empty() || !estGraphique(args[0])) return precedentGet(it, args, nargout);
    const Valeur h = args[0];
    const std::size_t m = h.nelem();
    if (m == 0) return nargout > 0 ? std::vector<Valeur>{Valeur::vide()} : std::vector<Valeur>{};
    if (args.size() == 1) {
        if (m > 1 && nargout == 0) refuserPlusieurs();
        if (m == 1) {
            const Valeur s = toutes(it, extraireElement(h, 0));
            if (nargout > 0) return {s};
            it.appeler("disp", {s}, 0);
            return {};
        }
        // Une structure par objet ; une propriété que l'un n'a pas y est vide.
        Valeur s = Valeur::structureVide();
        s.dims = {(int)m, 1};
        for (std::size_t e = 0; e < m; ++e) {
            const Valeur une = toutes(it, extraireElement(h, e));
            for (const auto& nom : une.champs()) s.poserChamp(nom, une.champ(nom), e);
        }
        return {s};
    }
    if (args[1].estCellule()) {
        const Valeur noms = args[1];
        const std::size_t n = noms.nelem();
        Valeur c = Valeur::celluleDims({(int)m, (int)n});
        for (std::size_t e = 0; e < m; ++e)
            for (std::size_t k = 0; k < n; ++k)
                c.cellules[e + k * m] =
                    lire(it, extraireElement(h, e), noms.cellules[k].versTexte());
        return {c};
    }
    if (m == 1) return precedentGet(it, args, nargout);
    const std::string nom = args[1].versTexte();
    Valeur c = Valeur::celluleDims({(int)m, 1});
    for (std::size_t e = 0; e < m; ++e) c.cellules[e] = lire(it, extraireElement(h, e), nom);
    return {c};
}

FONCTION(fnSet) {
    if (args.empty() || !estGraphique(args[0])) return precedentSet(it, args, nargout);
    const Valeur h = args[0];
    const std::size_t m = h.nelem();
    // s = set(H) et v = set(H,nom) : les valeurs possibles.
    const bool nomSeul = args.size() == 2 && (args[1].estTexte() || args[1].estChaine());
    if (args.size() == 1 || nomSeul) {
        if (m != 1) refuserPlusieurs();
        const Valeur un = extraireElement(h, 0);
        const std::string type = lire(it, un, "Type").versTexte();
        const Valeur proprietes = toutes(it, un);
        Valeur s = Valeur::structureVide();
        for (const auto& nom : proprietes.champs()) {
            const std::string permises = valeursPermises(type, nom);
            if (nomSeul && controles::memeNom(args[1].versTexte(), nom.c_str())) {
                const Valeur v = colonneDeTextes(mots(permises));
                if (nargout > 0) return {v};
                it.appeler("disp", {v}, 0);
                return {};
            }
            if (permises != "!") s.poserChamp(nom, colonneDeTextes(mots(permises)));
        }
        if (nomSeul) {
            lire(it, un, args[1].versTexte());   // lève l'erreur d'un nom inconnu
            return {Valeur::celluleDims({0, 0})};
        }
        if (nargout > 0) return {s};
        it.appeler("disp", {s}, 0);
        return {};
    }
    auto poser = [&](std::size_t e, const std::string& nom, const Valeur& v) {
        std::vector<Valeur> demande{extraireElement(h, e), Valeur::texte(nom), v};
        precedentSet(it, demande, 0);
    };
    for (std::size_t k = 1; k < args.size();) {
        const Valeur a = args[k];
        if (a.classe == Classe::Structure) {   // « set(H,S) »
            if (a.nelem() != 1)
                erreur("MATLAB:hg:InvalidStructure", "S must be a single structure.");
            for (const auto& nom : a.champs())
                for (std::size_t e = 0; e < m; ++e) poser(e, nom, a.champ(nom));
            ++k;
            continue;
        }
        if (k + 1 >= args.size())
            erreur("MATLAB:hg:PairedArgs", "Invalid parameter/value pair arguments.");
        const Valeur v = args[k + 1];
        k += 2;
        if (!a.estCellule()) {
            const std::string nom = a.versTexte();
            for (std::size_t e = 0; e < m; ++e) poser(e, nom, v);
            continue;
        }
        // « set(H,NameArray,ValueArray) » : une ligne par objet, une colonne
        // par nom ; une seule ligne vaut pour tous les objets.
        const std::size_t n = a.nelem();
        const bool commune = v.estCellule() && v.nelem() == n && (m == 1 || v.nlignes() == 1);
        const bool chacun = v.estCellule() && (std::size_t)v.nlignes() == m && v.nelem() == m * n;
        if (!commune && !chacun)
            erreur("MATLAB:hg:ValueArraySize",
                   "ValueArray must have one row per object and one column per property name.");
        for (std::size_t e = 0; e < m; ++e)
            for (std::size_t j = 0; j < n; ++j)
                poser(e, a.cellules[j].versTexte(), v.cellules[chacun ? e + j * m : j]);
    }
    return {};
}

}  // namespace

void enregistrerListeProprietes(Interpreteur& it) {
    // Après les contrôles, dont on enveloppe les « get » et « set » ; communs
    // au processus, ils se prennent une fois.
    static std::once_flag pose;
    std::call_once(pose, [&it] {
        if (const EntreeNative* e = it.natif("get")) precedentGet = e->fonction;
        if (const EntreeNative* e = it.natif("set")) precedentSet = e->fonction;
    });
    for (const char* nom : {"get", "set"}) {
        const EntreeNative* e = it.natif(nom);
        const std::string aide = e ? e->aide : std::string();
        it.enregistrer(nom, nom[0] == 'g' ? fnGet : fnSet, "graphique", aide);
    }
}

}  // namespace matlibre
