#include "matlibre/Analyseur.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <memory>
#include <set>

#include "matlibre/Entiers64.h"
#include "matlibre/Erreur.h"

namespace matlibre {

// La syntaxe « commande » — « hold on » plutôt que « hold('on') » — vaut
// en MATLAB pour N'IMPORTE QUELLE fonction, pas pour une liste choisie :
// « cvx_begin sdp », « maFonction argument » s'écrivent ainsi. La règle
// est syntaxique, à une réserve près : le nom ne doit pas être une
// variable, car « x -1 » soustrait quand x en est une et appelle
// x('-1') sinon. L'analyseur retient donc les noms affectés au fil de la
// lecture, comme le fait MATLAB.
//
// Cette liste-ci ne sert plus qu'aux quelques noms dont l'usage en
// commande est si répandu qu'on l'accepte même après une affectation du
// même nom — « hold on » après un « hold = ... » resterait une commande.
static const std::set<std::string>& commandesConnues() {
    static const std::set<std::string> c = {
        "format", "clc", "clear", "close", "hold", "grid", "warning", "more",
        "pkg", "help", "doc", "addpath", "rmpath", "path", "load", "save",
        "diary", "echo", "axis", "shading", "colormap", "who", "whos",
        "type", "what", "which", "dbstop", "dbclear", "profile", "syms",
        "figure", "cd", "ls", "dir", "delete", "mkdir", "rmdir", "beep",
        "commandwindow", "workspace", "graphics_toolkit", "pause"
    };
    return c;
}

Analyseur::Analyseur(std::vector<Jeton> jetons, std::string origine,
                     std::vector<UniteCouverte>* releve)
    : j_(std::move(jetons)), origine_(std::move(origine)), releve_(releve) {}

unsigned Analyseur::relever(std::size_t debut, const std::string& fonction) {
    const Jeton& t = j_[debut];
    const unsigned cle = UniteCouverte::cleDe(t.ligne, t.colonne);
    if (!releve_) return cle;
    std::size_t fin = i_;
    while (fin > debut + 1 && (j_[fin - 1].genre == Genre::NouvelleLigne ||
                               j_[fin - 1].estOp(";") || j_[fin - 1].estOp(",")))
        --fin;
    // Au bout du texte, « avancer » reste sur le dernier jeton.
    const Jeton& dernier = j_[fin > debut ? fin - 1 : debut];
    releve_->push_back({cle, t.ligne, t.colonne, dernier.ligneFin, dernier.colonneFin, fonction,
                        dernier.ligneFin});
    return cle;
}

const Jeton& Analyseur::jeton(int k) const {
    std::size_t p = i_ + (std::size_t)k;
    if (p >= j_.size()) return j_.back();
    return j_[p];
}

bool Analyseur::fini() const { return jeton().genre == Genre::Fin; }

bool Analyseur::accepterOp(const char* s) {
    if (jeton().estOp(s)) { avancer(); return true; }
    return false;
}

bool Analyseur::accepterMot(const char* s) {
    if (jeton().estMot(s)) { avancer(); return true; }
    return false;
}

void Analyseur::exigerOp(const char* s) {
    if (!accepterOp(s))
        erreurSyntaxe(std::string("Expected '") + s + "' but found '" + jeton().texte + "'.");
}

// « properties », « methods », « events » et « enumeration » ne sont des
// mots du langage que dans un classdef : ailleurs ce sont des fonctions
// ordinaires — « properties(objet) » doit s'analyser comme un appel.
// Le lexeur ne les distingue donc pas, et c'est ici qu'on les reconnait.
bool Analyseur::motDeClasse(const char* s) const {
    return jeton().genre == Genre::Ident && jeton().texte == s;
}

bool Analyseur::motFin() const {
    const Jeton& t = jeton();
    if (t.genre != Genre::MotCle) return false;
    return t.texte == "end" || t.texte == "endif" || t.texte == "endfor" ||
           t.texte == "endwhile" || t.texte == "endfunction" ||
           t.texte == "endswitch" || t.texte == "end_try_catch" ||
           t.texte == "end_unwind_protect";
}

void Analyseur::exigerMotFin() {
    if (!motFin()) erreurSyntaxe("Expected 'end'.");
    avancer();
}

void Analyseur::sauterFinsLignes() {
    while (jeton().genre == Genre::NouvelleLigne) avancer();
}

void Analyseur::sauterSeparateurs() {
    while (jeton().genre == Genre::NouvelleLigne || jeton().estOp(";") || jeton().estOp(","))
        avancer();
}

void Analyseur::erreurSyntaxe(const std::string& msg) const {
    erreur("MATLAB:parseError",
           formater("Parse error near line %d of %s: %s", jeton().ligne,
                    origine_.empty() ? "input" : origine_.c_str(), msg.c_str()));
}

// --------------------------------------------------------------- unité

UniteCompilee compiler(const std::string& source, const std::string& origine,
                       std::vector<UniteCouverte>* releve) {
    Lexeur l(source);
    Analyseur a(l.analyser(), origine, releve);
    return a.analyserUnite();
}

NoeudPtr compilerBloc(const std::string& source, const std::string& origine) {
    Lexeur l(source);
    Analyseur a(l.analyser(), origine);
    return a.analyserBloc();
}

static std::string aideDeTete(const std::vector<Jeton>&) { return std::string(); }

UniteCompilee Analyseur::analyserUnite() {
    UniteCompilee u;
    sauterSeparateurs();
    if (jeton().estMot("classdef")) {
        // Un fichier de classe peut porter, après le bloc classdef, des
        // fonctions locales visibles depuis ses méthodes.
        while (!fini()) {
            sauterSeparateurs();
            if (fini()) break;
            if (jeton().estMot("classdef")) {
                u.classes.push_back(definitionClasse());
            } else if (jeton().estMot("function")) {
                u.fonctions.push_back(definitionFonction());
            } else {
                erreurSyntaxe("Only class definitions and local functions are allowed "
                              "in a classdef file.");
            }
        }
        return u;
    }
    fonctionsTerminees_ = detecterFonctionsTerminees();
    if (!jeton().estMot("function")) {
        u.script = bloc({"function"});
        if (u.script->enfants.empty()) u.script = nullptr;
        if (!importations_.empty())
            u.importations = std::make_shared<std::vector<std::string>>(importations_);
    }
    while (!fini()) {
        sauterSeparateurs();
        if (fini()) break;
        if (jeton().estMot("function")) {
            u.fonctions.push_back(definitionFonction());
        } else if (u.script) {
            // Du code apres une definition de fonction, dans un script :
            // MATLAB veut les fonctions locales a la fin du fichier, et le
            // dit. « Unexpected token 'x' at file level » ne designait rien.
            erreurSyntaxe("Function definitions in a script must appear at the end of "
                          "the file.");
        } else {
            erreurSyntaxe("Unexpected token '" + jeton().texte + "' at file level.");
        }
    }
    (void)aideDeTete;
    return u;
}

// Un fichier dont les fonctions sont fermées par « end » se reconnaît à un
// « end » qui ne ferme aucun bloc de contrôle : c'est celui de la fonction.
// Les « end » d'indexation, entre parenthèses ou crochets, sont ignorés.
bool Analyseur::detecterFonctionsTerminees() const {
    // « arguments » n'est pas un mot réservé : seul, en tête de ligne, il
    // ouvre un bloc.
    auto blocArguments = [&](std::size_t k) {
        if (j_[k].genre != Genre::Ident || j_[k].texte != "arguments" || k == 0 ||
            j_[k - 1].genre != Genre::NouvelleLigne || k + 1 >= j_.size())
            return false;
        if (j_[k + 1].genre == Genre::NouvelleLigne) return true;
        return j_[k + 1].estOp("(") && k + 2 < j_.size() &&
               (j_[k + 2].texte == "Input" || j_[k + 2].texte == "Output" ||
                j_[k + 2].texte == "Repeating");
    };
    static const std::set<std::string> ouvrants = {
        "if", "for", "parfor", "while", "switch", "try", "spmd", "do",
        "unwind_protect", "classdef", "methods", "properties", "events",
        "enumeration"};
    int profondeur = 0;
    int crochets = 0;
    bool vuFonction = false;
    for (std::size_t k = 0; k < j_.size(); ++k) {
        const Jeton& t = j_[k];
        if (t.genre == Genre::Operateur) {
            if (t.texte == "(" || t.texte == "[" || t.texte == "{") ++crochets;
            else if (t.texte == ")" || t.texte == "]" || t.texte == "}") --crochets;
            continue;
        }
        if (crochets > 0) continue;
        if (vuFonction && blocArguments(k)) { ++profondeur; continue; }
        if (t.genre != Genre::MotCle) continue;
        if (t.texte == "function") { vuFonction = true; continue; }
        if (ouvrants.count(t.texte)) { ++profondeur; continue; }
        if (t.texte == "end" || t.texte.rfind("end", 0) == 0) {
            if (profondeur > 0) --profondeur;
            else if (vuFonction) return true;
        }
    }
    return false;
}

NoeudPtr Analyseur::analyserBloc() { return bloc({}); }

NoeudPtr Analyseur::bloc(const std::vector<std::string>& fins) {
    auto b = Noeud::creer(TypeN::Bloc);
    for (;;) {
        sauterSeparateurs();
        if (fini()) break;
        if (motFin()) break;
        const Jeton& t = jeton();
        if (t.genre == Genre::MotCle) {
            bool stop = false;
            for (const auto& f : fins)
                if (t.texte == f) stop = true;
            if (t.texte == "elseif" || t.texte == "else" || t.texte == "case" ||
                t.texte == "otherwise" || t.texte == "catch" || t.texte == "until" ||
                t.texte == "unwind_protect_cleanup")
                stop = true;
            if (stop) break;
        }
        const std::size_t debut = i_;
        NoeudPtr n = instruction();
        // Une instruction de contrôle se relève elle-même, sans son corps.
        if (!n->unite && n->type != TypeN::Bloc && n->type != TypeN::Rien)
            n->unite = relever(debut);
        b->enfants.push_back(std::move(n));
    }
    return b;
}

void Analyseur::terminer(NoeudPtr n) {
    // Le point-virgule éteint l'affichage ; la virgule et le retour à la
    // ligne le laissent.
    if (jeton().estOp(";")) {
        n->afficher = false;
        avancer();
        while (jeton().estOp(";")) avancer();
    } else if (jeton().estOp(",")) {
        n->afficher = true;
        avancer();
    } else if (jeton().genre == Genre::NouvelleLigne) {
        n->afficher = true;
        avancer();
    } else if (fini() || motFin() || jeton().genre == Genre::MotCle) {
        n->afficher = true;
    } else {
        erreurSyntaxe("Unexpected token '" + jeton().texte + "'.");
    }
}

bool Analyseur::ressembleCommande() const {
    const Jeton& t = jeton();
    if (t.genre != Genre::Ident) return false;
    // Une variable ne se commande pas : « x -1 » est une soustraction.
    const Jeton& s = jeton(1);
    if (!s.espaceAvant) return false;
    const bool variable = variablesVues_.count(t.texte) != 0;
    if (variable && !commandesConnues().count(t.texte)) return false;

    // Un mot-cle en argument reste un mot : « dbstop if error » et
    // « warning off all » sont des commandes, pas des « if » ni des
    // « for ». Le premier jeton, lui, ne peut pas etre un mot-cle : il a
    // deja fallu que ce soit un identifiant.
    if (s.genre == Genre::Ident || s.genre == Genre::Nombre || s.genre == Genre::MotCle) {
        // Deux mots de suite ne se lisent pas autrement, quoi qu'il vienne
        // après : « strcmp class(A) int8 », « codegen f -args {0} ». La page
        // « Choose Command Syntax or Function Syntax » ne regarde que ce qui
        // suit le premier. « a b = 3 » reste une affectation mal écrite.
        return !jeton(2).estOp("=");
    }
    // « commande 'texte' » : le lexeur a pris l'apostrophe pour une
    // transposition, faute de savoir que « commande » n'est pas une
    // variable. Ici on le sait : elle ouvre une chaîne.
    if (s.genre == Genre::Litteral || s.genre == Genre::LitteralChaine) return true;
    if (s.genre == Genre::Operateur && s.texte == "'") return true;
    // « f -option », « f +x », « f ~x » : l'opérateur collé au mot qui suit
    // fait partie de l'argument. Avec une espace de part et d'autre, c'est
    // une opération.
    //
    // « / » et « \ » sont là pour les chemins : « addpath /usr/local/lib »
    // et « cd \serveur\part » sont des commandes, et un chemin absolu ne
    // s'écrit pas autrement. Le risque de confusion avec une division est
    // écarté plus haut : un nom déjà vu comme variable ne se commande pas.
    if (s.genre == Genre::Operateur && !s.espaceApres &&
        (s.texte == "-" || s.texte == "+" || s.texte == "~" || s.texte == "@" ||
         s.texte == "/" || s.texte == "\\"))
        return true;
    if (variable || s.genre != Genre::Operateur) return false;
    // « Space after an identifier, but not after a potential operator,
    // implies a function call using command syntax » : « ls ./d » appelle
    // ls('./d') (page « Choose Command Syntax or Function Syntax »). Il en
    // va de même de tout opérateur, sauf ceux qui affectent.
    static const std::set<std::string> operateurs = {
        ".*", "./", ".\\", ".^", "*", "^", "==", "~=", "<", ">", "<=", ">=",
        "&", "|", "&&", "||", ":", "--"};
    const Jeton& u = jeton(2);
    const bool dernier = u.genre == Genre::NouvelleLigne || u.genre == Genre::Fin ||
                         u.estOp(";") || u.estOp(",");
    // « cd . », « cd .. », « who * » : le signe est le mot entier.
    if (dernier) return s.texte == "." || s.texte == "*";
    return s.texte == "." ? !s.espaceApres : operateurs.count(s.texte) != 0 && !s.espaceApres;
}

// Retient un nom affecté. Seul le nom compte : « a(3) = 1 » fait de « a »
// une variable tout autant que « a = 1 ».
void Analyseur::noterVariable(const NoeudPtr& cible) {
    if (!cible) return;
    if (cible->type == TypeN::Ident) {
        variablesVues_.insert(cible->texte);
        return;
    }
    if (cible->type == TypeN::Acces && !cible->enfants.empty())
        noterVariable(cible->enfants[0]);
}

// « paquet.f », « paquet.sous.* » : des identifiants séparés par des points,
// le dernier pouvant être une étoile.
bool importationValide(const std::string& nom) {
    bool point = false, debut = true;
    for (std::size_t k = 0; k < nom.size(); ++k) {
        const unsigned char c = (unsigned char)nom[k];
        if (c == '.') {
            if (debut) return false;
            point = debut = true;
        } else if (c == '*') {
            return point && debut && k + 1 == nom.size();
        } else if (std::isalpha(c) || (!debut && (std::isdigit(c) || c == '_'))) {
            debut = false;
        } else {
            return false;
        }
    }
    return point && !debut;
}

NoeudPtr Analyseur::instructionCommande() {
    auto n = Noeud::creer(TypeN::Commande);
    n->ligne = jeton().ligne;
    n->texte = jeton().texte;
    avancer();

    // Les arguments d'une commande ne sont pas des expressions : ce sont
    // des mots, découpés sur les espaces, où l'apostrophe groupe. On
    // reconstitue donc le texte de la ligne à partir des jetons, puis on le
    // découpe soi-même — c'est ce que fait MATLAB, et c'est la seule façon
    // d'accepter « f 'un texte' », que le lexeur découpe en apostrophe de
    // transposition suivie de deux identifiants.
    //
    // Un groupe entre parenthèses, crochets ou accolades passe tel qu'il est
    // écrit : les virgules, les blancs et les apostrophes en font partie.
    // « codegen foo2 -args {0, ones(3,5)} » et « codegen f -args
    // {0,coder.typeof('a')} » sont des exemples des pages de MATLAB Coder.
    std::vector<std::size_t> ouverts;
    std::set<std::size_t> fermants, ouvrants;   // ceux qui ont leur pendant
    for (std::size_t k = i_; k < j_.size() && j_[k].genre != Genre::NouvelleLigne; ++k) {
        if (j_[k].genre != Genre::Operateur) continue;
        const std::string& s = j_[k].texte;
        if (ouverts.empty() && (s == "," || s == ";")) break;   // la commande finit là
        if (s == "(" || s == "[" || s == "{") {
            ouverts.push_back(k);
        } else if ((s == ")" || s == "]" || s == "}") && !ouverts.empty()) {
            ouvrants.insert(ouverts.back());
            fermants.insert(k);
            ouverts.pop_back();
        }
    }
    std::string ligne;
    std::string brut;   // « x » sous chaque caractère d'un groupe
    int groupes = 0;
    bool premier = true;
    for (; !fini() && jeton().genre != Genre::NouvelleLigne; avancer()) {
        const Jeton& t = jeton();
        if (!groupes && (t.estOp(";") || t.estOp(","))) break;
        if (!premier && t.espaceAvant) ligne += ' ';
        premier = false;
        brut.resize(ligne.size(), groupes ? 'x' : ' ');
        if (ouvrants.count(i_)) ++groupes;
        const bool dansGroupe = groupes > 0;
        if (fermants.count(i_)) --groupes;
        // Un littéral que le lexeur a su reconnaître a perdu ses
        // apostrophes : on les lui rend, pour que le découpage qui suit le
        // traite comme les autres.
        // Les guillemets, eux, restent : « disp "string" » vaut
        // disp('"string"') (page « Choose Command Syntax or Function Syntax »).
        if (dansGroupe && (t.genre == Genre::Litteral || t.genre == Genre::LitteralChaine)) {
            const char guillemet = t.genre == Genre::LitteralChaine ? '"' : '\'';
            ligne += guillemet;
            for (char c : t.texte) {
                ligne += c;
                if (c == guillemet) ligne += c;
            }
            ligne += guillemet;
        } else if (t.genre == Genre::Litteral || t.genre == Genre::LitteralChaine) {
            const char* guillemet = t.genre == Genre::LitteralChaine ? "\"" : "";
            ligne += '\'';
            ligne += guillemet;
            for (char c : t.texte) {
                ligne += c;
                if (c == '\'') ligne += c;
            }
            ligne += guillemet;
            ligne += '\'';
        } else {
            ligne += t.texte;
        }
        brut.resize(ligne.size(), dansGroupe ? 'x' : ' ');
    }

    std::string mot;
    bool dansMot = false;
    for (std::size_t k = 0; k < ligne.size(); ++k) {
        char c = ligne[k];
        if (brut[k] == 'x') {
            dansMot = true;
            mot += c;
            continue;
        }
        if (c == ' ' || c == '\t') {
            if (dansMot) { n->noms.push_back(mot); mot.clear(); dansMot = false; }
            continue;
        }
        dansMot = true;
        if (c != '\'') { mot += c; continue; }
        // Une apostrophe ouvre un groupe : tout y entre tel quel jusqu'à la
        // suivante, et « '' » y désigne une apostrophe.
        ++k;
        while (k < ligne.size()) {
            if (ligne[k] == '\'') {
                if (k + 1 < ligne.size() && ligne[k + 1] == '\'') { mot += '\''; k += 2; continue; }
                break;
            }
            mot += ligne[k];
            ++k;
        }
    }
    if (dansMot) n->noms.push_back(mot);
    terminer(n);
    // « import » vaut pour toute la fonction : elle se note à la lecture.
    if (n->texte == "import")
        for (const std::string& nom : n->noms)
            if (importationValide(nom)) importations_.push_back(nom);
    return n;
}

NoeudPtr Analyseur::instruction() {
    Descente garde(*this);
    const Jeton& t = jeton();
    if (t.genre == Genre::MotCle) {
        if (t.texte == "if") return instructionSi();
        if (t.texte == "for") return instructionPour(false);
        if (t.texte == "parfor") return instructionPour(true);
        if (t.texte == "while") return instructionTantQue();
        if (t.texte == "do") return instructionFaire();
        if (t.texte == "switch") return instructionChoix();
        if (t.texte == "try" || t.texte == "unwind_protect") return instructionEssayer();
        if (t.texte == "break") return instructionSimple(TypeN::Rupture);
        if (t.texte == "continue") return instructionSimple(TypeN::Continuer);
        if (t.texte == "return") return instructionSimple(TypeN::Retour);
        if (t.texte == "global") return instructionDeclaration(TypeN::Global);
        if (t.texte == "persistent") return instructionDeclaration(TypeN::Persistant);
        if (t.texte == "spmd") {
            avancer();
            // spmd (n) : le nombre de travailleurs demandé est accepté puis
            // ignoré ; c'est la taille du pool qui décide.
            if (accepterOp("(")) {
                expression();
                exigerOp(")");
            }
            auto corps = bloc({});
            exigerMotFin();
            corps->texte = "spmd";
            return corps;
        }
        erreurSyntaxe("Unexpected keyword '" + t.texte + "'.");
    }
    // « arguments » n'est pas un mot réservé : c'est un bloc seulement en
    // tête de fonction, suivi d'un retour à la ligne. Ailleurs, c'est un
    // nom de variable comme un autre.
    if (debutBlocArguments() && !variablesVues_.count("arguments"))
        erreurSyntaxe("An arguments block must come before any executable code in the "
                      "function.");
    if (ressembleCommande()) return commandeOuOperation();

    // « obj@Parent(args) » : l'appel au constructeur du parent, qui n'est
    // ni une expression ni une affectation ordinaire. On le reecrit en
    // « obj = matlibre_heriter(obj, 'Parent', args) » : le constructeur du
    // parent s'exécute sur l'objet en cours de construction lui-même.
    // Le parent peut être celui d'un paquet : « obj@geo.Point(x, y) ».
    auto nomPuisParenthese = [&]() {
        std::size_t k = 3;
        while (jeton(k).estOp(".") && jeton(k + 1).genre == Genre::Ident) k += 2;
        return jeton(k).estOp("(");
    };
    // « obj = obj@Parent(args) », la forme des pages de MathWorks, dit la
    // même chose.
    if (t.genre == Genre::Ident && jeton(1).estOp("=") && jeton(2).genre == Genre::Ident &&
        jeton(2).texte == t.texte && t.texte != nomFonction_ && jeton(3).estOp("@") &&
        !jeton(3).espaceAvant && jeton(4).genre == Genre::Ident) {
        avancer();
        avancer();
        return instruction();
    }
    if (t.genre == Genre::Ident && t.texte != nomFonction_ && jeton(1).estOp("@") &&
        !jeton(1).espaceAvant && jeton(2).genre == Genre::Ident && nomPuisParenthese()) {
        int ligneParent = t.ligne;
        std::string nomObjet = t.texte;
        avancer();   // l'objet
        avancer();   // @
        std::string nomParent = jeton().texte;
        avancer();   // le parent
        while (jeton().estOp(".") && jeton(1).genre == Genre::Ident) {
            avancer();
            nomParent += "." + jeton().texte;
            avancer();
        }
        auto appel = Noeud::creer(TypeN::Acces);
        appel->ligne = ligneParent;
        auto cible = Noeud::creer(TypeN::Ident);
        cible->texte = "matlibre_heriter";
        cible->ligne = ligneParent;
        appel->enfants = {cible};
        ElementAcces element;
        element.genre = '(';
        auto premier = Noeud::creer(TypeN::Ident);
        premier->texte = nomObjet;
        premier->ligne = ligneParent;
        auto nom = Noeud::creer(TypeN::Litteral);
        nom->texte = nomParent;
        nom->ligne = ligneParent;
        element.args = {premier, nom};
        exigerOp("(");
        if (!jeton().estOp(")")) {
            for (;;) {
                element.args.push_back(expression());
                if (!accepterOp(",")) break;
            }
        }
        exigerOp(")");
        appel->acces = {element};
        auto affectation = Noeud::creer(TypeN::Affectation);
        affectation->ligne = ligneParent;
        auto gaucheParent = Noeud::creer(TypeN::Ident);
        gaucheParent->texte = nomObjet;
        gaucheParent->ligne = ligneParent;
        affectation->cibles = {gaucheParent};
        affectation->enfants = {appel};
        noterVariable(gaucheParent);
        terminer(affectation);
        return affectation;
    }

    return affectationOuExpression();
}

// « a -b », « a ./b » : un appel en syntaxe commande si a est une fonction,
// une opération si c'est une variable. « MATLAB uses syntactic rules, the
// current workspace, and path » pour trancher : l'espace de travail n'est
// connu qu'à l'exécution — un script y trouve les variables de l'appelant.
// Le nœud porte donc les deux lectures, et l'interpréteur choisit.
NoeudPtr Analyseur::commandeOuOperation() {
    const bool operateur = jeton(1).genre == Genre::Operateur && jeton(1).texte != "'";
    if (!operateur || (variablesVues_.count(jeton().texte) == 0 &&
                       (jeton(1).texte == "-" || jeton(1).texte == "+") &&
                       commandesConnues().count(jeton().texte)))
        return instructionCommande();
    const std::size_t depart = i_;
    const auto variables = variablesVues_;
    NoeudPtr operation;
    try {
        operation = affectationOuExpression();
    } catch (const ErreurMatlab&) {
        // « ls ../d », « cd .. » : aucune autre lecture que la commande.
        operation = nullptr;
    }
    // « An equal sign implies assignment » : « s .champ = 3 » affecte.
    if (operation && operation->type == TypeN::Affectation) return operation;
    i_ = depart;
    variablesVues_ = variables;
    NoeudPtr commande = instructionCommande();
    if (operation) {
        // sans ligne à elle : elle ne se compte ni ne s'arrête deux fois
        operation->ligne = 0;
        commande->enfants.push_back(operation);
    }
    return commande;
}

NoeudPtr Analyseur::affectationOuExpression() {
    int ligne = jeton().ligne;
    NoeudPtr gauche = expression();

    static const char* composes[] = {"+=", "-=", "*=", "/=", "^=", nullptr};
    for (int k = 0; composes[k]; ++k) {
        if (jeton().estOp(composes[k])) {
            std::string op(1, composes[k][0]);
            avancer();
            auto droite = expression();
            auto bin = Noeud::creer(TypeN::OpBinaire);
            bin->texte = op;
            bin->enfants = {gauche, droite};
            bin->marquerDirect();
            auto n = Noeud::creer(TypeN::Affectation);
            n->ligne = ligne;
            n->cibles = {gauche};
            n->enfants = {bin};
            noterVariable(gauche);
            terminer(n);
            return n;
        }
    }
    if (jeton().estOp("++") || jeton().estOp("--")) {
        std::string op(1, jeton().texte[0]);
        avancer();
        auto bin = Noeud::creer(TypeN::OpBinaire);
        bin->texte = op;
        auto un = Noeud::creer(TypeN::Nombre);
        un->nombre = 1;
        bin->enfants = {gauche, un};
        bin->marquerDirect();
        auto n = Noeud::creer(TypeN::Affectation);
        n->ligne = ligne;
        n->cibles = {gauche};
        n->enfants = {bin};
        noterVariable(gauche);
        terminer(n);
        return n;
    }

    if (jeton().estOp("=")) {
        avancer();
        auto valeur = expression();
        auto n = Noeud::creer(TypeN::Affectation);
        n->ligne = ligne;
        if (gauche->type == TypeN::Matrice) {
            for (auto& rangee : gauche->rangees)
                for (auto& e : rangee) n->cibles.push_back(e);
            n->drapeau = true;   // des cibles entre crochets
        } else {
            n->cibles = {gauche};
        }
        for (auto& c : n->cibles) {
            if (c->type != TypeN::Ident && c->type != TypeN::Acces)
                erreurSyntaxe("Invalid assignment target.");
            noterVariable(c);
        }
        n->enfants = {valeur};
        terminer(n);
        return n;
    }

    auto n = Noeud::creer(TypeN::Expression);
    n->ligne = ligne;
    n->enfants = {gauche};
    terminer(n);
    return n;
}

NoeudPtr Analyseur::instructionSimple(TypeN t) {
    auto n = Noeud::creer(t);
    n->ligne = jeton().ligne;
    avancer();
    terminer(n);
    n->afficher = false;
    return n;
}

NoeudPtr Analyseur::instructionDeclaration(TypeN t) {
    auto n = Noeud::creer(t);
    n->ligne = jeton().ligne;
    avancer();
    while (jeton().genre == Genre::Ident) {
        n->noms.push_back(jeton().texte);
        avancer();
        if (jeton().estOp("=")) {  // persistent n = 0
            avancer();
            n->enfants.push_back(expression());
        } else {
            n->enfants.push_back(nullptr);
        }
        if (jeton().estOp(",")) avancer();
    }
    terminer(n);
    n->afficher = false;
    return n;
}

NoeudPtr Analyseur::instructionSi() {
    auto n = Noeud::creer(TypeN::Si);
    std::size_t debut = i_;
    n->ligne = jeton().ligne;
    avancer();
    n->enfants.push_back(expression());
    n->unite = relever(debut);
    n->enfants.push_back(bloc({"elseif", "else"}));
    while (jeton().estMot("elseif")) {
        debut = i_;
        avancer();
        n->enfants.push_back(expression());
        n->enfants.back()->unite = relever(debut);
        n->enfants.push_back(bloc({"elseif", "else"}));
    }
    if (accepterMot("else")) {
        n->drapeau = true;
        n->enfants.push_back(bloc({}));
    }
    exigerMotFin();
    return n;
}

NoeudPtr Analyseur::instructionPour(bool parallele) {
    auto n = Noeud::creer(TypeN::Pour);
    const std::size_t debut = i_;
    n->ligne = jeton().ligne;
    n->drapeau = parallele;
    avancer();
    bool paren = accepterOp("(");
    auto cible = postfixe();
    if (cible->type != TypeN::Ident && cible->type != TypeN::Acces)
        erreurSyntaxe("Invalid loop variable.");
    noterVariable(cible);
    exigerOp("=");
    auto plageExpr = expression();
    if (paren) {
        if (jeton().estOp(",")) {  // parfor (i = 1:n, M)
            avancer();
            expression();
        }
        exigerOp(")");
    }
    n->unite = relever(debut);
    n->cibles = {cible};
    n->enfants = {plageExpr, bloc({})};
    exigerMotFin();
    return n;
}

NoeudPtr Analyseur::instructionTantQue() {
    auto n = Noeud::creer(TypeN::TantQue);
    const std::size_t debut = i_;
    n->ligne = jeton().ligne;
    avancer();
    n->enfants.push_back(expression());
    n->unite = relever(debut);
    n->enfants.push_back(bloc({}));
    exigerMotFin();
    return n;
}

NoeudPtr Analyseur::instructionFaire() {
    auto n = Noeud::creer(TypeN::FaireJusqua);
    const std::size_t debut = i_;
    n->ligne = jeton().ligne;
    avancer();
    n->unite = relever(debut);
    n->enfants.push_back(bloc({"until"}));
    if (!accepterMot("until")) erreurSyntaxe("Expected 'until'.");
    n->enfants.push_back(expression());
    return n;
}

NoeudPtr Analyseur::instructionChoix() {
    auto n = Noeud::creer(TypeN::Choix);
    std::size_t debut = i_;
    n->ligne = jeton().ligne;
    avancer();
    n->enfants.push_back(expression());
    n->unite = relever(debut);
    sauterSeparateurs();
    while (jeton().estMot("case")) {
        debut = i_;
        avancer();
        n->enfants.push_back(expression());
        n->enfants.back()->unite = relever(debut);
        n->enfants.push_back(bloc({"case", "otherwise"}));
    }
    if (accepterMot("otherwise")) {
        n->drapeau = true;
        n->enfants.push_back(bloc({"case"}));
    }
    exigerMotFin();
    return n;
}

NoeudPtr Analyseur::instructionEssayer() {
    auto n = Noeud::creer(TypeN::Essayer);
    std::size_t debut = i_;
    n->ligne = jeton().ligne;
    avancer();
    n->unite = relever(debut);
    n->enfants.push_back(bloc({"catch", "unwind_protect_cleanup"}));
    debut = i_;
    if (accepterMot("catch")) {
        if (jeton().genre == Genre::Ident &&
            (jeton(1).genre == Genre::NouvelleLigne || jeton(1).estOp(";") ||
             jeton(1).estOp(","))) {
            n->texte = jeton().texte;
            avancer();
        }
        const unsigned unite = relever(debut);
        n->enfants.push_back(bloc({}));
        n->enfants.back()->unite = unite;
    } else if (accepterMot("unwind_protect_cleanup")) {
        n->drapeau = true;  // le bloc de nettoyage tourne toujours
        n->enfants.push_back(bloc({}));
    } else {
        n->enfants.push_back(Noeud::creer(TypeN::Bloc));
    }
    exigerMotFin();
    return n;
}

// --------------------------------------------------- blocs « arguments »

bool Analyseur::debutBlocArguments() const {
    const Jeton& t = jeton();
    if (t.genre != Genre::Ident || t.texte != "arguments") return false;
    if (jeton(1).genre == Genre::NouvelleLigne || jeton(1).estOp(";")) return true;
    if (!jeton(1).estOp("(")) return false;
    const std::string& a = jeton(2).texte;
    return jeton(2).genre == Genre::Ident && (a == "Input" || a == "Output" || a == "Repeating") &&
           (jeton(3).estOp(")") || jeton(3).estOp(","));
}

// « (1,:) double {mustBePositive, mustBeLessThan(x,5)} = 3 » : chaque partie
// est facultative, dans cet ordre. VALEUR est ce que lisent les validateurs
// écrits par leur seul nom : « mustBePositive » vaut « mustBePositive(x) ».
void Analyseur::suiteDeclaration(Declaration& d, const NoeudPtr& valeur) {
    auto finDeLigne = [&] {
        return fini() || jeton().genre == Genre::NouvelleLigne || jeton().estOp(";") ||
               jeton().estOp(",");
    };
    if (accepterOp("(")) {
        d.aTaille = true;
        for (;;) {
            if (accepterOp(":")) d.taille.push_back(-1);
            else if (jeton().genre == Genre::Nombre && jeton().nombre >= 0 &&
                     jeton().nombre <= 2147483647.0 &&
                     jeton().nombre == std::floor(jeton().nombre)) {
                d.taille.push_back((int)jeton().nombre);
                avancer();
            } else {
                erreurSyntaxe("Size in the declaration of '" + d.nom +
                              "' must be made of nonnegative integers and colons.");
            }
            if (!accepterOp(",")) break;
        }
        exigerOp(")");
        if (d.taille.size() < 2)
            erreurSyntaxe("Size in the declaration of '" + d.nom +
                          "' must have at least two dimensions.");
    }
    if (jeton().genre == Genre::Ident) {
        d.classe = jeton().texte;
        avancer();
        while (jeton().estOp(".") && jeton(1).genre == Genre::Ident) {
            avancer();
            d.classe += "." + jeton().texte;
            avancer();
        }
    }
    if (accepterOp("{")) {
        const int tableau = dansTableau_;
        dansTableau_ = 0;
        for (;;) {
            sauterFinsLignes();
            if (accepterOp("}")) break;
            if (jeton().genre != Genre::Ident)
                erreurSyntaxe("Expected the name of a validation function.");
            NoeudPtr v = postfixe();
            const bool appel = v->type == TypeN::Acces && !v->acces.empty() &&
                               v->acces.back().genre == '(';
            if (!appel) {
                if (v->type != TypeN::Acces) {
                    auto a = Noeud::creer(TypeN::Acces);
                    a->enfants = {v};
                    a->ligne = v->ligne;
                    v = a;
                }
                ElementAcces parenthese;
                parenthese.genre = '(';
                parenthese.args = {valeur};
                v->acces.push_back(std::move(parenthese));
            }
            d.validateurs.push_back(v);
            sauterFinsLignes();
            if (accepterOp(",")) continue;
            exigerOp("}");
            break;
        }
        dansTableau_ = tableau;
    }
    if (accepterOp("=")) d.defaut = expression();
    if (!finDeLigne() && !motFin()) erreurSyntaxe("Unexpected token '" + jeton().texte + "'.");
}

void Analyseur::blocArguments(FonctionUtilisateur& f) {
    using Genre_ = ValidationFonction::Genre;
    avancer();   // « arguments »
    bool sortie = false, repete = false;
    if (accepterOp("(")) {
        for (;;) {
            const std::string a = jeton().texte;
            if (a == "Output") sortie = true;
            else if (a == "Repeating") repete = true;
            else if (a != "Input") erreurSyntaxe("Invalid attribute '" + a + "' for an arguments block.");
            avancer();
            if (!accepterOp(",")) break;
        }
        exigerOp(")");
    }
    if (!f.validation) f.validation = std::make_shared<ValidationFonction>();
    ValidationFonction& v = *f.validation;
    if (!sortie && !v.entreesDeclarees) {
        if (!v.sorties.empty())
            erreurSyntaxe("Input arguments blocks must come before output arguments blocks.");
        v.entreesDeclarees = true;
        v.entrees.resize(f.entrees.size());
    }
    // La place d'un nom dans la signature ; un « ~ » prend le premier « ~ »
    // qui n'est pas encore déclaré.
    auto placeDe = [&](const std::string& nom) {
        for (std::size_t k = 0; k < f.entrees.size(); ++k)
            if (f.entrees[k] == nom && (nom != "~" || v.entrees[k].genre == Genre_::Libre))
                return k;
        erreurSyntaxe("Argument '" + nom + "' in the arguments block is not in the signature of "
                      "function '" + f.nom + "'.");
    };
    // Requis, facultatifs, répétés, puis nom-valeur : dans cet ordre.
    auto exigerOrdre = [&](std::size_t place, Genre_ genre, const std::string& nom) {
        if (v.entrees[place].genre != Genre_::Libre)
            erreurSyntaxe("Argument '" + nom + "' is declared more than once.");
        for (std::size_t k = 0; k < v.entrees.size(); ++k) {
            const Genre_ g = v.entrees[k].genre;
            if (g == Genre_::Libre) continue;
            if ((k < place && g > genre) || (k > place && g < genre))
                erreurSyntaxe("Argument '" + nom + "': required positional arguments must come "
                              "first, then optional, repeating and name-value arguments.");
        }
        v.entrees[place].genre = genre;
    };
    for (;;) {
        sauterSeparateurs();
        if (fini() || motFin()) break;
        Declaration d;
        if (accepterOp("~")) {
            if (sortie) erreurSyntaxe("Invalid output argument declaration.");
            v.entrees[placeDe("~")].genre = Genre_::Requis;
            continue;
        }
        if (jeton().genre != Genre::Ident) erreurSyntaxe("Expected an argument name.");
        const int ligne = jeton().ligne;
        d.nom = jeton().texte;
        avancer();
        auto valeur = Noeud::creer(TypeN::Ident);
        valeur->texte = d.nom;
        valeur->ligne = ligne;
        if (!sortie && jeton().estOp(".")) {
            avancer();
            const std::string structure = d.nom;
            const std::size_t place = placeDe(structure);
            if (repete) erreurSyntaxe("Name-value arguments cannot be repeating.");
            if (v.entrees[place].genre != Genre_::Structure)
                exigerOrdre(place, Genre_::Structure, structure);
            // « opts.?Classe » : les propriétés publiques d'une classe.
            if (accepterOp("?")) {
                if (!v.classeOptions.empty())
                    erreurSyntaxe("Name-value arguments can be taken from one class only.");
                while (jeton().genre == Genre::Ident) {
                    v.classeOptions += jeton().texte;
                    avancer();
                    if (!jeton().estOp(".") || jeton(1).genre != Genre::Ident) break;
                    avancer();
                    v.classeOptions += ".";
                }
                if (v.classeOptions.empty()) erreurSyntaxe("Expected a class name after '?'.");
                v.structureClasse = structure;
                continue;
            }
            if (jeton().genre != Genre::Ident) erreurSyntaxe("Expected an option name.");
            d.structure = structure;
            d.nom = jeton().texte;
            avancer();
            for (const auto& o : v.options)
                if (o.nom == d.nom)
                    erreurSyntaxe("Argument '" + d.nom + "' is declared more than once.");
            auto champ = Noeud::creer(TypeN::Acces);
            champ->enfants = {valeur};
            champ->ligne = ligne;
            ElementAcces e;
            e.genre = '.';
            e.nom = d.nom;
            champ->acces.push_back(e);
            suiteDeclaration(d, champ);
            v.options.push_back(std::move(d));
            continue;
        }
        suiteDeclaration(d, valeur);
        if (sortie) {
            if (d.defaut) erreurSyntaxe("Output arguments cannot have default values.");
            if (std::find(f.sorties.begin(), f.sorties.end(), d.nom) == f.sorties.end())
                erreurSyntaxe("Argument '" + d.nom + "' in the arguments block is not an output "
                              "of function '" + f.nom + "'.");
            if (!v.sorties.emplace(d.nom, d).second)
                erreurSyntaxe("Argument '" + d.nom + "' is declared more than once.");
            continue;
        }
        const std::size_t place = placeDe(d.nom);
        if (repete && d.defaut) erreurSyntaxe("Repeating arguments cannot have default values.");
        exigerOrdre(place, repete ? Genre_::Repete : d.defaut ? Genre_::Facultatif : Genre_::Requis,
                    d.nom);
        v.entrees[place].declaration = std::move(d);
    }
    exigerMotFin();
}

// ---------------------------------------------------------- fonctions

void Analyseur::enteteFonction(FonctionUtilisateur& fonction) {
    FonctionUtilisateur* f = &fonction;
    // Formes : function nom, function nom(a), function s = nom(a),
    //          function [s1,s2] = nom(a,b)
    std::size_t sauve = i_;
    if (jeton().estOp("[")) {
        avancer();
        while (!jeton().estOp("]") && !fini()) {
            if (jeton().genre == Genre::Ident) { f->sorties.push_back(jeton().texte); avancer(); }
            else if (jeton().estOp("~")) { f->sorties.push_back("~"); avancer(); }
            else if (jeton().estOp(",")) avancer();
            else erreurSyntaxe("Invalid output argument list.");
        }
        exigerOp("]");
        exigerOp("=");
    } else if (jeton().genre == Genre::Ident && jeton(1).estOp("=")) {
        f->sorties.push_back(jeton().texte);
        avancer();
        avancer();
    } else {
        i_ = sauve;
    }
    // « end » est un nom de méthode valide : c'est celle qu'appelle
    // l'interpréteur pour résoudre « end » dans un indice.
    bool nomValide = jeton().genre == Genre::Ident ||
                     (jeton().genre == Genre::MotCle && jeton().texte == "end");
    if (!nomValide) erreurSyntaxe("Expected a function name.");
    f->nom = jeton().texte;
    avancer();
    // « get.Propriete » et « set.Propriete » gardent leur nom complet : ce
    // sont les accesseurs d'une propriété dépendante.
    while (jeton().estOp(".") && jeton(1).genre == Genre::Ident) {
        avancer();
        f->nom += "." + jeton().texte;
        avancer();
    }
    if (accepterOp("(")) {
        while (!jeton().estOp(")") && !fini()) {
            if (jeton().genre == Genre::Ident) { f->entrees.push_back(jeton().texte); avancer(); }
            else if (jeton().estOp("~")) { f->entrees.push_back("~"); avancer(); }
            else if (jeton().estOp(",")) avancer();
            else erreurSyntaxe("Invalid input argument list.");
            if (jeton().estOp("=")) {  // valeur par défaut (extension Octave)
                avancer();
                expression();
            }
        }
        exigerOp(")");
    }
}

std::shared_ptr<FonctionUtilisateur> Analyseur::definitionFonction() {
    auto f = std::make_shared<FonctionUtilisateur>();
    const std::size_t debut = i_;
    f->ligne = jeton().ligne;
    avancer();  // « function »
    enteteFonction(*f);
    f->unite = relever(debut, f->nom);
    const std::size_t releve = releve_ ? releve_->size() - 1 : 0;
    std::string fonctionEnglobante = f->nom;
    nomFonction_.swap(fonctionEnglobante);
    // MATLAB analyse chaque fonction pour elle-meme : ses parametres sont
    // des variables, et les variables de la fonction precedente ne le sont
    // plus. Sans cette remise a zero, un nom affecte dans une fonction
    // empecherait la syntaxe commande dans la suivante.
    std::set<std::string> variablesEnglobantes;
    variablesEnglobantes.swap(variablesVues_);
    std::vector<std::string> importationsEnglobantes;
    importationsEnglobantes.swap(importations_);
    for (const auto& nom : f->entrees) variablesVues_.insert(nom);
    for (const auto& nom : f->sorties) variablesVues_.insert(nom);
    sauterSeparateurs();
    while (debutBlocArguments()) {
        blocArguments(*f);
        sauterSeparateurs();
    }
    f->corps = bloc({"function"});
    // Dans un fichier dont les fonctions sont fermées par « end », une
    // fonction écrite avant ce « end » est imbriquée : elle partage
    // l'espace de travail de celle qui l'entoure.
    // Le corps peut reprendre après une fonction imbriquée, comme MATLAB
    // l'admet : « function r = p(x), function y = aide(z) ... end,
    // r = aide(x); end ». Seules les fonctions imbriquées placées à la fin
    // étaient lues, et la suite tombait sur « Unexpected token at file
    // level ».
    if (fonctionsTerminees_) {
        for (;;) {
            sauterSeparateurs();
            if (jeton().estMot("function")) {
                auto sous = definitionFonction();
                sous->imbriquee = true;
                f->imbriquees[sous->nom] = sous;
                continue;
            }
            if (fini() || motFin() || f->imbriquees.empty()) break;
            NoeudPtr suite = bloc({"function"});
            if (suite->enfants.empty()) break;
            for (auto& n : suite->enfants) f->corps->enfants.push_back(n);
        }
    }
    // Un nom importé en toutes lettres ne peut être ni affecté, ni porté par
    // une fonction imbriquée (page « Upgrade Code for R2019b Changes To
    // Function Precedence Order »).
    for (const std::string& i : importations_) {
        const std::string nom = i.substr(i.rfind('.') + 1);
        if (variablesVues_.count(nom))
            erreurSyntaxe("'" + nom + "' is imported by this function and cannot be used as "
                          "a variable.");
        if (f->imbriquees.count(nom))
            erreurSyntaxe("'" + nom + "' is both imported by this function and the name of a "
                          "nested function.");
    }
    if (!importations_.empty())
        f->importations = std::make_shared<std::vector<std::string>>(importations_);
    importations_.swap(importationsEnglobantes);
    if (!f->imbriquees.empty()) f->variablesPropres = variablesVues_;
    for (const auto& kv : f->imbriquees) {
        const FonctionUtilisateur& sous = *kv.second;
        auto& noms = f->nomsDesImbriquees;
        nomsCites(sous.corps, noms);
        noms.insert(sous.nomsDesImbriquees.begin(), sous.nomsDesImbriquees.end());
        if (!sous.validation) continue;
        for (const auto& a : sous.validation->entrees) nomsCites(a.declaration.defaut, noms);
        for (const auto& o : sous.validation->options) nomsCites(o.defaut, noms);
    }
    if (motFin()) avancer();
    if (releve_) {
        std::size_t fin = std::max(i_, debut + 1);
        while (fin > debut + 1 && j_[fin - 1].genre == Genre::NouvelleLigne) --fin;
        (*releve_)[releve].ligneCorps = j_[fin - 1].ligneFin;
    }
    variablesVues_.swap(variablesEnglobantes);
    nomFonction_.swap(fonctionEnglobante);
    return f;
}

// « The method does not contain function or end keywords, only the
// function syntax (for example, [a,b] = myMethod(x,y)) » : la signature
// d'une méthode abstraite. Un « function » en tête est toléré.
std::shared_ptr<FonctionUtilisateur> Analyseur::signatureMethode() {
    auto f = std::make_shared<FonctionUtilisateur>();
    accepterMot("function");
    enteteFonction(*f);
    if (!fini() && !motFin() && jeton().genre != Genre::NouvelleLigne && !jeton().estOp(";") &&
        !jeton().estOp(","))
        erreurSyntaxe("Abstract methods must be declared by their signature only.");
    return f;
}

std::vector<Analyseur::AttributLu> Analyseur::attributs() {
    std::vector<AttributLu> lus;
    if (!accepterOp("(")) return lus;
    // Une valeur qu'on ne lit pas (« Description = 'x' », « TestTags =
    // {'Unit'} ») se saute jusqu'à la virgule ou la parenthèse fermante.
    // Une autre valeur est sautée ; on en garde les textes littéraux, ce
    // que lit matlab.unittest dans « TestTags = {'Unit', 'Fast'} ».
    auto sauterValeur = [&](std::vector<std::string>& textes) {
        int profondeur = 0;
        while (!fini()) {
            if (profondeur == 0 && (jeton().estOp(",") || jeton().estOp(")"))) return;
            if (jeton().estOp("(") || jeton().estOp("{") || jeton().estOp("[")) ++profondeur;
            if (jeton().estOp(")") || jeton().estOp("}") || jeton().estOp("]")) --profondeur;
            if (jeton().genre == Genre::Litteral || jeton().genre == Genre::LitteralChaine)
                textes.push_back(jeton().texte);
            avancer();
        }
    };
    // « ?A » ou « ?paquet.A » : un nom de classe.
    auto nomClasse = [&]() {
        exigerOp("?");
        if (jeton().genre != Genre::Ident) erreurSyntaxe("Expected a class name after '?'.");
        std::string nom = jeton().texte;
        avancer();
        while (jeton().estOp(".") && jeton(1).genre == Genre::Ident) {
            avancer();
            nom += "." + jeton().texte;
            avancer();
        }
        return nom;
    };
    for (;;) {
        while (jeton().genre == Genre::NouvelleLigne) avancer();
        if (accepterOp(")") || fini()) break;
        AttributLu a;
        if (accepterOp("~")) a.vrai = false;
        if (jeton().genre != Genre::Ident && jeton().genre != Genre::MotCle)
            erreurSyntaxe("Expected an attribute name.");
        a.nom = jeton().texte;
        avancer();
        if (accepterOp("=")) {
            if (a.nom == "SharedTestFixtures") {
                // Des objets à construire, non des textes : l'expression se
                // garde, et matlab.unittest l'évalue avant les tests.
                a.expression = expression();
                a.autreValeur = true;
                lus.push_back(a);
                if (!accepterOp(",")) {
                    while (jeton().genre == Genre::NouvelleLigne) avancer();
                    if (!jeton().estOp(")"))
                        erreurSyntaxe("Expected ',' or ')' in the attribute list.");
                }
                continue;
            }
            const Jeton& v = jeton();
            const bool texte = v.genre == Genre::Litteral || v.genre == Genre::LitteralChaine;
            if ((v.genre == Genre::Ident || texte) && (v.texte == "public" ||
                v.texte == "protected" || v.texte == "private" || v.texte == "immutable")) {
                a.aNiveau = true;
                a.niveau.genre = v.texte == "public"      ? Visibilite::Publique
                                 : v.texte == "protected" ? Visibilite::Protegee
                                 : v.texte == "private"   ? Visibilite::Privee
                                                          : Visibilite::Immuable;
                avancer();
            } else if (v.genre == Genre::Ident && (v.texte == "true" || v.texte == "false")) {
                a.vrai = v.texte == "true";
                avancer();
            } else if (v.genre == Genre::Nombre) {
                a.vrai = v.nombre != 0;
                a.nombre = v.nombre;
                avancer();
            } else if (v.estOp("?")) {
                a.aNiveau = true;
                a.niveau.genre = Visibilite::Liste;
                a.niveau.classes.push_back(nomClasse());
            } else if (v.estOp("{") && (jeton(1).estOp("?") || jeton(1).estOp("}"))) {
                avancer();
                a.aNiveau = true;
                a.niveau.genre = Visibilite::Liste;
                while (!fini() && !accepterOp("}")) {
                    if (accepterOp(",")) continue;
                    a.niveau.classes.push_back(nomClasse());
                }
            } else if ((v.genre == Genre::Ident || texte) &&
                       (a.nom == "Access" || a.nom == "GetAccess" || a.nom == "SetAccess")) {
                erreurSyntaxe("Invalid value '" + v.texte + "' for attribute '" + a.nom + "'.");
            } else {
                sauterValeur(a.textes);
                a.autreValeur = true;
            }
        }
        lus.push_back(a);
        if (!accepterOp(",")) {
            while (jeton().genre == Genre::NouvelleLigne) avancer();
            if (!jeton().estOp(")")) erreurSyntaxe("Expected ',' or ')' in the attribute list.");
        }
    }
    return lus;
}

std::shared_ptr<DefinitionClasse> Analyseur::definitionClasse() {
    auto c = std::make_shared<DefinitionClasse>();
    avancer();  // « classdef »
    for (const auto& a : attributs()) {
        if (a.nom == "Abstract") c->abstraite = a.vrai;
        if (a.nom == "Sealed") c->scellee = a.vrai;
        if (a.nom == "TestTags") c->marques = a.textes;
        if (a.nom == "SharedTestFixtures") c->fixationsPartagees = a.expression;
    }
    if (jeton().genre != Genre::Ident) erreurSyntaxe("Expected a class name.");
    c->nom = jeton().texte;
    avancer();
    if (accepterOp("<")) {
        for (;;) {
            if (jeton().genre != Genre::Ident) break;
            // Le nom entier du parent : « matlab.mixin.Copyable »,
            // « paquet.Base » — un paquet est une partie du nom.
            std::string parent = jeton().texte;
            avancer();
            while (jeton().estOp(".") && jeton(1).genre == Genre::Ident) {
                avancer();
                parent += "." + jeton().texte;
                avancer();
            }
            c->parents.push_back(parent);
            if (parent == "handle" || parent == "matlab.mixin.Copyable" ||
                parent == "matlab.mixin.SetGet" || parent == "matlab.mixin.SetGetExactNames" ||
                parent == "dynamicprops")
                c->poignee = true;
            if (!accepterOp("&")) break;
        }
    }
    sauterSeparateurs();
    while (!fini() && !motFin()) {
        if (motDeClasse("properties")) {
            avancer();
            // Les attributs du bloc valent pour chacune de ses propriétés ;
            // Access fixe la lecture et l'écriture, GetAccess et SetAccess
            // l'une ou l'autre, dans l'ordre où ils sont écrits.
            bool dependantes = false;
            bool constantes = false;
            AttributsPropriete attributsBloc;
            for (const auto& a : attributs()) {
                if (a.nom == "Dependent") dependantes = a.vrai;
                else if (a.nom == "Constant") constantes = a.vrai;
                else if (a.nom == "Hidden") attributsBloc.cachee = a.vrai;
                else if (a.nom == "Abstract") attributsBloc.abstraite = a.vrai;
                else if (a.nom == "SetObservable") attributsBloc.observable = a.vrai;
                else if (a.nom == "GetObservable") attributsBloc.observableLecture = a.vrai;
                else if (a.nom == "PartialMatchPriority") {
                    if (!(a.nombre >= 1 && a.nombre <= 1e9 && a.nombre == std::floor(a.nombre)))
                        erreurSyntaxe("The value of attribute 'PartialMatchPriority' must be a "
                                      "positive integer.");
                    attributsBloc.prioritePartielle = (int)a.nombre;
                }
                else if (a.nom == "TestParameter" || a.nom == "MethodSetupParameter" ||
                         a.nom == "ClassSetupParameter")
                    attributsBloc.parametreTest = a.vrai ? a.nom : std::string();
                else if (a.nom == "Access" || a.nom == "GetAccess" || a.nom == "SetAccess") {
                    if (!a.aNiveau) erreurSyntaxe("Invalid value for attribute '" + a.nom + "'.");
                    if (a.niveau.genre == Visibilite::Immuable && a.nom != "SetAccess")
                        erreurSyntaxe("Invalid value 'immutable' for attribute '" + a.nom + "'.");
                    if (a.nom != "SetAccess") attributsBloc.lecture = a.niveau;
                    if (a.nom != "GetAccess") attributsBloc.ecriture = a.niveau;
                }
            }
            attributsBloc.constante = constantes;
            sauterSeparateurs();
            while (!fini() && !motFin()) {
                if (jeton().genre != Genre::Ident) { avancer(); continue; }
                std::string nom = jeton().texte;
                avancer();
                auto valeur = Noeud::creer(TypeN::Ident);
                valeur->texte = nom;
                valeur->ligne = jeton().ligne;
                auto declaration = std::make_shared<Declaration>();
                declaration->nom = nom;
                suiteDeclaration(*declaration, valeur);
                if (declaration->contrainte()) c->validations[nom] = declaration;
                c->ordreDeclaration.push_back(nom);
                if (dependantes) c->dependantes.push_back(nom);
                else c->ordreProprietes.push_back(nom);
                if (constantes) c->constantes.push_back(nom);
                if (!attributsBloc.parDefaut()) c->attributsProprietes[nom] = attributsBloc;
                c->defauts[nom] = declaration->defaut;
                sauterSeparateurs();
            }
            exigerMotFin();
        } else if (motDeClasse("methods")) {
            avancer();
            bool statiques = false, abstraites = false;
            FonctionUtilisateur modele;   // les attributs du bloc
            for (const auto& a : attributs()) {
                if (a.nom == "Static") statiques = a.vrai;
                else if (a.nom == "Abstract") abstraites = a.vrai;
                else if (a.nom == "Hidden") modele.cachee = a.vrai;
                else if (a.nom == "Sealed") modele.scellee = a.vrai;
                else if (a.nom == "Access") {
                    if (!a.aNiveau || a.niveau.genre == Visibilite::Immuable)
                        erreurSyntaxe("Invalid value for attribute 'Access'.");
                    modele.acces = a.niveau;
                } else if (a.nom == "TestTags") {
                    modele.marques = a.textes;
                } else if (a.nom == "ParameterCombination") {
                    modele.combinaison = a.textes.empty() ? std::string() : a.textes[0];
                } else if (a.vrai && !a.aNiveau && !a.autreValeur) {
                    modele.etiquettes.push_back(a.nom);
                }
            }
            auto poser = [&](FonctionUtilisateur& f) {
                f.acces = modele.acces;
                f.cachee = modele.cachee;
                f.scellee = modele.scellee;
                f.etiquettes = modele.etiquettes;
                f.marques = modele.marques;
                f.combinaison = modele.combinaison;
                if (statiques) c->statiques.push_back(f.nom);
                c->ordreMethodes.push_back(f.nom);
            };
            sauterSeparateurs();
            if (abstraites) {
                while (!fini() && !motFin()) {
                    auto f = signatureMethode();
                    poser(*f);
                    c->methodesAbstraites[f->nom] = f;
                    sauterSeparateurs();
                }
            } else {
                while (!fini() && jeton().estMot("function")) {
                    auto f = definitionFonction();
                    poser(*f);
                    c->methodes[f->nom] = f;
                    sauterSeparateurs();
                }
            }
            exigerMotFin();
        } else if (motDeClasse("events")) {
            avancer();
            attributs();   // ListenAccess, NotifyAccess... : lus, pas des noms d'événements
            sauterSeparateurs();
            while (!fini() && !motFin()) {
                if (jeton().genre == Genre::Ident) c->evenements.push_back(jeton().texte);
                avancer();
                sauterSeparateurs();
            }
            exigerMotFin();
        } else if (motDeClasse("enumeration")) {
            avancer();
            sauterSeparateurs();
            // Chaque membre : son nom, puis, entre parentheses, ce qu'il
            // passe au constructeur — la valeur d'une enumeration entiere,
            // « Mardi (2) », ou les proprietes d'une autre. Les membres se
            // separent par des virgules, des points-virgules ou des lignes.
            while (!fini() && !motFin()) {
                if (jeton().genre == Genre::Ident) {
                    c->enumerations.push_back(jeton().texte);
                    avancer();
                    std::vector<NoeudPtr> args;
                    if (jeton().estOp("(")) {
                        avancer();
                        args = listeArguments(")");
                    }
                    c->argumentsEnumeration.push_back(std::move(args));
                } else {
                    avancer();
                }
                sauterSeparateurs();
                while (jeton().estOp(",")) {
                    avancer();
                    sauterSeparateurs();
                }
            }
            exigerMotFin();
        } else {
            avancer();
        }
        sauterSeparateurs();
    }
    exigerMotFin();
    return c;
}

// -------------------------------------------------------- expressions

Analyseur::Descente::Descente(Analyseur& analyseur) : a(analyseur) {
    if (++a.profondeur_ > PROFONDEUR_MAX) {
        --a.profondeur_;
        a.erreurSyntaxe("Nesting is too deep (more than 256 levels).");
    }
}

NoeudPtr Analyseur::expression() {
    Descente garde(*this);
    return ouCourt();
}

static NoeudPtr binaire(const std::string& op, NoeudPtr a, NoeudPtr b) {
    auto n = Noeud::creer(TypeN::OpBinaire);
    n->texte = op;
    n->enfants = {a, b};
    n->marquerDirect();
    return n;
}

NoeudPtr Analyseur::ouCourt() {
    auto a = etCourt();
    while (jeton().estOp("||")) {
        avancer();
        a = binaire("||", a, etCourt());
    }
    return a;
}

NoeudPtr Analyseur::etCourt() {
    auto a = ouBinaire();
    while (jeton().estOp("&&")) {
        avancer();
        a = binaire("&&", a, ouBinaire());
    }
    return a;
}

NoeudPtr Analyseur::ouBinaire() {
    auto a = etBinaire();
    while (jeton().estOp("|")) {
        if (dansTableau_ && nouvelElement()) break;
        avancer();
        a = binaire("|", a, etBinaire());
    }
    return a;
}

NoeudPtr Analyseur::etBinaire() {
    auto a = comparaison();
    while (jeton().estOp("&")) {
        if (dansTableau_ && nouvelElement()) break;
        avancer();
        a = binaire("&", a, comparaison());
    }
    return a;
}

NoeudPtr Analyseur::comparaison() {
    auto a = plage();
    for (;;) {
        static const char* ops[] = {"==", "~=", "<=", ">=", "<", ">", nullptr};
        const char* trouve = nullptr;
        for (int k = 0; ops[k]; ++k)
            if (jeton().estOp(ops[k])) { trouve = ops[k]; break; }
        if (!trouve) break;
        if (dansTableau_ && nouvelElement()) break;
        avancer();
        a = binaire(trouve, a, plage());
    }
    return a;
}

NoeudPtr Analyseur::plage() {
    auto a = additif();
    if (!jeton().estOp(":")) return a;
    avancer();
    auto b = additif();
    auto n = Noeud::creer(TypeN::Plage);
    if (jeton().estOp(":")) {
        avancer();
        auto c = additif();
        n->enfants = {a, b, c};  // début, pas, fin
    } else {
        n->enfants = {a, nullptr, b};
    }
    return n;
}

NoeudPtr Analyseur::additif() {
    auto a = multiplicatif();
    for (;;) {
        if (!(jeton().estOp("+") || jeton().estOp("-"))) break;
        if (dansTableau_ && nouvelElement()) break;
        std::string op = jeton().texte;
        avancer();
        a = binaire(op, a, multiplicatif());
    }
    return a;
}

NoeudPtr Analyseur::multiplicatif() {
    auto a = unaire();
    for (;;) {
        static const char* ops[] = {"*", "/", "\\", ".*", "./", ".\\", nullptr};
        const char* trouve = nullptr;
        for (int k = 0; ops[k]; ++k)
            if (jeton().estOp(ops[k])) { trouve = ops[k]; break; }
        if (!trouve) break;
        if (dansTableau_ && nouvelElement()) break;
        avancer();
        a = binaire(trouve, a, unaire());
    }
    return a;
}

NoeudPtr Analyseur::unaire() {
    if (jeton().estOp("-") || jeton().estOp("+") || jeton().estOp("~") ||
        jeton().estOp("++") || jeton().estOp("--")) {
        Descente garde(*this);
        std::string op = jeton().texte;
        avancer();
        auto n = Noeud::creer(TypeN::OpUnaire);
        n->texte = (op == "++" || op == "--") ? op.substr(0, 1) : op;
        if (op == "++" || op == "--") {
            // ++x : incrément préfixe, traité comme + x (rare, toléré)
            n->texte = "+";
        }
        n->enfants = {unaire()};
        n->marquerDirect();
        return n;
    }
    return puissance();
}

static NoeudPtr transposee(const std::string& op, NoeudPtr a) {
    auto n = Noeud::creer(TypeN::OpPostfixe);
    n->texte = op;
    n->enfants = {std::move(a)};
    n->marquerDirect();
    return n;
}

// « a^b' », « a^b^c », « 2^-1 » : la puissance et la transposition ont le même
// rang, de gauche à droite — « a^b' » est (a^b)' ; la puissance dont
// l'exposant porte un signe (« ^- », « ^+ », « ^~ ») vient juste après, et
// « a^-b' » est a^-(b').
//
// Mêlées, ces puissances suivent l'ordre que les développeurs de MathWorks
// donnent sur MATLAB Answers (2130776) : a^-b^-c^-d se lit (a^-(b^-c))^-d, et
// 2^+3^2 vaut (2^+3)^2. Le dernier opérateur s'applique en dernier ; avant lui,
// les « ^- » s'emboîtent vers la droite et les autres vont d'abord. La page
// « Operator Precedence » conseille d'y mettre des parenthèses, et annonce que
// MATLAB finira par les exiger.
NoeudPtr Analyseur::puissance() {
    struct Maillon {
        std::string op;
        std::vector<std::string> signes;
        NoeudPtr operande;
        std::vector<std::string> transpositions;
    };
    auto premier = postfixe();
    std::vector<Maillon> chaine;
    std::deque<Descente> niveaux;   // chaque signe emboîte ce qui le suit
    while ((jeton().estOp("^") || jeton().estOp(".^")) && !(dansTableau_ && nouvelElement())) {
        Maillon m;
        m.op = jeton().texte;
        avancer();
        for (; jeton().estOp("-") || jeton().estOp("+") || jeton().estOp("~") ||
               jeton().estOp("--") || jeton().estOp("++");
             avancer()) {
            // « 2^--2 » : deux signes, que le lexeur lit d'un trait
            for (char signe : jeton().texte) {
                m.signes.push_back(std::string(1, signe));
                niveaux.emplace_back(*this);
            }
        }
        m.operande = postfixe(false);
        for (; jeton().estOp("'") || jeton().estOp(".'"); avancer())
            m.transpositions.push_back(jeton().texte);
        chaine.push_back(std::move(m));
    }
    if (chaine.empty()) return premier;

    auto transposer = [](NoeudPtr a, const Maillon& m) {
        for (const std::string& op : m.transpositions) a = transposee(op, std::move(a));
        return a;
    };
    auto signer = [](NoeudPtr a, const Maillon& m) {
        for (std::size_t k = m.signes.size(); k-- > 0;) {
            auto n = Noeud::creer(TypeN::OpUnaire);
            n->texte = m.signes[k];
            n->enfants = {std::move(a)};
            n->marquerDirect();
            a = std::move(n);
        }
        return a;
    };
    // les « ^- » dont l'exposant n'est pas encore entier
    std::vector<std::pair<NoeudPtr, const Maillon*>> attente;
    auto refermer = [&](NoeudPtr a) {
        for (; !attente.empty(); attente.pop_back()) {
            const Maillon& m = *attente.back().second;
            a = binaire(m.op, attente.back().first, signer(std::move(a), m));
        }
        return a;
    };
    NoeudPtr a = premier;
    for (std::size_t k = 0; k < chaine.size(); ++k) {
        const Maillon& m = chaine[k];
        if (k + 1 == chaine.size()) a = refermer(std::move(a));
        if (m.signes.empty()) {
            a = transposer(binaire(m.op, a, m.operande), m);
        } else {
            attente.emplace_back(a, &m);
            a = transposer(m.operande, m);
        }
    }
    return refermer(std::move(a));
}

std::vector<NoeudPtr> Analyseur::listeArguments(const char* fermeture, bool* nomValeur) {
    std::vector<NoeudPtr> args;
    int sauveTableau = dansTableau_;
    dansTableau_ = 0;
    ++dansIndice_;
    sauterFinsLignes();
    bool vuNomValeur = false;
    if (!jeton().estOp(fermeture)) {
        for (;;) {
            sauterFinsLignes();
            if (nomValeur && jeton().genre == Genre::Ident && jeton(1).estOp("=")) {
                // « f(x, Nom=valeur) », la forme de MATLAB depuis R2021a :
                // la fonction reçoit "Nom", valeur, le nom en chaîne.
                auto nom = Noeud::creer(TypeN::LitteralChaine);
                nom->texte = jeton().texte;
                avancer();
                avancer();
                args.push_back(nom);
                args.push_back(expression());
                vuNomValeur = true;
                *nomValeur = true;
            } else if (vuNomValeur) {
                // Comme MATLAB : après un nom=valeur, plus que des nom=valeur.
                erreurSyntaxe("Unsupported use of the '=' operator. To compare values for "
                              "equality, use '=='. To pass name-value arguments using the "
                              "name=value format, provide these arguments after all other "
                              "inputs.");
            } else if (jeton().estOp(":") &&
                (jeton(1).estOp(",") || jeton(1).estOp(fermeture))) {
                args.push_back(Noeud::creer(TypeN::DeuxPointsSeul));
                avancer();
            } else if (jeton().estOp("~") &&
                       (jeton(1).estOp(",") || jeton(1).estOp(fermeture))) {
                auto n = Noeud::creer(TypeN::Ident);
                n->texte = "~";
                args.push_back(n);
                avancer();
            } else {
                args.push_back(expression());
            }
            sauterFinsLignes();
            if (jeton().estOp(",")) { avancer(); continue; }
            break;
        }
    }
    sauterFinsLignes();
    exigerOp(fermeture);
    --dansIndice_;
    dansTableau_ = sauveTableau;
    return args;
}

NoeudPtr Analyseur::postfixe(bool transpositions) {
    groupeParenthese_ = false;
    auto base = primaire();
    // « (a)(b) » : une parenthèse qui en suit une autre est presque
    // toujours une multiplication oubliée. MATLAB refuse à l'analyse, en
    // le disant ; sans ce test, on tentait d'indexer le résultat et l'on
    // rendait « Index in position 1 is invalid », qui ne désigne rien.
    const bool baseParenthesee = groupeParenthese_;
    NoeudPtr acces;
    auto ajouter = [&](ElementAcces e) {
        if (!acces) {
            acces = Noeud::creer(TypeN::Acces);
            acces->enfants = {base};
            acces->ligne = base->ligne;
        }
        acces->acces.push_back(std::move(e));
    };
    for (;;) {
        const Jeton& t = jeton();
        if (t.estOp("(") && !(dansTableau_ && t.espaceAvant)) {
            if (baseParenthesee && !acces)
                erreurSyntaxe("Invalid expression. Check for missing multiplication "
                              "operator, missing or unbalanced delimiters, or other "
                              "syntax error.");
            avancer();
            ElementAcces e;
            e.genre = '(';
            e.args = listeArguments(")", &e.nomValeur);
            ajouter(std::move(e));
        } else if (t.estOp("{") && !(dansTableau_ && t.espaceAvant)) {
            avancer();
            ElementAcces e;
            e.genre = '{';
            e.args = listeArguments("}");
            ajouter(std::move(e));
        } else if (t.estOp(".") && (jeton(1).genre == Genre::Ident ||
                                    jeton(1).genre == Genre::MotCle)) {
            avancer();
            ElementAcces e;
            e.genre = '.';
            e.nom = jeton().texte;
            avancer();
            ajouter(std::move(e));
        } else if (t.estOp(".") && jeton(1).estOp("(")) {
            avancer();
            avancer();
            ElementAcces e;
            e.genre = '?';
            e.args = listeArguments(")");
            ajouter(std::move(e));
        } else if (transpositions && (t.estOp("'") || t.estOp(".'"))) {
            base = transposee(t.texte, acces ? acces : base);
            acces = nullptr;
            avancer();
        } else {
            break;
        }
    }
    if (acces) acces->marquerDirect();
    return acces ? acces : base;
}

bool Analyseur::nouvelElement() const {
    // Appelée dans [ ] et { } : le jeton courant commence-t-il un nouvel
    // élément plutôt que de poursuivre l'expression en cours ?
    const Jeton& t = jeton();
    if (!t.espaceAvant) return false;
    if (t.genre == Genre::Operateur) {
        if (t.texte == "+" || t.texte == "-" || t.texte == "~" || t.texte == "@")
            return !t.espaceApres;
        if (t.texte == "(" || t.texte == "[" || t.texte == "{") return true;
        return false;
    }
    if (t.genre == Genre::Nombre || t.genre == Genre::Ident ||
        t.genre == Genre::Litteral || t.genre == Genre::LitteralChaine)
        return true;
    if (t.genre == Genre::MotCle && t.texte == "end") return dansIndice_ > 0;
    return false;
}

NoeudPtr Analyseur::litteralTableau(bool cellule) {
    auto n = Noeud::creer(cellule ? TypeN::Cellule : TypeN::Matrice);
    n->ligne = jeton().ligne;
    avancer();  // [ ou {
    ++dansTableau_;
    std::vector<NoeudPtr> rangee;
    const char* fermeture = cellule ? "}" : "]";
    for (;;) {
        while (jeton().genre == Genre::NouvelleLigne || jeton().estOp(";")) {
            avancer();
            if (!rangee.empty()) {
                n->rangees.push_back(rangee);
                rangee.clear();
            }
        }
        if (jeton().estOp(fermeture)) { avancer(); break; }
        if (fini()) erreurSyntaxe(std::string("Expected '") + fermeture + "'.");
        if (jeton().estOp(",")) { avancer(); continue; }
        if (jeton().estOp("~") && (jeton(1).estOp(",") || jeton(1).estOp(fermeture) ||
                                   jeton(1).estOp("]"))) {
            auto id = Noeud::creer(TypeN::Ident);
            id->texte = "~";
            rangee.push_back(id);
            avancer();
            continue;
        }
        rangee.push_back(expression());
    }
    if (!rangee.empty()) n->rangees.push_back(rangee);
    --dansTableau_;
    return n;
}

// « @obj.methode » : si « obj » est une variable au moment où la poignée se
// crée, c'est « @(varargin)obj.methode(varargin{:}) », ce que MATLAB en
// affiche ; rien pour un nom d'un seul mot, ni pour « @s.obj.methode », que
// MATLAB ne sait pas appeler.
static std::vector<NoeudPtr> appelDeMethode(const std::string& nom, int ligne) {
    const std::size_t point = nom.find('.');
    if (point == std::string::npos || nom.find('.', point + 1) != std::string::npos) return {};
    auto creer = [ligne](TypeN type, const std::string& texte = {}) {
        auto n = Noeud::creer(type);
        n->texte = texte;
        n->ligne = ligne;
        return n;
    };
    auto arguments = creer(TypeN::Acces);
    arguments->enfants = {creer(TypeN::Ident, "varargin")};
    ElementAcces tous;
    tous.genre = '{';
    tous.args = {creer(TypeN::DeuxPointsSeul)};
    arguments->acces.push_back(std::move(tous));
    auto appel = creer(TypeN::Acces);
    appel->enfants = {creer(TypeN::Ident, nom.substr(0, point))};
    ElementAcces methode, parentheses;
    methode.genre = '.';
    methode.nom = nom.substr(point + 1);
    parentheses.args = {arguments};
    appel->acces.push_back(std::move(methode));
    appel->acces.push_back(std::move(parentheses));
    auto anonyme = creer(TypeN::Anonyme);
    anonyme->noms = {"varargin"};
    anonyme->enfants = {appel};
    return {anonyme};
}

NoeudPtr Analyseur::primaire() {
    const Jeton& t = jeton();
    switch (t.genre) {
        case Genre::Nombre: {
            auto n = Noeud::creer(TypeN::Nombre);
            n->nombre = t.nombre;
            n->imaginaire = t.imaginaire;
            if (t.entier) {
                n->texte = t.texte;
                const bool signe = t.classe == Classe::Int8 || t.classe == Classe::Int16 ||
                                   t.classe == Classe::Int32 || t.classe == Classe::Int64;
                const Int128 x = signe ? (Int128)(std::int64_t)t.bits : (Int128)t.bits;
                Valeur v = classe64(t.classe) ? valeurEntiers64(t.classe, {1, 1}, {x})
                                              : Valeur::scalaire(t.nombre);
                v.classe = t.classe;
                n->constante = std::make_shared<const Valeur>(std::move(v));
            }
            n->ligne = t.ligne;
            avancer();
            return n;
        }
        case Genre::Litteral: {
            auto n = Noeud::creer(TypeN::Litteral);
            n->texte = t.texte;
            n->ligne = t.ligne;
            avancer();
            return n;
        }
        case Genre::LitteralChaine: {
            auto n = Noeud::creer(TypeN::LitteralChaine);
            n->texte = t.texte;
            n->ligne = t.ligne;
            avancer();
            return n;
        }
        case Genre::Ident: {
            auto n = Noeud::creer(TypeN::Ident);
            n->texte = t.texte;
            n->ligne = t.ligne;
            avancer();
            // « methode@Parent(obj, args) », dans la methode de meme nom
            // d'une sous-classe : la methode de la classe parente. Le nom
            // entier se resout a l'appel (Interpreteur::appeler).
            if (n->texte == nomFonction_ && jeton().estOp("@") && !jeton().espaceAvant &&
                jeton(1).genre == Genre::Ident && !jeton(1).espaceAvant) {
                avancer();
                n->texte += "@" + jeton().texte;
                avancer();
                while (jeton().estOp(".") && jeton(1).genre == Genre::Ident) {
                    avancer();
                    n->texte += "." + jeton().texte;
                    avancer();
                }
            }
            return n;
        }
        case Genre::MotCle: {
            if (t.texte == "end" && dansIndice_ > 0) {
                auto n = Noeud::creer(TypeN::FinIndice);
                n->ligne = t.ligne;
                avancer();
                return n;
            }
            erreurSyntaxe("Unexpected keyword '" + t.texte + "' in an expression.");
        }
        case Genre::Operateur: {
            // « ?Nom » ou « ?paquet.Nom » : la métaclasse de Nom, ce que
            // prend TestSuite.fromClass. On l'écrit matlibre_metaclasse('Nom'),
            // un nom qu'une variable « metaclass » ne masque pas.
            if (t.texte == "?") {
                const int ligne = t.ligne;
                avancer();
                if (jeton().genre != Genre::Ident)
                    erreurSyntaxe("Expected a class name after '?'.");
                std::string nom = jeton().texte;
                avancer();
                while (jeton().estOp(".") && jeton(1).genre == Genre::Ident) {
                    avancer();
                    nom += "." + jeton().texte;
                    avancer();
                }
                auto appel = Noeud::creer(TypeN::Acces);
                appel->ligne = ligne;
                auto fonction = Noeud::creer(TypeN::Ident);
                fonction->texte = "matlibre_metaclasse";
                fonction->ligne = ligne;
                appel->enfants = {fonction};
                auto texte = Noeud::creer(TypeN::Litteral);
                texte->texte = nom;
                texte->ligne = ligne;
                ElementAcces element;
                element.genre = '(';
                element.args = {texte};
                appel->acces.push_back(std::move(element));
                return appel;
            }
            if (t.texte == "(") {
                avancer();
                int sauve = dansTableau_;
                dansTableau_ = 0;
                sauterFinsLignes();
                auto e = expression();
                sauterFinsLignes();
                dansTableau_ = sauve;
                exigerOp(")");
                groupeParenthese_ = true;
                return e;
            }
            if (t.texte == "[") return litteralTableau(false);
            if (t.texte == "{") return litteralTableau(true);
            if (t.texte == ":") {
                auto n = Noeud::creer(TypeN::DeuxPointsSeul);
                avancer();
                return n;
            }
            if (t.texte == "@") {
                avancer();
                if (jeton().estOp("(")) {
                    avancer();
                    auto n = Noeud::creer(TypeN::Anonyme);
                    n->ligne = t.ligne;
                    while (!jeton().estOp(")") && !fini()) {
                        if (jeton().genre == Genre::Ident) {
                            n->noms.push_back(jeton().texte);
                            avancer();
                        } else if (jeton().estOp("~")) {
                            n->noms.push_back("~");
                            avancer();
                        } else if (jeton().estOp(",")) {
                            avancer();
                        } else {
                            erreurSyntaxe("Invalid anonymous function parameter.");
                        }
                    }
                    exigerOp(")");
                    int sauve = dansTableau_;
                    dansTableau_ = 0;
                    n->enfants = {expression()};
                    dansTableau_ = sauve;
                    return n;
                }
                if (jeton().genre == Genre::Ident) {
                    auto n = Noeud::creer(TypeN::PoigneeNom);
                    n->texte = jeton().texte;
                    n->ligne = t.ligne;
                    avancer();
                    while (jeton().estOp(".") && jeton(1).genre == Genre::Ident) {
                        avancer();
                        n->texte += "." + jeton().texte;
                        avancer();
                    }
                    n->enfants = appelDeMethode(n->texte, n->ligne);
                    return n;
                }
                erreurSyntaxe("Invalid function handle.");
            }
            erreurSyntaxe("Unexpected operator '" + t.texte + "'.");
        }
        case Genre::NouvelleLigne:
        case Genre::Fin:
            erreurSyntaxe("Unexpected end of statement.");
    }
    erreurSyntaxe("Unexpected token.");
}

}  // namespace matlibre
