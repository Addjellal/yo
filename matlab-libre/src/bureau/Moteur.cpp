// Moteur.cpp — l'interpréteur dans son fil, et ce qu'il publie.
#include "Moteur.h"

#include <QCoreApplication>
#include <algorithm>
#include <stdexcept>

#include <QDir>
#include <QElapsedTimer>
#include <QFileInfo>
#include <QStringList>
#include <QTimer>
#include <ostream>
#include <chrono>
#include <cstring>
#include <functional>
#include <sstream>
#include <streambuf>

#include "matlibre/Affichage.h"
#include "matlibre/Bibliotheque.h"
#include "matlibre/Erreur.h"
#include "matlibre/Deboguage.h"
#include "matlibre/Arbre.h"
#include "matlibre/Installation.h"
#include "matlibre/Interpreteur.h"

using namespace matlibre;

namespace {

// Tampon de sortie qui pousse le texte vers le fil graphique au fil de
// l'eau : une boucle qui affiche pendant une minute se voit avancer, au
// lieu de tout livrer à la fin.
//
// Mais pas à chaque ligne. Afficher un vecteur de dix millions
// d'éléments postait dix millions de signaux dans la file du fil
// graphique : la fenêtre ne répondait plus, et Windows proposait de tuer
// le programme. On groupe donc : on envoie quand il y a de quoi remplir
// un paquet, ou quand assez de temps a passé pour qu'on voie avancer.
class TamponVersSignal : public std::streambuf {
public:
    explicit TamponVersSignal(Moteur* moteur)
        : moteur_(moteur), dernier_(std::chrono::steady_clock::now()) {}

protected:
    int overflow(int c) override {
        if (c == EOF) return 0;
        attente_ += (char)c;
        if (c == '\n') viderSiCestLeMoment();
        else if (attente_.size() >= TAILLE_PAQUET) vider();
        return c;
    }
    std::streamsize xsputn(const char* s, std::streamsize n) override {
        attente_.append(s, (std::size_t)n);
        if (attente_.size() >= TAILLE_PAQUET) vider();
        else if (attente_.find('\n') != std::string::npos) viderSiCestLeMoment();
        return n;
    }
    // « fprintf » demande une purge a chaque appel : c'est ce qu'il faut
    // pour qu'une ligne isolee paraisse tout de suite, mais pas pour que
    // vingt mille lignes fassent vingt mille signaux. On respecte donc le
    // meme delai — une ligne apres un silence part immediatement, une
    // rafale se groupe.
    int sync() override {
        viderSiCestLeMoment();
        return 0;
    }

public:
    // A la fin d'une commande : plus rien ne doit rester en attente.
    void forcer() { vider(); }

private:
    // Assez gros pour que dix millions de lignes tiennent en quelques
    // centaines de signaux ; assez petit pour que la console reste vive.
    static const std::size_t TAILLE_PAQUET = 16384;
    static const int DELAI_MS = 40;

    void viderSiCestLeMoment() {
        auto maintenant = std::chrono::steady_clock::now();
        auto ecoule = std::chrono::duration_cast<std::chrono::milliseconds>(
                          maintenant - dernier_).count();
        if (ecoule >= DELAI_MS) vider();
    }

    void vider() {
        if (attente_.empty()) return;
        moteur_->attendreLaFenetre();
        emit moteur_->sortieProduite(QString::fromUtf8(attente_.data(),
                                                       (int)attente_.size()));
        attente_.clear();
        dernier_ = std::chrono::steady_clock::now();
    }
    Moteur* moteur_;
    std::string attente_;
    std::chrono::steady_clock::time_point dernier_;
};

// Empreinte du contenu d'une figure : ce qui, en changeant, doit faire
// repeindre et remonter la fenetre. On melange les nombres eux-memes, et
// pas seulement les tailles : « ax.XTick = [...] » ne change aucune
// dimension mais change bien l'image.
std::uint64_t melanger(std::uint64_t graine, std::uint64_t valeur) {
    graine ^= valeur + 0x9e3779b97f4a7c15ULL + (graine << 6) + (graine >> 2);
    return graine;
}

std::uint64_t melangerReels(std::uint64_t graine, const std::vector<double>& v) {
    graine = melanger(graine, v.size());
    // Un tracé d'un million de points ne se relit pas en entier a chaque
    // commande : on echantillonne, et l'on garde les deux bouts.
    std::size_t pas = v.size() > 512 ? v.size() / 512 : 1;
    for (std::size_t k = 0; k < v.size(); k += pas) {
        std::uint64_t bits;
        double x = v[k];
        std::memcpy(&bits, &x, sizeof(bits));
        graine = melanger(graine, bits);
    }
    if (!v.empty()) {
        std::uint64_t bits;
        double x = v.back();
        std::memcpy(&bits, &x, sizeof(bits));
        graine = melanger(graine, bits);
    }
    return graine;
}

std::uint64_t melangerTexte(std::uint64_t graine, const std::string& s) {
    return melanger(graine, std::hash<std::string>{}(s));
}

std::uint64_t melangerAspect(std::uint64_t h, const AspectTexte& t) {
    for (const auto* e : {&t.couleur, &t.police, &t.graisse, &t.unitesPolice, &t.fond, &t.bord,
                          &t.trait, &t.unites})
        h = melangerTexte(h, *e);
    h = melanger(h, (std::uint64_t)(t.italique + 2 * t.angleDonne));
    h = melanger(h, (std::uint64_t)(unsigned char)t.horizontal);
    h = melanger(h, (std::uint64_t)(unsigned char)t.vertical);
    return melangerReels(h, {t.taille, t.angle, t.epaisseur, t.marge});
}

std::uint64_t melangerTuile(std::uint64_t h, const Tuile& t) {
    h = melanger(h, (std::uint64_t)t.numero);
    h = melanger(h, (std::uint64_t)t.emprise[0]);
    h = melanger(h, (std::uint64_t)t.emprise[1]);
    return melangerTexte(h, t.bord);
}

// Les textes et la place d'un axe, d'une mosaïque ou d'un titre commun.
std::uint64_t melangerCadre(std::uint64_t h, const Axes& a) {
    for (const auto* e : {&a.titre, &a.sousTitre, &a.etiquetteX, &a.etiquetteY})
        h = melangerTexte(h, *e);
    for (const auto& e : a.textes) {
        h = melangerTexte(h, e.first);
        h = melanger(h, (std::uint64_t)e.second.visible);
        h = melangerAspect(h, e.second.aspect);
    }
    for (const auto& e : a.interpretes) h = melangerTexte(melangerTexte(h, e.first), e.second);
    h = melanger(h, (std::uint64_t)(unsigned char)a.alignementTitre);
    h = melanger(h, (std::uint64_t)a.axesVisibles);
    h = melanger(h, (std::uint64_t)(a.positionManuelle + 2 * a.boiteImposee));
    h = melanger(h, (std::uint64_t)a.conteneur);
    h = melanger(h, (std::uint64_t)a.mosaique);
    h = melangerTuile(h, a.tuile);
    return melangerReels(h, {a.posGauche, a.posBas, a.posLargeur, a.posHauteur});
}

// Ce qui quitte ce fil d'une série : ses valeurs MATLAB restent, sauf les deux
// que le dessin lit, refaites à neuf.
void detacherValeurs(Serie& s) {
    s.donneesUtilisateur = Valeur::vide();
    const auto coupe = s.communes.autres.find("clipping");
    const std::string decoupe =
        coupe == s.communes.autres.end() ? std::string() : coupe->second.versTexte();
    const double opacite = opaciteBord(s);
    s.communes = Communes();
    s.propres.clear();
    if (!decoupe.empty()) s.communes.autres["clipping"] = Valeur::texte(decoupe);
    if (opacite != 1) s.propres["edgealpha"] = Valeur::scalaire(opacite);
}

std::uint64_t empreinteFigure(const Figure& f) {
    std::uint64_t h = 1469598103934665603ULL;
    h = melanger(h, (std::uint64_t)f.largeur);
    h = melanger(h, (std::uint64_t)f.hauteur);
    h = melanger(h, (std::uint64_t)f.gauche);
    h = melanger(h, (std::uint64_t)f.bas);
    h = melanger(h, (std::uint64_t)f.placee);
    h = melanger(h, (std::uint64_t)f.revisionPlace);
    h = melanger(h, (std::uint64_t)f.defilement.commande * 2 + f.defilement.permis);
    h = melangerTexte(h, f.nom);
    h = melangerTexte(h, f.outilSouris);
    h = melangerTexte(h, f.couleur);
    h = melanger(h, (std::uint64_t)f.titreNumero);
    h = melanger(h, (std::uint64_t)f.visible);
    h = melanger(h, (std::uint64_t)f.axeCourant);
    h = melangerReels(h, f.palette);
    h = melanger(h, (std::uint64_t)f.saisiePoints);
    for (const auto& a : f.axes) {
        if (!a) {
            h = melanger(h, 0);
            continue;
        }
        h = melangerCadre(h, *a);
        h = melangerTexte(h, a->etiquetteZ);
        h = melangerTexte(h, a->fond);
        for (const auto* t : {&a->tuileBarre, &a->tuileLegende}) h = melangerTuile(h, *t);
        h = melangerTexte(h, a->positionBarre);
        h = melangerTexte(h, a->positionLegende);
        h = melangerTexte(h, a->etiquetteBarre);
        for (const auto& e : a->etiquettesTicksBarre) h = melangerTexte(h, e);
        h = melangerReels(h, a->ticksBarre);
        h = melanger(h, (std::uint64_t)(a->barreCouleurs + 2 * a->legendeHorizontale +
                                        4 * a->boiteLegende));
        h = melanger(h, (std::uint64_t)a->grille);
        h = melanger(h, (std::uint64_t)a->tenir);
        h = melanger(h, (std::uint64_t)a->logX);
        h = melanger(h, (std::uint64_t)a->logY);
        h = melanger(h, (std::uint64_t)a->boite);
        h = melanger(h, (std::uint64_t)a->donneesManuelles * 2 + (std::uint64_t)a->boiteManuelle);
        for (int k = 0; k < 3; ++k) {
            h = melanger(h, std::hash<double>{}(a->rapportDonnees[k]));
            h = melanger(h, std::hash<double>{}(a->rapportBoite[k]));
        }
        h = melangerReels(h, std::vector<double>(a->marges, a->marges + 4));
        h = melanger(h, (std::uint64_t)a->position);
        h = melanger(h, (std::uint64_t)a->positionFin);
        h = melanger(h, (std::uint64_t)a->rangee);
        h = melanger(h, (std::uint64_t)a->colonne);
        h = melanger(h, (std::uint64_t)a->limitesManuellesX);
        h = melanger(h, (std::uint64_t)a->limitesManuellesY);
        h = melangerReels(h, {a->xmin, a->xmax, a->ymin, a->ymax, a->taillePolice});
        // Le point de vue, la troisieme dimension, le second axe des
        // ordonnees, le sens des axes : « view(30, 40) » ou une rotation a
        // la souris doivent repeindre.
        h = melanger(h, (std::uint64_t)a->limitesManuellesZ);
        h = melanger(h, (std::uint64_t)a->limitesManuellesYDroite);
        h = melanger(h, (std::uint64_t)a->deuxOrdonnees);
        h = melanger(h, (std::uint64_t)a->xInverse);
        h = melanger(h, (std::uint64_t)a->yInverse);
        h = melangerReels(h, {a->azimut, a->elevation, a->zmin, a->zmax, a->yminDroite,
                              a->ymaxDroite});
        for (const char axe : {'x', 'y', 'z', 'd'}) {
            const Graduations& g = graduationsDe(*a, axe);
            h = melanger(h, (std::uint64_t)(g.placesImposees + 2 * g.textesImposes));
            h = melangerReels(h, g.places);
            for (const auto& e : g.textes) h = melangerTexte(h, e);
        }
        h = melanger(h, (std::uint64_t)a->legendeVisible);
        for (const auto& e : a->legende) h = melangerTexte(h, e);
        for (const auto& s : a->series) {
            h = melanger(h, (std::uint64_t)s.genre);
            h = melangerTexte(h, s.couleur);
            h = melangerTexte(h, s.style);
            h = melangerTexte(h, s.marqueur);
            h = melangerTexte(h, s.etiquette);
            h = melangerReels(h, {s.epaisseur});
            // Un texte posé, l'étiquette d'une droite, la couche d'une bande.
            h = melangerAspect(h, s.aspect);
            h = melangerTexte(h, s.legendeConstante);
            h = melanger(h, (std::uint64_t)(unsigned char)s.axeConstante);
            const auto coupe = s.communes.autres.find("clipping");
            if (coupe != s.communes.autres.end())
                h = melangerTexte(h, coupe->second.versTexte());
            h = melanger(h, (std::uint64_t)(unsigned char)s.alignement);
            h = melanger(h, (std::uint64_t)(unsigned char)s.alignementVertical);
            h = melanger(h, (std::uint64_t)(s.etiquetteHorizontale + 2 * s.auDessus +
                                            4 * s.imageDirecte));
            const auto bord = s.propres.find("edgealpha");
            if (bord != s.propres.end() && bord->second.estNumerique())
                h = melangerReels(h, bord->second.re);
            h = melanger(h, (std::uint64_t)s.hauteurImage);
            h = melanger(h, (std::uint64_t)s.largeurImage);
            h = melangerReels(h, s.x);
            h = melangerReels(h, s.y);
            h = melangerReels(h, s.z);
            // La facon de peindre : « shading interp », « lighting
            // gouraud », « material shiny », une lumiere qu'on deplace.
            h = melangerTexte(h, s.couleurBord);
            h = melangerTexte(h, s.modeFaces);
            h = melangerTexte(h, s.modeAretes);
            h = melangerTexte(h, s.eclairageFaces);
            h = melangerTexte(h, s.eclairageAretes);
            h = melangerTexte(h, s.eclairageDos);
            h = melanger(h, (std::uint64_t)s.lumiereLocale);
            h = melanger(h, (std::uint64_t)(s.visible + 2 * s.compteLimites +
                                            4 * s.horsLegende));
            h = melangerReels(h, {s.opacite, s.forceAmbiante, s.forceDiffuse,
                                  s.forceSpeculaire, s.exposantSpeculaire,
                                  s.reflexionSpeculaire, s.couleurLumiere[0],
                                  s.couleurLumiere[1], s.couleurLumiere[2]});
            // Les objets composés : barres, histogrammes, barres d'erreur.
            h = melanger(h, (std::uint64_t)(s.empilees + 2 * s.couchees + 4 * s.contourSeul +
                                            8 * s.facesVides + 16 * s.bordImpose));
            h = melangerReels(h, {s.pied, s.largeurBarre, s.tailleCapuchon, s.tailleMarqueur});
            h = melangerReels(h, s.basesBarres);
            h = melangerReels(h, s.bordsClasses);
            for (const auto& e : s.ecarts) h = melangerReels(h, e);
            h = melangerReels(h, s.valeursCouleurPoints);
            const std::size_t pasCouleurs = 1 + s.couleursPoints.size() / 512;
            for (std::size_t k = 0; k < s.couleursPoints.size(); k += pasCouleurs)
                h = melangerTexte(h, s.couleursPoints[k]);
            h = melangerReels(h, s.airesPoints);
            h = melangerTexte(h, s.couleurFaceMarqueur);
            h = melangerTexte(h, s.couleurBordMarqueur);
            h = melangerReels(h, s.normalesSommets);
            h = melangerReels(h, s.valeursSommets);
            // Les bulles de données : en poser une, la déplacer, la changer.
            for (const auto& b : s.bulles) {
                h = melanger(h, (std::uint64_t)b.identifiant);
                h = melanger(h, (std::uint64_t)b.indice);
                h = melanger(h, (std::uint64_t)b.visible);
                h = melanger(h, (std::uint64_t)b.accrochee);
                h = melanger(h, (std::uint64_t)b.positionImposee);
                h = melangerTexte(h, b.position);
                h = melangerTexte(h, b.interprete);
                h = melangerTexte(h, b.anglePolice);
                h = melangerReels(h, {b.taillePolice, b.point[0], b.point[1], b.point[2]});
                for (const auto& l : b.lignes) h = melangerTexte(h, l);
            }
            h = melanger(h, s.bulles.size());
        }
        h = melangerReels(h, {a->couleurAmbiante[0], a->couleurAmbiante[1],
                              a->couleurAmbiante[2]});
    }
    for (const auto& m : f.mosaiques) {
        h = melangerCadre(h, *m);
        for (const int n : {m->identifiant, m->lignes, m->colonnes, (int)m->parColonnes})
            h = melanger(h, (std::uint64_t)n);
        for (const auto* e : {&m->arrangement, &m->espacement, &m->marge})
            h = melangerTexte(h, *e);
    }
    for (const auto& t : f.titresCommuns) h = melangerCadre(h, *t);
    // Les contrôles : un clic, un « set » ou un rappel qui en crée un doivent
    // se voir dans la fenêtre.
    h = melangerTexte(h, f.etatFenetre);
    h = melanger(h, (std::uint64_t)f.sansMenu);
    h = melanger(h, (std::uint64_t)f.sansOutils);
    h = melanger(h, (std::uint64_t)f.fermetureGeree);
    for (const auto& c : f.controles) {
        h = melanger(h, (std::uint64_t)c.identifiant);
        h = melanger(h, (std::uint64_t)c.parent);
        h = melanger(h, (std::uint64_t)c.genre);
        h = melanger(h, c.revision);
        h = melanger(h, (std::uint64_t)c.app.defilement.commande);
        h = melanger(h, (std::uint64_t)c.visible);
        h = melanger(h, (std::uint64_t)c.selection);
        h = melangerTexte(h, c.actif);
        h = melangerTexte(h, c.unites);
        h = melangerTexte(h, c.titre);
        h = melangerReels(h, c.valeur);
        h = melangerReels(h, {c.jauge});
        h = melangerTexte(h, c.icone);
        h = melangerReels(h, {c.position[0], c.position[1], c.position[2], c.position[3],
                              c.minimum, c.maximum});
        for (const auto& l : c.chaine) h = melangerTexte(h, l);
    }
    return h;
}

}  // namespace

// Le chemin de l'executable est releve ici, dans le fil graphique qui
// construit le moteur : « applicationFilePath » n'est pas garanti sur un
// autre fil, et « demarrer » tourne dans le fil de calcul.
Moteur::Moteur(QObject* parent)
    : QObject(parent), cheminExecutable_(QCoreApplication::applicationFilePath()) {}

// Purge complete : tout ce qui attend part vers le fil graphique. A
// appeler quand une commande finit, pas au milieu d'une rafale.
void Moteur::viderSortie() {
    if (flux_) flux_->flush();
    if (tamponConcret_) static_cast<TamponVersSignal*>(tamponConcret_)->forcer();
}

Moteur::~Moteur() = default;

void Moteur::demarrer() {
    it_ = std::make_unique<Interpreteur>();
    auto tampon = std::make_unique<TamponVersSignal>(this);
    tamponConcret_ = tampon.get();
    tampon_ = std::move(tampon);
    flux_ = std::make_unique<std::ostream>(tampon_.get());
    it_->installerBibliotheque();
    // Les toolboxes sont des fichiers .m : sans elles sur le chemin, le
    // bureau n'aurait que les fonctions natives, et l'aide n'aurait pas
    // ses fiches. La console les charge de la meme facon.
    chargerToolboxes(*it_, racineToolboxes(cheminExecutable_.toStdString()));
    it_->definirSortie(flux_.get());
    // Les avertissements et fprintf(2, ...) s'écrivent dans la même fenêtre.
    it_->definirErreurSortie(flux_.get());
    it_->modeInteractif = true;
    publierNoms();
    // « clc » efface la fenetre au lieu d'y ecrire « [2J[H ».
    it_->effacerEcran = [this] { emit effacementDemande(); };
    // « doc nom » ouvre le navigateur d'aide au lieu d'imprimer.
    it_->crochetDocumentation = [this](const std::string& nom) {
        emit documentationDemandee(QString::fromStdString(nom));
    };
    it_->crochetOuvrirVariable = [this](const std::string& nom) {
        emit variableDemandee(QString::fromStdString(nom));
    };
    it_->crochetInspecteur = [this](int volet) { emit inspecteurDemande(volet); };
    it_->crochetEditer = [this](const std::string& fichier) {
        emit editionDemandee(QString::fromStdString(fichier));
    };

    // Le crochet d'arret : appele par l'interpreteur avant l'instruction
    // ou se pose un point d'arret. Il rend la main quand l'utilisateur
    // reprend. Le fil de calcul dort ici ; l'interface reste vivante.
    it_->crochetArret = [this](Interpreteur& moteur, const std::string& fichier, int ligne) {
        arrete_ = true;
        // L'espace de travail est publie AVANT de dormir, depuis ce fil :
        // le fil graphique n'a ainsi rien a lire dans une structure qui
        // pourrait bouger.
        publierEtat();
        viderSortie();
        emit arreteSur(QString::fromStdString(fichier), ligne);
        int action = (int)ActionDebogueur::Continuer;
        for (;;) {
            QString expression;
            {
                std::unique_lock<std::mutex> garde(verrouArret_);
                signalArret_.wait(garde, [this] {
                    return repriseDemandee_ || !aEvaluer_.isEmpty();
                });
                if (repriseDemandee_) {
                    repriseDemandee_ = false;
                    action = actionDemandee_;
                    break;
                }
                expression = aEvaluer_;
                aEvaluer_.clear();
            }
            // « K>> » de MATLAB : on evalue dans l'espace de travail ou
            // l'execution s'est arretee, sans la reprendre.
            // Pendant l'evaluation, le fil ne dort plus : la fenetre doit
            // passer par la file des gestes au lieu d'agir en direct.
            evaluationArret_ = true;
            moteur.affichage.noterSaisie(expression.toStdString() + "\n");
            try {
                moteur.executerTexte(expression.toStdString(), "<K>>");
            } catch (const InterruptionUtilisateur&) {
                moteur.sortiePrincipale() << "Operation terminated by user.\n";
            } catch (const ErreurMatlab& e) {
                moteur.sortiePrincipale() << rapportErreur(e);
            } catch (const std::exception& e) {
                moteur.sortiePrincipale() << "Error: " << e.what() << "\n";
            } catch (...) {
                // Rien ne doit remonter : ce fil finit dans une boucle
                // d'evenements Qt, qui n'accepte aucune exception.
                moteur.sortiePrincipale() << "Error: interrompu.\n";
            }
            evaluationArret_ = false;
            viderSortie();
            publierEtat();
            if (moteur.debogueur.reprise) {   // dbcont, dbstep, dbquit, tapés
                action = -1;
                break;
            }
        }
        // C'est ici, dans le fil de calcul, que l'action prend effet :
        // l'interpréteur n'est jamais écrit depuis le fil graphique.
        // Une commande tapée l'a déjà posée.
        if (action >= 0) {
            moteur.debogueur.action = (ActionDebogueur)action;
            moteur.debogueur.hauteurPause = (int)moteur.cadres.size();
            moteur.debogueur.pasRestants = 0;
        }
        arrete_ = false;
        emit repriseEffectuee();
    };
    // Les gestes faits dans les fenêtres de figure : drawnow et pause(0)
    // les traitent ; uiwait, waitfor et pause(n) attendent en les traitant.
    it_->crochetTraiterEvenements = [this](Interpreteur&) {
        viderGestes(nullptr);
        publierFiguresBornee();
    };
    it_->crochetMontrerFigures = [this](Interpreteur&) { publierFigures(); };
    it_->crochetFocus = [this](Interpreteur&, int figure, int controle) {
        publierFigures();   // la fenêtre connaît alors le composant
        emit focusDemande(figure, controle);
    };
    it_->crochetProgres = [this](Interpreteur&, int figure, int controle, const Controle* c) {
        return suivreProgres(figure, controle, c);
    };
    it_->crochetAttenteInterface = [this](Interpreteur&, const std::function<bool()>& fini,
                                          double delai) { attendreInterface(fini, delai); };
    // Une boite modale : la fenetre l'ouvre, ce fil attend sa reponse.
    it_->crochetDialogue = [this](Interpreteur&, const Valeur& demande) {
        return attendreDialogue(demande);
    };
    // Sans cela, un script pose dans le dossier courant reste introuvable :
    // c'est la premiere chose qu'on fait dans un bureau — ecrire un
    // fichier a cote, et l'executer.
    it_->ajouterChemin(QDir::currentPath().toStdString(), true);
    dernierDossier_ = QDir::currentPath();
    emit dossierChange(dernierDossier_);
    emit pret();
    publierEtat();
}

// Ctrl-C. Appelee depuis le fil graphique pendant que le calcul tourne :
// elle ne fait que lever un drapeau atomique, que le fil de calcul lit a
// son prochain point de controle.
void Moteur::demanderArret() {
    if (it_) it_->demanderArret();
    // Le calcul peut dormir en attendant que la fenetre rattrape sa
    // sortie : on le reveille, sinon l'arret n'arriverait qu'au paquet
    // suivant.
    signalSortie_.notify_all();
    // Et s'il attend dans uiwait, on le reveille : le verrou pris a vide
    // evite qu'il s'endorme juste apres avoir lu le drapeau.
    { std::lock_guard<std::mutex> garde(verrouGestes_); }
    signalGestes_.notify_all();
}

// Le fil de calcul attend ici que la fenetre ait consomme ce qu'on lui a
// deja envoye. Sans cette retenue, afficher un vecteur de dix millions
// d'elements poste des milliers de paquets dans une file que le fil
// graphique n'a pas le temps de vider : la fenetre cesse de repondre, et
// avec elle le Ctrl-C qui l'aurait arretee.
//
// L'attente est bornee : si la fenetre ne consomme plus du tout — elle se
// ferme, une boite modale tient le fil —, le calcul repart quand meme.
void Moteur::attendreLaFenetre() {
    std::unique_lock<std::mutex> verrou(verrouSortie_);
    signalSortie_.wait_for(verrou, std::chrono::milliseconds(500), [this] {
        return paquetsEnVol_ < PAQUETS_MAX || fermeture_.load();
    });
    ++paquetsEnVol_;
}

// Appelee par la fenetre, dans son fil, quand un paquet est ecrit.
void Moteur::accuserSortie() {
    {
        std::lock_guard<std::mutex> verrou(verrouSortie_);
        if (paquetsEnVol_ > 0) --paquetsEnVol_;
    }
    signalSortie_.notify_all();
}

void Moteur::executer(const QString& texte) {
    if (!it_) return;
    occupe_ = true;
    it_->armerInterruption();
    it_->affichage.noterSaisie(texte.toStdString() + "\n");
    try {
        it_->executerTexte(texte.toStdString(), "<bureau>");
    } catch (const InterruptionUtilisateur& e) {
        // Le message de MATLAB, mot pour mot ; « dbquit » n'en écrit pas.
        if (!e.abandon) it_->sortiePrincipale() << "Operation terminated by user.\n";
    } catch (const ErreurMatlab& e) {
        it_->derniereException = it_->objetErreur(e);
        it_->sortiePrincipale() << rapportErreur(e);
        // Une faute de frappe : la commande corrigée attend dans la
        // saisie, Entrée l'exécute — comme dans MATLAB.
        const std::string correction = it_->correctionCommande(e, texte.toStdString());
        if (!correction.empty()) {
            it_->sortiePrincipale() << "\nDid you mean:\n";
            emit correctionProposee(QString::fromStdString(correction));
        }
    } catch (const std::exception& e) {
        it_->sortiePrincipale() << "Error: " << e.what() << "\n";
    } catch (...) {
        // Idem : une exception qui traverserait Qt abattrait le bureau.
        it_->sortiePrincipale() << "Error: interrompu.\n";
    }
    viderSortie();
    occupe_ = false;
    publierEtat();
    emit commandeFinie();
    programmerRappels();
}

// « Exécuter et chronométrer » : profile on, la commande, profile off, et
// le relevé part vers la fenêtre du profileur. MATLAB fait exactement
// cela quand on presse « Run and Time ».
void Moteur::executerEtChronometrer(const QString& texte) {
    if (!it_) return;
    occupe_ = true;
    it_->armerInterruption();
    it_->profil.effacer();
    it_->profil.demarrer();
    it_->affichage.noterSaisie(texte.toStdString() + "\n");
    QElapsedTimer chrono;
    chrono.start();
    try {
        it_->executerTexte(texte.toStdString(), "<bureau>");
    } catch (const InterruptionUtilisateur& e) {
        if (!e.abandon) it_->sortiePrincipale() << "Operation terminated by user.\n";
    } catch (const ErreurMatlab& e) {
        it_->derniereException = it_->objetErreur(e);
        it_->sortiePrincipale() << rapportErreur(e);
    } catch (const std::exception& e) {
        it_->sortiePrincipale() << "Error: " << e.what() << "\n";
    } catch (...) {
        it_->sortiePrincipale() << "Error: interrompu.\n";
    }
    double duree = chrono.nsecsElapsed() / 1e9;
    it_->profil.arreter();
    viderSortie();

    QVector<LigneProfil> entrees;
    for (const auto& e : it_->profil.classees()) {
        LigneProfil l;
        l.nom = QString::fromStdString(e.nom);
        l.appels = e.appels;
        l.total = e.tempsTotal;
        l.propre = e.tempsPropre;
        // Le fichier permet a la fenetre de montrer le code a cote des
        // compteurs : c'est ce qui rend un profil utile.
        if (auto f = it_->fonctionFichier(e.nom))
            l.fichier = QString::fromStdString(f->fichier);
        for (const auto& kv : e.lignes)
            l.lignes.push_back(qMakePair(kv.first, kv.second));
        entrees.push_back(l);
    }
    occupe_ = false;
    publierEtat();
    emit profilPret(entrees, duree);
    emit commandeFinie();
    programmerRappels();
}

void Moteur::changerDossier(const QString& chemin) {
    if (!it_) return;
    QDir::setCurrent(chemin);
    // ajouterChemin réindexe, et signale que le dossier courant a changé.
    it_->ajouterChemin(chemin.toStdString(), true);
    dernierDossier_ = QDir::currentPath();
    emit dossierChange(dernierDossier_);
}

void Moteur::poserPointArret(const QString& fichier, int ligne) {
    if (!it_) return;
    // Le debogueur designe un fichier par son nom court, sans dossier ni
    // extension : c'est ainsi que MATLAB nomme « dbstop in monScript ».
    QFileInfo info(fichier);
    it_->debogueur.poser(info.completeBaseName().toStdString(), ligne, std::string());
}

void Moteur::retirerPointArret(const QString& fichier, int ligne) {
    if (!it_) return;
    QFileInfo info(fichier);
    it_->debogueur.retirer(info.completeBaseName().toStdString(), ligne);
}

void Moteur::retirerTousPointsArret() {
    if (!it_) return;
    it_->debogueur.toutRetirer();
}

// Appele depuis le fil graphique pendant que le fil de calcul dort : ne
// touche donc que l'etat garde par le verrou. L'action elle-meme est posee
// dans le debogueur par le fil de calcul, a son reveil.
void Moteur::reprendre(int action) {
    {
        std::lock_guard<std::mutex> garde(verrouArret_);
        actionDemandee_ = action;
        repriseDemandee_ = true;
    }
    signalArret_.notify_all();
}

void Moteur::evaluerALArret(const QString& texte) {
    {
        std::lock_guard<std::mutex> garde(verrouArret_);
        aEvaluer_ = texte;
    }
    signalArret_.notify_all();
}

// A la fermeture : on reveille le fil arrete en lui demandant de quitter le
// debogage, ce qui deroule le script et rend la main a la boucle
// d'evenements — sans quoi « quit() » n'aurait personne pour l'entendre.
void Moteur::libererPourFermeture() {
    fermeture_ = true;
    if (it_) it_->demanderArret();
    // Un fil qui attend la fenetre doit repartir : elle ne consommera
    // plus rien.
    signalSortie_.notify_all();
    { std::lock_guard<std::mutex> garde(verrouGestes_); }
    signalGestes_.notify_all();
    reprendre((int)ActionDebogueur::Quitter);
}

// L'aide vient de l'interpreteur, dans son fil : « matlibre_aide_structuree »
// fait tout le travail, on ne fait que traduire en Qt.
void Moteur::demanderAide(const QString& nom) {
    FicheAide fiche;
    fiche.nom = nom;
    if (!it_) {
        emit aidePrete(fiche);
        return;
    }
    auto texteDe = [](const Valeur& s, const char* champ) {
        if (!s.aChamp(champ)) return QString();
        return QString::fromStdString(s.champ(champ).versTexte());
    };
    auto listeDe = [](const Valeur& s, const char* champ) {
        QStringList liste;
        if (!s.aChamp(champ)) return liste;
        Valeur v = s.champ(champ);
        if (v.classe == Classe::Cellule)
            for (const auto& c : v.cellules) liste << QString::fromStdString(c.versTexte());
        return liste;
    };
    try {
        std::vector<Valeur> args = {Valeur::texte(nom.toStdString())};
        auto sortie = it_->appeler("matlibre_aide_structuree", args, 1);
        if (!sortie.empty()) {
            const Valeur& s = sortie[0];
            fiche.resume = texteDe(s, "Resume");
            fiche.description = texteDe(s, "Description");
            fiche.texte = texteDe(s, "Texte");
            fiche.source = texteDe(s, "Source");
            fiche.fichier = texteDe(s, "Fichier");
            fiche.syntaxe = listeDe(s, "Syntaxe");
            fiche.exemples = listeDe(s, "Exemples");
            fiche.voirAussi = listeDe(s, "VoirAussi");
            fiche.trouvee = !fiche.texte.isEmpty();
        }
    } catch (...) {
        // Une aide introuvable n'est pas une erreur : la fenetre le dira.
    }
    emit aidePrete(fiche);
}

// Ce que rend MATLIBRE_SL_ICONE.
static IconeBloc iconeDepuis(const Valeur& v) {
    IconeBloc icone;
    if (!v.aChamp("elements")) return icone;
    auto vrai = [](const Valeur& x) { return !x.estVide() && x.scal() != 0.0; };
    icone.cadre = vrai(v.champ("cadre"));
    icone.opaque = vrai(v.champ("opaque"));
    icone.tourne = vrai(v.champ("tourne"));
    const Valeur elements = v.champ("elements");
    for (std::size_t k = 0; k < elements.nelem(); ++k) {
        ElementIcone e;
        const std::string genre = elements.champ("genre", k).versTexte();
        e.genre = genre == "ligne"   ? ElementIcone::Genre::Ligne
                  : genre == "face"  ? ElementIcone::Genre::Face
                  : genre == "image" ? ElementIcone::Genre::Image
                                     : ElementIcone::Genre::Texte;
        const Valeur x = elements.champ("x", k), y = elements.champ("y", k);
        for (std::size_t j = 0; j < x.nelem() && j < y.nelem(); ++j)
            e.points << QPointF(x.re[j], y.re[j]);
        e.texte = QString::fromStdString(elements.champ("texte", k).versTexte());
        e.tex = elements.champ("interprete", k).versTexte() == "tex";
        const Valeur c = elements.champ("couleur", k);
        if (c.nelem() == 3) e.couleur = QColor::fromRgbF(c.re[0], c.re[1], c.re[2]);
        const std::string h = elements.champ("horizontal", k).versTexte();
        e.horizontal = h == "left" ? -1 : h == "right" ? 1 : 0;
        const std::string vertical = elements.champ("vertical", k).versTexte();
        e.vertical = vertical == "base" ? 'l' : vertical.empty() ? 'm' : vertical[0];
        e.port = vrai(elements.champ("port", k));
        const Valeur image = elements.champ("image", k);
        if (e.genre == ElementIcone::Genre::Image && image.dims.size() == 3 &&
            image.dims[2] == 3) {
            const int m = image.dims[0], n = image.dims[1];
            const double echelle = image.classe == Classe::UInt8    ? 1.0
                                   : image.classe == Classe::UInt16 ? 255.0 / 65535.0
                                                                    : 255.0;
            e.image = QImage(n, m, QImage::Format_RGB32);
            const std::size_t plan = (std::size_t)m * (std::size_t)n;
            auto octet = [&](std::size_t rang) {
                return qBound(0, int(std::lround(image.re[rang] * echelle)), 255);
            };
            for (int i = 0; i < m; ++i)
                for (int j = 0; j < n; ++j) {
                    const std::size_t p = (std::size_t)i + (std::size_t)j * (std::size_t)m;
                    e.image.setPixel(j, i, qRgb(octet(p), octet(p + plan), octet(p + 2 * plan)));
                }
        }
        if (!e.points.isEmpty()) icone.elements.push_back(e);
    }
    return icone;
}

// La geometrie d'un schema : ou se place chaque bloc, et par ou passe
// chaque lien. C'est MATLIBRE_SL_GEOMETRIE qui la calcule — la meme que
// celle dont OPEN_SYSTEM tire sa figure —, si bien que la toile de
// l'editeur et la figure montrent la meme chose.
void Moteur::demanderSchemaSimulink(const QString& nom) {
    SchemaSimulink schema;
    schema.nom = nom;
    if (!it_) {
        schema.erreur = QStringLiteral("l'interpreteur n'est pas pret");
        emit schemaSimulinkPret(schema);
        return;
    }
    // Le nom peut porter un chemin — « asservi/correcteur » —, quand
    // l'editeur est descendu dans un sous-systeme. La racine seule est
    // une variable ; le reste se traverse.
    const int barre = nom.indexOf(QLatin1Char('/'));
    const QString racine = barre < 0 ? nom : nom.left(barre);
    const QString chemin = barre < 0 ? QString() : nom.mid(barre + 1);
    Valeur modele;
    if (const Valeur* v = variableDeBase(racine.toStdString())) {
        modele = *v;
    } else {
        schema.erreur =
            QStringLiteral("« %1 » n'est plus dans l'espace de travail").arg(racine);
        emit schemaSimulinkPret(schema);
        return;
    }
    if (!modele.estStructure() || !modele.aChamp("blocs")) {
        schema.erreur = QStringLiteral("« %1 » n'est pas un modele").arg(racine);
        emit schemaSimulinkPret(schema);
        return;
    }
    const Valeur entier = modele;
    if (!chemin.isEmpty()) {
        try {
            std::vector<Valeur> args = {modele, Valeur::texte(chemin.toStdString())};
            auto sortie = it_->appeler("matlibre_sl_dedans", args, 1);
            if (sortie.empty()) throw std::runtime_error("sous-systeme introuvable");
            modele = sortie[0];
        } catch (const std::exception& e) {
            schema.erreur = QString::fromStdString(e.what());
            emit schemaSimulinkPret(schema);
            return;
        } catch (...) {
            schema.erreur = QStringLiteral("« %1 » ne s'ouvre pas").arg(nom);
            emit schemaSimulinkPret(schema);
            return;
        }
    }

    Valeur geometrie;
    try {
        // Le modèle entier et le chemin : l'icône d'un masque peut se servir
        // des variables de ceux qui l'englobent.
        std::vector<Valeur> args = {modele, entier, Valeur::texte(chemin.toStdString())};
        auto sortie = it_->appeler("matlibre_sl_geometrie", args, 1);
        if (sortie.empty()) throw std::runtime_error("aucune geometrie rendue");
        geometrie = sortie[0];
    } catch (const std::exception& e) {
        schema.erreur = QString::fromStdString(e.what());
        emit schemaSimulinkPret(schema);
        return;
    } catch (...) {
        schema.erreur = QStringLiteral("le schema n'a pas pu etre place");
        emit schemaSimulinkPret(schema);
        return;
    }
    schema.trouve = true;
    if (geometrie.aChamp("hauteur")) schema.hauteurType = geometrie.champ("hauteur").scal();
    if (geometrie.aChamp("configuration")) {
        const Valeur conf = geometrie.champ("configuration");
        for (const std::string& nomReglage : conf.champs())
            schema.configuration.insert(QString::fromStdString(nomReglage),
                                        QString::fromStdString(
                                            conf.champ(nomReglage).versTexte()));
    }
    if (geometrie.aChamp("solveurs")) {
        const Valeur solveurs = geometrie.champ("solveurs");
        if (solveurs.aChamp("fixe"))
            for (const Valeur& v : solveurs.champ("fixe").cellules)
                schema.solveursFixes << QString::fromStdString(v.versTexte());
        if (solveurs.aChamp("variable"))
            for (const Valeur& v : solveurs.champ("variable").cellules)
                schema.solveursVariables << QString::fromStdString(v.versTexte());
    }

    if (geometrie.aChamp("blocs")) {
        Valeur blocs = geometrie.champ("blocs");
        // Un tableau de structures : chaque champ porte autant de valeurs
        // qu'il y a de blocs, et « champ(nom, k) » en donne la k-ieme.
        std::size_t nBlocs = blocs.nelem();
        for (std::size_t k = 0; k < nBlocs; ++k) {
            BlocSchema b;
            b.nom = QString::fromStdString(blocs.champ("nom", k).versTexte());
            b.type = QString::fromStdString(blocs.champ("type", k).versTexte());
            b.etiquette = QString::fromStdString(blocs.champ("etiquette", k).versTexte());
            b.signes = QString::fromStdString(blocs.champ("signes", k).versTexte());
            b.gauche = blocs.champ("gauche", k).scal();
            b.haut = blocs.champ("haut", k).scal();
            b.droite = blocs.champ("droite", k).scal();
            b.bas = blocs.champ("bas", k).scal();
            b.pose = blocs.champ("pose", k).scal() != 0.0;
            if (blocs.aChamp("masque")) b.masque = blocs.champ("masque", k).scal() != 0.0;
            if (blocs.aChamp("entrees") && !blocs.champ("entrees", k).estVide())
                b.entrees = (int)blocs.champ("entrees", k).scal();
            if (blocs.aChamp("sorties") && !blocs.champ("sorties", k).estVide())
                b.sorties = (int)blocs.champ("sorties", k).scal();
            if (blocs.aChamp("physG") && !blocs.champ("physG", k).estVide())
                b.physG = (int)blocs.champ("physG", k).scal();
            if (blocs.aChamp("physD") && !blocs.champ("physD", k).estVide())
                b.physD = (int)blocs.champ("physD", k).scal();
            if (blocs.aChamp("parametres")) {
                const Valeur tous = blocs.champ("parametres", k);
                const Valeur defauts = blocs.champ("defauts", k);
                const Valeur choix = blocs.champ("choix", k);
                for (std::size_t j = 0; j < tous.cellules.size(); ++j) {
                    b.parametresNoms << QString::fromStdString(tous.cellules[j].versTexte());
                    b.parametresValeurs << (j < defauts.cellules.size()
                                                ? QString::fromStdString(
                                                      defauts.cellules[j].versTexte())
                                                : QString());
                    b.parametresChoix << (j < choix.cellules.size()
                                              ? QString::fromStdString(
                                                    choix.cellules[j].versTexte())
                                              : QString());
                }
            }
            if (blocs.aChamp("libelles"))
                for (const Valeur& v : blocs.champ("libelles", k).cellules)
                    b.parametresLibelles << QString::fromStdString(v.versTexte());
            if (blocs.aChamp("typeMasque"))
                b.typeMasque = QString::fromStdString(blocs.champ("typeMasque", k).versTexte());
            if (blocs.aChamp("description"))
                b.description = QString::fromStdString(blocs.champ("description", k).versTexte());
            const Valeur noms = blocs.champ("noms", k);
            const Valeur valeurs = blocs.champ("valeurs", k);
            for (std::size_t j = 0; j < noms.cellules.size(); ++j) {
                b.reglagesNoms << QString::fromStdString(noms.cellules[j].versTexte());
                b.reglagesValeurs << (j < valeurs.cellules.size()
                                          ? QString::fromStdString(
                                                valeurs.cellules[j].versTexte())
                                          : QString());
            }
            // Le sens du signal, que la toile suit pour placer les ports.
            const int rangOrientation = b.reglagesNoms.indexOf(QStringLiteral("Orientation"));
            if (rangOrientation >= 0) {
                QString o = b.reglagesValeurs[rangOrientation].toLower();
                o.remove(QLatin1Char('\''));
                o.remove(QLatin1Char('"'));
                b.orientation = o == QLatin1String("down")   ? 1
                                : o == QLatin1String("left") ? 2
                                : o == QLatin1String("up")   ? 3
                                                             : 0;
            }
            if (blocs.aChamp("icone")) b.icone = iconeDepuis(blocs.champ("icone", k));
            schema.blocs.push_back(b);
        }
    }
    if (geometrie.aChamp("liens")) {
        Valeur liens = geometrie.champ("liens");
        std::size_t nLiens = liens.nelem();
        for (std::size_t k = 0; k < nLiens; ++k) {
            LienSchema l;
            l.source = (int)liens.champ("source", k).scal();
            l.cible = (int)liens.champ("cible", k).scal();
            l.port = (int)liens.champ("port", k).scal();
            if (liens.aChamp("sortie") && !liens.champ("sortie", k).estVide())
                l.sortie = (int)liens.champ("sortie", k).scal();
            l.retour = liens.champ("retour", k).scal() != 0.0;
            if (liens.aChamp("nom"))
                l.nom = QString::fromStdString(liens.champ("nom", k).versTexte());
            if (liens.aChamp("journal") && !liens.champ("journal", k).estVide())
                l.journal = liens.champ("journal", k).scal() != 0.0;
            schema.liens.push_back(l);
        }
    }
    if (geometrie.aChamp("connexions")) {
        Valeur connexions = geometrie.champ("connexions");
        for (std::size_t k = 0; k < connexions.nelem(); ++k) {
            ConnexionSchema c;
            c.a = (int)connexions.champ("a", k).scal();
            c.pa = (int)connexions.champ("pa", k).scal();
            c.b = (int)connexions.champ("b", k).scal();
            c.pb = (int)connexions.champ("pb", k).scal();
            schema.connexions.push_back(c);
        }
    }
    if (geometrie.aChamp("annotations")) {
        Valeur annotations = geometrie.champ("annotations");
        for (std::size_t k = 0; k < annotations.nelem(); ++k) {
            AnnotationSchema a;
            a.id = (int)annotations.champ("id", k).scal();
            a.zone = annotations.champ("genre", k).versTexte() == "area";
            a.texte = QString::fromStdString(annotations.champ("texte", k).versTexte());
            a.alignement = QString::fromStdString(annotations.champ("alignement", k).versTexte());
            a.gauche = annotations.champ("gauche", k).scal();
            a.haut = annotations.champ("haut", k).scal();
            a.droite = annotations.champ("droite", k).scal();
            a.bas = annotations.champ("bas", k).scal();
            schema.annotations.push_back(a);
        }
    }
    // La simulation en cours du modèle, s'il y en a une : c'est ce que la
    // barre d'état et les étiquettes des fils montrent.
    try {
        std::vector<Valeur> args = {Valeur::texte("etat"), Valeur::texte(racine.toStdString())};
        auto sortie = it_->appeler("matlibre_sl_pas", args, 1);
        if (!sortie.empty() && sortie[0].estStructure()) {
            const Valeur& e = sortie[0];
            SimulationSchema& sim = schema.simulation;
            sim.active = e.champ("actif").scal() != 0.0;
            sim.terminee = e.champ("termine").scal() != 0.0;
            sim.t = e.champ("t").scal();
            sim.debut = e.champ("debut").scal();
            sim.fin = e.champ("fin").scal();
            sim.course = (int)e.champ("course").scal();
            sim.morceaux = (int)e.champ("morceaux").scal();
            sim.jeton = (int)e.champ("jeton").scal();
            sim.erreur = QString::fromStdString(e.champ("erreur").versTexte());
            // MATLIBRE_SL_PAS marque ainsi la demande qu'il commence ; hors
            // d'un point d'arrêt, c'est qu'elle a été interrompue.
            sim.enSuspens = arrete_ && sim.erreur == QLatin1String("interrompue");
            const Valeur& ports = e.champ("ports");
            const Valeur& valeurs = e.champ("valeurs");
            for (std::size_t k = 0; k < ports.cellules.size() && k < valeurs.cellules.size(); ++k)
                sim.valeurs.insert(QString::fromStdString(ports.cellules[k].versTexte()),
                                   QString::fromStdString(valeurs.cellules[k].versTexte()));
        }
    } catch (...) {
    }
    emit schemaSimulinkPret(schema);
}

void Moteur::demanderCatalogueSimulink() {
    QMap<QString, QStringList> chemins;
    if (it_) {
        try {
            const std::vector<Valeur> sortie = it_->appeler("matlibre_sl_catalogue", {}, 1);
            if (!sortie.empty() && sortie[0].aChamp("type") && sortie[0].aChamp("chemins")) {
                const Valeur& c = sortie[0];
                for (std::size_t k = 0; k < c.nelem(); ++k) {
                    const QString type = QString::fromStdString(c.champ("type", k).versTexte());
                    const Valeur liste = c.champ("chemins", k);
                    QStringList l;
                    if (liste.estCellule())
                        for (const Valeur& chemin : liste.cellules)
                            l << QString::fromStdString(chemin.versTexte());
                    chemins.insert(type, l);
                }
            }
        } catch (...) {
            // Sans catalogue, la bibliothèque garde ses familles à elle.
        }
    }
    emit catalogueSimulinkPret(chemins);
}

void Moteur::demanderIndexAide() {
    QVector<EntreeIndexAide> entrees;
    if (!it_) {
        emit indexAidePret(entrees);
        return;
    }
    for (const auto& nom : it_->nomsNatifs()) {
        // Les rouages internes ne sont pas de la documentation : MATLAB ne
        // liste pas non plus ses fonctions privees.
        if (nom.rfind("matlibre_", 0) == 0) continue;
        EntreeIndexAide e;
        e.nom = QString::fromStdString(nom);
        const EntreeNative* n = it_->natif(nom);
        e.groupe = n ? QString::fromStdString(n->groupe) : QString();
        // Le resume est la premiere ligne de l'aide, nom retire.
        std::vector<Valeur> args = {Valeur::texte(nom)};
        try {
            auto sortie = it_->appeler("matlibre_aide_structuree", args, 1);
            if (!sortie.empty() && sortie[0].aChamp("Resume"))
                e.resume = QString::fromStdString(sortie[0].champ("Resume").versTexte());
        } catch (...) {
        }
        entrees.push_back(e);
    }
    emit indexAidePret(entrees);
}

void Moteur::reindexer() {
    // Un fichier qu'on vient d'ecrire doit etre visible tout de suite :
    // MATLAB reconstruit son index a l'enregistrement, on fait de meme.
    if (!it_) return;
    it_->reindexerChemin();
    publierNoms();
}

void Moteur::publierNoms() {
    if (!it_) return;
    QStringList noms;
    for (const std::string& nom : it_->nomsNatifs()) {
        if (nom.rfind("matlibre_", 0) == 0) continue;   // les rouages internes
        noms << QString::fromStdString(nom);
    }
    for (const auto& entree : it_->indexFichiers())
        noms << QString::fromStdString(entree.first);
    static const char* motsCles[] = {
        "break", "case", "catch", "classdef", "continue", "else", "elseif", "end",
        "for", "function", "global", "if", "otherwise", "parfor", "persistent",
        "return", "spmd", "switch", "try", "while"};
    for (const char* mot : motsCles) noms << QLatin1String(mot);
    noms.removeDuplicates();
    noms.sort(Qt::CaseInsensitive);
    emit nomsConnus(noms);
}

const Valeur* Moteur::variableDeBase(const std::string& nom) const {
    const Portee& base = it_->porteeBase();
    const bool globale = base.globales.count(nom) != 0;
    const auto& table = globale ? it_->globales : base.variables;
    const auto trouvee = table.find(nom);
    return trouvee == table.end() ? nullptr : &trouvee->second;
}

namespace {

// Relever l'espace de travail exécute des méthodes écrites en MATLAB — la
// taille d'une table, le texte d'une date, une propriété. Ce n'est pas le
// calcul de l'utilisateur : ni le pas à pas ni un point d'arrêt ne s'y
// arrêtent, et le profileur ne le compte pas. Un Ctrl-C déjà demandé vaut
// pour le calcul en cours, non pour le relevé ; levé hors de toute
// commande, il ne vaut plus rien.
class RelevePaisible {
public:
    RelevePaisible(Interpreteur& it, bool calculEnCours)
        : it_(it), calcul_(calculEnCours), enPause_(it.debogueur.enPause),
          profil_(it.profil.actif), demande_(it.interruption.exchange(false)) {
        it_.debogueur.enPause = true;
        it_.profil.actif = false;
    }
    ~RelevePaisible() {
        it_.debogueur.enPause = enPause_;
        it_.profil.actif = profil_;
        if (demande_ && calcul_) it_.demanderArret();
    }
    // Un Ctrl-C arrivé pendant le relevé l'a coupé : il visait le calcul.
    void interrompu() { demande_ = true; }

private:
    Interpreteur& it_;
    bool calcul_, enPause_, profil_, demande_;
};

}  // namespace

void Moteur::publierEtat() {
    if (!it_) return;
    etatDu_ = false;
    dernierEtat_ = std::chrono::steady_clock::now();
    RelevePaisible releve(*it_, occupe_);
    // « cd » tape dans la console change le dossier courant du processus
    // sans que personne ne le dise a la fenetre : le panneau « Dossier
    // courant » restait sur l'ancien, et la completion proposait les
    // fichiers d'ailleurs. On compare a chaque commande.
    QString dossier = QDir::currentPath();
    if (dossier != dernierDossier_) {
        dernierDossier_ = dossier;
        emit dossierChange(dossier);
    }
    QVector<LigneEspaceTravail> lignes;
    QStringList modeles;
    for (const auto& nom : it_->nomsVariables()) {
        Valeur v = it_->lireVariable(nom);
        LigneEspaceTravail l;
        l.nom = QString::fromStdString(nom);
        l.classe = QString::fromStdString(v.classeNom());
        l.source = sourceValeur(v);
        try {
            l.taille = dimensionsTexte(dimensionsDe(*it_, v));
            l.valeur = resumeValeur(*it_, v);
        } catch (const InterruptionUtilisateur&) {
            releve.interrompu();
        } catch (...) {
            // Une méthode « size » fautive : la variable reste dans la
            // liste. Rien ne doit traverser la boucle de Qt.
        }
        l.octets = octetsValeur(v);
        if (statistiques_) l.statistiques = statistiquesDe(v, ignorerNaN_);
        lignes.push_back(l);
    }
    // Les modeles sont ceux de l'espace de base : c'est la que les commandes
    // de l'editeur Simulink les lisent et les changent. Arrete dans une
    // fonction, l'espace courant ne les a pas. Un modele se reconnait a ses
    // trois champs : c'est ce que NEW_SYSTEM rend, et ce que SIM et
    // OPEN_SYSTEM attendent.
    const Portee& base = it_->porteeBase();
    std::set<std::string> nomsBase(base.globales);
    for (const auto& kv : base.variables) nomsBase.insert(kv.first);
    for (const std::string& nom : nomsBase) {
        const Valeur* v = variableDeBase(nom);
        if (v && v->estStructure() && v->aChamp("nom") && v->aChamp("blocs") &&
            v->aChamp("liens"))
            modeles << QString::fromStdString(nom);
    }
    emit espaceTravailChange(lignes);
    emit modelesSimulinkChanges(modeles);
    publierVariables();
    publierInspecteur();
    publierFigures();
}

// --- l'editeur de masque ----------------------------------------------------

QStringList FicheMasque::reglagesDits() const {
    QStringList dits;
    for (auto it = reglages.begin(); it != reglages.end(); ++it)
        if (it.value() != defauts.value(it.key())) dits << it.key() << it.value();
    return dits;
}

// Le nom d'abord : c'est lui que cite une erreur sur la suite.
QStringList FicheMasque::parametreDit(const QMap<QString, QString>& p) {
    QStringList dits{QStringLiteral("Name"), p.value(QStringLiteral("Name"))};
    for (auto it = p.begin(); it != p.end(); ++it) {
        const QString& cle = it.key();
        if (cle == QLatin1String("Name")) continue;
        QString defaut;
        if (cle == QLatin1String("Type")) defaut = QStringLiteral("edit");
        else if (cle == QLatin1String("ReadOnly") || cle == QLatin1String("Hidden") ||
                 cle == QLatin1String("NeverSave")) defaut = QStringLiteral("off");
        else if (cle == QLatin1String("Evaluate") || cle == QLatin1String("Tunable") ||
                 cle == QLatin1String("Enabled") || cle == QLatin1String("Visible") ||
                 cle == QLatin1String("ShowTooltip")) defaut = QStringLiteral("on");
        if (it.value() != defaut) dits << cle << it.value();
    }
    return dits;
}

namespace {

Valeur celluleDeTextes(const QStringList& textes) {
    std::vector<Valeur> v;
    for (const QString& t : textes) v.push_back(Valeur::texte(t.toStdString()));
    return Valeur::celluleLigne(v);
}

}  // namespace

void Moteur::demanderMasque(const QString& ancre, const QString& bloc) {
    FicheMasque fiche;
    fiche.ancre = ancre;
    fiche.bloc = bloc;
    if (!it_) return;
    {
        RelevePaisible releve(*it_, occupe_);
        try {
            const int barre = ancre.indexOf(QLatin1Char('/'));
            const Valeur* modele = variableDeBase(ancre.left(barre).toStdString());
            if (!modele)
                throw std::runtime_error("ce modele n'est plus dans l'espace de travail");
            std::vector<Valeur> args = {
                *modele, Valeur::texte(barre < 0 ? "" : ancre.mid(barre + 1).toStdString())};
            auto systeme = it_->appeler("matlibre_sl_dedans", args, 1);
            args = {Valeur::texte("lire"), systeme.at(0), Valeur::texte(bloc.toStdString())};
            const auto sortie = it_->appeler("matlibre_sl_editeur_masque", args, 1);
            const Valeur& f = sortie.at(0);
            const auto texte = [](const Valeur& v) {
                return QString::fromStdString(v.versTexte());
            };
            fiche.masque = f.champ("masque").scal() != 0.0;
            const Valeur reglages = f.champ("reglages");
            const std::size_t n = reglages.cellules.size() / 3;
            for (std::size_t k = 0; k < n; ++k) {
                const QString nom = texte(reglages.cellules[k]);
                fiche.reglages[nom] = texte(reglages.cellules[k + n]);
                fiche.defauts[nom] = texte(reglages.cellules[k + 2 * n]);
            }
            for (const Valeur& p : f.champ("parametres").cellules) {
                QMap<QString, QString> parametre;
                for (std::size_t k = 0; k + 1 < p.cellules.size(); k += 2)
                    parametre[texte(p.cellules[k])] = texte(p.cellules[k + 1]);
                fiche.parametres.push_back(parametre);
            }
        } catch (const std::exception& e) {
            fiche.erreur = QString::fromStdString(e.what());
        } catch (...) {
            fiche.erreur = QStringLiteral("le masque n'a pas pu etre lu");
        }
    }
    emit masquePret(fiche);
}

void Moteur::essayerMasque(const FicheMasque& fiche) {
    if (!it_) return;
    QString texte;
    bool refus = true, joue = true;
    {
        RelevePaisible releve(*it_, occupe_);
        // Le code du masque est celui de l'utilisateur : il peut ne pas finir,
        // et le bouton d'arrêt l'interrompt.
        poserDrapeauInterruption(&it_->interruption);
        emit rappelsEnCours(true);
        try {
            const int barre = fiche.ancre.indexOf(QLatin1Char('/'));
            const Valeur* modele = variableDeBase(fiche.ancre.left(barre).toStdString());
            if (!modele)
                throw std::runtime_error("ce modele n'est plus dans l'espace de travail");
            std::vector<Valeur> parametres;
            for (const auto& p : fiche.parametres)
                parametres.push_back(celluleDeTextes(FicheMasque::parametreDit(p)));
            const Valeur liste = Valeur::celluleLigne(parametres);
            std::vector<Valeur> args = {
                Valeur::texte("verifier"), *modele,
                Valeur::texte(barre < 0 ? "" : fiche.ancre.mid(barre + 1).toStdString()),
                Valeur::texte(fiche.bloc.toStdString()), celluleDeTextes(fiche.reglagesDits()),
                liste};
            const auto sortie = it_->appeler("matlibre_sl_editeur_masque", args, 3);
            texte = QString::fromStdString(sortie.at(0).versTexte());
            refus = sortie.at(1).scal() != 0.0;
            joue = sortie.at(2).scal() != 0.0;
        } catch (const InterruptionUtilisateur&) {
            texte = QStringLiteral("Essai interrompu : rien n'est enregistré.");
        } catch (const std::exception& e) {
            texte = QString::fromStdString(e.what());
        } catch (...) {
            texte = QStringLiteral("le masque n'a pas pu etre essaye");
        }
    }
    viderSortie();
    emit rappelsEnCours(false);
    emit masqueEssaye(fiche, texte, refus, joue);
}

// --- l'inspecteur de donnees ------------------------------------------------

void Moteur::suivreInspecteur(bool suivre) {
    inspecteurSuivi_ = suivre;
    versionInspecteur_ = -1;
    publierInspecteur();
}

void Moteur::gesteInspecteur(const QString& action, std::vector<Valeur> args) {
    if (!it_) return;
    {
        RelevePaisible releve(*it_, occupe_);
        args.insert(args.begin(), Valeur::texte(action.toStdString()));
        try {
            it_->appeler("matlibre_sdi_geste", args, 0);
        } catch (const std::exception& e) {
            emit inspecteurErreur(QString::fromStdString(e.what()));
        } catch (...) {
            emit inspecteurErreur(QStringLiteral("la commande n'a pas abouti"));
        }
    }
    viderSortie();
    // Même après une erreur : la fenêtre a déjà coché ou renommé, et doit
    // revenir à ce qui est.
    versionInspecteur_ = -1;
    publierInspecteur();
}

namespace {

QString texteDuRang(const Valeur& v, const char* champ, std::size_t k = 0) {
    return QString::fromStdString(v.champ(champ, k).versTexte());
}
double nombreDuRang(const Valeur& v, const char* champ, std::size_t k = 0) {
    const Valeur x = v.champ(champ, k);
    return x.estVide() ? 0.0 : x.scal();
}
// Les N premiers nombres d'un champ, dans un tableau de cette taille.
template <std::size_t N>
void nombresDuRang(const Valeur& v, const char* champ, std::size_t k, double (&sortie)[N]) {
    const Valeur x = v.champ(champ, k);
    for (std::size_t j = 0; j < N && j < x.re.size(); ++j) sortie[j] = x.re[j];
}
std::vector<double> vecteurDuRang(const Valeur& v, const char* champ, std::size_t k = 0) {
    const Valeur x = v.champ(champ, k);
    return std::vector<double>(x.re.begin(), x.re.end());
}
QVector<double> listeDuChamp(const Valeur& v, const char* champ) {
    const std::vector<double> x = vecteurDuRang(v, champ);
    return QVector<double>(x.begin(), x.end());
}

EtatInspecteur etatInspecteur(const Valeur& v) {
    EtatInspecteur e;
    double paire[2] = {1, 1};
    nombresDuRang(v, "grille", 0, paire);
    e.lignes = (int)paire[0];
    e.colonnes = (int)paire[1];
    nombresDuRang(v, "actif", 0, paire);
    e.ligneActive = (int)paire[0];
    e.colonneActive = (int)paire[1];
    e.archiver = nombreDuRang(v, "archiver") != 0;
    e.curseurs = listeDuChamp(v, "curseurs");
    e.curseursComparer = listeDuChamp(v, "curseursComparer");
    const Valeur passages = v.champ("passages");
    for (std::size_t k = 0; passages.estStructure() && k < passages.nelem(); ++k) {
        PassageInspecteur p;
        p.id = (int)nombreDuRang(passages, "id", k);
        p.nom = texteDuRang(passages, "nom", k);
        p.infos = texteDuRang(passages, "infos", k);
        p.archive = nombreDuRang(passages, "archive", k) != 0;
        p.debut = (int)nombreDuRang(passages, "debut", k) - 1;
        p.nombre = (int)nombreDuRang(passages, "nombre", k);
        e.passages.push_back(p);
    }
    const Valeur signaux = v.champ("signaux");
    for (std::size_t k = 0; signaux.estStructure() && k < signaux.nelem(); ++k) {
        SignalInspecteur s;
        s.id = (int)nombreDuRang(signaux, "id", k);
        s.niveau = (int)nombreDuRang(signaux, "niveau", k);
        s.nom = texteDuRang(signaux, "nom", k);
        s.infos = texteDuRang(signaux, "infos", k);
        s.trait = texteDuRang(signaux, "trait", k);
        s.groupe = nombreDuRang(signaux, "groupe", k) != 0;
        s.coche = nombreDuRang(signaux, "coche", k) != 0;
        s.epaisseur = nombreDuRang(signaux, "epaisseur", k);
        nombresDuRang(signaux, "couleur", k, s.couleur);
        e.signaux.push_back(s);
    }
    const Valeur traces = v.champ("traces");
    for (std::size_t k = 0; traces.estStructure() && k < traces.nelem(); ++k) {
        TraceInspecteur t;
        t.signal = (int)nombreDuRang(traces, "signal", k);
        t.ligne = (int)nombreDuRang(traces, "ligne", k);
        t.colonne = (int)nombreDuRang(traces, "colonne", k);
        t.nom = texteDuRang(traces, "nom", k);
        t.passage = texteDuRang(traces, "passage", k);
        t.trait = texteDuRang(traces, "trait", k);
        t.mode = texteDuRang(traces, "mode", k);
        t.epaisseur = nombreDuRang(traces, "epaisseur", k);
        nombresDuRang(traces, "couleur", k, t.couleur);
        t.t = vecteurDuRang(traces, "t", k);
        t.y = vecteurDuRang(traces, "y", k);
        t.y.resize(t.t.size(), NAN);
        e.traces.push_back(std::move(t));
    }
    const Valeur c = v.champ("comparaison");
    if (!c.estStructure() || c.estVide()) return e;
    e.comparaison = true;
    e.id1 = (int)nombreDuRang(c, "id1");
    e.id2 = (int)nombreDuRang(c, "id2");
    e.nom1 = texteDuRang(c, "nom1");
    e.nom2 = texteDuRang(c, "nom2");
    e.choisi = (int)nombreDuRang(c, "choisi");
    nombresDuRang(c, "tolerances", 0, e.tolerances);
    const Valeur resultats = c.champ("resultats");
    for (std::size_t k = 0; resultats.estStructure() && k < resultats.nelem(); ++k) {
        ResultatInspecteur r;
        r.nom = texteDuRang(resultats, "nom", k);
        r.statut = texteDuRang(resultats, "statut", k);
        r.id1 = (int)nombreDuRang(resultats, "id1", k);
        r.ecart = nombreDuRang(resultats, "ecart", k);
        nombresDuRang(resultats, "tolerances", k, r.tolerances);
        e.resultats.push_back(r);
    }
    if (e.choisi > 0 && c.aChamp("diff")) {
        e.t = vecteurDuRang(c, "t");
        e.y1 = vecteurDuRang(c, "y1");
        e.y2 = vecteurDuRang(c, "y2");
        e.ecart = vecteurDuRang(c, "diff");
        e.bas = vecteurDuRang(c, "bas");
        e.haut = vecteurDuRang(c, "haut");
        for (auto* x : {&e.y1, &e.y2, &e.ecart, &e.bas, &e.haut}) x->resize(e.t.size(), NAN);
    }
    return e;
}

}  // namespace

// L'état n'est relevé que si le dépôt a changé depuis : son compteur le dit,
// et une commande qui n'y touche pas ne recopie aucun signal.
void Moteur::publierInspecteur() {
    if (!it_ || !inspecteurSuivi_) return;
    RelevePaisible releve(*it_, occupe_);
    try {
        std::vector<Valeur> args = {Valeur::texte("version")};
        auto version = it_->appeler("matlibre_sdi_depot", args, 1);
        if (version.empty() || version[0].scal() == versionInspecteur_) return;
        args.clear();
        auto vue = it_->appeler("matlibre_sdi_vue", args, 1);
        if (vue.empty()) return;
        versionInspecteur_ = version[0].scal();
        emit inspecteurPret(etatInspecteur(vue[0]));
    } catch (const InterruptionUtilisateur&) {
        releve.interrompu();
    } catch (const std::exception& e) {
        emit inspecteurErreur(QString::fromStdString(e.what()));
    } catch (...) {
        emit inspecteurErreur(QStringLiteral("l'inspecteur n'a pas pu etre releve"));
    }
}

void Moteur::publierVariables() {
    if (!it_ || suivies_.isEmpty()) return;
    RelevePaisible releve(*it_, occupe_);
    QVector<VueVariable> vues;
    for (const SuiviVariable& s : suivies_) {
        vues.push_back(releverVariable(*it_, s));
        if (vues.last().interrompue) releve.interrompu();
    }
    emit variablesRelevees(vues);
}

void Moteur::suivreVariables(const QVector<SuiviVariable>& suivies) {
    suivies_ = suivies;
    publierVariables();
}

void Moteur::reglerStatistiques(bool calculer, bool ignorerNaN) {
    statistiques_ = calculer;
    ignorerNaN_ = ignorerNaN;
    publierEtat();
}

void Moteur::publierFigures() {
    if (!it_) return;
    dernierePublication_ = std::chrono::steady_clock::now();
    QVector<FigureCopiee> figures;
    std::map<int, std::uint64_t> presentes;
    for (const auto& kv : it_->figures) {
        if (!kv.second) continue;
        FigureCopiee f;
        f.numero = kv.first;
        f.empreinte = empreinteFigure(*kv.second);
        presentes[f.numero] = f.empreinte;
        auto ancienne = empreintesEnvoyees_.find(f.numero);
        f.contenu = ancienne == empreintesEnvoyees_.end() || ancienne->second != f.empreinte;
        if (f.contenu) {
            // Copie profonde : le fil graphique peint pendant que le calcul
            // repart, et ne doit pas lire des axes en cours de
            // modification. On ne la paie que si le tracé a bougé.
            f.figure = *kv.second;
            // Les valeurs MATLAB de l'interface (rappels, UserData) ne
            // quittent pas ce fil.
            f.figure.valeursInterface.reset();
            f.figure.donneesUtilisateur = Valeur::vide();
            f.figure.axes.clear();
            for (const auto& a : kv.second->axes) {
                if (!a) {
                    f.figure.axes.push_back(nullptr);
                    continue;
                }
                auto copie = std::make_shared<Axes>(*a);
                copie->donneesUtilisateur = Valeur::vide();
                copie->communes = Communes();
                for (auto& s : copie->series) detacherValeurs(s);
                f.figure.axes.push_back(copie);
            }
            auto copier = [](auto& liste) {
                for (auto& x : liste) {
                    x = std::make_shared<std::decay_t<decltype(*x)>>(*x);
                    x->donneesUtilisateur = Valeur::vide();
                    x->communes = Communes();
                }
            };
            copier(f.figure.mosaiques);
            copier(f.figure.titresCommuns);
        }
        figures.push_back(f);
    }
    empreintesEnvoyees_.swap(presentes);
    emit figuresChangees(figures, it_->figureCourante);
}

// Le geste est deja peint dans la fenetre ; il entre ici dans la figure du
// moteur, ou les programmes le liront (« xlim », « ax.View »). Un axe que
// le programme a efface entre-temps est ignore.
void Moteur::reglerVue(const ReglageVue& r) {
    if (!it_) return;
    auto figure = it_->figures.find(r.figure);
    if (figure == it_->figures.end() || !figure->second) return;
    for (auto& a : figure->second->axes) {
        if (!a || a->identifiant != r.axe) continue;
        if (r.poserX) {
            a->limitesManuellesX = r.manuelX;
            if (r.manuelX) {
                a->xmin = r.xmin;
                a->xmax = r.xmax;
            }
        }
        if (r.poserY) {
            a->limitesManuellesY = r.manuelY;
            if (r.manuelY) {
                a->ymin = r.ymin;
                a->ymax = r.ymax;
            }
        }
        if (r.poserYDroite) {
            a->limitesManuellesYDroite = r.manuelYDroite;
            if (r.manuelYDroite) {
                a->yminDroite = r.yminDroite;
                a->ymaxDroite = r.ymaxDroite;
            }
        }
        if (r.poserVue) {
            a->azimut = r.azimut;
            a->elevation = r.elevation;
        }
    }
    // Les axes liés (linkaxes) suivent le geste.
    synchroniserLiens(*it_);
    publierEtat();
}

void Moteur::publierFiguresBornee() {
    if (std::chrono::steady_clock::now() - dernierePublication_ < std::chrono::milliseconds(30))
        return;
    publierFigures();
}

// --- les gestes des fenetres de figure --------------------------------------

void Moteur::deposerGeste(std::function<void()> action) {
    {
        std::lock_guard<std::mutex> garde(verrouGestes_);
        gestes_.push_back(std::move(action));
    }
    // Reveille un uiwait ; et si le moteur est libre, le slot les traitera.
    signalGestes_.notify_all();
    QMetaObject::invokeMethod(this, &Moteur::traiterGestes, Qt::QueuedConnection);
}

void Moteur::deposerEvenementControle(const EvenementControle& e) {
    // Une barre de défilement et un changement de taille s'attendent à part.
    const std::pair<int, int> cle{e.figure, e.action == "scroll" ? -1 - e.controle
                                                                  : e.controle};
    auto geste = std::make_shared<EvenementControle>(e);
    const bool annule = e.action == "cancel";
    if (annule) {
        std::lock_guard<std::mutex> garde(verrouProgres_);
        annulations_.insert({e.figure, e.controle});
    }
    {
        std::lock_guard<std::mutex> garde(verrouGestes_);
        auto attend = passages_.find(cle);
        if (e.enCours && attend != passages_.end()) {
            *attend->second = e;
            return;
        }
        // Un geste achevé passe après ceux qui attendent, sans les changer.
        if (e.enCours) passages_[cle] = geste;
        else if (attend != passages_.end()) passages_.erase(attend);
    }
    deposerGeste([this, cle, geste, annule] {
        EvenementControle dernier;
        {
            std::lock_guard<std::mutex> garde(verrouGestes_);
            dernier = *geste;
            auto attend = passages_.find(cle);
            if (attend != passages_.end() && attend->second == geste) passages_.erase(attend);
        }
        appliquerEvenementControle(dernier);
        if (annule) {
            std::lock_guard<std::mutex> garde(verrouProgres_);
            annulations_.erase(cle);
        }
    });
}

bool Moteur::suivreProgres(int figure, int controle, const Controle* boite) {
    bool prevenir = false, annule = false;
    {
        std::lock_guard<std::mutex> garde(verrouProgres_);
        if (boite) {
            prevenir = progres_.empty();
            progres_[{figure, controle}] = *boite;
        }
        annule = annulations_.count({figure, controle}) > 0;
    }
    if (prevenir) emit progresChange();
    return annule;
}

std::vector<std::pair<int, Controle>> Moteur::prendreProgres() {
    std::map<std::pair<int, int>, Controle> changees;
    {
        std::lock_guard<std::mutex> garde(verrouProgres_);
        changees.swap(progres_);
    }
    std::vector<std::pair<int, Controle>> sortie;
    for (auto& kv : changees) sortie.push_back({kv.first.first, std::move(kv.second)});
    return sortie;
}

bool Moteur::viderGestes(const std::function<bool()>& arret) {
    bool traite = false;
    for (;;) {
        if (arret && arret()) break;
        std::function<void()> action;
        {
            std::lock_guard<std::mutex> garde(verrouGestes_);
            if (gestes_.empty()) break;
            action = std::move(gestes_.front());
            gestes_.pop_front();
        }
        traite = true;
        action();
        viderSortie();
        publierFigures();
    }
    return traite;
}

// Le moteur est libre : les gestes s'executent comme une petite commande,
// interruptible, dont la sortie va a la console.
void Moteur::traiterGestes() {
    if (!it_) return;
    {
        std::lock_guard<std::mutex> garde(verrouGestes_);
        if (gestes_.empty()) return;
    }
    occupe_ = true;
    emit rappelsEnCours(true);
    it_->armerInterruption();
    try {
        viderGestes(nullptr);
    } catch (const InterruptionUtilisateur& e) {
        if (!e.abandon) it_->sortiePrincipale() << "Operation terminated by user.\n";
    } catch (const ErreurMatlab& e) {
        it_->derniereException = it_->objetErreur(e);
        it_->sortiePrincipale() << rapportErreur(e);
    } catch (const std::exception& e) {
        it_->sortiePrincipale() << "Error: " << e.what() << "\n";
    } catch (...) {
        it_->sortiePrincipale() << "Error: interrompu.\n";
    }
    viderSortie();
    occupe_ = false;
    publierEtat();
    emit rappelsEnCours(false);
    programmerRappels();
}

// Un seul réveil, réglé sur le prochain rappel : une commande qui lance une
// minuterie plus pressée le ramène.
void Moteur::programmerRappels() {
    if (!it_) return;
    auto quand = prochainRappel(*it_, std::chrono::milliseconds(20));
    if (etatDu_) quand = std::min(quand, dernierEtat_ + ENTRE_DEUX_ETATS);
    if (quand == std::chrono::steady_clock::time_point::max()) {
        if (reveilRappels_) reveilRappels_->stop();
        return;
    }
    if (!reveilRappels_) {
        reveilRappels_ = new QTimer(this);
        reveilRappels_->setSingleShot(true);
        reveilRappels_->setTimerType(Qt::PreciseTimer);
        connect(reveilRappels_, &QTimer::timeout, this, &Moteur::traiterRappelsAuRepos);
    }
    const auto reste = std::chrono::duration_cast<std::chrono::milliseconds>(
                           quand - std::chrono::steady_clock::now()).count();
    // Un jour au plus : QTimer compte ses millisecondes sur un int.
    reveilRappels_->start((int)std::clamp<long long>(reste + 1, 0, 86400000));
}

void Moteur::traiterRappelsAuRepos() {
    // Une commande, un geste ou un dialogue tient le moteur : il
    // reprogrammera les rappels en finissant.
    if (!it_ || occupe_) return;
    occupe_ = true;
    it_->armerInterruption();
    bool appele = false;
    try {
        traiterRappels(*it_, std::chrono::steady_clock::time_point::max(), [&] {
            appele = true;
            emit rappelsEnCours(true);   // « Arrêter » et Ctrl-C l'interrompent
        });
    } catch (const InterruptionUtilisateur& e) {
        if (!e.abandon) it_->sortiePrincipale() << "Operation terminated by user.\n";
    } catch (const std::exception& e) {
        it_->sortiePrincipale() << "Error: " << e.what() << "\n";
    } catch (...) {
        // « exit » dans un rappel : rien ne doit traverser la boucle de Qt.
        it_->sortiePrincipale() << "Error: interrompu.\n";
    }
    occupe_ = false;
    if (appele) {
        emit rappelsEnCours(false);
        viderSortie();
        etatDu_ = true;
    }
    // Relire tout l'espace de travail coûte : une minuterie rapide ne le fait
    // que dix fois par seconde. Ce qui reste dû se publie au réveil suivant,
    // qu'un rappel y parte ou non.
    if (etatDu_ && std::chrono::steady_clock::now() >= dernierEtat_ + ENTRE_DEUX_ETATS)
        publierEtat();
    else if (appele)
        publierFigures();
    programmerRappels();
}

void Moteur::attendreInterface(const std::function<bool()>& fini, double delai) {
    // La fenetre doit avoir la figure, et ses boutons, avant qu'on dorme.
    // Les figures seulement : republier l'espace de travail a chaque
    // pause d'une animation couterait plus que l'animation.
    viderSortie();
    publierFigures();
    // Au-dela d'un an, une attente n'a pas de fin : la duree convertie
    // deborderait.
    const bool sansFin = delai < 0 || !(delai < 3.2e7);
    const auto echeance =
        sansFin ? std::chrono::steady_clock::time_point::max()
                : std::chrono::steady_clock::now() +
                      std::chrono::duration_cast<std::chrono::steady_clock::duration>(
                          std::chrono::duration<double>(delai));
    while (!fini()) {
        verifierInterruption();
        if (fermeture_.load()) throw InterruptionUtilisateur();
        // Des gestes qui arrivent sans cesse ne doivent pas prolonger une
        // pause au-dela de son delai.
        if (viderGestes(fini)) {
            if (!sansFin && std::chrono::steady_clock::now() >= echeance) break;
            continue;
        }
        // Les rappels des minuteries ; ceux d'une liaison TCP/IP ou serie,
        // dont on regarde souvent si des octets sont arrives.
        if (it_ && traiterRappels(*it_, echeance)) {
            viderSortie();
            publierFigures();
            if (!sansFin && std::chrono::steady_clock::now() >= echeance) break;
            continue;
        }
        std::unique_lock<std::mutex> verrou(verrouGestes_);
        auto reveil = [this] {
            return !gestes_.empty() || (it_ && it_->interruption.load()) || fermeture_.load();
        };
        const auto prochain =
            it_ ? prochainRappel(*it_, std::chrono::milliseconds(10))
                : std::chrono::steady_clock::time_point::max();
        if (prochain != std::chrono::steady_clock::time_point::max()) {
            if (!signalGestes_.wait_until(verrou, std::min(prochain, echeance), reveil) &&
                !sansFin && std::chrono::steady_clock::now() >= echeance)
                break;
        } else if (sansFin) {
            signalGestes_.wait(verrou, reveil);
        } else if (!signalGestes_.wait_until(verrou, echeance, reveil)) {
            break;
        }
    }
}

namespace {

QString texteChamp(const Valeur& v, const char* nom) {
    if (!v.aChamp(nom)) return QString();
    const Valeur c = v.champ(nom);
    if (!(c.estTexte() || c.estChaine())) return QString();
    return QString::fromStdString(c.versTexte());
}

QStringList listeChamp(const Valeur& v, const char* nom) {
    QStringList liste;
    if (!v.aChamp(nom)) return liste;
    const Valeur c = v.champ(nom);
    if (c.estCellule())
        for (const auto& e : c.cellules) liste << QString::fromStdString(e.versTexte());
    else if (c.estTexte() || c.estChaine())
        liste << QString::fromStdString(c.versTexte());
    return liste;
}

QVector<double> nombresChamp(const Valeur& v, const char* nom) {
    QVector<double> n;
    if (!v.aChamp(nom)) return n;
    const Valeur c = v.champ(nom);
    if (c.estNumerique() || c.classe == Classe::Logique)
        for (double x : c.re) n << x;
    return n;
}

}  // namespace

// Le fil de calcul demande une boite modale et dort jusqu'a la reponse.
// La boite est modale : rien d'autre ne peut se faire dans la fenetre
// pendant ce temps. Seule la fermeture du bureau l'interrompt.
Valeur Moteur::attendreDialogue(const Valeur& v) {
    DemandeDialogue d;
    d.genre = texteChamp(v, "Genre");
    d.titre = texteChamp(v, "Titre");
    d.invite = texteChamp(v, "Invite");
    d.textes = listeChamp(v, "Textes");
    d.boutons = listeChamp(v, "Boutons");
    d.defaut = texteChamp(v, "Defaut");
    d.valeurs = listeChamp(v, "Valeurs");
    d.lignes = nombresChamp(v, "Lignes");
    d.initiales = nombresChamp(v, "Initiales");
    d.taille = nombresChamp(v, "Taille");
    d.multiple = !nombresChamp(v, "Multiple").isEmpty() && nombresChamp(v, "Multiple")[0] != 0;
    d.dossier = texteChamp(v, "Dossier");
    d.nom = texteChamp(v, "Nom");
    if (v.aChamp("Filtres")) {
        const Valeur f = v.champ("Filtres");
        const int n = f.dims.empty() ? 0 : f.dims[0];
        if (f.estCellule() && f.nelem() == (std::size_t)(2 * n))
            for (int k = 0; k < n; ++k) {
                d.motifs << QString::fromStdString(f.cellules[(std::size_t)k].versTexte());
                d.descriptions
                    << QString::fromStdString(f.cellules[(std::size_t)(k + n)].versTexte());
            }
    }
    {
        std::lock_guard<std::mutex> garde(verrouDialogue_);
        reponsePrete_ = false;
    }
    viderSortie();
    publierEtat();
    emit dialogueDemande(d);
    ReponseDialogue r;
    {
        std::unique_lock<std::mutex> verrou(verrouDialogue_);
        while (!reponsePrete_) {
            signalDialogue_.wait_for(verrou, std::chrono::milliseconds(100));
            if (fermeture_.load()) throw InterruptionUtilisateur();
        }
        r = reponse_;
    }
    Valeur sortie = Valeur::structureVide();
    sortie.poserChamp("Annule", Valeur::booleen(r.annule));
    Valeur textes = Valeur::celluleDims({1, (int)r.textes.size()});
    for (int k = 0; k < r.textes.size(); ++k)
        textes.cellules[(std::size_t)k] = Valeur::texte(r.textes[k].toStdString());
    sortie.poserChamp("Textes", textes);
    std::vector<double> indices(r.indices.begin(), r.indices.end());
    sortie.poserChamp("Indices", indices.empty() ? Valeur::vide() : Valeur::ligne(indices));
    return sortie;
}

void Moteur::repondreDialogue(const ReponseDialogue& reponse) {
    {
        std::lock_guard<std::mutex> garde(verrouDialogue_);
        reponse_ = reponse;
        reponsePrete_ = true;
    }
    signalDialogue_.notify_all();
}

void Moteur::appliquerEvenementControle(const EvenementControle& e) {
    if (it_) executerEvenementControle(*it_, e);
}

// Le point entre dans la figure qui attend ; ginput le lit en revenant.
// Cliquer un axe en fait l'axe courant, comme un clic dans MATLAB.
void Moteur::saisirPoint(const PointSaisi& p) {
    if (!it_) return;
    auto f = it_->figures.find(p.figure);
    if (f == it_->figures.end() || !f->second || !f->second->saisiePoints) return;
    Figure& figure = *f->second;
    if (p.fin) {
        figure.saisieArretee = true;
        return;
    }
    if (p.retrait) {
        if (figure.pointsSaisis.size() >= 3)
            figure.pointsSaisis.resize(figure.pointsSaisis.size() - 3);
        return;
    }
    figure.pointsSaisis.push_back(p.x);
    figure.pointsSaisis.push_back(p.y);
    figure.pointsSaisis.push_back(p.bouton);
    for (std::size_t k = 0; k < figure.axes.size(); ++k)
        if (p.axe != 0 && figure.axes[k] && figure.axes[k]->identifiant == p.axe)
            figure.axeCourant = (int)k;
}

void Moteur::poserBulle(const DemandeBulle& d) {
    if (!it_) return;
    poserBulleDonnees(*it_, d.figure, d.axe, d.serie, d.indice, d.point, d.ajouter);
}

void Moteur::demanderFermeture(int numero) {
    if (!it_) return;
    demanderFermetureFigure(*it_, numero);
    if (!it_->figures.count(numero)) empreintesEnvoyees_.erase(numero);
}

// La fenetre d'une figure fermee a la main : la figure quitte le moteur,
// sinon la prochaine publication la ferait reapparaitre.
void Moteur::fermerFigure(int numero) {
    if (!it_) return;
    // Les DeleteFcn des controles passent, comme MATLAB quand on detruit
    // la figure.
    try {
        supprimerFigure(*it_, numero);
    } catch (const ErreurMatlab& e) {
        it_->derniereException = it_->objetErreur(e);
        it_->sortiePrincipale() << rapportErreur(e);
        it_->figures.erase(numero);
    }
    empreintesEnvoyees_.erase(numero);
    publierEtat();
}
