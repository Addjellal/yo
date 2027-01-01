// XmlLecture.h — un lecteur XML en continu, pour les morceaux d'un .xlsx.
//
// Il rend les balises et les textes l'un après l'autre, sans bâtir d'arbre :
// une feuille d'un million de cases ferait un arbre de plusieurs
// gigaoctets. Il refuse ce qui n'est pas du XML bien formé, et toute
// déclaration DOCTYPE : OOXML les interdit, et c'est par elles que
// quelques lignes d'entités en deviennent des milliards.
#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace matlibre {

class LecteurXml {
public:
    enum class Genre { Debut, Fin, Texte, Termine };

    // « texte » doit vivre autant que le lecteur ; « nom » sert aux erreurs.
    LecteurXml(std::string_view texte, std::string nom);

    // Avance jusqu'à l'événement suivant. Une balise <a/> donne Debut puis Fin.
    Genre suivant();
    Genre genre() const { return genre_; }

    // Le nom sans son préfixe d'espace de noms, et le préfixe, « x: ».
    std::string_view nom() const { return local_; }
    std::string_view prefixe() const { return prefixe_; }
    // Un attribut par son nom sans préfixe ; faux s'il manque.
    bool attribut(std::string_view nom, std::string& valeur) const;
    // Les attributs tels qu'écrits : « r="A1" s="3" ».
    std::string_view attributsBruts() const { return attributsBruts_; }
    const std::vector<std::pair<std::string_view, std::string_view>>& attributs() const {
        return attributs_;
    }
    // Le texte de l'événement Texte, entités résolues, ajouté à la sortie.
    void ajouterTexte(std::string& sortie) const;

    // Où commence et où finit l'événement dans le texte.
    std::size_t debut() const { return debut_; }
    std::size_t fin() const { return fin_; }
    std::size_t profondeur() const { return pile_.size(); }

    // De Debut, saute jusqu'à la Fin du même élément.
    void sauter();
    // De Debut, rend tout le texte que l'élément contient, et va à sa Fin.
    std::string contenuTexte();

private:
    [[noreturn]] void invalide(const char* pourquoi) const;
    void lireBalise();

    std::string_view t_;
    std::string nomFichier_;
    std::size_t p_ = 0, debut_ = 0, fin_ = 0;
    Genre genre_ = Genre::Termine;
    std::string_view entier_, local_, prefixe_, attributsBruts_, texte_;
    bool cdata_ = false, autoFerme_ = false, racineFermee_ = false;
    std::vector<std::pair<std::string_view, std::string_view>> attributs_;
    std::vector<std::string_view> pile_;
};

// Résout les entités d'un texte XML ; lève une erreur si l'une est inconnue.
std::string decoderXml(std::string_view brut);
// L'inverse, pour un texte ou un attribut.
std::string encoderXml(std::string_view texte);
// Un morceau en UTF-8, quel que soit l'encodage que son début annonce.
std::string xmlEnUtf8(std::string contenu, const std::string& nom);

}  // namespace matlibre
