// ArchiveZip.cpp — le format ZIP : en-têtes locaux, répertoire central, fin.
//
// Une archive ZIP est une suite d'entrées, chacune précédée d'un en-tête
// local, puis un répertoire central qui les recense, puis un
// enregistrement de fin qui dit où trouver le répertoire. On lit par la
// fin : le répertoire central porte les tailles et les décalages exacts,
// même quand l'en-tête local les a laissés à zéro.
#include "matlibre/ArchiveZip.h"

#include <ctime>
#include <fstream>
#include <sstream>

#include "matlibre/Compression.h"
#include "matlibre/Erreur.h"

namespace matlibre {

namespace {

const char* const INVALIDE = "MATLAB:unzip:invalidZipFile";

std::uint32_t lire16(const std::string& d, std::size_t p) {
    if (p > d.size() || d.size() - p < 2) erreur(INVALIDE, "The ZIP archive is truncated.");
    return (std::uint32_t)(unsigned char)d[p] | ((std::uint32_t)(unsigned char)d[p + 1] << 8);
}

std::uint32_t lire32(const std::string& d, std::size_t p) {
    return lire16(d, p) | (lire16(d, p + 2) << 16);
}

void ecrire16(std::string& d, std::uint32_t v) {
    d.push_back((char)(v & 0xFF));
    d.push_back((char)((v >> 8) & 0xFF));
}

void ecrire32(std::string& d, std::uint32_t v) {
    ecrire16(d, v & 0xFFFF);
    ecrire16(d, v >> 16);
}

// L'heure et la date au format de MS-DOS, que porte chaque en-tête.
void dateDos(std::uint32_t& heure, std::uint32_t& date) {
    std::time_t maintenant = std::time(nullptr);
    std::tm t{};
#if defined(_WIN32)
    localtime_s(&t, &maintenant);
#else
    localtime_r(&maintenant, &t);
#endif
    heure = ((std::uint32_t)t.tm_hour << 11) | ((std::uint32_t)t.tm_min << 5) |
            (std::uint32_t)(t.tm_sec / 2);
    date = ((std::uint32_t)(t.tm_year - 80) << 9) | ((std::uint32_t)(t.tm_mon + 1) << 5) |
           (std::uint32_t)t.tm_mday;
}

}  // namespace

std::vector<EntreeZip> lireArchiveZip(const std::string& fichier) {
    std::ifstream f(fichier, std::ios::binary);
    if (!f) erreur(INVALIDE, "Unable to open file '" + fichier + "' as a ZIP archive.");
    std::ostringstream ss;
    ss << f.rdbuf();
    const std::string d = ss.str();
    // L'enregistrement de fin : 22 octets, plus un commentaire d'au plus
    // 65535 octets, à chercher en remontant depuis la fin.
    std::size_t fin = std::string::npos;
    if (d.size() >= 22) {
        const std::size_t plancher = d.size() >= 22 + 65535 ? d.size() - 22 - 65535 : 0;
        for (std::size_t p = d.size() - 22 + 1; p-- > plancher;) {
            if (lire32(d, p) == 0x06054b50u) {
                fin = p;
                break;
            }
        }
    }
    if (fin == std::string::npos)
        erreur(INVALIDE, "'" + fichier + "' is not a ZIP archive: no end of central directory.");
    const std::size_t nombre = lire16(d, fin + 10);
    std::size_t p = lire32(d, fin + 16);
    std::vector<EntreeZip> entrees;
    entrees.reserve(nombre);
    // Les octets déjà pris : des entrées qui se recouvrent feraient d'une
    // petite archive des gigaoctets de copies, avant toute décompression.
    std::uint64_t pris = 0;
    for (std::size_t k = 0; k < nombre; ++k) {
        if (lire32(d, p) != 0x02014b50u)
            erreur(INVALIDE, "The ZIP central directory is corrupt.");
        const std::uint32_t drapeaux = lire16(d, p + 8);
        EntreeZip e;
        e.methode = lire16(d, p + 10);
        e.heure = lire16(d, p + 12);
        e.date = lire16(d, p + 14);
        e.crc = lire32(d, p + 16);
        const std::uint32_t taille = lire32(d, p + 20);
        e.tailleNette = lire32(d, p + 24);
        const std::size_t longNom = lire16(d, p + 28);
        const std::size_t longExtra = lire16(d, p + 30);
        const std::size_t longCommentaire = lire16(d, p + 32);
        const std::size_t local = lire32(d, p + 42);
        if (taille == 0xFFFFFFFFu || e.tailleNette == 0xFFFFFFFFu || local == 0xFFFFFFFFu)
            erreur(INVALIDE, "ZIP64 archives, beyond 4 GB, are not supported.");
        if (d.size() - p < 46 || d.size() - p - 46 < longNom)
            erreur(INVALIDE, "The ZIP archive is truncated.");
        e.nom = d.substr(p + 46, longNom);
        p += 46 + longNom + longExtra + longCommentaire;
        if (drapeaux & 1)
            erreur(INVALIDE, "The ZIP entry '" + e.nom + "' is encrypted.");
        if (lire32(d, local) != 0x04034b50u)
            erreur(INVALIDE, "A ZIP local header is corrupt.");
        const std::size_t debut = local + 30 + lire16(d, local + 26) + lire16(d, local + 28);
        pris += taille;
        if (debut > d.size() || taille > d.size() - debut || pris > d.size())
            erreur(INVALIDE, "The ZIP entry '" + e.nom + "' is truncated.");
        e.octets.assign(d, debut, taille);
        entrees.push_back(std::move(e));
    }
    return entrees;
}

std::string contenuZip(const EntreeZip& e, const LimitesZip& limites) {
    std::string contenu;
    const std::uint64_t taille = e.octets.size();
    if (e.methode == 0) {
        contenu = e.octets;
    } else if (e.methode == 8) {
        // DEFLATE code au mieux 258 octets sur deux bits.
        if (e.tailleNette > taille * 1032 + 1032)
            erreur(INVALIDE, "The ZIP entry '" + e.nom + "' declares an impossible size.");
        if ((limites.tailleMax && e.tailleNette > limites.tailleMax) ||
            (limites.rapportMax && e.tailleNette > limites.seuilRapport &&
             e.tailleNette > taille * limites.rapportMax))
            erreur(INVALIDE, "The ZIP entry '" + e.nom + "' expands to a suspicious size.");
        contenu = inflater(reinterpret_cast<const unsigned char*>(e.octets.data()),
                           e.octets.size(), e.tailleNette, e.tailleNette);
    } else {
        erreur(INVALIDE,
               formater("The ZIP entry '%s' uses compression method %u, which is not "
                        "supported: only stored (0) and deflated (8) entries are.",
                        e.nom.c_str(), e.methode));
    }
    if (contenu.size() != e.tailleNette ||
        crc32((const unsigned char*)contenu.data(), contenu.size()) != e.crc)
        erreur(INVALIDE, "The ZIP entry '" + e.nom + "' fails its CRC-32 check.");
    return contenu;
}

EntreeZip entreeZip(const std::string& nom, const std::string& contenu, bool comprimer) {
    EntreeZip e;
    e.nom = nom;
    dateDos(e.heure, e.date);
    e.crc = crc32((const unsigned char*)contenu.data(), contenu.size());
    if (contenu.size() >= 0xFFFFFFFFu)
        erreur("MATLAB:zip:tooLarge", "The ZIP entry '" + nom + "' is larger than 4 GB.");
    e.tailleNette = (std::uint32_t)contenu.size();
    if (comprimer) {
        // Le flux DEFLATE nu : sans les deux octets de tête ni l'Adler-32.
        const std::string z = comprimerZlib(contenu);
        if (z.size() > 6 && z.size() - 6 < contenu.size()) {
            e.methode = 8;
            e.octets.assign(z, 2, z.size() - 6);
            return e;
        }
    }
    e.octets = contenu;
    return e;
}

std::string archiveZip(const std::vector<EntreeZip>& entrees) {
    std::string d, central;
    if (entrees.size() >= 0xFFFFu)
        erreur("MATLAB:zip:tooLarge", "A ZIP archive holds at most 65534 entries.");
    for (const EntreeZip& e : entrees) {
        const std::uint32_t decalage = (std::uint32_t)d.size();
        // Ce que l'en-tête local et le répertoire central ont en commun :
        // version 2.0, drapeau 11 (noms en UTF-8), méthode, date, tailles.
        std::string commun;
        ecrire16(commun, 20);
        ecrire16(commun, 0x0800);
        ecrire16(commun, e.methode);
        ecrire16(commun, e.heure);
        ecrire16(commun, e.date);
        ecrire32(commun, e.crc);
        ecrire32(commun, (std::uint32_t)e.octets.size());
        ecrire32(commun, e.tailleNette);
        ecrire16(commun, (std::uint32_t)e.nom.size());
        ecrire16(commun, 0);
        ecrire32(d, 0x04034b50u);
        d += commun;
        d += e.nom;
        d += e.octets;
        ecrire32(central, 0x02014b50u);
        ecrire16(central, 20);
        central += commun;
        ecrire16(central, 0);
        ecrire16(central, 0);
        ecrire16(central, 0);
        ecrire32(central, 0);
        ecrire32(central, decalage);
        central += e.nom;
        if (d.size() + central.size() >= 0xFFFFFFFFu)
            erreur("MATLAB:zip:tooLarge", "The ZIP archive is larger than 4 GB.");
    }
    const std::uint32_t debutCentral = (std::uint32_t)d.size();
    d += central;
    ecrire32(d, 0x06054b50u);
    ecrire16(d, 0);
    ecrire16(d, 0);
    ecrire16(d, (std::uint32_t)entrees.size());
    ecrire16(d, (std::uint32_t)entrees.size());
    ecrire32(d, (std::uint32_t)central.size());
    ecrire32(d, debutCentral);
    ecrire16(d, 0);
    return d;
}

}  // namespace matlibre
