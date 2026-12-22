// VueVariable.h — ce que l'éditeur de variables et l'espace de travail
// montrent d'une variable, relevé en une fois dans le fil de calcul.
//
// La fenêtre ne lit jamais l'interpréteur : elle demande qu'on suive une
// expression — « A », « s.mesures{2} » —, et reçoit après chaque commande
// les cases à peindre, avec le texte qu'on y retape.
#pragma once

#include <QByteArray>
#include <QString>
#include <QStringList>
#include <QVector>
#include <string>

#include "matlibre/Valeur.h"

namespace matlibre {
class Interpreteur;
}

// Une expression à suivre ; PAGE donne les indices au-delà du deuxième,
// pour un tableau à plus de deux dimensions.
struct SuiviVariable {
    QString expression;
    QVector<int> page;
};

// Comment un texte tapé dans une case devient une valeur MATLAB.
enum class SaisieVariable {
    Aucune,       // la case ne se change pas sur place
    Expression,   // le texte est une expression : 3, 'abc', [1 2]
    Nombre,       // de même, et une case vide vaut 0
    Texte,        // le texte lui-même, mis entre guillemets
    Date,         // une expression, ou une date telle qu'elle se lit
    Duree,        // de même, pour 01:30:00
    DureeCalendaire,   // une expression ; montrée « 1y 2mo »
};

struct ColonneVariable {
    QString entete;
    QString motif;   // la case de la ligne %1, telle qu'un programme l'écrit
    SaisieVariable saisie = SaisieVariable::Expression;
    QString format;  // celui où se lisent ses dates ou ses durées
};

struct VueVariable {
    enum class Genre {
        Nombres,      // numérique ou logique, une page
        Textes,       // tableau de string
        Caracteres,   // char : une case par ligne
        Cellules,
        Grille,       // datetime, duration, categorical
        Champs,       // structure ou objet scalaire : une ligne par champ
        Elements,     // tableau de structures : une ligne par élément
        Table,
        Autre,        // rien à montrer : MESSAGE dit pourquoi
    };
    QString expression;
    bool existe = false;
    bool interrompue = false;   // Ctrl-C pendant le relevé
    QString message;
    Genre genre = Genre::Autre;
    SaisieVariable saisie = SaisieVariable::Expression;   // d'une Grille
    QString format;             // le sien, s'il n'est pas celui par défaut
    QString classe, taille;
    QVector<int> dims, page;
    int lignes = 0, colonnes = 0;
    // Les cases, colonne par colonne. Des nombres pour le genre Nombres ;
    // ailleurs le texte montré, celui qu'on retape (nul : la case ne se
    // change pas sur place), et si le double-clic ouvre la case.
    QVector<double> re, im;
    QStringList textes, sources;
    QByteArray ouvrables;
    QVector<ColonneVariable> modeles;   // Champs, Elements et Table
    QStringList entetesLignes;
};

VueVariable releverVariable(matlibre::Interpreteur& it, const SuiviVariable& suivi);

// La taille que dit la classe d'un objet — une table a des lignes et des
// variables —, celle du tableau sinon.
QVector<int> dimensionsDe(matlibre::Interpreteur& it, const matlibre::Valeur& v);
QString dimensionsTexte(const QVector<int>& dims);
// Le résumé d'une valeur, sur une ligne.
QString resumeValeur(matlibre::Interpreteur& it, const matlibre::Valeur& v);
// La valeur telle qu'un programme la réécrit ; nulle quand elle est trop
// grande ou d'une autre nature.
QString sourceValeur(const matlibre::Valeur& v);
// Un nombre comme « format short », et avec tous ses chiffres.
QString nombreCourt(double re, double im = 0);
QString nombreExact(double re, double im = 0);
// Un nom de variable permis.
bool estNomValide(const QString& nom);

// Les statistiques de l'espace de travail, celles des fonctions du même
// nom : min et max passent les NaN, les autres rendent NaN — sauf si l'on
// demande de les ignorer.
struct StatistiquesVariable {
    enum { Min, Max, Etendue, Moyenne, Mediane, Mode, Variance, EcartType, Nombre };
    bool calculees = false;
    double valeurs[Nombre] = {};
};
StatistiquesVariable statistiquesDe(const matlibre::Valeur& v, bool ignorerNaN,
                                    std::size_t elementsMax = 500000);
