// Pile.h — la pile d'exécution des fils qui font tourner l'interpréteur.
//
// Un appel d'une fonction écrite en MATLAB coûte de la pile au programme :
// en Release sous Linux, 7,3 Ko par niveau quand une fonction s'appelle
// nue, 17 Ko à travers un « for », un « while » et un « switch », 29 Ko
// quand l'appel est l'argument de quatre autres ; en Debug, un tiers de
// plus. La limite de récursion de MATLAB, 500 appels, demande donc jusqu'à
// 20 Mo : plus que les 8 Mo du fil principal sous Linux et macOS, les 2 Mo
// d'un exécutable MinGW ou les 512 Ko d'un fil secondaire sous macOS.
// 64 Mo la portent trois fois dans le pire de ces cas, et 9000 appels d'une
// fonction simple pour qui relève la limite.
//
// Les assainisseurs ont leurs propres bornes. AddressSanitizer grossit les
// cadres neuf fois (65 Ko par niveau d'une fonction nue, 250 Ko au pire) et
// ne suit pas une pile de plus de 64 Mo : la pile reste la même, et c'est
// exigerPile qui arrête les récursions les plus lourdes, vers 270 appels.
// ThreadSanitizer tombe au-delà de 65536 cadres C++, soit quelques milliers
// d'appels : une limite relevée n'y est plus protégée.
//
// Deux défenses :
//   - tout interpréteur tourne sur un fil à grande pile, la même sous Linux,
//     Windows et macOS : la ligne de commande et les essais C++
//     (executerSurGrandePile), les ouvriers de parfor, parfeval et spmd
//     (FilPile), le moteur du bureau (QThread::setStackSize, et sous Windows
//     la réserve des exécutables, que prend tout fil créé sans taille) ;
//   - avant d'empiler un appel, exigerPile mesure ce qui reste et lève
//     MATLAB:recursionLimit plutôt que de laisser le programme tomber.
#pragma once

#include <cstddef>
#include <functional>

namespace matlibre {

// La pile donnée aux fils qui font tourner un interpréteur. Ce n'est que de
// la mémoire réservée, engagée au fur et à mesure.
constexpr std::size_t taillePileInterpreteur = std::size_t(64) << 20;

// Les octets de pile qui restent au fil en cours, ou SIZE_MAX si le système
// ne dit pas où elle finit.
std::size_t pileRestante();

// Lève MATLAB:recursionLimit quand la pile restante passe sous la marge
// qu'il faut pour un appel de plus et pour lever l'erreur elle-même ;
// PROFONDEUR, le nombre d'appels en cours, va dans le message.
void exigerPile(int profondeur);

// Un fil dont la pile a la taille demandée, que std::thread ne règle pas.
// Quand la mémoire manque pour la réserver, la pile est deux fois plus
// petite, autant de fois qu'il faut, sans descendre sous PLANCHER.
// Comme std::thread, il faut le joindre ou le détacher avant de le
// détruire ; une exception qui sortirait du corps termine le programme.
class FilPile {
public:
    FilPile() = default;
    explicit FilPile(std::function<void()> corps,
                     std::size_t taille = taillePileInterpreteur,
                     std::size_t plancher = std::size_t(1) << 20);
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

// Exécute CORPS sur un fil à pile d'interpréteur, attend sa fin et relance
// l'exception qui en sortirait. C'est là que tourne le programme de la ligne
// de commande : la pile du fil principal est celle du système (8 Mo sous
// Linux et macOS, ce que dit « ulimit -s » ailleurs), et l'on ne la choisit
// pas. Si la mémoire ne laisse partir qu'un fil à pile plus petite que celle
// de l'appelant, CORPS s'exécute sur place. Le fil principal ne fait
// qu'attendre : il reste celui qui reçoit Ctrl-C, dont le gestionnaire ne
// fait que lever un drapeau.
void executerSurGrandePile(const std::function<void()>& corps);

}  // namespace matlibre
