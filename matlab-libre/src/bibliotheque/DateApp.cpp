// DateApp.cpp — « uidatepicker » : le choix d'une date, tapée ou prise dans
// un calendrier.
//
// Une date est ici le nombre de jours de « datenum » : « valeur » en porte
// un, ou rien quand Value vaut NaT ; « chaine » porte son texte, écrit selon
// DisplayFormat. Lire et écrire les dates reste l'affaire de datetime.
//
// Les propriétés suivent la page DatePicker de MathWorks.
#include <algorithm>
#include <cctype>
#include <cmath>
#include <string>
#include <vector>

#include "ControlesInternes.h"
#include "matlibre/Erreur.h"
#include "matlibre/Interpreteur.h"

namespace matlibre {

using namespace controles;

namespace {

const double PREMIER_JOUR = 1, DERNIER_JOUR = 3652425;   // 1/1/0000, 31/12/9999

[[noreturn]] void refuserDate(const std::string& nom, const std::string& attendu) {
    erreur("MATLAB:hg:InvalidProperty",
           "Invalid value for '" + nom + "' property: " + attendu);
}

bool estDate(const Valeur& v) { return v.classe == Classe::Objet && v.nomObjet == "datetime"; }

Valeur un(std::vector<Valeur> r) { return r.empty() ? Valeur::vide() : r[0]; }

// Les jours d'un tableau de dates, sans leur heure ; NaN pour NaT.
std::vector<double> joursDe(Interpreteur& it, const Valeur& v) {
    const Valeur n = un(it.appeler("datenum", {v}, 1));
    std::vector<double> jours;
    for (std::size_t k = 0; k < n.nelem(); ++k) jours.push_back(std::floor(n.re[k]));
    return jours;
}

Valeur dateDe(Interpreteur& it, const Controle& c, const std::vector<double>& jours) {
    Valeur nombres = jours.empty() ? Valeur::scalaire(std::nan("")) : Valeur::ligne(jours);
    return un(it.appeler("datetime", {nombres, Valeur::texte("ConvertFrom"),
                                      Valeur::texte("datenum"), Valeur::texte("Format"),
                                      Valeur::texte(c.app.format)}, 1));
}

void ecrireTexte(Interpreteur& it, Controle& c) {
    c.chaine = {c.valeur.empty()
                    ? std::string() : un(it.appeler("char", {dateDe(it, c, c.valeur)}, 1)).versTexte()};
}

bool permise(const Controle& c, double jour) {
    if (!(jour >= c.minimum) || !(jour <= c.maximum)) return false;
    // Le 1er janvier de l'an 0 est un samedi : le jour 1, le septième.
    const int semaine = (int)std::fmod(jour + 5, 7) + 1;
    return !std::count(c.app.joursExclus.begin(), c.app.joursExclus.end(), semaine) &&
           !std::count(c.app.datesExclues.begin(), c.app.datesExclues.end(), jour);
}

// DisabledDaysOfWeek : des nombres de 1 (dimanche) à 7, ou des noms, entiers
// ou abrégés tant qu'ils ne se confondent pas.
std::vector<int> joursSemaine(const Valeur& v) {
    static const char* noms[] = {"sunday", "monday", "tuesday", "wednesday", "thursday",
                                 "friday", "saturday"};
    const char* attendu = "specify a vector of whole numbers in the range [1, 7], or "
                          "unambiguous names of days.";
    std::vector<int> jours;
    if (v.estVide()) return jours;
    if (v.estNumerique()) {
        for (double x : vecteur(v, "DisabledDaysOfWeek")) {
            if (!(x >= 1) || x > 7 || x != std::floor(x))
                refuserDate("DisabledDaysOfWeek", attendu);
            jours.push_back((int)x);
        }
        return jours;
    }
    if (!v.estCellule() && !v.estChaine() && !v.estTexte())
        refuserDate("DisabledDaysOfWeek", attendu);
    for (const auto& brut : lignesDe(v, GenreControle::Saisie)) {
        const std::string debut = minuscules(brut);
        int trouve = 0, combien = 0;
        for (int k = 0; k < 7; ++k)
            if (!debut.empty() && std::string(noms[k]).compare(0, debut.size(), debut) == 0) {
                trouve = k + 1;
                ++combien;
            }
        if (combien != 1) refuserDate("DisabledDaysOfWeek", attendu);
        jours.push_back(trouve);
    }
    return jours;
}

// Une date tapée en nombres séparés, dans l'ordre de DisplayFormat : « the
// edit field [...] accepts delimited numeric values, even when the
// DisplayFormat includes words » (page DatePicker). NaN si ce n'en est pas
// une.
double dateEnNombres(Interpreteur& it, const std::string& format, const std::string& texte) {
    std::vector<double> nombres;
    for (std::size_t k = 0; k < texte.size();) {
        if (std::isalpha((unsigned char)texte[k])) return std::nan("");
        if (!std::isdigit((unsigned char)texte[k])) {
            ++k;
            continue;
        }
        double n = 0;
        int chiffres = 0;
        for (; k < texte.size() && std::isdigit((unsigned char)texte[k]); ++k, ++chiffres)
            n = 10 * n + (texte[k] - '0');
        if (chiffres > 4) return std::nan("");
        nombres.push_back(n);
    }
    std::string ordre;   // les lettres y, M et d, dans l'ordre du format
    for (char o : format) {
        const char lettre = o == 'u' ? 'y' : o;
        if ((lettre == 'y' || lettre == 'M' || lettre == 'd') &&
            ordre.find(lettre) == std::string::npos)
            ordre += lettre;
    }
    if (nombres.size() != 3 || ordre.size() != 3) return std::nan("");
    double an = nombres[ordre.find('y')];
    // « yy » : le siècle, comme datetime le devine.
    if (format.find("yy") != std::string::npos && format.find("yyy") == std::string::npos &&
        an < 100)
        an += an < 50 ? 2000 : 1900;
    const double mois = nombres[ordre.find('M')],
                 jour = nombres[ordre.find('d')];
    if (mois < 1 || mois > 12 || jour < 1) return std::nan("");
    auto numero = [&](double m, double j) {
        return un(it.appeler("datenum", {Valeur::scalaire(an), Valeur::scalaire(m),
                                         Valeur::scalaire(j)}, 1)).scal();
    };
    const double n = numero(mois, jour);
    // Le 31 avril n'existe pas : datenum en ferait le 1er mai.
    return n < numero(mois + 1, 1) ? n : std::nan("");
}

// Les nombres et les mots d'une date, sans leurs séparateurs ni leurs zéros.
std::vector<std::string> morceaux(const std::string& texte) {
    std::vector<std::string> tous;
    for (std::size_t k = 0; k < texte.size();) {
        const std::size_t debut = k;
        auto suite = [&](auto genre) {
            while (k < texte.size() && genre((unsigned char)texte[k])) ++k;
            return k > debut;
        };
        if (suite([](unsigned char o) { return std::isdigit(o) != 0; })) {
            std::string n = texte.substr(debut, k - debut);
            n.erase(0, std::min(n.find_first_not_of('0'), n.size() - 1));
            tous.push_back(n);
        } else if (suite([](unsigned char o) { return std::isalpha(o) || o >= 128; })) {
            tous.push_back(minuscules(texte.substr(debut, k - debut)));
        } else {
            ++k;
        }
    }
    return tous;
}

double dateTapee(Interpreteur& it, const Controle& c, const std::string& texte) {
    try {
        const Valeur d = un(it.appeler("datetime", {Valeur::texte(texte),
                                                    Valeur::texte("InputFormat"),
                                                    Valeur::texte(c.app.format)}, 1));
        const auto jours = joursDe(it, d);
        // datetime reporte ce qui déborde, le 31 avril au 1er mai : la date
        // lue doit se récrire comme elle a été tapée.
        if (jours.size() == 1 && !std::isnan(jours[0]) &&
            morceaux(un(it.appeler("char", {dateDe(it, c, jours)}, 1)).versTexte()) ==
                morceaux(texte))
            return jours[0];
    } catch (const ErreurMatlab&) {
    }
    return dateEnNombres(it, c.app.format, texte);
}

}  // namespace

namespace controles {

void preparerDate(Controle& c) {
    c.app.format = "yyyy-MM-dd";
    c.minimum = PREMIER_JOUR;
    c.maximum = DERNIER_JOUR;
    c.valeur.clear();
    c.chaine = {""};
}

bool lireDate(Interpreteur& it, const Controle& c, const std::string& nom, Valeur& sortie) {
    if (nom == "Value") sortie = dateDe(it, c, c.valeur);
    else if (nom == "Limits") sortie = dateDe(it, c, {c.minimum, c.maximum});
    else if (nom == "DisplayFormat") sortie = Valeur::texte(c.app.format);
    else if (nom == "DisabledDates" && c.app.datesExclues.empty())
        sortie = un(it.appeler("NaT", {Valeur::scalaire(0)}, 1));
    else return false;
    return true;
}

bool ecrireDate(Interpreteur& it, Figure& f, Controle& c, const std::string& nom,
                const Valeur& v) {
    if (nom == "Value") {
        if (!estDate(v) || v.nelem() != 1) refuserDate(nom, "specify a datetime scalar.");
        const auto jours = joursDe(it, v);
        if (jours.size() != 1) refuserDate(nom, "specify a datetime scalar.");
        if (std::isnan(jours[0])) {
            c.valeur.clear();
        } else {
            if (jours[0] < c.minimum || jours[0] > c.maximum)
                refuserDate(nom, "the date must be within 'Limits'.");
            c.valeur = jours;
        }
        ecrireTexte(it, c);
        return true;
    }
    if (nom == "Limits") {
        const auto jours = estDate(v) ? joursDe(it, v) : std::vector<double>();
        if (jours.size() != 2 || !(jours[0] < jours[1]) || jours[0] < PREMIER_JOUR ||
            jours[1] > DERNIER_JOUR)
            refuserDate(nom, "specify a 1-by-2 datetime array, the second date later than the "
                             "first.");
        c.minimum = jours[0];
        c.maximum = jours[1];
        if (!c.valeur.empty() && (c.valeur[0] < c.minimum || c.valeur[0] > c.maximum)) {
            c.valeur.clear();
            ecrireTexte(it, c);
        }
        return true;
    }
    if (nom == "DisplayFormat") {
        const std::string avant = c.app.format;
        c.app.format = texteOuErreur(v, nom);
        try {
            if (c.app.format.empty()) refuserDate(nom, "specify a date format.");
            // Un format que datetime refuse ne vaut pas mieux ici.
            un(it.appeler("char", {dateDe(it, c, {738000})}, 1));
            ecrireTexte(it, c);
        } catch (...) {
            c.app.format = avant;
            throw;
        }
        return true;
    }
    if (nom == "DisabledDates") {
        const char* attendu = "specify a datetime array sorted in ascending order, without NaT.";
        if (!estDate(v) && !v.estVide()) refuserDate(nom, attendu);
        const auto jours = estDate(v) ? joursDe(it, v) : std::vector<double>();
        for (std::size_t k = 0; k < jours.size(); ++k)
            if (std::isnan(jours[k]) || (k && jours[k] < jours[k - 1])) refuserDate(nom, attendu);
        c.app.datesExclues = jours;
        const Valeur colonne =
            jours.empty() ? v
                          : un(it.appeler("reshape", {v, Valeur::vide(), Valeur::scalaire(1)}, 1));
        valeursDe(f, c.identifiant).autres[nom] = colonne;
        return true;
    }
    if (nom == "DisabledDaysOfWeek") {
        c.app.joursExclus = joursSemaine(v);
        valeursDe(f, c.identifiant).autres[nom] = v;
        return true;
    }
    return false;
}

bool gesteDate(Interpreteur& it, Controle& c, const EvenementControle& e) {
    double jour;
    if (e.aTexte) {
        if (!c.app.editable) return false;
        const std::string t = e.texte.empty() ? std::string() : e.texte[0];
        if (std::all_of(t.begin(), t.end(), [](unsigned char o) { return std::isspace(o); })) {
            // Un champ vidé : la date n'est plus choisie.
            if (c.valeur.empty()) return false;
            c.valeur.clear();
            c.chaine = {""};
            return true;
        }
        jour = dateTapee(it, c, t);
    } else {
        jour = e.valeur.empty() ? std::nan("") : std::floor(e.valeur[0]);
    }
    if (!permise(c, jour) || (c.valeur.size() == 1 && c.valeur[0] == jour)) return false;
    c.valeur = {jour};
    ecrireTexte(it, c);
    return true;
}

std::vector<double> joursChoisis(Interpreteur& it, const Valeur& v) {
    return estDate(v) ? joursDe(it, v) : std::vector<double>();
}

}  // namespace controles

}  // namespace matlibre
