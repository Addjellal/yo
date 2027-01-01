// ArchiveZip.h — lire et écrire une archive ZIP en mémoire.
//
// Deux usages : UNZIP et ZIP, qui traitent l'archive entière, et les
// classeurs .xlsx, qui n'en ouvrent que quelques morceaux et recopient les
// autres tels quels. D'où une entrée décrite sans être décompressée.
//
// Ce qu'une archive dit d'elle-même ne se croit pas : une taille annoncée
// peut mentir, et quelques kilo-octets en donner des milliards. Chaque
// taille est donc comparée à ce que DEFLATE peut rendre (1032 pour un), et
// la décompression s'arrête à la taille annoncée.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace matlibre {

struct EntreeZip {
    std::string nom;
    std::uint32_t methode = 0;      // 0 : stockée, 8 : DEFLATE
    std::uint32_t heure = 0;        // au format de MS-DOS
    std::uint32_t date = 0;
    std::uint32_t crc = 0;
    std::uint32_t tailleNette = 0;  // décompressée
    std::string octets;             // tels que rangés dans l'archive
};

// Une limite à ce que rend la décompression d'une seule entrée. ZERO : pas
// de limite, hors celle que DEFLATE impose.
struct LimitesZip {
    std::uint64_t tailleMax = 0;
    // Au-delà de SEUIL octets rendus, le rapport de compression maximal
    // admis : un vrai classeur reste loin de 200, une bombe approche 1032.
    std::uint64_t seuilRapport = 0;
    std::uint64_t rapportMax = 0;
};

// Les entrées d'une archive, non décompressées. Lève MATLAB:unzip:invalidZipFile.
std::vector<EntreeZip> lireArchiveZip(const std::string& fichier);

// Le contenu d'une entrée, taille et CRC vérifiés.
std::string contenuZip(const EntreeZip& e, const LimitesZip& limites = LimitesZip());

// Une entrée neuve, datée de maintenant ; comprimée si cela la réduit.
EntreeZip entreeZip(const std::string& nom, const std::string& contenu, bool comprimer);

// L'archive entière, prête à écrire.
std::string archiveZip(const std::vector<EntreeZip>& entrees);

}  // namespace matlibre
