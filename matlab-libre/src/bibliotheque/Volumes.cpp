// Volumes.cpp — surfaces de niveau, leurs bouchons et lignes de courant.
//
// Une surface de niveau se construit cube par cube (« marching cubes ») : elle
// coupe chaque arête dont les deux bouts sont de part et d'autre de la valeur
// cherchée. Sur chaque face du cube, les coupures se joignent deux à deux ;
// les segments forment des boucles, et chaque boucle se découpe en triangles.
// Une face dont les coins opposés sont du même côté se lit de deux façons :
// les coins au-dessus y sont toujours séparés. Les deux cubes qui la
// partagent font donc le même choix, et la surface n'a pas de trou.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <unordered_map>
#include <vector>

#include "matlibre/Bibliotheque.h"
#include "matlibre/Erreur.h"
#include "matlibre/Interpreteur.h"
#include "matlibre/Operations.h"

namespace matlibre {
namespace {

#define FONCTION(nom) \
    std::vector<Valeur> nom(Interpreteur& it, Arguments args, int nargout)
#define INUTILISE (void)it; (void)args; (void)nargout;

// Le coin c est en (c & 1, c >> 1 & 1, c >> 2 & 1), selon x, y et z.
// Les arêtes 0 à 3 suivent x, 4 à 7 suivent y, 8 à 11 suivent z.
constexpr int ARETES[12][2] = {{0, 1}, {2, 3}, {4, 5}, {6, 7}, {0, 2}, {1, 3},
                               {4, 6}, {5, 7}, {0, 4}, {1, 5}, {2, 6}, {3, 7}};
// Les faces, leurs coins tournant dans le sens direct vus du dehors.
constexpr int FACES[6][4] = {{0, 2, 3, 1}, {4, 5, 7, 6}, {0, 1, 5, 4},
                             {2, 6, 7, 3}, {0, 4, 6, 2}, {1, 3, 7, 5}};

int areteEntre(int a, int b) {
    for (int k = 0; k < 12; ++k)
        if ((ARETES[k][0] == a && ARETES[k][1] == b) || (ARETES[k][0] == b && ARETES[k][1] == a))
            return k;
    return -1;
}

// Pour chacun des 256 cas, les triangles, en numéros d'arête. Vus du côté des
// grandes valeurs, leurs sommets tournent dans le sens direct, comme ceux que
// montre la page isosurface.
const std::array<std::vector<int>, 256>& casDuCube() {
    static const std::array<std::vector<int>, 256> table = [] {
        std::array<std::vector<int>, 256> t;
        for (int cas = 0; cas < 256; ++cas) {
            int suivante[12];
            std::fill(suivante, suivante + 12, -1);
            for (const auto& f : FACES) {
                // En tournant autour de la face, chaque suite de coins
                // au-dessus est bornée par une entrée et une sortie : le
                // segment va de la sortie à l'entrée.
                for (int k = 0; k < 4; ++k) {
                    const int a = f[k], b = f[(k + 1) % 4];
                    if ((cas >> a & 1) || !(cas >> b & 1)) continue;
                    int j = (k + 1) % 4;
                    while (cas >> f[(j + 1) % 4] & 1) j = (j + 1) % 4;
                    suivante[areteEntre(a, b)] = areteEntre(f[j], f[(j + 1) % 4]);
                }
            }
            bool vue[12] = {};
            for (int depart = 0; depart < 12; ++depart) {
                if (suivante[depart] < 0 || vue[depart]) continue;
                std::vector<int> boucle;
                for (int e = depart; !vue[e]; e = suivante[e]) {
                    vue[e] = true;
                    boucle.push_back(e);
                }
                for (std::size_t k = 1; k + 1 < boucle.size(); ++k) {
                    t[(std::size_t)cas].push_back(boucle[0]);
                    t[(std::size_t)cas].push_back(boucle[k + 1]);
                    t[(std::size_t)cas].push_back(boucle[k]);
                }
            }
        }
        return t;
    }();
    return table;
}

Valeur matriceDe(const std::vector<double>& parLignes, int colonnes) {
    const std::size_t n = parLignes.size() / (std::size_t)colonnes;
    Valeur v = Valeur::matrice((int)n, colonnes);
    for (std::size_t i = 0; i < n; ++i)
        for (std::size_t j = 0; j < (std::size_t)colonnes; ++j)
            v.re[i + j * n] = parLignes[i * (std::size_t)colonnes + j];
    return v;
}

// Les quatre tableaux X, Y, Z, V, tous m x n x p, et ce qu'on y interpole.
struct Volume {
    std::size_t m = 0, n = 0, p = 0;
    const double* champ[5] = {};   // X, Y, Z, V, couleurs (ou rien)
    std::size_t rang(std::size_t i, std::size_t j, std::size_t k) const {
        return i + m * (j + n * k);
    }
};

Volume lireVolume(const Arguments& args, std::size_t couleurs) {
    Volume v;
    const Valeur& donnees = args[3];
    v.m = (std::size_t)donnees.dims[0];
    v.n = (std::size_t)donnees.dims[1];
    v.p = donnees.dims.size() > 2 ? (std::size_t)donnees.dims[2] : 1;
    for (std::size_t k = 0; k < 4; ++k) {
        if (args[k].nelem() != v.m * v.n * v.p)
            erreur("MATLAB:isosurface:SizeMismatch", "X, Y, Z, and V must have the same size.");
        v.champ[k] = args[k].re.data();
    }
    if (couleurs && args.size() > couleurs && args[couleurs].nelem() > 0) {
        if (args[couleurs].nelem() != v.m * v.n * v.p)
            erreur("MATLAB:isosurface:SizeMismatch", "The colors must have the size of V.");
        v.champ[4] = args[couleurs].re.data();
    }
    return v;
}

// [faces, sommets, couleurs] = matlibre_isosurface(X, Y, Z, V, valeur, C, partage)
FONCTION(fnIsosurface) {
    INUTILISE
    exigerArguments(args, 7, 7, "matlibre_isosurface");
    const Volume v = lireVolume(args, 5);
    const double iso = args[4].scal();
    const bool partage = args[6].scal() != 0;
    const auto& table = casDuCube();
    std::unordered_map<std::uint64_t, double> connus;
    std::vector<double> faces, sommets, couleurs;
    auto sommet = [&](std::size_t a, std::size_t b, int direction) {
        const std::uint64_t cle = (std::uint64_t)a * 3 + (std::uint64_t)direction;
        if (partage) {
            auto deja = connus.find(cle);
            if (deja != connus.end()) return deja->second;
        }
        const double t = (iso - v.champ[3][a]) / (v.champ[3][b] - v.champ[3][a]);
        for (int c = 0; c < 3; ++c)
            sommets.push_back(v.champ[c][a] + t * (v.champ[c][b] - v.champ[c][a]));
        if (v.champ[4]) couleurs.push_back(v.champ[4][a] + t * (v.champ[4][b] - v.champ[4][a]));
        const double numero = (double)(sommets.size() / 3);
        if (partage) connus[cle] = numero;
        return numero;
    };
    for (std::size_t k = 0; k + 1 < v.p; ++k) {
        for (std::size_t j = 0; j + 1 < v.n; ++j) {
            for (std::size_t i = 0; i + 1 < v.m; ++i) {
                std::size_t coin[8];
                int cas = 0;
                bool fini = true;
                for (int c = 0; c < 8; ++c) {
                    coin[c] = v.rang(i + (std::size_t)(c >> 1 & 1), j + (std::size_t)(c & 1),
                                     k + (std::size_t)(c >> 2 & 1));
                    const double x = v.champ[3][coin[c]];
                    fini = fini && std::isfinite(x);
                    if (x >= iso) cas |= 1 << c;
                }
                if (!fini) continue;
                for (int e : table[(std::size_t)cas])
                    faces.push_back(sommet(coin[ARETES[e][0]], coin[ARETES[e][1]], e / 4));
            }
        }
        verifierInterruption();
    }
    return {matriceDe(faces, 3), matriceDe(sommets, 3),
            v.champ[4] ? Valeur::colonne(couleurs) : Valeur::vide()};
}

// [faces, sommets, couleurs] = matlibre_isocaps(X, Y, Z, V, valeur, dessous, plans)
// plans : six logiques, xmin, xmax, ymin, ymax, zmin, zmax.
FONCTION(fnIsocaps) {
    INUTILISE
    exigerArguments(args, 7, 7, "matlibre_isocaps");
    const Volume v = lireVolume(args, 0);
    const double iso = args[4].scal();
    const bool dessous = args[5].scal() != 0;
    std::vector<double> faces, sommets, couleurs;
    auto dedans = [&](std::size_t q) {
        return dessous ? v.champ[3][q] <= iso : v.champ[3][q] >= iso;
    };
    for (int plan = 0; plan < 6; ++plan) {
        if (args[6].re[(std::size_t)plan] == 0) continue;
        std::unordered_map<std::uint64_t, double> connus;
        auto poser = [&](std::size_t a, std::size_t b) {
            if (a > b) std::swap(a, b);
            const std::uint64_t cle = (std::uint64_t)a * (v.m * v.n * v.p) + b;
            auto deja = connus.find(cle);
            if (deja != connus.end()) return deja->second;
            const double va = v.champ[3][a], vb = v.champ[3][b];
            const double t = a == b ? 0.0 : (iso - va) / (vb - va);
            for (int c = 0; c < 3; ++c)
                sommets.push_back(v.champ[c][a] + t * (v.champ[c][b] - v.champ[c][a]));
            couleurs.push_back(va + t * (vb - va));
            return connus[cle] = (double)(sommets.size() / 3);
        };
        auto triangles = [&](const std::vector<double>& polygone) {
            for (std::size_t k = 1; k + 1 < polygone.size(); ++k) {
                faces.push_back(polygone[0]);
                faces.push_back(polygone[k]);
                faces.push_back(polygone[k + 1]);
            }
        };
        // Un pas le long de chaque dimension, et le départ du plan.
        const std::size_t taille[3] = {v.n, v.m, v.p};
        const std::size_t pas[3] = {v.m, 1, v.m * v.n};
        const int axe = plan / 2, u = (axe + 1) % 3, w = (axe + 2) % 3;
        const bool fin = plan % 2 == 1;
        const std::size_t base = fin ? (taille[axe] - 1) * pas[axe] : 0;
        for (std::size_t a = 0; a + 1 < taille[u]; ++a) {
            for (std::size_t b = 0; b + 1 < taille[w]; ++b) {
                const std::size_t o = base + a * pas[u] + b * pas[w];
                std::size_t q[4] = {o, o + pas[u], o + pas[u] + pas[w], o + pas[w]};
                if (!fin) std::swap(q[1], q[3]);
                bool fini = true, d[4];
                int nombre = 0;
                for (int c = 0; c < 4; ++c) {
                    fini = fini && std::isfinite(v.champ[3][q[c]]);
                    d[c] = dedans(q[c]);
                    nombre += d[c];
                }
                if (!fini || nombre == 0) continue;
                // Les coins au-dessus, séparés s'ils sont opposés, comme
                // pour la surface : le bouchon en suit alors le bord.
                const bool deux = nombre == 2 && d[0] == d[2];
                const bool separer = deux && !dessous;
                if (separer) {
                    for (int c = 0; c < 4; ++c)
                        if (d[c])
                            triangles({poser(q[c], q[c]), poser(q[c], q[(c + 1) % 4]),
                                       poser(q[(c + 3) % 4], q[c])});
                    continue;
                }
                std::vector<double> polygone;
                for (int c = 0; c < 4; ++c) {
                    const int s = (c + 1) % 4;
                    if (d[c]) polygone.push_back(poser(q[c], q[c]));
                    if (d[c] != d[s]) polygone.push_back(poser(q[c], q[s]));
                }
                triangles(polygone);
            }
        }
    }
    return {matriceDe(faces, 3), matriceDe(sommets, 3), Valeur::colonne(couleurs)};
}

// La maille où tombe un point, et sa place dedans. Hors de la grille : faux.
bool placer(const std::vector<double>& grille, double x, std::size_t& maille, double& t) {
    const std::size_t n = grille.size();
    const bool montant = grille.back() >= grille.front();
    const double bas = montant ? grille.front() : grille.back();
    const double haut = montant ? grille.back() : grille.front();
    if (!(x >= bas && x <= haut)) return false;
    auto suite = montant ? std::upper_bound(grille.begin(), grille.end(), x)
                         : std::upper_bound(grille.begin(), grille.end(), x, std::greater<>());
    maille = suite == grille.begin() ? 0 : (std::size_t)(suite - grille.begin()) - 1;
    maille = std::min(maille, n - 2);
    t = (x - grille[maille]) / (grille[maille + 1] - grille[maille]);
    return true;
}

// lignes = matlibre_courant(grilles, vitesses, departs, [pas maximum])
// Deux ou trois grilles (des vecteurs) et autant de composantes ; une ligne
// de DEPARTS par courbe. Le pas est une fraction de maille : le point avance
// d'autant de mailles dans la direction où il va le plus vite.
FONCTION(fnCourant) {
    INUTILISE
    exigerArguments(args, 4, 4, "matlibre_courant");
    const std::size_t nd = args[0].cellules.size();
    std::vector<std::vector<double>> grille(nd);
    std::vector<const double*> vitesse(nd);
    std::size_t total = 1;
    for (std::size_t d = 0; d < nd; ++d) {
        const auto& g = args[0].cellules[d].re;
        grille[d].assign(g.begin(), g.end());
        if (grille[d].size() < 2)
            erreur("MATLAB:stream:TooFewPoints", "The vector data must have two points or more.");
        total *= grille[d].size();
    }
    for (std::size_t d = 0; d < nd; ++d) {
        if (args[1].cellules[d].nelem() != total)
            erreur("MATLAB:stream:SizeMismatch",
                   "The coordinates and the vector data must have the same size.");
        vitesse[d] = args[1].cellules[d].re.data();
    }
    // Les tableaux sont rangés en lignes (y), colonnes (x), pages (z).
    const std::size_t pasDe[3] = {grille[1].size(), 1, grille[0].size() * grille[1].size()};
    const double pas = args[3].re[0];
    const std::size_t maximum = (std::size_t)std::max(1.0, args[3].re[1]);

    // La vitesse en un point, en mailles, réduite à un pas.
    auto avance = [&](const double* x, double* dx) {
        std::size_t m[3] = {};
        double t[3] = {}, plusGrande = 0;
        for (std::size_t d = 0; d < nd; ++d)
            if (!placer(grille[d], x[d], m[d], t[d])) return false;
        for (std::size_t c = 0; c < nd; ++c) {
            double somme = 0;
            for (std::size_t coin = 0; coin < (std::size_t)1 << nd; ++coin) {
                double poids = 1;
                std::size_t q = 0;
                for (std::size_t d = 0; d < nd; ++d) {
                    const std::size_t haut = coin >> d & 1;
                    poids *= haut ? t[d] : 1 - t[d];
                    q += (m[d] + haut) * pasDe[d];
                }
                if (poids != 0) somme += poids * vitesse[c][q];
            }
            dx[c] = somme;
            plusGrande = std::max(
                plusGrande, std::fabs(somme / (grille[c][m[c] + 1] - grille[c][m[c]])));
        }
        if (!std::isfinite(plusGrande) || plusGrande == 0) return false;
        for (std::size_t c = 0; c < nd; ++c) dx[c] *= pas / plusGrande;
        return true;
    };

    const std::size_t nombre = (std::size_t)args[2].dims[0];
    Valeur r = Valeur::celluleDims({1, (int)nombre});
    for (std::size_t l = 0; l < nombre; ++l) {
        double x[3] = {}, k1[3], milieu[3], k2[3];
        for (std::size_t d = 0; d < nd; ++d) x[d] = args[2].re[l + d * nombre];
        std::vector<double> points;
        for (std::size_t n = 0; n < maximum; ++n) {
            if (!avance(x, k1)) {
                // Le départ se garde s'il est dans la grille, même sans vitesse.
                if (n == 0) {
                    std::size_t m;
                    double t;
                    bool dans = true;
                    for (std::size_t d = 0; d < nd; ++d)
                        dans = dans && placer(grille[d], x[d], m, t);
                    if (dans) points.insert(points.end(), x, x + nd);
                }
                break;
            }
            if (n == 0) points.insert(points.end(), x, x + nd);
            if (points.size() / nd >= maximum) break;
            // Le point du milieu : sur un champ qui tourne, la courbe se
            // referme, ce qu'un pas simple ne ferait pas.
            for (std::size_t d = 0; d < nd; ++d) milieu[d] = x[d] + k1[d] / 2;
            if (!avance(milieu, k2)) std::copy(k1, k1 + 3, k2);
            bool dans = true;
            for (std::size_t d = 0; d < nd; ++d) {
                std::size_t m;
                double t;
                x[d] += k2[d];
                dans = dans && placer(grille[d], x[d], m, t);
            }
            if (!dans) break;
            points.insert(points.end(), x, x + nd);
        }
        r.cellules[l] = matriceDe(points, (int)nd);
        verifierInterruption();
    }
    return {r};
}

}  // namespace

void enregistrerVolumes(Interpreteur& it) {
    it.enregistrer("matlibre_isosurface", fnIsosurface, "graphiques",
                   "matlibre_isosurface  Triangles d'une surface de niveau.");
    it.enregistrer("matlibre_isocaps", fnIsocaps, "graphiques",
                   "matlibre_isocaps  Triangles des bouchons d'une surface de niveau.");
    it.enregistrer("matlibre_courant", fnCourant, "graphiques",
                   "matlibre_courant  Points des lignes de courant d'un champ.");
}

}  // namespace matlibre
