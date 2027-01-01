// DossierCourant.cpp — le dossier courant, partagé entre les fils.
#include "matlibre/DossierCourant.h"

#include <condition_variable>
#include <deque>
#include <mutex>

#include "matlibre/Interpreteur.h"

namespace matlibre {

namespace fs = std::filesystem;

namespace {

struct Partage {
    std::mutex verrou;
    std::condition_variable signal;
    std::deque<unsigned long> file;   // les demandes en attente, dans l'ordre
    unsigned long prochaine = 0;
    int presents = 0;                 // ceux qui travaillent dans COURANT
    fs::path courant;
    // Les fils inscrits, et où l'on était avant le premier : on y revient
    // après le dernier.
    int inscrits = 0;
    fs::path origine;
};

Partage& partage() {
    static Partage* p = new Partage;   // un fil détaché peut nous survivre
    return *p;
}

// Ce qu'un fil inscrit a demandé.
thread_local bool inscrit = false;
thread_local fs::path sejour;

void sortir(Partage& p) {
    --p.presents;
    p.signal.notify_all();
}

// Attend son tour, puis entre dans DOSSIER. S'il n'existe plus, EC le dit et
// le fil travaille dans celui où l'on est.
void entrer(Partage& p, std::unique_lock<std::mutex>& garde, const fs::path& dossier,
            std::error_code& ec) {
    const unsigned long rang = p.prochaine++;
    p.file.push_back(rang);
    p.signal.wait(garde, [&] {
        return p.file.front() == rang && (p.presents == 0 || p.courant == dossier);
    });
    p.file.pop_front();
    ec.clear();
    if (p.presents == 0) {
        std::error_code lecture;
        if (fs::current_path(lecture) != dossier) {
            fs::current_path(dossier, ec);
            Interpreteur::signalerFichiersChanges();
        }
        p.courant = fs::current_path(lecture);
    }
    ++p.presents;
    sejour = p.courant;
    p.signal.notify_all();   // le suivant veut peut-être le même
}

// Le nom que le système rend du dossier courant : sous macOS, /tmp est un
// lien, et deux noms du même dossier ne feraient pas attendre pour rien.
fs::path canonique(const fs::path& dossier, std::error_code& ec) {
    fs::path c = fs::canonical(dossier, ec);
    if (!ec && !fs::is_directory(c, ec) && !ec)
        ec = std::make_error_code(std::errc::not_a_directory);
    return c;
}

}  // namespace

SejourDossier::SejourDossier(const fs::path& dossier) {
    std::error_code ec;
    fs::path voulu = canonique(dossier, ec);
    Partage& p = partage();
    std::unique_lock<std::mutex> garde(p.verrou);
    std::error_code lecture;
    if (p.inscrits++ == 0) p.origine = fs::current_path(lecture);
    if (ec) voulu = p.presents > 0 ? p.courant : fs::current_path(ec);
    entrer(p, garde, voulu, ec);
    inscrit = true;
}

SejourDossier::~SejourDossier() {
    inscrit = false;
    Partage& p = partage();
    const std::lock_guard<std::mutex> garde(p.verrou);
    sortir(p);
    if (--p.inscrits > 0) return;
    std::error_code ec;
    fs::current_path(p.origine, ec);
    Interpreteur::signalerFichiersChanges();
}

void cederDossier() {
    if (!inscrit) return;
    Partage& p = partage();
    std::unique_lock<std::mutex> garde(p.verrou);
    if (p.file.empty()) return;
    const fs::path ici = sejour;
    sortir(p);
    std::error_code ec;
    entrer(p, garde, ici, ec);
}

void changerDossierCourant(const fs::path& dossier, std::error_code& ec) {
    if (!inscrit) {
        fs::current_path(dossier, ec);
        Interpreteur::signalerFichiersChanges();
        return;
    }
    const fs::path voulu = canonique(dossier, ec);
    if (ec || voulu == sejour) return;
    Partage& p = partage();
    std::unique_lock<std::mutex> garde(p.verrou);
    const fs::path avant = sejour;
    sortir(p);
    entrer(p, garde, voulu, ec);
    if (!ec) return;
    // Le dossier a disparu pendant l'attente : on revient d'où l'on vient.
    sortir(p);
    std::error_code retour;
    entrer(p, garde, avant, retour);
}

}  // namespace matlibre
