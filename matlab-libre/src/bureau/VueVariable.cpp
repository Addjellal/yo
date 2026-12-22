// VueVariable.cpp — le relevé d'une variable, dans le fil de calcul.
#include "VueVariable.h"

#include <QRegularExpression>
#include <QSet>
#include <algorithm>
#include <cmath>
#include <functional>
#include <limits>

#include "matlibre/Erreur.h"
#include "matlibre/Interpreteur.h"

using namespace matlibre;

namespace {

// Au-delà, la fenêtre mettrait trop de temps à suivre chaque commande.
const double NOMBRES_MAX = 5e6;
const double CASES_MAX = 2e5;

QString qs(const std::string& t) { return QString::fromStdString(t); }

QString entreGuillemets(QString t, QChar guillemet) {
    t.replace(guillemet, QString(2, guillemet));
    return guillemet + t + guillemet;
}

bool surUneLigne(const QString& t) {
    for (QChar c : t)
        if (c.unicode() < 32 || c == QChar(0x7f)) return false;
    return true;
}

// Le texte d'une chaîne manquante, tel que l'interpréteur le range.
bool estManquante(const std::string& t) { return t == "\xFF\xFE\xFF"; }

QString accesChamp(const QString& nom) {
    if (estNomValide(nom)) return QLatin1Char('.') + nom;
    return QStringLiteral(".(") + entreGuillemets(nom, QLatin1Char('\'')) + QLatin1Char(')');
}

Valeur evaluer(Interpreteur& it, const QString& expression) {
    std::vector<Valeur> args = {Valeur::texte(expression.toStdString())};
    auto r = it.appeler("eval", args, 1);
    if (r.empty()) throw ErreurMatlab("MatLibre:sansValeur", "no value");
    return r[0];
}

struct Cases {
    VueVariable& vue;
    void ajouter(const QString& texte, const QString& source, bool ouvrable) {
        vue.textes << texte;
        vue.sources << source;
        vue.ouvrables.append(ouvrable ? '\1' : '\0');
    }
};

// Les dates, les durées et les catégories : des tableaux, bien que des objets.
bool estGrille(const Valeur& v) {
    return v.classe == Classe::Objet &&
           (v.nomObjet == "datetime" || v.nomObjet == "duration" ||
            v.nomObjet == "calendarDuration" || v.nomObjet == "categorical");
}

SaisieVariable saisieGrille(const std::string& classe) {
    if (classe == "categorical") return SaisieVariable::Texte;
    if (classe == "datetime") return SaisieVariable::Date;
    if (classe == "duration") return SaisieVariable::Duree;
    if (classe == "calendarDuration") return SaisieVariable::DureeCalendaire;
    return SaisieVariable::Expression;
}

// Le format où une date ou une durée se montre, s'il a été choisi.
QString formatGrille(const Valeur& v) {
    if ((v.nomObjet != "datetime" && v.nomObjet != "duration") || !v.aChamp("Format"))
        return QString();
    const std::string f = v.champ("Format").versTexte();
    return f.rfind("default", 0) == 0 || f.rfind("dd-MMM-uuuu", 0) == 0 ? QString() : qs(f);
}

// Les cases DEBUT à DEBUT+N d'une grille : le texte que la classe en donne,
// et l'expression qui les réécrit.
void casesDeGrille(Interpreteur& it, VueVariable& vue, const Valeur& v, std::size_t debut,
                   std::size_t n) {
    Cases cases{vue};
    std::vector<Valeur> args = {v};
    const Valeur t = it.appeler("string", args, 1).at(0);
    auto champ = [&](const char* nom) { return v.aChamp(nom) ? v.champ(nom) : Valeur::vide(); };
    const bool date = v.nomObjet == "datetime", duree = v.nomObjet == "duration";
    const Valeur x = champ(date ? "Serie" : duree ? "Secondes" : "Mois");
    const Valeur jours = champ("Jours"), temps = champ("Temps");
    const std::string format =
        duree && v.aChamp("Format") ? v.champ("Format").versTexte() : std::string();
    auto nombre = [](double e) { return nombreExact(e); };
    Valeur composantes;
    if (date && x.re.size() >= debut + n && n > 0) {
        std::vector<Valeur> a = {Valeur::colonne(std::vector<double>(
            x.re.begin() + (std::ptrdiff_t)debut, x.re.begin() + (std::ptrdiff_t)(debut + n)))};
        composantes = it.appeler("datevec", a, 1).at(0);
    }
    for (std::size_t k = 0; k < n; ++k) {
        const std::size_t p = debut + k;
        const std::string texte = p < t.chaines.size() ? t.chaines[p] : std::string();
        const QString montre = estManquante(texte) ? QStringLiteral("<missing>") : qs(texte);
        QString source = montre;
        if (date) {
            if (p >= x.re.size() || std::isnan(x.re[p])) {
                source = QStringLiteral("NaT");
            } else if (composantes.re.size() == 6 * n) {
                QStringList c;
                for (int j = 0; j < 6; ++j) c << nombre(composantes.re[k + n * (std::size_t)j]);
                // Un numéro de série ne tient pas mieux que le centième de
                // milliseconde.
                c[5] = nombre(std::round(composantes.re[k + n * 5] * 1e5) / 1e5);
                if (c[3] == QLatin1String("0") && c[4] == QLatin1String("0") &&
                    c[5] == QLatin1String("0"))
                    c = c.mid(0, 3);
                source = QStringLiteral("datetime(") + c.join(QLatin1Char(',')) + QLatin1Char(')');
            }
        } else if (duree && p < x.re.size()) {
            const double s = x.re[p];
            struct Unite { const char* nom; double secondes; };
            Unite u{"seconds", 1};
            if (format == "y") u = {"years", 365.2425 * 86400};
            else if (format == "d") u = {"days", 86400};
            else if (format == "h") u = {"hours", 3600};
            else if (format == "m") u = {"minutes", 60};
            // L'unité affichée, si elle redonne la même durée.
            const double e = nombre(s / u.secondes).toDouble();
            if (!(e * u.secondes == s)) u = {"seconds", 1};
            source = QStringLiteral("%1(%2)").arg(QLatin1String(u.nom), nombre(s / u.secondes));
        } else if (v.nomObjet == "calendarDuration" && p < x.re.size() && p < jours.re.size() &&
                   p < temps.re.size()) {
            const double annees = std::trunc(x.re[p] / 12);
            QStringList c = {nombre(annees), nombre(x.re[p] - 12 * annees), nombre(jours.re[p])};
            if (temps.re[p] != 0) c << QStringLiteral("0,0") << nombre(temps.re[p]);
            source = QStringLiteral("calendarDuration(") + c.join(QLatin1Char(',')) +
                     QLatin1Char(')');
        }
        cases.ajouter(montre, source, false);
    }
}

bool grandeur(VueVariable& vue, double cases, double maximum) {
    if (cases <= maximum) return true;
    vue.genre = VueVariable::Genre::Autre;
    vue.message = QStringLiteral("%1 cases : c'est trop pour les montrer ici.")
                      .arg(cases, 0, 'f', 0);
    return false;
}

// Une colonne de table : ses cases, comme MATLAB les écrit.
void colonneDeTable(Interpreteur& it, VueVariable& vue, const QString& nom, const Valeur& v) {
    Cases cases{vue};
    const QString acces = vue.expression + accesChamp(nom);
    const int lignes = vue.lignes;
    const QVector<int> dims = dimensionsDe(it, v);
    const int largeur = dims.size() == 2 && dims[0] == lignes ? dims[1] : -1;
    auto poser = [&](SaisieVariable saisie, bool accolades, int k) {
        ColonneVariable c;
        c.entete = largeur > 1 ? QStringLiteral("%1 (%2)").arg(nom).arg(k + 1) : nom;
        QString suite = QStringLiteral("%1");
        if (largeur > 1) suite += QLatin1Char(',') + QString::number(k + 1);
        c.motif = acces + (accolades ? QLatin1Char('{') : QLatin1Char('(')) + suite +
                  (accolades ? QLatin1Char('}') : QLatin1Char(')'));
        c.saisie = saisie;
        vue.modeles.push_back(c);
    };
    const std::size_t n = (std::size_t)lignes;
    if (largeur >= 1 && (v.estNumerique() || v.classe == Classe::Logique) && !v.estCreux()) {
        for (int k = 0; k < largeur; ++k) {
            poser(SaisieVariable::Nombre, false, k);
            for (std::size_t i = 0; i < n; ++i) {
                const std::size_t p = i + n * (std::size_t)k;
                const double im = v.estComplexe() ? v.im[p] : 0;
                cases.ajouter(nombreCourt(v.re[p], im), nombreExact(v.re[p], im), false);
            }
        }
        return;
    }
    if (largeur >= 1 && v.estChaine()) {
        for (int k = 0; k < largeur; ++k) {
            poser(SaisieVariable::Texte, false, k);
            for (std::size_t i = 0; i < n; ++i) {
                const std::string& t = v.chaines[i + n * (std::size_t)k];
                const QString texte = estManquante(t) ? QStringLiteral("<missing>") : qs(t);
                cases.ajouter(texte, texte, false);
            }
        }
        return;
    }
    if (largeur >= 1 && v.estCellule()) {
        for (int k = 0; k < largeur; ++k) {
            poser(SaisieVariable::Expression, true, k);
            for (std::size_t i = 0; i < n; ++i) {
                const Valeur& c = v.cellules[i + n * (std::size_t)k];
                cases.ajouter(resumeValeur(it, c), sourceValeur(c), true);
            }
        }
        return;
    }
    if (largeur >= 1 && estGrille(v)) {
        for (int k = 0; k < largeur; ++k) {
            poser(saisieGrille(v.nomObjet), false, k);
            vue.modeles.last().format = formatGrille(v);
            casesDeGrille(it, vue, v, n * (std::size_t)k, n);
        }
        return;
    }
    ColonneVariable c;
    c.entete = nom;
    c.motif = acces;
    c.saisie = SaisieVariable::Aucune;
    vue.modeles.push_back(c);
    for (int i = 0; i < lignes; ++i)
        cases.ajouter(QStringLiteral("<%1>").arg(qs(v.classeNom())), QString(), true);
}

void releverTable(Interpreteur& it, VueVariable& vue) {
    vue.genre = VueVariable::Genre::Table;
    vue.lignes = vue.dims.value(0);
    const Valeur proprietes = evaluer(it, vue.expression + QStringLiteral(".Properties"));
    const Valeur noms = proprietes.champ("VariableNames");
    if (!grandeur(vue, (double)vue.lignes * (double)noms.nelem(), CASES_MAX)) return;
    for (const Valeur& nom : noms.cellules) {
        const QString n = qs(nom.versTexte());
        colonneDeTable(it, vue, n, evaluer(it, vue.expression + accesChamp(n)));
    }
    vue.colonnes = (int)vue.modeles.size();
    if (proprietes.aChamp("RowNames")) {
        const Valeur lignes = proprietes.champ("RowNames");
        for (const Valeur& nom : lignes.cellules) vue.entetesLignes << qs(nom.versTexte());
    }
}

void releverChamps(Interpreteur& it, VueVariable& vue, const Valeur& v) {
    Cases cases{vue};
    vue.genre = VueVariable::Genre::Champs;
    std::vector<std::string> noms;
    if (v.classe == Classe::Objet) {
        std::vector<Valeur> args = {v};
        const Valeur p = it.appeler("properties", args, 1).at(0);
        for (const Valeur& c : p.cellules) noms.push_back(c.versTexte());
    } else {
        noms = v.champs();
    }
    std::vector<Valeur> valeurs;
    for (const std::string& nom : noms) {
        try {
            valeurs.push_back(v.classe == Classe::Objet
                                  ? evaluer(it, vue.expression + accesChamp(qs(nom)))
                                  : v.champ(nom));
        } catch (const ErreurMatlab& e) {
            valeurs.push_back(Valeur::texte("<" + e.message + ">"));
        }
    }
    vue.lignes = (int)noms.size();
    vue.colonnes = 4;
    for (const char* titre : {"Champ", "Valeur", "Taille", "Classe"}) {
        ColonneVariable c;
        c.entete = QLatin1String(titre);
        c.saisie = SaisieVariable::Aucune;
        vue.modeles.push_back(c);
    }
    vue.modeles[1].saisie = SaisieVariable::Expression;
    for (const auto& nom : noms) cases.ajouter(qs(nom), QString(), true);
    for (const auto& c : valeurs) cases.ajouter(resumeValeur(it, c), sourceValeur(c), true);
    for (const auto& c : valeurs)
        cases.ajouter(dimensionsTexte(dimensionsDe(it, c)), QString(), true);
    for (const auto& c : valeurs) cases.ajouter(qs(c.classeNom()), QString(), true);
    // Le chemin d'une ligne, celui de son champ.
    for (const auto& nom : noms) vue.entetesLignes << vue.expression + accesChamp(qs(nom));
}

void releverElements(Interpreteur& it, VueVariable& vue, const Valeur& v) {
    Cases cases{vue};
    vue.genre = VueVariable::Genre::Elements;
    const std::size_t n = v.nelem();
    if (!grandeur(vue, (double)n * (double)v.champs().size(), CASES_MAX)) return;
    vue.lignes = (int)n;
    for (const std::string& nom : v.champs()) {
        ColonneVariable c;
        c.entete = qs(nom);
        c.motif = vue.expression + QStringLiteral("(%1)") + accesChamp(c.entete);
        vue.modeles.push_back(c);
        for (std::size_t k = 0; k < n; ++k) {
            const Valeur e = v.champ(nom, k);
            cases.ajouter(resumeValeur(it, e), sourceValeur(e), true);
        }
    }
    vue.colonnes = (int)vue.modeles.size();
}

void relever(Interpreteur& it, VueVariable& vue, const Valeur& v) {
    using Genre = VueVariable::Genre;
    vue.classe = qs(v.classeNom());
    vue.dims = dimensionsDe(it, v);
    vue.taille = dimensionsTexte(vue.dims);

    if (v.estCreux()) {
        vue.message = QStringLiteral("Le contenu d'un tableau creux ne se montre pas ici ; "
                                     "full(%1) en rend un plein.").arg(vue.expression);
        return;
    }
    if (v.classe == Classe::Objet && (v.nomObjet == "table" || v.nomObjet == "timetable")) {
        releverTable(it, vue);
        return;
    }
    const bool grille = estGrille(v);
    if (v.estStructure() && !grille) {
        if (v.nelem() == 1) releverChamps(it, vue, v);
        else if (v.classe == Classe::Structure) releverElements(it, vue, v);
        else vue.message = QStringLiteral("Tableau d'objets %1.").arg(vue.classe);
        return;
    }
    if (v.estFonction()) {
        std::vector<Valeur> args = {v};
        vue.message = qs(it.appeler("func2str", args, 1).at(0).versTexte());
        return;
    }

    // Un tableau : la page demandée, ramenée dans ses bornes.
    vue.lignes = vue.dims.value(0);
    vue.colonnes = vue.dims.value(1);
    double pageMax = (double)vue.lignes * vue.colonnes;
    std::size_t debut = 0, pas = (std::size_t)vue.lignes * (std::size_t)vue.colonnes;
    QVector<int> page;
    for (int d = 2; d < vue.dims.size(); ++d) {
        const int p = std::max(1, std::min(vue.dims[d], vue.page.value(d - 2, 1)));
        page << p;
        debut += pas * (std::size_t)(p - 1);
        pas *= (std::size_t)vue.dims[d];
    }
    vue.page = page;
    const std::size_t n = (std::size_t)vue.lignes * (std::size_t)vue.colonnes;
    if (pas == 0) pageMax = 0;

    Cases cases{vue};
    if (v.estNumerique() || v.classe == Classe::Logique) {
        if (!grandeur(vue, pageMax, NOMBRES_MAX)) return;
        vue.genre = Genre::Nombres;
        if (pas == 0) return;
        vue.re.reserve((qsizetype)n);
        for (std::size_t k = 0; k < n; ++k) vue.re.push_back(v.re[debut + k]);
        if (v.estComplexe())
            for (std::size_t k = 0; k < n; ++k) vue.im.push_back(v.im[debut + k]);
        return;
    }
    if (!grandeur(vue, pageMax, CASES_MAX)) return;
    if (v.estTexte()) {
        vue.genre = Genre::Caracteres;
        std::vector<Valeur> args = {v};
        if (vue.dims.size() > 2) {
            vue.genre = Genre::Autre;
            vue.message = QStringLiteral("Tableau de caractères à %1 dimensions.")
                              .arg(vue.dims.size());
            return;
        }
        if (vue.lignes <= 1) {
            const QString t = qs(v.versTexte());
            cases.ajouter(t, surUneLigne(t) ? t : QString(), false);
        } else {
            const Valeur lignes = it.appeler("cellstr", args, 1).at(0);
            for (const Valeur& c : lignes.cellules) {
                const QString t = qs(c.versTexte());
                cases.ajouter(t, surUneLigne(t) ? t : QString(), false);
            }
        }
        vue.lignes = (int)vue.textes.size();
        vue.colonnes = 1;
        return;
    }
    if (v.estChaine()) {
        vue.genre = Genre::Textes;
        for (std::size_t k = 0; pas && k < n; ++k) {
            const std::string& t = v.chaines[debut + k];
            const QString texte = estManquante(t) ? QStringLiteral("<missing>") : qs(t);
            cases.ajouter(texte, surUneLigne(texte) ? texte : QString(), false);
        }
        return;
    }
    if (v.estCellule()) {
        vue.genre = Genre::Cellules;
        for (std::size_t k = 0; pas && k < n; ++k) {
            const Valeur& c = v.cellules[debut + k];
            cases.ajouter(resumeValeur(it, c), sourceValeur(c), true);
        }
        return;
    }
    if (grille) {
        vue.genre = Genre::Grille;
        vue.saisie = saisieGrille(v.nomObjet);
        vue.format = formatGrille(v);
        if (pas) casesDeGrille(it, vue, v, debut, n);
        return;
    }
    vue.message = QStringLiteral("Une valeur de classe %1.").arg(vue.classe);
}

}  // namespace

bool estNomValide(const QString& nom) {
    static const QRegularExpression forme(QStringLiteral("^[A-Za-z][A-Za-z0-9_]{0,2047}$"));
    static const QSet<QString> reserves = {
        QStringLiteral("break"),    QStringLiteral("case"),      QStringLiteral("catch"),
        QStringLiteral("classdef"), QStringLiteral("continue"),  QStringLiteral("else"),
        QStringLiteral("elseif"),   QStringLiteral("end"),       QStringLiteral("for"),
        QStringLiteral("function"), QStringLiteral("global"),    QStringLiteral("if"),
        QStringLiteral("otherwise"), QStringLiteral("parfor"),   QStringLiteral("persistent"),
        QStringLiteral("return"),   QStringLiteral("spmd"),      QStringLiteral("switch"),
        QStringLiteral("try"),      QStringLiteral("while")};
    return forme.match(nom).hasMatch() && !reserves.contains(nom);
}

QVector<int> dimensionsDe(Interpreteur& it, const Valeur& v) {
    QVector<int> dims;
    if (v.classe == Classe::Objet) {
        try {
            std::vector<Valeur> args = {v};
            auto r = it.appeler("size", args, 1);
            if (!r.empty())
                for (double x : r[0].re) dims << (int)x;
        } catch (const ErreurMatlab&) {
            dims.clear();
        }
        if (dims.size() >= 2) return dims;
        dims.clear();
    }
    for (int d : v.dims) dims << d;
    while (dims.size() < 2) dims << 1;
    return dims;
}

QString dimensionsTexte(const QVector<int>& dims) {
    QStringList s;
    for (int d : dims) s << QString::number(d);
    return s.join(QLatin1Char('x'));
}

QString nombreExact(double re, double im) {
    auto un = [](double x) {
        if (std::isnan(x)) return QStringLiteral("NaN");
        if (std::isinf(x)) return x > 0 ? QStringLiteral("Inf") : QStringLiteral("-Inf");
        for (int chiffres = 15; chiffres < 17; ++chiffres) {
            const QString t = QString::number(x, 'g', chiffres);
            if (t.toDouble() == x) return t;
        }
        return QString::number(x, 'g', 17);
    };
    if (im == 0) return un(re);
    // NaN et Inf ne s'écrivent pas devant « i » : « Infi » est un nom.
    if (std::isnan(im) || std::isinf(im))
        return QStringLiteral("complex(%1,%2)").arg(un(re), un(im));
    const QString t = un(im);
    return un(re) + (t.startsWith(QLatin1Char('-')) ? QString() : QStringLiteral("+")) + t +
           QLatin1Char('i');
}

QString nombreCourt(double re, double im) {
    auto un = [](double x) {
        if (std::isnan(x)) return QStringLiteral("NaN");
        if (std::isinf(x)) return x > 0 ? QStringLiteral("Inf") : QStringLiteral("-Inf");
        const double a = std::fabs(x);
        if (x == std::floor(x) && a < 1e9) return QString::number(x, 'f', 0);
        if (a >= 1e-3 && a < 1e5) return QString::number(x, 'f', 4);
        return QString::number(x, 'e', 4);
    };
    if (im == 0) return un(re);
    const QString t = un(std::fabs(im));
    return un(re) + (im < 0 ? QStringLiteral(" - ") : QStringLiteral(" + ")) + t +
           QLatin1Char('i');
}

QString resumeValeur(Interpreteur& it, const Valeur& v) {
    const QVector<int> dims = dimensionsDe(it, v);
    if (v.estScalaire() && (v.estNumerique() || v.classe == Classe::Logique) && !v.estCreux())
        return v.estComplexe() ? nombreCourt(v.re[0], v.im[0])
                               : QString::number(v.re[0], 'g', 6);
    if (v.estTexte() && v.nlignes() <= 1 && v.dims.size() == 2)
        return QStringLiteral("'") + qs(v.versTexte()).left(60) + QStringLiteral("'");
    if (v.estChaine() && v.chaines.size() == 1)
        return estManquante(v.chaines[0])
                   ? QStringLiteral("<missing>")
                   : QStringLiteral("\"") + qs(v.chaines[0]).left(60) + QStringLiteral("\"");
    // Un petit vecteur numerique se lit d'un coup d'oeil : on le montre.
    if (v.estNumerique() && !v.estComplexe() && !v.estCreux() && v.dims.size() == 2 &&
        (v.nlignes() == 1 || v.ncolonnes() == 1) && v.re.size() <= 8 && !v.re.empty()) {
        QStringList morceaux;
        for (double x : v.re) morceaux << QString::number(x, 'g', 5);
        const QString entre = v.nlignes() == 1 ? QStringLiteral(" ") : QStringLiteral(";");
        return QStringLiteral("[") + morceaux.join(entre) + QStringLiteral("]");
    }
    if (v.estVide() && v.classe == Classe::Double && dims == QVector<int>({0, 0}))
        return QStringLiteral("[]");
    // Sinon sa forme, entre chevrons, comme le fait MATLAB.
    return QStringLiteral("<%1 %2>").arg(dimensionsTexte(dims), qs(v.classeNom()));
}

QString sourceValeur(const Valeur& v) {
    if (v.dims.size() != 2 || v.estCreux()) return QString();
    const std::size_t n = v.nelem(), lignes = (std::size_t)v.nlignes();
    const bool vide = v.nlignes() == 0 && v.ncolonnes() == 0;
    if (v.estTexte()) {
        if (vide) return QStringLiteral("''");
        const QString t = qs(v.versTexte());
        if (v.nlignes() != 1 || n > 10000 || !surUneLigne(t)) return QString();
        return entreGuillemets(t, QLatin1Char('\''));
    }
    if (n > 100 || (n == 0 && !vide)) return QString();
    auto tableau = [&](const std::function<QString(std::size_t)>& element) {
        QStringList rangs;
        for (std::size_t i = 0; i < lignes; ++i) {
            QStringList rang;
            for (std::size_t j = 0; j < n / lignes; ++j) rang << element(i + lignes * j);
            rangs << rang.join(QLatin1Char(' '));
        }
        const QString t = rangs.join(QLatin1Char(';'));
        return n == 1 ? t : QLatin1Char('[') + t + QLatin1Char(']');
    };
    if (v.estChaine()) {
        if (vide) return QString();
        for (const auto& t : v.chaines)
            if (!estManquante(t) && !surUneLigne(qs(t))) return QString();
        return tableau([&](std::size_t k) {
            return estManquante(v.chaines[k])
                       ? QStringLiteral("missing")
                       : entreGuillemets(qs(v.chaines[k]), QLatin1Char('"'));
        });
    }
    if (v.classe == Classe::Logique)
        return vide ? QString() : tableau([&](std::size_t k) {
            return v.re[k] != 0 ? QStringLiteral("true") : QStringLiteral("false");
        });
    if (v.estNumerique()) {
        const QString t = vide ? QStringLiteral("[]") : tableau([&](std::size_t k) {
            return nombreExact(v.re[k], v.estComplexe() ? v.im[k] : 0);
        });
        // La classe reste celle qu'elle est : 5 seul serait un double.
        return v.classe == Classe::Double ? t : QStringLiteral("%1(%2)").arg(qs(v.classeNom()), t);
    }
    if (v.estCellule() && vide) return QStringLiteral("{}");
    return QString();
}

VueVariable releverVariable(Interpreteur& it, const SuiviVariable& suivi) {
    VueVariable vue;
    vue.expression = suivi.expression;
    vue.page = suivi.page;
    static const QRegularExpression debut(QStringLiteral("^[A-Za-z]\\w*"));
    const QString racine = debut.match(suivi.expression).captured(0);
    if (racine.isEmpty() || !it.existeVariable(racine.toStdString())) {
        vue.message = QStringLiteral("La variable « %1 » n'existe pas.")
                          .arg(racine.isEmpty() ? suivi.expression : racine);
        return vue;
    }
    try {
        const Valeur v = racine == suivi.expression ? it.lireVariable(racine.toStdString())
                                                    : evaluer(it, suivi.expression);
        vue.existe = true;
        relever(it, vue, v);
    } catch (const InterruptionUtilisateur&) {
        vue.genre = VueVariable::Genre::Autre;
        vue.interrompue = true;
        vue.message = QStringLiteral("Lecture interrompue.");
    } catch (const ErreurMatlab& e) {
        vue.genre = VueVariable::Genre::Autre;
        vue.message = qs(e.message);
    } catch (const std::exception& e) {
        vue.genre = VueVariable::Genre::Autre;
        vue.message = QString::fromUtf8(e.what());
    } catch (...) {
        vue.genre = VueVariable::Genre::Autre;
        vue.message = QStringLiteral("Lecture interrompue.");
    }
    if (vue.genre == VueVariable::Genre::Autre) {
        vue.lignes = vue.colonnes = 0;
        vue.textes.clear();
        vue.sources.clear();
        vue.ouvrables.clear();
        vue.modeles.clear();
        vue.entetesLignes.clear();
    }
    return vue;
}

StatistiquesVariable statistiquesDe(const Valeur& v, bool ignorerNaN, std::size_t elementsMax) {
    StatistiquesVariable s;
    if (!(v.estNumerique() || v.classe == Classe::Logique) || v.estComplexe() || v.estCreux() ||
        v.re.empty() || v.re.size() > elementsMax)
        return s;
    const double nan = std::numeric_limits<double>::quiet_NaN();
    std::vector<double> x;
    x.reserve(v.re.size());
    for (double e : v.re)
        if (!std::isnan(e)) x.push_back(e);
    const bool troue = x.size() != v.re.size() && !ignorerNaN;
    s.calculees = true;
    for (double& valeur : s.valeurs) valeur = nan;
    if (x.empty()) return s;
    std::sort(x.begin(), x.end());
    s.valeurs[s.Min] = x.front();
    s.valeurs[s.Max] = x.back();
    // MODE compte les valeurs, et les NaN n'en sont pas.
    std::size_t plus = 0;
    for (std::size_t k = 0; k < x.size();) {
        std::size_t fin = k;
        while (fin < x.size() && x[fin] == x[k]) ++fin;
        if (fin - k > plus) {
            plus = fin - k;
            s.valeurs[s.Mode] = x[k];
        }
        k = fin;
    }
    s.valeurs[s.Etendue] = x.back() - x.front();
    if (troue) return s;
    const double n = (double)x.size();
    double somme = 0;
    for (double e : x) somme += e;
    const double moyenne = somme / n;
    double carres = 0, reste = 0;
    for (double e : x) {
        carres += (e - moyenne) * (e - moyenne);
        reste += e - moyenne;
    }
    s.valeurs[s.Moyenne] = moyenne;
    const std::size_t m = x.size() / 2;
    s.valeurs[s.Mediane] = x.size() % 2 ? x[m] : x[m - 1] + (x[m] - x[m - 1]) / 2;
    s.valeurs[s.Variance] = x.size() == 1 ? 0 : (carres - reste * reste / n) / (n - 1);
    s.valeurs[s.EcartType] = std::sqrt(s.valeurs[s.Variance]);
    return s;
}
