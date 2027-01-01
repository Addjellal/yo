// DossierCourant.h — le dossier courant, partagé entre les fils.
//
// Un processus n'a qu'un dossier courant. Le lanceur de tests en change à
// chaque classe (« changes the current folder to the folder that defines
// the test content ») et un test peut en changer lui-même : des ouvriers
// qui lancent des tests côte à côte se le prendraient. Chacun dit donc dans
// quel dossier il travaille, et ne tournent ensemble que ceux qui veulent
// le même ; les autres attendent qu'ils s'arrêtent, à la fin d'un test ou
// pour changer de dossier à leur tour. Les demandes se servent dans l'ordre
// d'arrivée : personne n'attend sans fin.
//
// Un fil qui ne s'est pas inscrit (la console, le bureau, un ouvrier de
// parfor) change de dossier comme avant.
#pragma once

#include <filesystem>
#include <system_error>

namespace matlibre {

// Le fil en cours travaille dans DOSSIER tant que cet objet vit.
// Le dernier à partir remet le dossier d'avant le premier.
class SejourDossier {
public:
    explicit SejourDossier(const std::filesystem::path& dossier);
    ~SejourDossier();
    SejourDossier(const SejourDossier&) = delete;
    SejourDossier& operator=(const SejourDossier&) = delete;
};

// Entre deux tests : laisse passer ceux qui attendent un autre dossier. Ne
// fait rien pour un fil qui n'est pas inscrit.
void cederDossier();

// Change de dossier courant. Un fil inscrit attend son tour.
void changerDossierCourant(const std::filesystem::path& dossier, std::error_code& ec);

}  // namespace matlibre
