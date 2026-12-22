// Reserve.h — les scalaires qu'on vient de rendre, gardés pour les suivants.
//
// « s = s + k*2 » calcule deux scalaires et en jette deux : chacun demandait
// au système un vecteur, son contenu et le compteur qui le partage, pour les
// lui rendre aussitôt. La réserve garde ces petits blocs, fil par fil : le
// scalaire suivant les reprend tels quels.
//
// Les vérificateurs de mémoire (ASan, TSan, Valgrind en débogage) ne
// verraient plus la fin d'une valeur : on s'en passe sous eux. Sous Windows,
// une variable de fil passe par un appel, et la réserve n'y gagnerait rien.
#pragma once

#include <cstddef>
#include <memory>
#include <new>
#include <vector>

#if defined(__SANITIZE_ADDRESS__) || defined(__SANITIZE_THREAD__) || defined(_WIN32)
#define MATLIBRE_SANS_RESERVE 1
#elif defined(__has_feature)
#if __has_feature(address_sanitizer) || __has_feature(thread_sanitizer) || \
    __has_feature(memory_sanitizer)
#define MATLIBRE_SANS_RESERVE 1
#endif
#endif

namespace matlibre {

using VecteurPartage = std::shared_ptr<std::vector<double>>;

#ifdef MATLIBRE_SANS_RESERVE

inline VecteurPartage nouveauScalaire(double v) {
    return std::make_shared<std::vector<double>>((std::size_t)1, v);
}

#else

namespace reserve {

constexpr int kPlaces = 64;            // par fil, et par sorte de bloc
constexpr std::size_t kBloc = 48;      // de quoi tenir un compteur partagé

// Sans constructeur ni destructeur : la lire ne coûte qu'un accès. C'est
// GARDIEN, touché au premier dépôt seulement, qui la vide à la fin du fil ;
// CLOSE dit alors que ce qui se libère encore va au système.
struct Etat {
    int vecteurs;
    int blocs;
    bool close;
    std::vector<double>* vecteur[kPlaces];
    void* bloc[kPlaces];
};
inline thread_local Etat etat;

struct Gardien {
    bool la = false;
    ~Gardien() {
        etat.close = true;
        while (etat.vecteurs > 0) delete etat.vecteur[--etat.vecteurs];
        while (etat.blocs > 0) ::operator delete(etat.bloc[--etat.blocs]);
    }
};
inline thread_local Gardien gardien;

inline bool ouverte(int occupees) {
    if (occupees >= kPlaces || etat.close) return false;
    if (occupees == 0) gardien.la = true;   // le construit, une fois par fil
    return true;
}

struct Rendre {
    void operator()(std::vector<double>* v) const noexcept {
        if (v->capacity() == 1 && ouverte(etat.vecteurs)) etat.vecteur[etat.vecteurs++] = v;
        else delete v;
    }
};

// L'allocateur du compteur de shared_ptr, toujours de la même taille.
template <class T>
struct Blocs {
    using value_type = T;
    Blocs() = default;
    template <class U>
    Blocs(const Blocs<U>&) noexcept {}   // NOLINT : demandé par shared_ptr
    T* allocate(std::size_t n) {
        if (n * sizeof(T) > kBloc) return static_cast<T*>(::operator new(n * sizeof(T)));
        if (etat.blocs > 0) return static_cast<T*>(etat.bloc[--etat.blocs]);
        return static_cast<T*>(::operator new(kBloc));
    }
    void deallocate(T* p, std::size_t n) noexcept {
        if (n * sizeof(T) <= kBloc && ouverte(etat.blocs)) etat.bloc[etat.blocs++] = p;
        else ::operator delete(p);
    }
    template <class U>
    bool operator==(const Blocs<U>&) const { return true; }
    template <class U>
    bool operator!=(const Blocs<U>&) const { return false; }
};

}  // namespace reserve

inline VecteurPartage nouveauScalaire(double v) {
    std::vector<double>* pris;
    if (reserve::etat.vecteurs > 0) {
        pris = reserve::etat.vecteur[--reserve::etat.vecteurs];
        pris->clear();
        pris->push_back(v);   // sa place d'un double est déjà là
    } else {
        pris = new std::vector<double>((std::size_t)1, v);
    }
    // si le compteur ne peut se prendre, shared_ptr rend lui-même le vecteur
    return VecteurPartage(pris, reserve::Rendre{}, reserve::Blocs<char>{});
}

#endif

}  // namespace matlibre
