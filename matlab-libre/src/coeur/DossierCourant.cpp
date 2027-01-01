// DossierCourant.cpp — le dossier courant, partagé entre les fils.
#include "matlibre/DossierCourant.h"

#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <mutex>

#include "matlibre/Erreur.h"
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

// Ce qu'un fil inscrit a demandé ; s'il y est, ou s'il attend ailleurs ; si
// Ctrl-C peut couper son attente.
thread_local bool inscrit = false;
thread_local bool present = false;
thread_local bool interruptible = true;
thread_local fs::path sejour;

void sortir(Partage& p) {
    if (!present) return;
    present = false;
    --p.presents;
    p.signal.notify_all();
}

// Attend son tour, puis entre dans DOSSIER. S'il n'existe plus, EC le dit et
// le fil travaille dans celui où l'on est. Une attente coupée par Ctrl-C
// laisse le fil dehors.
void entrer(Partage& p, std::unique_lock<std::mutex>& garde, const fs::path& dossier,
            std::error_code& ec) {
    const unsigned long rang = p.prochaine++;
    p.file.push_back(rang);
    auto sonTour = [&] {
        return p.file.front() == rang && (p.presents == 0 || p.courant == dossier);
    };
    try {
        while (!sonTour()) {
            if (!interruptible) {
                p.signal.wait(garde);
                continue;
            }
            verifierInterruption();
            p.signal.wait_for(garde, std::chrono::milliseconds(20));
        }
    } catch (...) {
        p.file.erase(std::find(p.file.begin(), p.file.end(), rang));
        p.signal.notify_all();
        throw;
    }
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
    present = true;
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

// La première inscription d'un fil : il part comme il est venu.
struct Inscription {
    Partage& p;
    std::unique_lock<std::mutex>& garde;
    Inscription(Partage& partage, std::unique_lock<std::mutex>& g) : p(partage), garde(g) {
        std::error_code lecture;
        if (p.inscrits++ == 0) p.origine = fs::current_path(lecture);
        inscrit = true;
        interruptible = true;
    }
    ~Inscription() {
        if (!garde.owns_lock()) garde.lock();
        sortir(p);
        inscrit = false;
        if (--p.inscrits > 0) return;
        std::error_code ec;
        fs::current_path(p.origine, ec);
        Interpreteur::signalerFichiersChanges();
    }
};

}  // namespace

void sejourner(const fs::path& dossier, Sejour genre, const std::function<void()>& action) {
    std::error_code ec;
    fs::path voulu = canonique(dossier, ec);
    Partage& p = partage();
    std::unique_lock<std::mutex> garde(p.verrou);
    if (!inscrit) {
        const Inscription inscription(p, garde);
        if (ec) voulu = p.presents > 0 ? p.courant : fs::current_path(ec);
        entrer(p, garde, voulu, ec);
        interruptible = genre == Sejour::Hote;
        garde.unlock();
        action();
        return;
    }
    const fs::path avant = sejour;
    if (ec) voulu = avant;
    sortir(p);
    entrer(p, garde, voulu, ec);
    garde.unlock();
    auto revenir = [&] {
        garde.lock();
        sortir(p);
        entrer(p, garde, avant, ec);
    };
    try {
        action();
    } catch (const InterruptionUtilisateur&) {
        // Rien ne presse plus : le prochain changement de dossier, ou la fin
        // du séjour du dehors, remettra de l'ordre.
        garde.lock();
        sortir(p);
        sejour = avant;
        throw;
    } catch (...) {
        revenir();
        throw;
    }
    revenir();
}

void horsDuDossier(const std::function<void()>& attente) {
    if (!inscrit || !present) {
        attente();
        return;
    }
    Partage& p = partage();
    std::unique_lock<std::mutex> garde(p.verrou);
    const fs::path ici = sejour;
    sortir(p);
    garde.unlock();
    attente();
    garde.lock();
    std::error_code ec;
    entrer(p, garde, ici, ec);
}

void cederDossier() {
    if (!inscrit || !present) return;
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
    if (ec || (present && voulu == sejour)) return;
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

fs::path dossierDuFil() {
    if (inscrit) return sejour;
    Partage& p = partage();
    const std::lock_guard<std::mutex> garde(p.verrou);
    std::error_code ec;
    return p.inscrits > 0 ? p.origine : fs::current_path(ec);
}

}  // namespace matlibre
