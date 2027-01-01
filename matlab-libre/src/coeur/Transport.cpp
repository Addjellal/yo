// Transport.cpp — des valeurs d'un interpréteur à un autre, sans rien partager.
#include "matlibre/Transport.h"

#include <unordered_map>
#include <unordered_set>

#include "matlibre/Interpreteur.h"

namespace matlibre {

namespace {

class Emballeur {
public:
    Emballeur(Interpreteur& it, Colis& colis) : it_(it), colis_(colis) {}

    Valeur copier(const Valeur& v) {
        Valeur r = v;
        // Un nombre ou un texte de la cellule est déjà copié, son tampon
        // partagé jusqu'à la première écriture.
        for (auto& c : r.cellules)
            if (c.st || c.fn || !c.cellules.empty()) c = copier(c);
        if (v.st) {
            r.st = etat(v.st);
            if (it_.estCarte(v)) carte((long long)v.champ("__id", 0).scal());
        }
        if (v.fn) r.fn = fonction(v.fn);
        return r;
    }

private:
    using Table = std::unordered_map<std::string, Valeur>;

    // Chaque objet une fois : la copie se note avant qu'on descende dans ses
    // champs, car un objet peut se contenir.
    std::shared_ptr<ChampsStructure> etat(const std::shared_ptr<ChampsStructure>& s) {
        auto deja = etats_.find(s.get());
        if (deja != etats_.end()) return deja->second;
        auto r = std::make_shared<ChampsStructure>();
        etats_[s.get()] = r;
        r->ordre = s->ordre;
        r->suppression = s->suppression;
        for (const auto& kv : s->champs) {
            std::vector<Valeur> copies;
            copies.reserve(kv.second.size());
            for (const auto& x : kv.second) copies.push_back(copier(x));
            r->champs[kv.first] = std::move(copies);
        }
        return r;
    }

    std::shared_ptr<Fonction> fonction(const std::shared_ptr<Fonction>& f) {
        if (!f->capture && !f->porteeEnglobante) return f;
        auto deja = fonctions_.find(f.get());
        if (deja != fonctions_.end()) return deja->second;
        auto r = std::make_shared<Fonction>(*f);
        fonctions_[f.get()] = r;
        if (f->capture) r->capture = std::make_shared<Table>(table(*f->capture));
        r->porteeEnglobante = portee(f->porteeEnglobante);
        return r;
    }

    std::shared_ptr<Portee> portee(const std::shared_ptr<Portee>& p) {
        if (!p) return nullptr;
        auto deja = portees_.find(p.get());
        if (deja != portees_.end()) return deja->second;
        auto r = std::make_shared<Portee>(*p);
        portees_[p.get()] = r;
        r->variables = table(p->variables);
        if (p->capture) r->capture = std::make_shared<const Table>(table(*p->capture));
        r->englobante = portee(p->englobante);
        return r;
    }

    Table table(const Table& t) {
        Table r;
        for (const auto& kv : t) r.emplace(kv.first, copier(kv.second));
        return r;
    }

    void carte(long long id) {
        if (colis_.cartes.count(id)) return;
        auto ici = it_.cartes.find(id);
        if (ici == it_.cartes.end()) return;
        auto r = std::make_shared<CarteAssociative>(*ici->second);
        colis_.cartes[id] = r;
        for (auto& kv : r->valeurs) kv.second = copier(kv.second);
    }

    Interpreteur& it_;
    Colis& colis_;
    std::unordered_map<const ChampsStructure*, std::shared_ptr<ChampsStructure>> etats_;
    std::unordered_map<const Fonction*, std::shared_ptr<Fonction>> fonctions_;
    std::unordered_map<const Portee*, std::shared_ptr<Portee>> portees_;
};

// Donne aux cartes un numéro du destinataire, et aux objets dont la classe a
// une méthode delete de quoi l'appeler chez lui.
class Deballeur {
public:
    Deballeur(Interpreteur& it, Colis& colis) : it_(it), colis_(colis) {}

    void installer(Valeur& v) {
        for (auto& c : v.cellules) installer(c);
        if (v.st) {
            const ChampsStructure* avant = v.st.get();
            auto deja = etats_.find(avant);
            if (deja != etats_.end()) {
                v.st = deja->second;
            } else {
                it_.veillerDestruction(v);
                etats_[avant] = v.st;
                if (it_.estCarte(v)) carte(v);
                for (auto& kv : v.st->champs)
                    for (auto& x : kv.second) installer(x);
            }
        }
        if (v.fn) fonction(*v.fn);
    }

private:
    void fonction(Fonction& f) {
        if ((!f.capture && !f.porteeEnglobante) || !vus_.insert(&f).second) return;
        if (f.capture)
            for (auto& kv : *f.capture) installer(kv.second);
        for (Portee* p = f.porteeEnglobante.get(); p && vus_.insert(p).second;
             p = p->englobante.get()) {
            for (auto& kv : p->variables) installer(kv.second);
            if (!p->capture) continue;
            auto neuve =
                std::make_shared<std::unordered_map<std::string, Valeur>>(*p->capture);
            for (auto& kv : *neuve) installer(kv.second);
            p->capture = neuve;
        }
    }

    void carte(Valeur& v) {
        auto ici = colis_.cartes.find((long long)v.champ("__id", 0).scal());
        if (ici == colis_.cartes.end()) return;
        for (auto& kv : ici->second->valeurs) installer(kv.second);
        const Valeur chezLui = it_.creerCarte(ici->second);
        v.st->champs["__id"] = chezLui.st->champs.at("__id");
    }

    Interpreteur& it_;
    Colis& colis_;
    std::unordered_map<const ChampsStructure*, std::shared_ptr<ChampsStructure>> etats_;
    std::unordered_set<const void*> vus_;
};

}  // namespace

bool designeUnObjet(const Valeur& v) {
    if (v.poigneeObjet) return true;
    for (const auto& c : v.cellules)
        if (designeUnObjet(c)) return true;
    if (v.st)
        for (const auto& kv : v.st->champs)
            for (const auto& x : kv.second)
                if (designeUnObjet(x)) return true;
    if (!v.fn) return false;
    // Une fonction imbriquée écrit dans les variables de son parent.
    if (v.fn->porteeEnglobante) return true;
    if (v.fn->capture)
        for (const auto& kv : *v.fn->capture)
            if (designeUnObjet(kv.second)) return true;
    return false;
}

Colis emballer(Interpreteur& expediteur, const std::vector<Valeur>& valeurs) {
    Colis colis;
    Emballeur e(expediteur, colis);
    colis.valeurs.reserve(valeurs.size());
    for (const auto& v : valeurs) colis.valeurs.push_back(e.copier(v));
    return colis;
}

std::vector<Valeur> deballer(Interpreteur& destinataire, Colis colis) {
    Deballeur d(destinataire, colis);
    for (auto& v : colis.valeurs) d.installer(v);
    return std::move(colis.valeurs);
}

}  // namespace matlibre
