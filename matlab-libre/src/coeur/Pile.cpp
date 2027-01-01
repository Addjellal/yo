// Pile.cpp — mesure de la pile restante et fils à grande pile.
//
// La pile descend sur toutes les machines que vise MatLibre (x86-64,
// ARM64) : ce qui reste, c'est la distance entre une variable locale et
// le bas de la pile du fil, lu une fois par fil auprès du système.

#include "matlibre/Pile.h"

#include "matlibre/Erreur.h"

#include <algorithm>
#include <cerrno>
#include <cstdint>
#include <exception>
#include <limits>
#include <memory>
#include <string>
#include <system_error>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <process.h>
#include <windows.h>
#else
#include <pthread.h>
#endif

#if defined(_MSC_VER)
#include <intrin.h>
#endif

#if defined(__SANITIZE_ADDRESS__)
#define MATLIBRE_ASAN 1
#elif defined(__has_feature)
#if __has_feature(address_sanitizer)
#define MATLIBRE_ASAN 1
#endif
#endif

namespace matlibre {

namespace {

// Une adresse de la vraie pile, dans le cadre de l'appelant. Non celle
// d'une variable locale : avec la détection « stack-use-after-return »
// d'AddressSanitizer, les variables locales vivent sur une pile factice,
// ailleurs en mémoire, et la pile semblerait épuisée dès le premier appel.
#if defined(_MSC_VER)
#define MATLIBRE_ICI() static_cast<const char*>(_AddressOfReturnAddress())
#else
#define MATLIBRE_ICI() static_cast<const char*>(__builtin_frame_address(0))
#endif

// Le bas de la pile du fil en cours (son adresse la plus basse), et sa
// taille ; nullptr quand le système ne le dit pas.
struct BornesPile {
    const char* bas = nullptr;
    std::size_t taille = 0;
};

BornesPile lireBornes() {
    BornesPile b;
#if defined(_WIN32)
    // La réserve de la pile commence à la base de l'allocation qui contient
    // une variable locale.
    MEMORY_BASIC_INFORMATION info;
    const char* ici = MATLIBRE_ICI();
    if (VirtualQuery(ici, &info, sizeof info) != 0) {
        b.bas = static_cast<const char*>(info.AllocationBase);
        b.taille = static_cast<std::size_t>(ici - b.bas);
    }
#elif defined(__APPLE__)
    pthread_t soi = pthread_self();
    const char* haut = static_cast<const char*>(pthread_get_stackaddr_np(soi));
    b.taille = pthread_get_stacksize_np(soi);
    if (haut && b.taille) b.bas = haut - b.taille;
#else
    pthread_attr_t attributs;
    if (pthread_getattr_np(pthread_self(), &attributs) == 0) {
        void* adresse = nullptr;
        std::size_t taille = 0;
        if (pthread_attr_getstack(&attributs, &adresse, &taille) == 0 && adresse) {
            b.bas = static_cast<const char*>(adresse);
            b.taille = taille;
        }
        pthread_attr_destroy(&attributs);
    }
#endif
    return b;
}

const BornesPile& bornes() {
    thread_local const BornesPile b = lireBornes();
    return b;
}

// Ce qu'il faut garder sous le dernier appel : de quoi descendre jusqu'au
// contrôle suivant (un appel de fonction, ses expressions, une native qui
// rappelle l'interpréteur) puis lever et propager l'erreur. Le 64e de la
// pile, 1 Mo pour celle d'un interpréteur, et 256 Ko au moins. Sous
// AddressSanitizer les cadres grossissent de leurs zones rouges : la
// marge est quatre fois plus grande.
std::size_t marge(std::size_t taille) {
    std::size_t m = std::max(std::size_t(256) << 10, taille / 64);
#if defined(MATLIBRE_ASAN)
    m *= 4;
#endif
    // Une petite pile (un fil que MatLibre n'a pas créé) en garde la moitié.
    if (taille && m > taille / 2) m = taille / 2;
    return m;
}

}  // namespace

std::size_t pileRestante() {
    const BornesPile& b = bornes();
    if (!b.bas) return std::numeric_limits<std::size_t>::max();
    const char* ici = MATLIBRE_ICI();
    if (ici <= b.bas) return 0;
    return static_cast<std::size_t>(ici - b.bas);
}

void exigerPile(int profondeur) {
    const BornesPile& b = bornes();
    if (!b.bas) return;
    // La pile du programme manque avant la limite de récursion (ou dans
    // des eval imbriqués, qu'elle ne compte pas) : le message le dit, au
    // lieu d'annoncer une limite qui n'est pas atteinte. L'identifiant
    // reste celui de la limite, que le code qui l'attrape connaît déjà.
    if (pileRestante() < marge(b.taille))
        erreur("MATLAB:recursionLimit",
               "Out of program stack at recursion depth " + std::to_string(profondeur) +
                   ": the recursion stops here instead of crashing MatLibre.");
}

// --- FilPile ----------------------------------------------------------------

namespace {

void executerCorps(std::function<void()>* corps) {
    std::unique_ptr<std::function<void()>> possede(corps);
    try {
        (*possede)();
    } catch (...) {
        // Comme std::thread : une exception ne sort pas d'un fil.
        std::terminate();
    }
}

#if defined(_WIN32)
unsigned __stdcall lancement(void* arg) {
    executerCorps(static_cast<std::function<void()>*>(arg));
    return 0;
}
#else
void* lancement(void* arg) {
    executerCorps(static_cast<std::function<void()>*>(arg));
    return nullptr;
}
#endif

}  // namespace

FilPile::FilPile(std::function<void()> corps, std::size_t taille, std::size_t plancher) {
    auto* tache = new std::function<void()>(std::move(corps));
    // Faute de mémoire pour la pile demandée (ulimit -v, surengagement
    // interdit, beaucoup de cœurs), une pile deux fois plus petite, jusqu'à
    // PLANCHER : exigerPile arrête alors la récursion plus tôt, sans planter.
#if defined(_WIN32)
    std::uintptr_t h = 0;
    // _beginthreadex prend la taille sur 32 bits.
    const std::size_t maximum = 0x7fffffff;
    for (std::size_t t = taille < maximum ? taille : maximum;; t /= 2) {
        // Une réserve, non une pile engagée d'un coup.
        h = _beginthreadex(nullptr, static_cast<unsigned>(t), lancement, tache,
                           STACK_SIZE_PARAM_IS_A_RESERVATION, nullptr);
        if (h != 0) break;
        const int code = errno;
        if ((code != EAGAIN && code != EACCES && code != ENOMEM) || t / 2 < plancher) {
            delete tache;
            throw std::system_error(code, std::generic_category(), "_beginthreadex");
        }
    }
    poignee_ = reinterpret_cast<void*>(h);
#else
    auto* fil = new pthread_t;
    for (std::size_t t = taille;; t /= 2) {
        pthread_attr_t attributs;
        pthread_attr_init(&attributs);
        pthread_attr_setstacksize(&attributs, t);
        const int code = pthread_create(fil, &attributs, lancement, tache);
        pthread_attr_destroy(&attributs);
        if (code == 0) break;
        if ((code != EAGAIN && code != ENOMEM) || t / 2 < plancher) {
            delete fil;
            delete tache;
            throw std::system_error(code, std::generic_category(), "pthread_create");
        }
    }
    poignee_ = fil;
#endif
}

FilPile::FilPile(FilPile&& autre) noexcept : poignee_(autre.poignee_) {
    autre.poignee_ = nullptr;
}

FilPile& FilPile::operator=(FilPile&& autre) noexcept {
    if (this != &autre) {
        if (poignee_) std::terminate();
        poignee_ = autre.poignee_;
        autre.poignee_ = nullptr;
    }
    return *this;
}

FilPile::~FilPile() {
    if (poignee_) std::terminate();
}

void FilPile::joindre() {
    if (!poignee_) return;
#if defined(_WIN32)
    HANDLE h = static_cast<HANDLE>(poignee_);
    WaitForSingleObject(h, INFINITE);
    CloseHandle(h);
#else
    auto* fil = static_cast<pthread_t*>(poignee_);
    pthread_join(*fil, nullptr);
    delete fil;
#endif
    poignee_ = nullptr;
}

void FilPile::detacher() {
    if (!poignee_) return;
#if defined(_WIN32)
    CloseHandle(static_cast<HANDLE>(poignee_));
#else
    auto* fil = static_cast<pthread_t*>(poignee_);
    pthread_detach(*fil);
    delete fil;
#endif
    poignee_ = nullptr;
}

void executerSurGrandePile(const std::function<void()>& corps) {
    std::exception_ptr echec;
    FilPile fil;
    try {
        fil = FilPile([&]() {
            try {
                corps();
            } catch (...) {
                echec = std::current_exception();
            }
        }, taillePileInterpreteur, std::max(bornes().taille, std::size_t(1) << 20));
    } catch (const std::system_error&) {
        corps();
        return;
    }
    fil.joindre();
    if (echec) std::rethrow_exception(echec);
}

}  // namespace matlibre
