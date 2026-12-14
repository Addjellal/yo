// Pile.h — la pile d'exécution des fils qui font tourner l'interpréteur.
//
// Chaque appel d'une fonction écrite en MATLAB coûte quelques kilo-octets
// de pile au programme (environ 7 Ko par niveau en Release, bien plus en
// Debug ou sous AddressSanitizer). La limite de récursion de MATLAB, 400
// appels, demande donc plus que les 2 Mo d'un exécutable MinGW ou les
// 512 Ko d'un fil secondaire sous macOS. Deux défenses :
//   - les fils qui font tourner un interpréteur reçoivent une grande pile
//     (FilPile, QThread::setStackSize, et sous Windows la réserve des
//     exécutables, que prend tout fil créé sans taille) ;
//   - avant d'empiler un appel, exigerPile mesure ce qui reste et lève
//     MATLAB:recursionLimit plutôt que de laisser le programme tomber.
#pragma once

#include <cstddef>
#include <functional>

namespace matlibre {

// La pile donnée aux fils qui font tourner un interpréteur : la limite de
// récursion y tient, même en Debug. Ce n'est que de la mémoire réservée,
// engagée au fur et à mesure.
constexpr std::size_t taillePileInterpreteur = std::size_t(64) << 20;

// Les octets de pile qui restent au fil en cours, ou SIZE_MAX si le système
// ne dit pas où elle finit.
std::size_t pileRestante();

// Lève MATLAB:recursionLimit quand la pile restante passe sous la marge
// qu'il faut pour un appel de plus et pour lever l'erreur elle-même ;
// PROFONDEUR, le nombre d'appels en cours, va dans le message.
void exigerPile(int profondeur);

// Un fil dont la pile a la taille demandée, que std::thread ne règle pas.
// Comme std::thread, il faut le joindre ou le détacher avant de le
// détruire ; une exception qui sortirait du corps termine le programme.
class FilPile {
public:
    FilPile() = default;
    explicit FilPile(std::function<void()> corps,
                     std::size_t taille = taillePileInterpreteur);
    FilPile(FilPile&& autre) noexcept;
    FilPile& operator=(FilPile&& autre) noexcept;
    FilPile(const FilPile&) = delete;
    FilPile& operator=(const FilPile&) = delete;
    ~FilPile();

    bool joignable() const { return poignee_ != nullptr; }
    void joindre();
    void detacher();

private:
    void* poignee_ = nullptr;  // pthread_t* ou HANDLE
};

}  // namespace matlibre
