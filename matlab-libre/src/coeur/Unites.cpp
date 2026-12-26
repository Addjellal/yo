// Unites.cpp — le texte en unités UTF-16 (voir Unites.h).
#include "matlibre/Unites.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>

#include "matlibre/Erreur.h"
#include "matlibre/Valeur.h"

namespace matlibre {

namespace {

// Le code du caractère UTF-8 qui commence en K, qui passe après lui. Un octet
// qui n'est pas de l'UTF-8 vaut son code ; une moitié seule, sur trois octets,
// vaut la sienne.
unsigned long lireCode(const std::string& s, std::size_t& k) {
    const auto octet = [&](std::size_t i) { return (unsigned long)(unsigned char)s[i]; };
    const unsigned long c = octet(k);
    std::size_t suite = 0;
    unsigned long code = 0, moins = 0;
    if (c >= 0xC2 && c < 0xE0) { suite = 1; code = c & 0x1F; moins = 0x80; }
    else if (c >= 0xE0 && c < 0xF0) { suite = 2; code = c & 0x0F; moins = 0x800; }
    else if (c >= 0xF0 && c < 0xF5) { suite = 3; code = c & 0x07; moins = 0x10000; }
    if (suite == 0 || k + suite >= s.size()) {
        ++k;
        return c;
    }
    for (std::size_t j = 1; j <= suite; ++j) {
        const unsigned long o = octet(k + j);
        if ((o & 0xC0) != 0x80) {
            ++k;
            return c;
        }
        code = (code << 6) | (o & 0x3F);
    }
    if (code < moins || code > 0x10FFFF) {
        ++k;
        return c;
    }
    k += suite + 1;
    return code;
}

// La moitié d'un caractère écrite sur trois octets en K, ou 0.
unsigned long moitieEn(const std::string& t, std::size_t k) {
    if (k + 2 >= t.size() || (unsigned char)t[k] != 0xED ||
        ((unsigned char)t[k + 1] & 0xE0) != 0xA0)
        return 0;
    return 0xD000 | (((unsigned char)t[k + 1] & 0x3FUL) << 6) | ((unsigned char)t[k + 2] & 0x3FUL);
}

const std::array<unsigned char, 65536>& tableFamilles() {
    static const std::array<unsigned char, 65536> table = [] {
        std::array<unsigned char, 65536> t{};
        for (std::size_t s = 0; s < suitesFamillesTaille; ++s) {
            const std::size_t a = suitesFamilles[s].debut;
            const std::size_t b =
                s + 1 < suitesFamillesTaille ? suitesFamilles[s + 1].debut : t.size();
            const auto f = (Famille)suitesFamilles[s].famille;
            for (std::size_t c = a; c < b; ++c)
                t[c] = (unsigned char)(f != Famille::Alterne ? f
                                       : (c - a) % 2 == 0    ? Famille::Majuscule
                                                             : Famille::Minuscule);
        }
        return t;
    }();
    return table;
}

char16_t convertirCasse(char16_t c, const SuiteCasse* suites, std::size_t taille) {
    // Les suites de pas deux peuvent se chevaucher : on remonte de la dernière
    // qui commence avant C.
    const SuiteCasse* fin = std::upper_bound(
        suites, suites + taille, c, [](char16_t x, const SuiteCasse& s) { return x < s.debut; });
    for (int recul = 0; fin != suites && recul < 4; ++recul) {
        --fin;
        if (c <= fin->fin && (c - fin->debut) % fin->pas == 0) return (char16_t)(c + fin->ecart);
    }
    return c;
}

// Les paires de casse d'un jeu Latin-1. « Windows Latin-1 » porte aussi Š, Œ,
// Ž et Ÿ, qu'ISO 8859-1 n'a pas ; la page donne le premier au PC, le second
// aux autres.
bool dansLatin1(char16_t c) {
    if (c < 256) return true;
#ifdef _WIN32
    return c == 0x152 || c == 0x153 || c == 0x160 || c == 0x161 || c == 0x178 || c == 0x17D ||
           c == 0x17E;
#else
    return false;
#endif
}

template <class Conversion>
std::string changerCasse(const std::string& s, bool latin1, char premiere, Conversion convertir) {
    std::string r = s;
    bool ascii = true;
    for (char& c : r) {
        if ((unsigned char)c >= 0x80) ascii = false;
        else if (c >= premiere && c < premiere + 26) c = (char)(c ^ 0x20);
    }
    if (ascii) return r;
    std::u16string u = versUnites(r);
    for (char16_t& c : u) {
        if (c < 128) continue;
        const char16_t x = convertir(c);
        if (!latin1 || (dansLatin1(c) && dansLatin1(x))) c = x;
    }
    return versUtf8(u);
}

}  // namespace

bool estAscii(const std::string& s) {
    const char* p = s.data();
    std::size_t n = s.size();
    for (; n >= 8; p += 8, n -= 8) {
        std::uint64_t m;
        std::memcpy(&m, p, 8);
        if ((m & 0x8080808080808080ULL) != 0) return false;
    }
    for (; n > 0; ++p, --n)
        if ((unsigned char)*p >= 0x80) return false;
    return true;
}

std::size_t compterUnites(const std::string& s) {
    if (estAscii(s)) return s.size();
    std::size_t n = 0;
    for (std::size_t k = 0; k < s.size();) n += lireCode(s, k) > 0xFFFF ? 2 : 1;
    return n;
}

std::u16string versUnites(const std::string& s) {
    std::u16string u;
    u.reserve(s.size());
    for (std::size_t k = 0; k < s.size();) {
        if ((unsigned char)s[k] < 0x80) {
            u += (char16_t)s[k++];
            continue;
        }
        const unsigned long code = lireCode(s, k);
        if (code > 0xFFFF) {
            u += (char16_t)(0xD800 + ((code - 0x10000) >> 10));
            u += (char16_t)(0xDC00 + ((code - 0x10000) & 0x3FF));
        } else {
            u += (char16_t)code;
        }
    }
    return u;
}

std::size_t octetsPourUnites(const std::string& s, std::size_t n) {
    std::size_t k = 0;
    while (n > 0 && k < s.size()) n -= std::min<std::size_t>(n, lireCode(s, k) > 0xFFFF ? 2 : 1);
    return k;
}

std::string debutUnites(const std::string& t, std::size_t i, std::size_t n) {
    // Une unité tient au plus trois octets.
    const std::string s = t.substr(i, 3 * std::min(n, t.size()) + 1);
    return s.substr(0, octetsPourUnites(s, n));
}

Encodage encodageNomme(const std::string& nom) {
    std::string n;
    for (char c : nom)
        if (c != '-' && c != '_' && c != ' ')
            n += c >= 'A' && c <= 'Z' ? (char)(c + 32) : c;
    if (n.empty() || n == "utf8" || n == "utf8bom") return Encodage::Utf8;
    if (n == "usascii" || n == "ascii") return Encodage::Ascii;
    if (n == "iso88591" || n == "latin1" || n == "l1" || n == "iso8859") return Encodage::Latin1;
    erreur("MATLAB:unicode:EncodageInconnu",
           "Unsupported encoding '" + nom +
               "'. MatLibre supports UTF-8, US-ASCII, and ISO-8859-1.");
}
const char* nomEncodage(Encodage e) {
    return e == Encodage::Utf8 ? "UTF-8" : e == Encodage::Latin1 ? "ISO-8859-1" : "US-ASCII";
}

std::string encoder(std::string texte, Encodage e) {
    reunirMoities(texte);
    if (e == Encodage::Utf8 || estAscii(texte)) return texte;
    const unsigned long limite = e == Encodage::Latin1 ? 256 : 128;
    std::string r;
    for (std::size_t k = 0; k < texte.size();) {
        const unsigned long code = lireCode(texte, k);
        r += code < limite ? (char)(unsigned char)code : '?';
    }
    return r;
}
std::string decoder(const std::string& octets, Encodage e) {
    if (estAscii(octets)) return octets;
    std::string r;
    for (std::size_t k = 0; k < octets.size();) {
        if (e == Encodage::Utf8) ajouterCode(r, lireCode(octets, k));
        else ajouterCode(r, (unsigned char)octets[k++]);
    }
    return r;
}

void ajouterCode(std::string& t, unsigned long code) {
    if (code < 0x80) {
        t += (char)code;
        return;
    }
    if (code < 0x800) {
        t += (char)(0xC0 | (code >> 6));
    } else {
        if (code < 0x10000) {
            t += (char)(0xE0 | (code >> 12));
        } else {
            t += (char)(0xF0 | (code >> 18));
            t += (char)(0x80 | ((code >> 12) & 0x3F));
        }
        t += (char)(0x80 | ((code >> 6) & 0x3F));
    }
    t += (char)(0x80 | (code & 0x3F));
}

std::string versUtf8(const char16_t* u, std::size_t n) {
    std::string t;
    t.reserve(n);
    for (std::size_t k = 0; k < n; ++k) {
        const unsigned long c = u[k];
        if (c < 0x80) {
            t += (char)c;
        } else if (c >= 0xD800 && c < 0xDC00 && k + 1 < n && u[k + 1] >= 0xDC00 &&
                   u[k + 1] < 0xE000) {
            ajouterCode(t, 0x10000 + ((c - 0xD800) << 10) + (u[++k] - 0xDC00UL));
        } else {
            ajouterCode(t, c);
        }
    }
    return t;
}

void reunirMoities(std::string& t, bool seules) {
    if (t.find('\xED') == std::string::npos) return;
    std::string r;
    r.reserve(t.size());
    for (std::size_t k = 0; k < t.size(); ++k) {
        const unsigned long haut = moitieEn(t, k);
        if (haut == 0) {
            r += t[k];
            continue;
        }
        const unsigned long bas = haut < 0xDC00 ? moitieEn(t, k + 3) : 0;
        if (bas >= 0xDC00) {
            ajouterCode(r, 0x10000 + ((haut - 0xD800) << 10) + (bas - 0xDC00));
            k += 5;
            continue;
        }
        ajouterCode(r, seules ? 0xFFFD : haut);
        k += 2;
    }
    t = std::move(r);
}

void joindre(std::string& a, const std::string& b) {
    const std::size_t n = a.size();
    const bool moities = n >= 3 && moitieEn(a, n - 3) != 0 && moitieEn(b, 0) >= 0xDC00;
    a += b;
    if (!moities) return;
    std::string fin = a.substr(n - 3);
    reunirMoities(fin, false);
    a.replace(n - 3, std::string::npos, fin);
}

std::u16string unitesDe(const Valeur& v) {
    if (v.classe == Classe::Chaine) return versUnites(v.versTexte());
    std::u16string u;
    u.reserve(v.re.size());
    for (double d : v.re) u += (char16_t)(int)d;
    return u;
}

Valeur texteUnites(const std::u16string& u) {
    Valeur x;
    x.classe = Classe::Caractere;
    x.dims = {u.empty() ? 0 : 1, (int)u.size()};
    x.re.reserve(u.size());
    for (char16_t c : u) x.re.push_back((double)c);
    return x;
}

std::string ligneTexte(const Valeur& v, std::size_t ligne) {
    const std::size_t l = (std::size_t)v.nlignes();
    if (l == 0) return {};
    const std::size_t c = v.re.size() / l;
    std::u16string u(c, u' ');
    for (std::size_t j = 0; j < c; ++j) u[j] = (char16_t)(int)v.re[ligne + j * l];
    return versUtf8(u);
}

std::vector<std::string> lignesDeTexte(const Valeur& v) {
    std::vector<std::string> r;
    if (v.estLigne()) {
        r.push_back(v.versTexte());
        return r;
    }
    for (std::size_t i = 0; i < (std::size_t)v.nlignes(); ++i) r.push_back(ligneTexte(v, i));
    return r;
}

Valeur matriceTexte(const std::vector<std::string>& lignes) {
    std::vector<std::u16string> u;
    u.reserve(lignes.size());
    std::size_t largeur = 0;
    for (const auto& l : lignes) {
        u.push_back(versUnites(l));
        largeur = std::max(largeur, u.back().size());
    }
    Valeur r = Valeur::matrice((int)lignes.size(), (int)largeur, (double)' ');
    r.classe = Classe::Caractere;
    if (largeur == 0) return r;
    double* p = r.re.data();
    for (std::size_t i = 0; i < u.size(); ++i)
        for (std::size_t j = 0; j < u[i].size(); ++j) p[i + j * u.size()] = (double)u[i][j];
    return r;
}

Famille familleDe(char16_t c) { return (Famille)tableFamilles()[c]; }

char16_t enMajuscule(char16_t c) {
    if (c < 128) return c >= 'a' && c <= 'z' ? (char16_t)(c - 32) : c;
    return convertirCasse(c, suitesMajuscules, suitesMajusculesTaille);
}
char16_t enMinuscule(char16_t c) {
    if (c < 128) return c >= 'A' && c <= 'Z' ? (char16_t)(c + 32) : c;
    return convertirCasse(c, suitesMinuscules, suitesMinusculesTaille);
}

std::string majuscules(const std::string& s, bool latin1) {
    return changerCasse(s, latin1, 'a', enMajuscule);
}
std::string minuscules(const std::string& s, bool latin1) {
    return changerCasse(s, latin1, 'A', enMinuscule);
}

}  // namespace matlibre
