// XmlLecture.cpp — voir XmlLecture.h.
#include "matlibre/XmlLecture.h"

#include <cstdint>

#include "matlibre/Erreur.h"

namespace matlibre {

namespace {

bool blanc(char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r'; }

void ajouterUtf8(std::string& s, std::uint32_t c) {
    if (c < 0x80) {
        s.push_back((char)c);
    } else if (c < 0x800) {
        s.push_back((char)(0xC0 | (c >> 6)));
        s.push_back((char)(0x80 | (c & 0x3F)));
    } else if (c < 0x10000) {
        s.push_back((char)(0xE0 | (c >> 12)));
        s.push_back((char)(0x80 | ((c >> 6) & 0x3F)));
        s.push_back((char)(0x80 | (c & 0x3F)));
    } else {
        s.push_back((char)(0xF0 | (c >> 18)));
        s.push_back((char)(0x80 | ((c >> 12) & 0x3F)));
        s.push_back((char)(0x80 | ((c >> 6) & 0x3F)));
        s.push_back((char)(0x80 | (c & 0x3F)));
    }
}

void decoderDans(std::string& sortie, std::string_view brut) {
    std::size_t p = 0;
    while (p < brut.size()) {
        const std::size_t e = brut.find_first_of("&\r", p);
        if (e == std::string_view::npos) {
            sortie.append(brut.substr(p));
            return;
        }
        sortie.append(brut.substr(p, e - p));
        if (brut[e] == '\r') {
            // XML 1.0, 2.11 : CR et CRLF se lisent LF.
            sortie.push_back('\n');
            p = e + 1;
            if (p < brut.size() && brut[p] == '\n') ++p;
            continue;
        }
        const std::size_t f = brut.find(';', e);
        if (f == std::string_view::npos || f - e > 12)
            erreur("MATLAB:xml:invalid", "An XML entity is not terminated.");
        const std::string_view n = brut.substr(e + 1, f - e - 1);
        if (n == "amp") sortie.push_back('&');
        else if (n == "lt") sortie.push_back('<');
        else if (n == "gt") sortie.push_back('>');
        else if (n == "quot") sortie.push_back('"');
        else if (n == "apos") sortie.push_back('\'');
        else if (n.size() > 1 && n[0] == '#') {
            const bool hexa = n[1] == 'x' || n[1] == 'X';
            std::uint32_t c = 0;
            bool bon = n.size() > (hexa ? 2u : 1u);
            for (std::size_t k = hexa ? 2 : 1; k < n.size() && bon; ++k) {
                const char ch = n[k];
                std::uint32_t chiffre = 99;
                if (ch >= '0' && ch <= '9') chiffre = (std::uint32_t)(ch - '0');
                else if (hexa && ch >= 'a' && ch <= 'f') chiffre = (std::uint32_t)(ch - 'a' + 10);
                else if (hexa && ch >= 'A' && ch <= 'F') chiffre = (std::uint32_t)(ch - 'A' + 10);
                bon = chiffre != 99;
                c = c * (hexa ? 16u : 10u) + chiffre;
                if (c > 0x10FFFF) bon = false;
            }
            if (!bon || c == 0 || (c >= 0xD800 && c < 0xE000))
                erreur("MATLAB:xml:invalid", "An XML character reference is not valid.");
            ajouterUtf8(sortie, c);
        } else {
            erreur("MATLAB:xml:invalid", "Unknown XML entity '&" + std::string(n) + ";'.");
        }
        p = f + 1;
    }
}

}  // namespace

std::string decoderXml(std::string_view brut) {
    std::string s;
    decoderDans(s, brut);
    return s;
}

std::string encoderXml(std::string_view texte) {
    std::string s;
    s.reserve(texte.size() + 8);
    for (char c : texte) {
        switch (c) {
            case '&': s += "&amp;"; break;
            case '<': s += "&lt;"; break;
            case '>': s += "&gt;"; break;
            case '"': s += "&quot;"; break;
            case '\r': s += "&#13;"; break;
            default: s.push_back(c);
        }
    }
    return s;
}

std::string xmlEnUtf8(std::string contenu, const std::string& nom) {
    const auto octet = [&](std::size_t k) {
        return k < contenu.size() ? (unsigned char)contenu[k] : 0u;
    };
    if (octet(0) == 0xEF && octet(1) == 0xBB && octet(2) == 0xBF) return contenu.substr(3);
    const bool petit = octet(0) == 0xFF && octet(1) == 0xFE;
    const bool gros = octet(0) == 0xFE && octet(1) == 0xFF;
    if (!petit && !gros) return contenu;
    std::string s;
    s.reserve(contenu.size());
    std::uint32_t haut = 0;
    for (std::size_t k = 2; k + 1 < contenu.size(); k += 2) {
        const std::uint32_t c = petit ? octet(k) | (octet(k + 1) << 8)
                                      : octet(k + 1) | (octet(k) << 8);
        if (c >= 0xD800 && c < 0xDC00) {
            haut = c;
        } else if (c >= 0xDC00 && c < 0xE000) {
            if (!haut) erreur("MATLAB:xml:invalid", "'" + nom + "' is not valid UTF-16.");
            ajouterUtf8(s, 0x10000 + ((haut - 0xD800) << 10) + (c - 0xDC00));
            haut = 0;
        } else {
            ajouterUtf8(s, c);
        }
    }
    // La déclaration annonçait UTF-16 : elle mentirait désormais.
    if (s.compare(0, 5, "<?xml") == 0) {
        const std::size_t f = s.find("?>");
        if (f != std::string::npos) s.erase(0, f + 2);
    }
    return s;
}

LecteurXml::LecteurXml(std::string_view texte, std::string nom)
    : t_(texte), nomFichier_(std::move(nom)) {}

void LecteurXml::invalide(const char* pourquoi) const {
    erreur("MATLAB:xml:invalid", "'" + nomFichier_ + "' is not well-formed XML: " + pourquoi);
}

LecteurXml::Genre LecteurXml::suivant() {
    if (autoFerme_) {
        autoFerme_ = false;
        pile_.pop_back();
        racineFermee_ = pile_.empty();
        return genre_ = Genre::Fin;
    }
    for (;;) {
        debut_ = p_;
        if (p_ >= t_.size()) {
            if (!pile_.empty() || !racineFermee_) invalide("unexpected end.");
            fin_ = p_;
            return genre_ = Genre::Termine;
        }
        if (t_[p_] != '<') {
            std::size_t f = t_.find('<', p_);
            if (f == std::string_view::npos) f = t_.size();
            texte_ = t_.substr(p_, f - p_);
            p_ = fin_ = f;
            if (pile_.empty()) {
                for (char c : texte_)
                    if (!blanc(c)) invalide("text outside the root element.");
                continue;
            }
            cdata_ = false;
            return genre_ = Genre::Texte;
        }
        const std::string_view reste = t_.substr(p_);
        if (reste.compare(0, 4, "<!--") == 0) {
            const std::size_t f = t_.find("-->", p_ + 4);
            if (f == std::string_view::npos) invalide("unterminated comment.");
            p_ = f + 3;
            continue;
        }
        if (reste.compare(0, 9, "<![CDATA[") == 0) {
            const std::size_t f = t_.find("]]>", p_ + 9);
            if (f == std::string_view::npos) invalide("unterminated CDATA section.");
            if (pile_.empty()) invalide("text outside the root element.");
            texte_ = t_.substr(p_ + 9, f - p_ - 9);
            p_ = fin_ = f + 3;
            cdata_ = true;
            return genre_ = Genre::Texte;
        }
        if (reste.compare(0, 2, "<?") == 0) {
            const std::size_t f = t_.find("?>", p_ + 2);
            if (f == std::string_view::npos) invalide("unterminated processing instruction.");
            p_ = f + 2;
            continue;
        }
        if (reste.compare(0, 2, "<!") == 0) invalide("DTD declarations are not allowed.");
        lireBalise();
        return genre_;
    }
}

void LecteurXml::lireBalise() {
    std::size_t p = p_ + 1;
    const bool fermante = p < t_.size() && t_[p] == '/';
    if (fermante) ++p;
    const std::size_t n = t_.find_first_of(" \t\r\n/>", p);
    if (n == std::string_view::npos || n == p) invalide("malformed tag.");
    entier_ = t_.substr(p, n - p);
    const std::size_t deux = entier_.find(':');
    prefixe_ = deux == std::string_view::npos ? std::string_view() : entier_.substr(0, deux + 1);
    local_ = entier_.substr(prefixe_.size());
    p = n;
    const auto sauterBlancs = [&] {
        while (p < t_.size() && blanc(t_[p])) ++p;
        if (p >= t_.size()) invalide("unterminated tag.");
    };
    if (fermante) {
        sauterBlancs();
        if (t_[p] != '>') invalide("malformed closing tag.");
        if (pile_.empty() || pile_.back() != entier_) invalide("mismatched closing tag.");
        pile_.pop_back();
        racineFermee_ = pile_.empty();
        p_ = fin_ = p + 1;
        genre_ = Genre::Fin;
        return;
    }
    if (racineFermee_) invalide("more than one root element.");
    attributs_.clear();
    const std::size_t debutAttributs = p;
    for (;;) {
        sauterBlancs();
        if (t_[p] == '>' || t_[p] == '/') break;
        const std::size_t egal = t_.find_first_of("= \t\r\n/><", p);
        if (egal == std::string_view::npos) invalide("unterminated tag.");
        const std::string_view cle = t_.substr(p, egal - p);
        p = egal;
        sauterBlancs();
        if (t_[p] != '=' || cle.empty()) invalide("malformed attribute.");
        ++p;
        sauterBlancs();
        const char guillemet = t_[p];
        if (guillemet != '"' && guillemet != '\'') invalide("unquoted attribute value.");
        const std::size_t f = t_.find(guillemet, p + 1);
        if (f == std::string_view::npos) invalide("unterminated attribute value.");
        attributs_.emplace_back(cle, t_.substr(p + 1, f - p - 1));
        p = f + 1;
    }
    attributsBruts_ = t_.substr(debutAttributs, p - debutAttributs);
    if (t_[p] == '/') {
        ++p;
        if (p >= t_.size() || t_[p] != '>') invalide("malformed tag.");
        autoFerme_ = true;
    }
    pile_.push_back(entier_);
    p_ = fin_ = p + 1;
    genre_ = Genre::Debut;
}

bool LecteurXml::attribut(std::string_view nom, std::string& valeur) const {
    for (const auto& [cle, brut] : attributs_) {
        const std::size_t deux = cle.find(':');
        const std::string_view local =
            deux == std::string_view::npos ? cle : cle.substr(deux + 1);
        // « xmlns:r » déclare un espace de noms : ce n'est pas l'attribut r.
        if (local == nom && cle.compare(0, 5, "xmlns") != 0) {
            valeur.clear();
            decoderDans(valeur, brut);
            return true;
        }
    }
    return false;
}

void LecteurXml::ajouterTexte(std::string& sortie) const {
    if (cdata_) sortie.append(texte_);
    else decoderDans(sortie, texte_);
}

void LecteurXml::sauter() {
    const std::size_t dehors = pile_.size() - 1;
    while (pile_.size() > dehors) suivant();
}

std::string LecteurXml::contenuTexte() {
    std::string s;
    const std::size_t dehors = pile_.size() - 1;
    while (suivant(), pile_.size() > dehors)
        if (genre_ == Genre::Texte) ajouterTexte(s);
    return s;
}

}  // namespace matlibre
