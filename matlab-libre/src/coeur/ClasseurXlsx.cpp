// ClasseurXlsx.cpp — lecture et écriture des classeurs Office Open XML.
//
// La norme citée est ECMA-376, première partie : les numéros de section
// viennent d'elle.
#include "matlibre/ClasseurXlsx.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>

#include "matlibre/Erreur.h"
#include "matlibre/XmlLecture.h"

namespace matlibre {

namespace fs = std::filesystem;

namespace {

using Genre = LecteurXml::Genre;

const char* const TYPES_CLASSEUR = "application/vnd.openxmlformats-officedocument.spreadsheetml.";
const char* const RELATIONS =
    "http://schemas.openxmlformats.org/officeDocument/2006/relationships";
const char* const TETE = "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\n";

// Un vrai morceau de classeur tient sous le gigaoctet et se comprime de
// dix à cent fois ; au-delà, c'est une bombe.
const LimitesZip LIMITES{1ull << 30, 64ull << 20, 200};

std::string minuscules(std::string s) {
    for (char& c : s)
        if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a');
    return s;
}

bool finitPar(const std::string& s, const std::string& fin) {
    return s.size() >= fin.size() && s.compare(s.size() - fin.size(), fin.size(), fin) == 0;
}

[[noreturn]] void illisible(const std::string& fichier, const std::string& raison) {
    erreur("MATLAB:spreadsheet:book:fileOpen",
           "Unable to open file '" + fichier + "' as a workbook. Check that the file exists, "
           "read access is available, and the file is a valid spreadsheet file. " + raison);
}

// Un chemin de relation, rapporté au dossier du morceau qui la porte.
std::string resoudre(const std::string& depuis, std::string cible) {
    std::replace(cible.begin(), cible.end(), '\\', '/');
    std::string chemin = cible;
    if (cible.empty() || cible[0] != '/') {
        const std::size_t barre = depuis.rfind('/');
        chemin = (barre == std::string::npos ? "" : depuis.substr(0, barre + 1)) + cible;
    }
    std::vector<std::string> parties;
    std::size_t p = 0;
    while (p <= chemin.size()) {
        std::size_t f = chemin.find('/', p);
        if (f == std::string::npos) f = chemin.size();
        const std::string partie = chemin.substr(p, f - p);
        if (partie == "..") {
            if (!parties.empty()) parties.pop_back();
        } else if (!partie.empty() && partie != ".") {
            parties.push_back(partie);
        }
        p = f + 1;
    }
    std::string s;
    for (const std::string& partie : parties) s += (s.empty() ? "" : "/") + partie;
    return s;
}

// Le chemin des relations d'un morceau : « a/b.xml » → « a/_rels/b.xml.rels ».
std::string cheminRelations(const std::string& chemin) {
    const std::size_t barre = chemin.rfind('/');
    const std::string dossier = barre == std::string::npos ? "" : chemin.substr(0, barre + 1);
    return dossier + "_rels/" + chemin.substr(dossier.size()) + ".rels";
}

struct Relation { std::string id, type, cible; };

std::vector<Relation> lireRelations(const std::string& xml, const std::string& porteur) {
    std::vector<Relation> relations;
    LecteurXml x(xml, cheminRelations(porteur));
    while (x.suivant() != Genre::Termine) {
        if (x.genre() != Genre::Debut || x.nom() != "Relationship") continue;
        Relation r;
        std::string mode;
        x.attribut("Id", r.id);
        x.attribut("Type", r.type);
        x.attribut("Target", r.cible);
        if (x.attribut("TargetMode", mode) && mode == "External") continue;
        r.cible = resoudre(porteur, r.cible);
        relations.push_back(r);
    }
    return relations;
}

// --- Les textes : § 22.9.2.19, « _x000D_ » code un caractère interdit en XML.

int chiffreHexa(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

int codeEchappe(const std::string& s, std::size_t p) {
    if (p + 7 > s.size() || s[p] != '_' || s[p + 1] != 'x' || s[p + 6] != '_') return -1;
    int code = 0;
    for (std::size_t k = p + 2; k < p + 6; ++k) {
        const int c = chiffreHexa(s[k]);
        if (c < 0) return -1;
        code = code * 16 + c;
    }
    return code;
}

std::string decoderTexte(const std::string& s) {
    if (s.find("_x") == std::string::npos) return s;
    std::string r;
    for (std::size_t p = 0; p < s.size();) {
        const int code = codeEchappe(s, p);
        if (code < 0 || code > 0x7F) {
            r.push_back(s[p++]);
        } else {
            r.push_back((char)code);
            p += 7;
        }
    }
    return r;
}

std::string encoderTexte(const std::string& s) {
    std::string r;
    for (std::size_t p = 0; p < s.size(); ++p) {
        const unsigned char c = (unsigned char)s[p];
        if ((c < 0x20 && c != '\t' && c != '\n') || codeEchappe(s, p) >= 0)
            r += formater("_x%04X_", (unsigned)c);
        else
            r.push_back(s[p]);
    }
    return encoderXml(r);
}

// Le texte d'un <si> ou d'un <is> : ses <t>, hors des annotations phonétiques.
std::string texteRiche(LecteurXml& x) {
    std::string s;
    const std::size_t dehors = x.profondeur() - 1;
    while (x.suivant(), x.profondeur() > dehors) {
        if (x.genre() != Genre::Debut) continue;
        if (x.nom() == "rPh") x.sauter();
        else if (x.nom() == "t") s += x.contenuTexte();
    }
    return decoderTexte(s);
}

// --- Les nombres et les dates.

bool lireNombre(const std::string& s, double& x) {
    const char* p = s.c_str();
    while (*p == ' ' || *p == '\n' || *p == '\r' || *p == '\t') ++p;
    // STRTOD accepterait « nan », « inf » et l'hexadécimal, pas la norme.
    if (!*p || std::strspn(p, "0123456789+-.eE") == 0) return false;
    char* fin = nullptr;
    x = std::strtod(p, &fin);
    if (fin == p) return false;
    while (*fin == ' ' || *fin == '\n' || *fin == '\r' || *fin == '\t') ++fin;
    return *fin == 0 && std::isfinite(x);
}

// Le format le plus court qui redonne le même nombre.
std::string ecrireNombre(double x) {
    char t[40];
    for (int chiffres = 15; chiffres <= 17; ++chiffres) {
        std::snprintf(t, sizeof t, "%.*g", chiffres, x);
        if (std::strtod(t, nullptr) == x) break;
    }
    return t;
}

bool lireDateIso(const std::string& s, double& serie, bool date1904) {
    int a = 0, m = 0, j = 0, h = 0, mn = 0;
    double sec = 0;
    char t = 0;
    const int lus = std::sscanf(s.c_str(), "%d-%d-%d%c%d:%d:%lf", &a, &m, &j, &t, &h, &mn, &sec);
    if (lus < 3 || a < 1 || a > 9999 || m < 1 || m > 12 || j < 1 || j > 31) return false;
    serie = serieExcel(a, m, j) + (h * 3600.0 + mn * 60.0 + sec) / 86400.0;
    if (date1904) serie -= 1462;
    return true;
}

// Ce que montre un format de nombre (§ 18.8.31) : une date, une durée, ni
// l'un ni l'autre. Seule compte sa première section, hors des textes.
GenreCase genreDuFormat(const std::string& format) {
    const std::string f = minuscules(format);
    if (f.find("general") != std::string::npos) return GenreCase::Nombre;
    bool jour = false, mois = false, heure = false;
    for (std::size_t p = 0; p < f.size(); ++p) {
        const char c = f[p];
        if (c == ';') break;
        if (c == '"') {
            p = f.find('"', p + 1);
            if (p == std::string::npos) break;
        } else if (c == '\\' || c == '_' || c == '*') {
            ++p;
        } else if (c == '[') {
            const std::size_t fin = f.find(']', p);
            if (fin == std::string::npos) break;
            const std::string dedans = f.substr(p + 1, fin - p - 1);
            if (!dedans.empty() && dedans.find_first_not_of(dedans[0]) == std::string::npos &&
                (dedans[0] == 'h' || dedans[0] == 'm' || dedans[0] == 's'))
                heure = true;
            p = fin;
        } else if (c == 'd' || c == 'y') {
            jour = true;
        } else if (c == 'h' || c == 's') {
            heure = true;
        } else if (c == 'm') {
            mois = true;
        }
    }
    if (jour || (mois && !heure)) return GenreCase::Date;
    return heure ? GenreCase::Duree : GenreCase::Nombre;
}

// Les formats que la norme numérote sans les écrire (§ 18.8.30).
GenreCase genreDuNumero(int n) {
    if ((n >= 14 && n <= 17) || n == 22 || (n >= 27 && n <= 31) || n == 36 ||
        (n >= 50 && n <= 54) || n == 57 || n == 58)
        return GenreCase::Date;
    if ((n >= 18 && n <= 21) || (n >= 45 && n <= 47) || (n >= 32 && n <= 35))
        return GenreCase::Duree;
    return GenreCase::Nombre;
}

// --- Les adresses.

// « AB12 » à la position P : avance, et rend 0 pour la part absente.
bool lireAdresse(const std::string& s, std::size_t& p, int& ligne, int& colonne) {
    ligne = colonne = 0;
    const std::size_t depart = p;
    if (p < s.size() && s[p] == '$') ++p;
    while (p < s.size()) {
        const char c = (char)(s[p] & ~0x20);
        if (c < 'A' || c > 'Z') break;
        colonne = colonne * 26 + (c - 'A' + 1);
        if (colonne > COLONNES_CLASSEUR) return false;
        ++p;
    }
    if (p < s.size() && s[p] == '$') ++p;
    while (p < s.size() && s[p] >= '0' && s[p] <= '9') {
        ligne = ligne * 10 + (s[p] - '0');
        if (ligne > LIGNES_CLASSEUR) return false;
        ++p;
    }
    return p > depart && (ligne || colonne);
}

// --- Retoucher un XML sans le réécrire.

// Enlève les éléments que DIT désigne.
template <class Predicat>
void couper(std::string& xml, const std::string& nom, Predicat dit) {
    std::vector<std::pair<std::size_t, std::size_t>> morceaux;
    {
        LecteurXml x(xml, nom);
        while (x.suivant() != Genre::Termine) {
            if (x.genre() != Genre::Debut || !dit(x)) continue;
            const std::size_t debut = x.debut();
            x.sauter();
            morceaux.emplace_back(debut, x.fin());
        }
    }
    for (std::size_t k = morceaux.size(); k-- > 0;)
        xml.erase(morceaux[k].first, morceaux[k].second - morceaux[k].first);
}

// Ajoute TEXTE dans le premier élément ELEMENT, à sa fin. « @: » y est
// remplacé par le préfixe de l'élément. Faux si l'élément manque.
bool insererDans(std::string& xml, const std::string& nom, std::string_view element,
                 const std::string& texte) {
    LecteurXml x(xml, nom);
    while (x.suivant() != Genre::Termine) {
        if (x.genre() != Genre::Debut || x.nom() != element) continue;
        const std::string prefixe(x.prefixe());
        std::string ajout = texte;
        for (std::size_t p; (p = ajout.find("@:")) != std::string::npos;)
            ajout.replace(p, 2, prefixe);
        const std::size_t finBalise = x.fin();
        x.sauter();
        if (x.fin() == finBalise) {   // « <a/> » devient « <a>...</a> »
            ajout = ">" + ajout + "</" + prefixe + std::string(element) + ">";
            xml.replace(finBalise - 2, 2, ajout);
        } else {
            xml.insert(x.debut(), ajout);
        }
        return true;
    }
    return false;
}

// Pose un attribut sur la première balise ELEMENT. Faux si elle manque.
bool poserAttribut(std::string& xml, const std::string& nom, std::string_view element,
                   const std::string& attribut, const std::string& valeur) {
    LecteurXml x(xml, nom);
    while (x.suivant() != Genre::Termine) {
        if (x.genre() != Genre::Debut || x.nom() != element) continue;
        for (const auto& [cle, brut] : x.attributs()) {
            if (cle != attribut) continue;
            xml.replace((std::size_t)(brut.data() - xml.data()), brut.size(), valeur);
            return true;
        }
        const std::size_t p =
            x.debut() + 1 + x.prefixe().size() + element.size();
        xml.insert(p, " " + attribut + "=\"" + valeur + "\"");
        return true;
    }
    return false;
}

std::string feuilleVide() {
    return std::string(TETE) +
           "<worksheet xmlns=\"http://schemas.openxmlformats.org/spreadsheetml/2006/main\">"
           "<dimension ref=\"A1\"/><sheetViews><sheetView workbookViewId=\"0\"/></sheetViews>"
           "<sheetFormatPr defaultRowHeight=\"15\"/><sheetData/></worksheet>";
}

}  // namespace

double serieExcel(int annee, int mois, int jour) {
    // Le rang d'un jour du calendrier grégorien, par ères de 400 ans.
    const int a = annee - (mois <= 2);
    const int ere = (a >= 0 ? a : a - 399) / 400;
    const int reste = a - ere * 400;
    const int quantieme = (153 * (mois + (mois > 2 ? -3 : 9)) + 2) / 5 + jour - 1;
    const int dansEre = reste * 365 + reste / 4 - reste / 100 + quantieme;
    const double jours = ere * 146097.0 + dansEre - 719468.0;   // depuis 1970
    const double serie = jours + 25569.0;                       // depuis le 30/12/1899
    // Excel croit que 1900 était bissextile : avant mars, un jour de moins.
    return serie <= 60 ? serie - 1 : serie;
}

std::string nomCase(int ligne, int colonne) {
    std::string lettres;
    for (int c = colonne; c > 0; c = (c - 1) / 26)
        lettres.insert(lettres.begin(), (char)('A' + (c - 1) % 26));
    return lettres + (ligne > 0 ? std::to_string(ligne) : "");
}

bool analyserPlage(const std::string& texte, PlageClasseur& plage) {
    std::string s;
    for (char c : texte)
        if (c != ' ') s.push_back(c);
    plage = PlageClasseur();
    if (s.empty()) return true;
    std::size_t p = 0;
    int l1 = 0, c1 = 0, l2 = 0, c2 = 0;
    if (!lireAdresse(s, p, l1, c1)) return false;
    if (p == s.size()) {
        if (!l1) return false;
        plage.genre = c1 ? PlageClasseur::Genre::Depart : PlageClasseur::Genre::LigneDepart;
        plage.r.ligne1 = l1;
        plage.r.colonne1 = c1 ? c1 : 1;
        return true;
    }
    if (s[p++] != ':' || !lireAdresse(s, p, l2, c2) || p != s.size()) return false;
    if ((l1 == 0) != (l2 == 0) || (c1 == 0) != (c2 == 0)) return false;
    plage.genre = !l1   ? PlageClasseur::Genre::Colonnes
                  : !c1 ? PlageClasseur::Genre::Lignes
                        : PlageClasseur::Genre::Rectangle;
    if (l1) {
        plage.r.ligne1 = std::min(l1, l2);
        plage.r.ligne2 = std::max(l1, l2);
    }
    if (c1) {
        plage.r.colonne1 = std::min(c1, c2);
        plage.r.colonne2 = std::max(c1, c2);
    }
    return true;
}

// --- Les morceaux de l'archive.

const EntreeZip* ClasseurXlsx::trouver(const std::string& chemin) const {
    for (const EntreeZip& e : entrees_)
        if (e.nom == chemin) return &e;
    // Les noms de morceaux ne distinguent pas la casse (§ 9.1.1.3, OPC).
    const std::string cherche = minuscules(chemin);
    for (const EntreeZip& e : entrees_)
        if (minuscules(e.nom) == cherche) return &e;
    return nullptr;
}

std::string ClasseurXlsx::morceau(const std::string& chemin) const {
    const EntreeZip* e = trouver(chemin);
    if (!e) illisible(fichier_, "The part '" + chemin + "' is missing.");
    return xmlEnUtf8(contenuZip(*e, LIMITES), chemin);
}

void ClasseurXlsx::poserMorceau(const std::string& chemin, const std::string& contenu) {
    EntreeZip neuve = entreeZip(chemin, contenu, true);
    if (const EntreeZip* e = trouver(chemin)) {
        neuve.nom = e->nom;
        entrees_[(std::size_t)(e - entrees_.data())] = std::move(neuve);
    } else {
        entrees_.push_back(std::move(neuve));
    }
}

void ClasseurXlsx::retirerMorceau(const std::string& chemin) {
    if (const EntreeZip* e = trouver(chemin)) entrees_.erase(entrees_.begin() + (e - &entrees_[0]));
}

// --- Ouvrir.

ClasseurXlsx ClasseurXlsx::ouvrir(const std::string& fichier) {
    ClasseurXlsx c;
    c.fichier_ = fichier;
    std::string tete(8, '\0');
    {
        std::ifstream f(fichier, std::ios::binary);
        if (!f) illisible(fichier, "The file cannot be read.");
        f.read(&tete[0], 8);
        tete.resize((std::size_t)std::max<std::streamsize>(f.gcount(), 0));
    }
    if (tete.compare(0, 4, "\xD0\xCF\x11\xE0", 4) == 0)
        illisible(fichier, "It is a binary .xls file or a password-protected workbook, "
                           "which MatLibre does not read; save it as an unprotected .xlsx file.");
    if (tete.compare(0, 2, "PK") != 0)
        illisible(fichier, "It is not an Office Open XML file (.xlsx).");
    try {
        c.entrees_ = lireArchiveZip(fichier);
        for (EntreeZip& e : c.entrees_) std::replace(e.nom.begin(), e.nom.end(), '\\', '/');
        if (!c.trouver("[Content_Types].xml") && c.trouver("mimetype"))
            illisible(fichier, "It is an OpenDocument file (.ods), which MatLibre does not read; "
                               "save it as an .xlsx file.");
        for (const Relation& r : lireRelations(c.morceau("_rels/.rels"), ""))
            if (finitPar(r.type, "/officeDocument")) c.chemin_ = r.cible;
        if (c.chemin_.empty()) illisible(fichier, "It has no workbook part.");
        if (finitPar(minuscules(c.chemin_), ".bin"))
            illisible(fichier, "It is a binary workbook (.xlsb), which MatLibre does not read; "
                               "save it as an .xlsx file.");
        std::map<std::string, Relation> relations;
        for (const Relation& r : lireRelations(c.morceau(cheminRelations(c.chemin_)), c.chemin_)) {
            relations[r.id] = r;
            if (finitPar(r.type, "/styles")) c.cheminStyles_ = r.cible;
            if (finitPar(r.type, "/sharedStrings")) c.cheminTextes_ = r.cible;
        }
        const std::string xml = c.morceau(c.chemin_);
        LecteurXml x(xml, c.chemin_);
        x.suivant();
        if (x.nom() != "workbook") illisible(fichier, "It is not a spreadsheet document.");
        while (x.suivant() != Genre::Termine) {
            if (x.genre() != Genre::Debut) continue;
            std::string v;
            if (x.nom() == "workbookPr") {
                c.date1904_ = x.attribut("date1904", v) && (v == "1" || v == "true");
            } else if (x.nom() == "sheet") {
                FeuilleClasseur f;
                x.attribut("name", f.nom);
                x.attribut("id", f.lien);
                const auto r = relations.find(f.lien);
                if (r == relations.end())
                    illisible(fichier, "The worksheet '" + f.nom + "' has no content.");
                f.chemin = r->second.cible;
                // Une feuille de graphique n'a pas de cases.
                if (finitPar(r->second.type, "/worksheet")) c.feuilles_.push_back(f);
                else c.autresNoms_.push_back(f.nom);
            } else if (x.nom() == "definedName") {
                NomDefini n;
                x.attribut("name", n.nom);
                n.reference = x.contenuTexte();
                c.noms_.push_back(n);
            }
        }
        if (c.feuilles_.empty()) illisible(fichier, "It has no worksheet.");
    } catch (const ErreurMatlab& e) {
        if (e.identifiant == "MATLAB:spreadsheet:book:fileOpen") throw;
        illisible(fichier, e.message);
    }
    return c;
}

int ClasseurXlsx::rangFeuille(const std::string& nom) const {
    for (std::size_t k = 0; k < feuilles_.size(); ++k)
        if (feuilles_[k].nom == nom) return (int)k;
    const std::string cherche = minuscules(nom);
    for (std::size_t k = 0; k < feuilles_.size(); ++k)
        if (minuscules(feuilles_[k].nom) == cherche) return (int)k;
    return -1;
}

bool ClasseurXlsx::nomPris(const std::string& nom) const {
    if (rangFeuille(nom) >= 0) return true;
    for (const std::string& autre : autresNoms_)
        if (minuscules(autre) == minuscules(nom)) return true;
    return false;
}

std::vector<GenreCase> ClasseurXlsx::genresDesStyles() const {
    std::vector<GenreCase> genres;
    if (cheminStyles_.empty()) return genres;
    const std::string xml = morceau(cheminStyles_);
    std::map<int, GenreCase> propres;
    LecteurXml x(xml, cheminStyles_);
    bool dansXfs = false;
    while (x.suivant() != Genre::Termine) {
        if (x.nom() == "cellXfs") dansXfs = x.genre() == Genre::Debut;
        if (x.genre() != Genre::Debut) continue;
        std::string v, code;
        if (x.nom() == "numFmt" && x.attribut("numFmtId", v) && x.attribut("formatCode", code)) {
            propres[std::atoi(v.c_str())] = genreDuFormat(code);
        } else if (dansXfs && x.nom() == "xf") {
            const int n = x.attribut("numFmtId", v) ? std::atoi(v.c_str()) : 0;
            const auto p = propres.find(n);
            genres.push_back(p != propres.end() ? p->second : genreDuNumero(n));
        }
    }
    return genres;
}

std::vector<std::string> ClasseurXlsx::textesPartages() const {
    std::vector<std::string> textes;
    if (cheminTextes_.empty()) return textes;
    const std::string xml = morceau(cheminTextes_);
    LecteurXml x(xml, cheminTextes_);
    while (x.suivant() != Genre::Termine)
        if (x.genre() == Genre::Debut && x.nom() == "si") textes.push_back(texteRiche(x));
    return textes;
}

// --- Lire une feuille.

FeuilleLue ClasseurXlsx::lire(std::size_t rang) const {
    FeuilleLue lue;
    const std::string& chemin = feuilles_.at(rang).chemin;
    try {
        const std::vector<GenreCase> genres = genresDesStyles();
        const std::vector<std::string> partages = textesPartages();
        std::vector<int> places(partages.size(), -1);
        const std::string xml = morceau(chemin);
        LecteurXml x(xml, chemin);
        int ligne = 0, colonne = 0;
        bool dansDonnees = false, vue = false;
        std::string v, type, brut;
        while (x.suivant() != Genre::Termine) {
            if (x.nom() == "sheetData" && x.genre() != Genre::Texte) {
                dansDonnees = x.genre() == Genre::Debut;
                vue = true;
            }
            if (x.genre() != Genre::Debut) continue;
            if (x.nom() == "mergeCell" && x.attribut("ref", v)) {
                PlageClasseur p;
                if (!analyserPlage(v, p))
                    illisible(fichier_, "'" + v + "' is not a valid merged range.");
                if (p.genre == PlageClasseur::Genre::Rectangle) lue.fusions.push_back(p.r);
                continue;
            }
            if (!dansDonnees) continue;
            if (x.nom() == "row") {
                // Le numéro est facultatif : sans lui, la ligne suit la précédente.
                if (x.attribut("r", v)) {
                    double n = 0;
                    if (!lireNombre(v, n) || n != std::floor(n) || n <= ligne ||
                        n > LIGNES_CLASSEUR)
                        illisible(fichier_, "'" + v + "' is not a valid row number.");
                    ligne = (int)n;
                } else if (++ligne > LIGNES_CLASSEUR) {
                    illisible(fichier_, "A worksheet has too many rows.");
                }
                colonne = 0;
                continue;
            }
            if (x.nom() != "c") continue;
            if (x.attribut("r", v)) {
                std::size_t p = 0;
                int l = 0, c = 0;
                if (!lireAdresse(v, p, l, c) || p != v.size() || l != ligne || c <= colonne)
                    illisible(fichier_, "'" + v + "' is not a valid cell address.");
                colonne = c;
            } else if (++colonne > COLONNES_CLASSEUR) {
                illisible(fichier_, "A worksheet has too many columns.");
            }
            std::size_t style = 0;
            if (x.attribut("s", v)) style = (std::size_t)std::max(0, std::atoi(v.c_str()));
            if (!x.attribut("t", type)) type = "n";
            brut.clear();
            bool valeur = false, formule = false;
            const std::size_t dehors = x.profondeur() - 1;
            while (x.suivant(), x.profondeur() > dehors) {
                if (x.genre() != Genre::Debut) continue;
                if (x.nom() == "v") {
                    brut = x.contenuTexte();
                    valeur = true;
                } else if (x.nom() == "is") {
                    brut = texteRiche(x);
                    valeur = true;
                } else {
                    formule = formule || x.nom() == "f";
                    x.sauter();   // la formule : c'est sa valeur qui compte
                }
            }
            if (!valeur && formule) lue.sansValeur.emplace_back(ligne, colonne);
            if (!valeur || brut.empty()) continue;
            CaseLue c{ligne, (std::int16_t)colonne, GenreCase::Nombre, 0};
            const auto refuser = [&] {
                illisible(fichier_, "The cell " + nomCase(ligne, colonne) + " of '" +
                                        feuilles_[rang].nom + "' has an invalid value '" +
                                        brut.substr(0, 40) + "'.");
            };
            if (type == "n") {
                if (!lireNombre(brut, c.nombre)) refuser();
                if (style < genres.size()) c.genre = genres[style];
            } else if (type == "b") {
                if (brut != "0" && brut != "1" && brut != "true" && brut != "false") refuser();
                c.genre = GenreCase::Logique;
                c.nombre = brut == "1" || brut == "true";
            } else if (type == "d") {
                if (!lireDateIso(brut, c.nombre, date1904_)) refuser();
                c.genre = GenreCase::Date;
            } else if (type == "s") {
                double n = 0;
                if (!lireNombre(brut, n) || n < 0 || n != std::floor(n) ||
                    n >= (double)partages.size())
                    refuser();
                const std::size_t k = (std::size_t)n;
                if (partages[k].empty()) continue;
                if (places[k] < 0) {
                    places[k] = (int)lue.textes.size();
                    lue.textes.push_back(partages[k]);
                }
                c.genre = GenreCase::Texte;
                c.nombre = places[k];
            } else if (type == "str" || type == "inlineStr" || type == "e") {
                c.genre = type == "e" ? GenreCase::Erreur : GenreCase::Texte;
                c.nombre = (double)lue.textes.size();
                lue.textes.push_back(type == "str" ? decoderTexte(brut) : brut);
            } else {
                refuser();
            }
            lue.cases.push_back(c);
        }
        if (!vue) illisible(fichier_, "The part '" + chemin + "' is not a worksheet.");
    } catch (const ErreurMatlab& e) {
        if (e.identifiant == "MATLAB:spreadsheet:book:fileOpen") throw;
        illisible(fichier_, e.message);
    }
    return lue;
}

// --- Écrire.

ClasseurXlsx ClasseurXlsx::neuf(const std::string& fichier) {
    ClasseurXlsx c;
    c.fichier_ = fichier;
    c.chemin_ = "xl/workbook.xml";
    c.cheminStyles_ = "xl/styles.xml";
    const std::string ext = minuscules(fs::path(fichier).extension().string());
    const std::string macros = "application/vnd.ms-excel.";
    const std::string type = ext == ".xlsm"   ? macros + "sheet.macroEnabled.main"
                             : ext == ".xltm" ? macros + "template.macroEnabled.main"
                             : ext == ".xltx" ? std::string(TYPES_CLASSEUR) + "template.main"
                                              : std::string(TYPES_CLASSEUR) + "sheet.main";
    const std::string main = "http://schemas.openxmlformats.org/spreadsheetml/2006/main";
    const std::string paquet = "http://schemas.openxmlformats.org/package/2006/";
    c.poserMorceau("[Content_Types].xml",
                   std::string(TETE) + "<Types xmlns=\"" + paquet + "content-types\">"
                   "<Default Extension=\"rels\" ContentType=\"application/vnd.openxmlformats-"
                   "package.relationships+xml\"/><Default Extension=\"xml\" "
                   "ContentType=\"application/xml\"/><Override PartName=\"/xl/workbook.xml\" "
                   "ContentType=\"" + type + "+xml\"/><Override PartName=\"/xl/styles.xml\" "
                   "ContentType=\"" + TYPES_CLASSEUR + "styles+xml\"/></Types>");
    c.poserMorceau("_rels/.rels",
                   std::string(TETE) + "<Relationships xmlns=\"" + paquet + "relationships\">"
                   "<Relationship Id=\"rId1\" Type=\"" + RELATIONS +
                   "/officeDocument\" Target=\"xl/workbook.xml\"/></Relationships>");
    c.poserMorceau(c.chemin_, std::string(TETE) + "<workbook xmlns=\"" + main + "\" xmlns:r=\"" +
                                  RELATIONS + "\"><bookViews><workbookView/></bookViews><sheets/>"
                                  "</workbook>");
    c.poserMorceau("xl/_rels/workbook.xml.rels",
                   std::string(TETE) + "<Relationships xmlns=\"" + paquet + "relationships\">"
                   "<Relationship Id=\"rId1\" Type=\"" + RELATIONS +
                   "/styles\" Target=\"styles.xml\"/></Relationships>");
    c.poserMorceau(c.cheminStyles_,
                   std::string(TETE) + "<styleSheet xmlns=\"" + main + "\">"
                   "<fonts count=\"1\"><font><sz val=\"11\"/><name val=\"Calibri\"/>"
                   "<family val=\"2\"/></font></fonts>"
                   "<fills count=\"2\"><fill><patternFill patternType=\"none\"/></fill>"
                   "<fill><patternFill patternType=\"gray125\"/></fill></fills>"
                   "<borders count=\"1\"><border><left/><right/><top/><bottom/><diagonal/>"
                   "</border></borders><cellStyleXfs count=\"1\"><xf numFmtId=\"0\" fontId=\"0\" "
                   "fillId=\"0\" borderId=\"0\"/></cellStyleXfs><cellXfs count=\"1\">"
                   "<xf numFmtId=\"0\" fontId=\"0\" fillId=\"0\" borderId=\"0\" xfId=\"0\"/>"
                   "</cellXfs><cellStyles count=\"1\"><cellStyle name=\"Normal\" xfId=\"0\" "
                   "builtinId=\"0\"/></cellStyles></styleSheet>");
    return c;
}

void ClasseurXlsx::ajouterFeuille(const std::string& nom) {
    // Les règles d'Excel : de 1 à 31 caractères, sans []:*?/\ ni apostrophe
    // au bord. Un nom qui les viole ferait un classeur qu'il refuse.
    int longueur = 0;
    for (char c : nom) longueur += ((unsigned char)c & 0xC0) != 0x80;
    if (longueur == 0 || longueur > 31 || nom.find_first_of("[]:*?/\\") != std::string::npos ||
        nom.front() == '\'' || nom.back() == '\'')
        erreur("MATLAB:spreadsheet:sheet:invalidName",
               "'" + nom + "' is not a valid worksheet name: it must have 1 to 31 characters "
               "and none of []:*?/\\.");
    // Un identifiant de feuille, un de relation et un morceau encore libres.
    std::string classeur = morceau(chemin_);
    int numero = 1;
    std::string prefixeLien;
    {
        LecteurXml x(classeur, chemin_);
        std::string v;
        while (x.suivant() != Genre::Termine) {
            if (x.genre() != Genre::Debut) continue;
            if (x.nom() == "sheet" && x.attribut("sheetId", v))
                numero = std::max(numero, std::atoi(v.c_str()) + 1);
            for (const auto& [cle, valeur] : x.attributs())
                if (finitPar(std::string(valeur), "/relationships") &&
                    cle.compare(0, 6, "xmlns:") == 0)
                    prefixeLien = std::string(cle.substr(6));
        }
    }
    const std::string cheminLiens = cheminRelations(chemin_);
    std::string liens = morceau(cheminLiens);
    int libre = 1;
    for (bool pris = true; pris; ++libre)
        pris = liens.find("\"rId" + std::to_string(libre) + "\"") != std::string::npos;
    const std::string lien = "rId" + std::to_string(libre - 1);
    const std::string dossier = chemin_.substr(0, chemin_.rfind('/') + 1);
    int k = (int)feuilles_.size() + 1;
    while (trouver(dossier + "worksheets/sheet" + std::to_string(k) + ".xml")) ++k;
    const std::string cible = "worksheets/sheet" + std::to_string(k) + ".xml";

    std::string declaration;
    if (prefixeLien.empty()) {
        prefixeLien = "r";
        declaration = std::string(" xmlns:r=\"") + RELATIONS + "\"";
    }
    const bool pose = insererDans(
        classeur, chemin_, "sheets",
        "<@:sheet name=\"" + encoderXml(nom) + "\" sheetId=\"" + std::to_string(numero) + "\" " +
            prefixeLien + ":id=\"" + lien + "\"" + declaration + "/>");
    if (!pose) illisible(fichier_, "The workbook has no list of worksheets.");
    poserMorceau(chemin_, classeur);
    insererDans(liens, cheminLiens, "Relationships",
                "<@:Relationship Id=\"" + lien + "\" Type=\"" + RELATIONS +
                    "/worksheet\" Target=\"" + cible + "\"/>");
    poserMorceau(cheminLiens, liens);
    std::string types = morceau("[Content_Types].xml");
    insererDans(types, "[Content_Types].xml", "Types",
                "<@:Override PartName=\"/" + dossier + cible + "\" ContentType=\"" +
                    TYPES_CLASSEUR + "worksheet+xml\"/>");
    poserMorceau("[Content_Types].xml", types);
    poserMorceau(dossier + cible, feuilleVide());
    feuilles_.push_back({nom, lien, dossier + cible});
}

// Le rang, parmi les formats de cases, de celui qui montre une date (1), une
// date et une heure (2) ou une durée (3) ; posé au premier besoin.
int ClasseurXlsx::styleDe(int format) {
    if (format < 1 || format > 3) return -1;
    if (stylesPoses_[format] >= 0) return stylesPoses_[format];
    static const char* const CODES[] = {"", "dd\\-mmm\\-yyyy", "dd\\-mmm\\-yyyy\\ hh:mm:ss",
                                        "[h]:mm:ss"};
    if (cheminStyles_.empty()) {
        // Un classeur sans styles : lui donner ceux d'un classeur neuf.
        const ClasseurXlsx modele = neuf("a.xlsx");
        const std::string dossier = chemin_.substr(0, chemin_.rfind('/') + 1);
        cheminStyles_ = dossier + "styles.xml";
        poserMorceau(cheminStyles_, modele.morceau("xl/styles.xml"));
        std::string liens = morceau(cheminRelations(chemin_));
        insererDans(liens, cheminRelations(chemin_), "Relationships",
                    std::string("<@:Relationship Id=\"rIdStyles\" Type=\"") + RELATIONS +
                        "/styles\" Target=\"styles.xml\"/>");
        poserMorceau(cheminRelations(chemin_), liens);
        std::string types = morceau("[Content_Types].xml");
        insererDans(types, "[Content_Types].xml", "Types",
                    "<@:Override PartName=\"/" + cheminStyles_ + "\" ContentType=\"" +
                        TYPES_CLASSEUR + "styles+xml\"/>");
        poserMorceau("[Content_Types].xml", types);
    }
    std::string styles = morceau(cheminStyles_);
    int numero = 164, formats = 0, xfs = 0;
    std::string prefixe;
    std::size_t apresRacine = 0;
    bool aFormats = false;
    {
        LecteurXml x(styles, cheminStyles_);
        bool dansXfs = false;
        std::string v;
        while (x.suivant() != Genre::Termine) {
            if (x.nom() == "cellXfs") dansXfs = x.genre() == Genre::Debut;
            if (x.genre() != Genre::Debut) continue;
            if (!apresRacine) {
                apresRacine = x.fin();
                prefixe = std::string(x.prefixe());
            }
            if (x.nom() == "numFmts") aFormats = true;
            if (x.nom() == "numFmt" && x.attribut("numFmtId", v)) {
                numero = std::max(numero, std::atoi(v.c_str()) + 1);
                ++formats;
            }
            if (dansXfs && x.nom() == "xf") ++xfs;
        }
    }
    if (!aFormats)   // en tête : le schéma impose l'ordre
        styles.insert(apresRacine, "<" + prefixe + "numFmts count=\"0\"/>");
    insererDans(styles, cheminStyles_, "numFmts",
                "<@:numFmt numFmtId=\"" + std::to_string(numero) + "\" formatCode=\"" +
                    encoderXml(CODES[format]) + "\"/>");
    poserAttribut(styles, cheminStyles_, "numFmts", "count", std::to_string(formats + 1));
    if (!insererDans(styles, cheminStyles_, "cellXfs",
                     "<@:xf numFmtId=\"" + std::to_string(numero) + "\" fontId=\"0\" fillId=\"0\" "
                     "borderId=\"0\" xfId=\"0\" applyNumberFormat=\"1\"/>"))
        illisible(fichier_, "Its styles have no cell formats.");
    poserAttribut(styles, cheminStyles_, "cellXfs", "count", std::to_string(xfs + 1));
    poserMorceau(cheminStyles_, styles);
    return stylesPoses_[format] = xfs;
}

// Les morceaux que les relations atteignent depuis la racine.
std::vector<std::string> ClasseurXlsx::atteints() const {
    std::set<std::string> vus;
    std::vector<std::string> file{""};
    while (!file.empty()) {
        const std::string porteur = file.back();
        file.pop_back();
        const std::string liens = porteur.empty() ? "_rels/.rels" : cheminRelations(porteur);
        const EntreeZip* e = trouver(liens);
        if (!e) continue;
        for (const Relation& r : lireRelations(morceau(liens), porteur))
            if (vus.insert(r.cible).second) file.push_back(r.cible);
    }
    return std::vector<std::string>(vus.begin(), vus.end());
}

// La chaîne de calcul cite les cases à formule : fausse dès qu'on en
// remplace une, et Excel la refait. Les valeurs en cache des autres formules
// peuvent dater : on lui demande de tout recalculer à l'ouverture.
void ClasseurXlsx::nettoyerCalculs() {
    const std::string cheminLiens = cheminRelations(chemin_);
    std::string liens = morceau(cheminLiens), chaine;
    for (const Relation& r : lireRelations(liens, chemin_))
        if (finitPar(r.type, "/calcChain")) chaine = r.cible;
    if (!chaine.empty()) {
        couper(liens, cheminLiens, [](const LecteurXml& x) {
            std::string type;
            return x.nom() == "Relationship" && x.attribut("Type", type) &&
                   finitPar(type, "/calcChain");
        });
        poserMorceau(cheminLiens, liens);
        retirerMorceau(chaine);
        std::string types = morceau("[Content_Types].xml");
        couper(types, "[Content_Types].xml", [&](const LecteurXml& x) {
            std::string nom;
            return x.nom() == "Override" && x.attribut("PartName", nom) &&
                   minuscules(nom) == "/" + minuscules(chaine);
        });
        poserMorceau("[Content_Types].xml", types);
    }
    std::string classeur = morceau(chemin_);
    if (!poserAttribut(classeur, chemin_, "calcPr", "fullCalcOnLoad", "1")) {
        // Le schéma impose la place : après les noms, les références ou les feuilles.
        std::size_t place = 0;
        std::string prefixe;
        LecteurXml x(classeur, chemin_);
        while (x.suivant() != Genre::Termine)
            if (x.genre() == Genre::Fin && x.profondeur() == 1 &&
                (x.nom() == "sheets" || x.nom() == "functionGroups" ||
                 x.nom() == "externalReferences" || x.nom() == "definedNames")) {
                place = x.fin();
                prefixe = std::string(x.prefixe());
            }
        if (place)
            classeur.insert(place, "<" + prefixe + "calcPr calcId=\"0\" fullCalcOnLoad=\"1\"/>");
    }
    poserMorceau(chemin_, classeur);
}

void ClasseurXlsx::ecrire(std::size_t rang, const Ecriture& e) {
    const std::string chemin = feuilles_.at(rang).chemin;
    int ligne0 = e.ligne;
    int colonne0 = e.colonne;
    try {
        if (e.effacer) {
            // Images, tableaux et commentaires de la feuille partent avec elle :
            // ce qui n'était atteint que par elle, et rien d'autre.
            const std::vector<std::string> avant = atteints();
            poserMorceau(chemin, feuilleVide());
            retirerMorceau(cheminRelations(chemin));
            const std::vector<std::string> apres = atteints();
            std::set<std::string> partis;
            for (const std::string& m : avant)
                if (!std::binary_search(apres.begin(), apres.end(), m)) partis.insert(m);
            for (const std::string& m : partis) {
                retirerMorceau(cheminRelations(m));
                retirerMorceau(m);
            }
            if (!partis.empty()) {
                std::string types = morceau("[Content_Types].xml");
                couper(types, "[Content_Types].xml", [&](const LecteurXml& x) {
                    std::string nom;
                    return x.nom() == "Override" && x.attribut("PartName", nom) &&
                           !nom.empty() && partis.count(nom.substr(1));
                });
                poserMorceau("[Content_Types].xml", types);
            }
        }
        if (e.ajouter) {
            const FeuilleLue lue = lire(rang);
            int derniere = 0, premiere = COLONNES_CLASSEUR + 1;
            for (const CaseLue& c : lue.cases) {
                derniere = std::max(derniere, (int)c.ligne);
                premiere = std::min(premiere, (int)c.colonne);
            }
            ligne0 = derniere + 1;
            colonne0 = derniere ? premiere : 1;
        }
        if (e.hauteur && e.largeur &&
            (ligne0 + e.hauteur - 1 > LIGNES_CLASSEUR ||
             colonne0 + e.largeur - 1 > COLONNES_CLASSEUR))
            erreur("MATLAB:spreadsheet:sheet:outOfBounds",
                   "The data exceeds the sheet boundaries: a worksheet has 1048576 rows and "
                   "16384 columns.");
        int styles[4] = {-1, -1, -1, -1};
        for (const CaseEcrite& c : e.cases)
            if (c.genre != GenreCase::Vide && c.format > 0 && c.format < 4 && styles[c.format] < 0)
                styles[c.format] = styleDe(c.format);

        const std::string xml = morceau(chemin);
        LecteurXml x(xml, chemin);
        std::size_t debut = 0, fin = 0, debutZone = 0, finZone = 0, avantDonnees = 0;
        std::string prefixe;
        bool aColonnes = false;
        // Les cases gardées telles quelles : leurs attributs hors « r », leur contenu.
        struct CaseGardee { std::string attributs; std::string dedans; };
        struct LigneGardee { std::string attributs; std::map<int, CaseGardee> cases; };
        std::map<int, LigneGardee> lignes;
        std::string v;
        int ligne = 0, colonne = 0;
        const auto autres = [&x](std::initializer_list<std::string_view> sauf) {
            std::string s;
            for (const auto& [cle, valeur] : x.attributs()) {
                if (std::find(sauf.begin(), sauf.end(), cle) != sauf.end()) continue;
                // Recopiée telle quelle, une valeur entre apostrophes peut
                // contenir un guillemet.
                const char g = valeur.find('"') == std::string_view::npos ? '"' : '\'';
                s += " " + std::string(cle) + "=" + g + std::string(valeur) + g;
            }
            return s;
        };
        while (x.suivant() != Genre::Termine) {
            if (x.genre() != Genre::Debut) continue;
            if (x.nom() == "dimension") {
                debutZone = x.debut();
                finZone = x.fin();
            } else if (x.nom() == "cols") {
                aColonnes = true;
            } else if (x.nom() == "sheetData") {
                debut = avantDonnees = x.debut();
                prefixe = std::string(x.prefixe());
                const std::size_t dehors = x.profondeur() - 1;
                while (x.suivant(), x.profondeur() > dehors) {
                    if (x.genre() != Genre::Debut) continue;
                    if (x.nom() == "row") {
                        if (x.attribut("r", v)) ligne = std::atoi(v.c_str());
                        else ++ligne;
                        colonne = 0;
                        lignes[ligne].attributs = autres({"r", "spans"});
                    } else if (x.nom() == "c") {
                        std::size_t p = 0;
                        int l = 0;
                        if (!x.attribut("r", v)) ++colonne;
                        else if (!lireAdresse(v, p, l, colonne) || p != v.size())
                            illisible(fichier_, "'" + v + "' is not a valid cell address.");
                        CaseGardee c;
                        c.attributs = autres({"r"});
                        const std::size_t f = x.fin();
                        x.sauter();
                        if (x.fin() != f) c.dedans = xml.substr(f, x.debut() - f);
                        lignes[ligne].cases[colonne] = std::move(c);
                    }
                }
                fin = x.fin();
            }
        }
        if (!debut) illisible(fichier_, "The part '" + chemin + "' is not a worksheet.");

        // Poser les cases neuves ; une case vide efface ce qu'elle remplace.
        std::set<std::string> meneursPerdus;
        const auto attributFormule = [](const std::string& dedans, const char* nom) {
            LecteurXml f(dedans, "f");
            std::string valeur;
            if (f.suivant() == Genre::Debut && f.nom() == "f") f.attribut(nom, valeur);
            return valeur;
        };
        std::vector<std::size_t> longueurs((std::size_t)e.largeur, 0);
        for (int i = 0; i < e.hauteur; ++i) {
            for (int j = 0; j < e.largeur; ++j) {
                const CaseEcrite& c =
                    e.cases[(std::size_t)j * (std::size_t)e.hauteur + (std::size_t)i];
                const int l = ligne0 + i, k = colonne0 + j;
                if (c.genre == GenreCase::Vide) {
                    const auto ou = lignes.find(l);
                    if (ou == lignes.end() || !ou->second.cases.count(k)) continue;
                }
                CaseGardee& cible = lignes[l].cases[k];
                std::string style;
                if (!cible.attributs.empty()) {
                    LecteurXml a(cible.attributs = "<c" + cible.attributs + "/>", "c");
                    a.suivant();
                    a.attribut("s", style);
                }
                if (cible.dedans.find("shared") != std::string::npos) {
                    // Seul le meneur porte le texte de la formule.
                    LecteurXml f(cible.dedans = "<c>" + cible.dedans + "</c>", "c");
                    std::string type, groupe;
                    while (f.suivant() != Genre::Termine)
                        if (f.genre() == Genre::Debut && f.nom() == "f" && f.attribut("t", type) &&
                            type == "shared" && f.attribut("si", groupe) &&
                            !f.contenuTexte().empty())
                            meneursPerdus.insert(groupe);
                }
                if (!e.garderFormat) style.clear();
                if (c.genre != GenreCase::Vide && c.format > 0 && c.format < 4)
                    style = std::to_string(styles[c.format]);
                cible.attributs = style.empty() ? "" : " s=\"" + style + "\"";
                cible.dedans.clear();
                std::size_t large = 0;
                switch (c.genre) {
                    case GenreCase::Vide: break;
                    case GenreCase::Texte: {
                        std::size_t unites = 0;
                        for (char o : c.texte) {
                            const unsigned char u = (unsigned char)o;
                            unites += (u & 0xC0) != 0x80 ? (u >= 0xF0 ? 2u : 1u) : 0u;
                        }
                        if (unites > 32767)
                            erreur("MATLAB:spreadsheet:sheet:textTooLong",
                                   "The text for the cell " + nomCase(l, k) +
                                       " is longer than the 32767 characters a cell can hold.");
                        cible.attributs += " t=\"inlineStr\"";
                        cible.dedans = "<" + prefixe + "is><" + prefixe +
                                       "t xml:space=\"preserve\">" + encoderTexte(c.texte) +
                                       "</" + prefixe + "t></" + prefixe + "is>";
                        large = unites;
                        break;
                    }
                    default: {
                        std::string t = ecrireNombre(c.nombre);
                        if (c.genre == GenreCase::Logique) cible.attributs += " t=\"b\"";
                        if (c.genre == GenreCase::Erreur) {
                            cible.attributs += " t=\"e\"";
                            t = encoderXml(c.texte);
                        }
                        cible.dedans = "<" + prefixe + "v>" + t + "</" + prefixe + "v>";
                        large = c.format == 2 ? 20 : c.format ? 12 : t.size();
                    }
                }
                longueurs[(std::size_t)j] = std::max(longueurs[(std::size_t)j], large);
            }
        }
        for (const std::string& groupe : meneursPerdus)
            for (auto& [l, rangee] : lignes)
                for (auto& [k, c] : rangee.cases) {
                    if (c.dedans.find("shared") == std::string::npos) continue;
                    if (attributFormule(c.dedans, "si") != groupe) continue;
                    couper(c.dedans = "<c>" + c.dedans + "</c>", "c",
                           [](const LecteurXml& f) { return f.nom() == "f"; });
                    c.dedans = c.dedans.substr(3, c.dedans.size() - 7);
                    ++formulesPerdues_;
                }

        // Refaire les données.
        std::string donnees = "<" + prefixe + "sheetData>";
        Rectangle zone{LIGNES_CLASSEUR + 1, COLONNES_CLASSEUR + 1, 0, 0};
        for (const auto& [l, rangee] : lignes) {
            if (rangee.cases.empty() && rangee.attributs.empty()) continue;
            const std::string n = std::to_string(l);
            donnees += "<" + prefixe + "row r=\"" + n + "\"" + rangee.attributs + ">";
            for (const auto& [k, c] : rangee.cases) {
                if (c.dedans.empty() && c.attributs.empty()) continue;
                donnees += "<" + prefixe + "c r=\"" + nomCase(0, k) + n + "\"" + c.attributs;
                if (c.dedans.empty()) donnees += "/>";
                else donnees += ">" + c.dedans + "</" + prefixe + "c>";
                zone.ligne1 = std::min(zone.ligne1, l);
                zone.ligne2 = std::max(zone.ligne2, l);
                zone.colonne1 = std::min(zone.colonne1, k);
                zone.colonne2 = std::max(zone.colonne2, k);
            }
            donnees += "</" + prefixe + "row>";
        }
        donnees += "</" + prefixe + "sheetData>";
        // Les largeurs, seulement où la feuille n'en a pas choisi.
        std::string colonnes;
        if (e.ajusterLargeur && !aColonnes) {
            for (std::size_t j = 0; j < longueurs.size(); ++j) {
                if (longueurs[j] <= 8) continue;
                const std::string k = std::to_string(colonne0 + (int)j);
                colonnes += "<" + prefixe + "col min=\"" + k + "\" max=\"" + k + "\" width=\"" +
                            std::to_string(std::min<std::size_t>(longueurs[j] + 2, 255)) +
                            "\" bestFit=\"1\" customWidth=\"1\"/>";
            }
            if (!colonnes.empty())
                colonnes = "<" + prefixe + "cols>" + colonnes + "</" + prefixe + "cols>";
        }
        std::string sortie = xml.substr(0, avantDonnees);
        if (finZone > debutZone && finZone <= avantDonnees) {
            std::string ref = "A1";
            if (zone.ligne2) {
                ref = nomCase(zone.ligne1, zone.colonne1);
                if (zone.ligne1 != zone.ligne2 || zone.colonne1 != zone.colonne2)
                    ref += ":" + nomCase(zone.ligne2, zone.colonne2);
            }
            sortie.replace(debutZone, finZone - debutZone,
                           "<" + prefixe + "dimension ref=\"" + ref + "\"/>");
            if (xml.compare(finZone - 2, 2, "/>") != 0) {
                const std::string ferme = "</" + prefixe + "dimension>";
                const std::size_t p = sortie.find(ferme);
                if (p != std::string::npos) sortie.erase(p, ferme.size());
            }
        }
        sortie += colonnes + donnees + xml.substr(fin);
        poserMorceau(chemin, sortie);
        nettoyerCalculs();
    } catch (const ErreurMatlab& err) {
        if (err.identifiant.compare(0, 19, "MATLAB:spreadsheet:") == 0) throw;
        illisible(fichier_, err.message);
    }
}

void ClasseurXlsx::enregistrer(const std::string& fichier) const {
    const std::string d = archiveZip(entrees_);
    // À côté, puis à la place : un disque plein ne détruit pas le classeur.
    std::error_code ec;
    fs::path cible(fichier);
    const bool existe = fs::exists(cible, ec);
    if (existe) {
        const fs::path vrai = fs::canonical(cible, ec);
        if (!ec) cible = vrai;
    }
    fs::path provisoire = cible;
    provisoire += ".tmp~";
    bool bon = true;
    // Renommer par-dessus un fichier protégé réussirait : l'essayer d'abord.
    if (existe) bon = (bool)std::ofstream(cible, std::ios::binary | std::ios::app);
    if (bon) {
        bon = false;
        std::ofstream f(provisoire, std::ios::binary);
        if (f) {
            f.write(d.data(), (std::streamsize)d.size());
            f.close();
            bon = !f.fail();
        }
    }
    if (bon) {
        if (existe) fs::permissions(provisoire, fs::status(cible, ec).permissions(), ec);
        fs::rename(provisoire, cible, ec);
        bon = !ec;
    }
    if (!bon) {
        fs::remove(provisoire, ec);
        erreur("MATLAB:spreadsheet:book:fileSave",
               "Unable to write to file '" + fichier + "'. You may not have write permissions "
               "or the file may be open by another application.");
    }
}

}  // namespace matlibre
