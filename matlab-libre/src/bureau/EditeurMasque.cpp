// EditeurMasque.cpp — les quatre volets de l'éditeur de masque.
#include "EditeurMasque.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDropEvent>
#include <QFontDatabase>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QMimeData>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QSplitter>
#include <QTabWidget>
#include <QTextBlock>
#include <QTreeWidget>
#include <QVBoxLayout>
#include <functional>

#include "ToileSimulink.h"

namespace {

// Les contrôles de paramètre de la palette : le type que lui donne
// Simulink.MaskParameter, et son nom ici.
struct Controle {
    const char* type;
    const char* nom;
};
const Controle kControles[] = {
    {"edit", "Champ"},
    {"checkbox", "Case à cocher"},
    {"popup", "Menu"},
    {"combobox", "Menu modifiable"},
    {"listbox", "Liste"},
    {"radiobutton", "Boutons radio"},
    {"slider", "Glissière"},
    {"dial", "Cadran"},
    {"spinbox", "Compteur"},
    {"unit", "Unité"},
    {"textarea", "Zone de texte"},
    {"min", "Minimum"},
    {"max", "Maximum"},
    {"promote", "Paramètre promu"},
};

QString nomDuType(const QString& type) {
    for (const Controle& c : kControles)
        if (type == QLatin1String(c.type)) return QString::fromUtf8(c.nom);
    return type;
}

bool aDesChoix(const QString& type) {
    return type == QLatin1String("popup") || type == QLatin1String("radiobutton") ||
           type == QLatin1String("combobox") || type == QLatin1String("listbox") ||
           type == QLatin1String("promote");
}

// Un paramètre neuf, comme « addParameter » le laisse (Simulink.Mask).
QMap<QString, QString> parametreNeuf(const QString& type) {
    QMap<QString, QString> p;
    for (const char* champ : {"Name", "Alias", "Prompt", "TypeOptions", "Callback", "TabName",
                              "ConstraintName", "Value"})
        p[QLatin1String(champ)] = QString();
    for (const char* champ : {"Evaluate", "Tunable", "Enabled", "Visible", "ShowTooltip"})
        p[QLatin1String(champ)] = QStringLiteral("on");
    for (const char* champ : {"ReadOnly", "Hidden", "NeverSave"})
        p[QLatin1String(champ)] = QStringLiteral("off");
    p[QStringLiteral("Type")] = type;
    if (type == QLatin1String("checkbox")) p[QStringLiteral("Value")] = QStringLiteral("on");
    else if (type == QLatin1String("listbox")) p[QStringLiteral("Value")] = QStringLiteral("{''}");
    else if (!aDesChoix(type)) p[QStringLiteral("Value")] = QStringLiteral("[]");
    return p;
}

// Les choix de TypeOptions, un par ligne.
QStringList choixDe(const QString& texte) {
    QStringList choix;
    for (const QString& c : texte.split(QLatin1Char('\n')))
        if (!c.trimmed().isEmpty()) choix << c.trimmed();
    return choix;
}

// Une valeur que ce contrôle ne peut pas prendre laisse sa place à la première
// qu'il admet.
QString valeurAdmise(const QString& type, const QStringList& choix, const QString& valeur) {
    if (type == QLatin1String("checkbox"))
        return valeur == QLatin1String("off") ? valeur : QStringLiteral("on");
    const bool ferme = type == QLatin1String("popup") || type == QLatin1String("radiobutton");
    return !ferme || choix.contains(valeur) ? valeur : choix.value(0);
}

QMap<QString, QString> parametreDe(const QTreeWidgetItem* ligne) {
    QMap<QString, QString> p;
    const QVariantMap v = ligne->data(0, Qt::UserRole).toMap();
    for (auto it = v.begin(); it != v.end(); ++it) p[it.key()] = it.value().toString();
    return p;
}

void poserParametre(QTreeWidgetItem* ligne, const QMap<QString, QString>& p) {
    QVariantMap v;
    for (auto it = p.begin(); it != p.end(); ++it) v[it.key()] = it.value();
    ligne->setData(0, Qt::UserRole, v);
}

// Les choix de cette ligne ont été réécrits : sa valeur est à revoir.
const int kChoixChanges = Qt::UserRole + 1;

// Ce qu'on tire porte son contenu : le type d'un contrôle de la palette, ou
// le rang d'une ligne de la liste.
const char kMimeControle[] = "application/x-matlibre-controle";
const char kMimeLigne[] = "application/x-matlibre-parametre";

class Palette : public QListWidget {
protected:
    QMimeData* mimeData(const QList<QListWidgetItem*>& tires) const override {
        auto* m = new QMimeData;
        if (!tires.isEmpty())
            m->setData(QLatin1String(kMimeControle),
                       tires.first()->data(Qt::UserRole).toString().toUtf8());
        return m;
    }
};

// La liste des paramètres : ses lignes se rangent à la souris, et ce qu'on y
// lâche de la palette devient un paramètre.
class ListeParametres : public QTreeWidget {
public:
    std::function<void(const QString& type, int rang)> surControle;
    std::function<void(int ligne, int rang)> surLigne;

protected:
    QStringList mimeTypes() const override {
        return {QLatin1String(kMimeControle), QLatin1String(kMimeLigne)};
    }
    QMimeData* mimeData(const QList<QTreeWidgetItem*>& tires) const override {
        auto* m = new QMimeData;
        if (!tires.isEmpty())
            m->setData(QLatin1String(kMimeLigne),
                       QByteArray::number(indexOfTopLevelItem(tires.first())));
        return m;
    }
    void dragMoveEvent(QDragMoveEvent* e) override {
        QTreeWidget::dragMoveEvent(e);   // le trait qui montre où l'on pose
        const auto formats = mimeTypes();
        for (const QString& f : formats)
            if (e->mimeData()->hasFormat(f)) {
                e->setDropAction(Qt::CopyAction);
                e->accept();
            }
    }
    void dropEvent(QDropEvent* e) override {
        const QPoint point = e->position().toPoint();
        int rang = topLevelItemCount();
        if (QTreeWidgetItem* sous = itemAt(point)) {
            rang = indexOfTopLevelItem(sous);
            if (point.y() > visualItemRect(sous).center().y()) ++rang;
        }
        const QByteArray controle = e->mimeData()->data(QLatin1String(kMimeControle));
        const QByteArray ligne = e->mimeData()->data(QLatin1String(kMimeLigne));
        if (!controle.isEmpty()) surControle(QString::fromUtf8(controle), rang);
        else if (!ligne.isEmpty()) surLigne(ligne.toInt(), rang);
        // Copie, et non déplacement : la vue ôterait elle-même la ligne tirée.
        e->setDropAction(Qt::CopyAction);
        e->accept();
        stopAutoScroll();
        setState(NoState);
        viewport()->update();
    }
};

QPlainTextEdit* codeEditable(const QString& texteGris) {
    auto* t = new QPlainTextEdit;
    t->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    t->setPlaceholderText(texteGris);
    t->setLineWrapMode(QPlainTextEdit::NoWrap);
    return t;
}

// Un menu dont chaque entrée porte la valeur qu'attend MATLAB.
QComboBox* menu(const QVector<QPair<QString, QString>>& choix) {
    auto* m = new QComboBox;
    for (const auto& c : choix) m->addItem(c.first, c.second);
    return m;
}

QString lireControle(const QWidget* w) {
    if (auto* c = qobject_cast<const QCheckBox*>(w))
        return c->isChecked() ? QStringLiteral("on") : QStringLiteral("off");
    if (auto* c = qobject_cast<const QComboBox*>(w))
        return c->isEditable() ? c->currentText() : c->currentData().toString();
    if (auto* c = qobject_cast<const QLineEdit*>(w)) return c->text();
    if (auto* c = qobject_cast<const QPlainTextEdit*>(w)) return c->toPlainText();
    return QString();
}

void ecrireControle(QWidget* w, const QString& valeur) {
    const QSignalBlocker silence(w);
    if (auto* c = qobject_cast<QCheckBox*>(w)) {
        c->setChecked(valeur == QLatin1String("on"));
    } else if (auto* c = qobject_cast<QComboBox*>(w)) {
        if (c->isEditable()) {
            c->setEditText(valeur);
        } else {
            // une valeur que le menu ne connaît pas s'y ajoute, et reste
            if (c->findData(valeur) < 0) c->addItem(valeur, valeur);
            c->setCurrentIndex(c->findData(valeur));
        }
    } else if (auto* c = qobject_cast<QLineEdit*>(w)) {
        if (c->text() != valeur) c->setText(valeur);
    } else if (auto* c = qobject_cast<QPlainTextEdit*>(w)) {
        if (c->toPlainText() != valeur) c->setPlainText(valeur);
    }
}

}  // namespace

EditeurMasque::EditeurMasque(const QString& bloc, QWidget* parent)
    : QDialog(parent), bloc_(bloc) {
    setObjectName(QStringLiteral("editeurMasque"));
    setWindowTitle(QStringLiteral("Éditeur de masque : %1").arg(bloc));
    resize(980, 640);
    volets_ = new QTabWidget;
    volets_->addTab(construireParametres(), QStringLiteral("Paramètres et boîte"));
    volets_->addTab(construireCode(), QStringLiteral("Code"));
    volets_->addTab(construireIcone(), QStringLiteral("Icône"));
    volets_->addTab(construireDocumentation(), QStringLiteral("Documentation"));

    message_ = new QLabel;
    message_->setObjectName(QStringLiteral("messageMasque"));
    message_->setWordWrap(true);
    auto* boutons = new QHBoxLayout;
    auto ajouter = [&](const QString& texte, const char* nom, const QString& aide) {
        auto* b = new QPushButton(texte);
        b->setObjectName(QLatin1String(nom));
        b->setToolTip(aide);
        b->setAutoDefault(false);
        boutons->addWidget(b);
        ecriture_ << b;
        return b;
    };
    connect(ajouter(QStringLiteral("Enregistrer le masque"), "enregistrerMasque",
                    QStringLiteral("Poser ce masque sur le bloc ; l'éditeur reste ouvert")),
            &QPushButton::clicked, this,
            [this] { demanderEssai(FicheMasque::But::Enregistrer); });
    connect(ajouter(QStringLiteral("Aperçu de la boîte"), "apercuMasque",
                    QStringLiteral("Enregistrer, puis ouvrir la boîte de dialogue du bloc")),
            &QPushButton::clicked, this, [this] { demanderEssai(FicheMasque::But::Apercu); });
    connect(ajouter(QStringLiteral("Essayer le code"), "essayerMasque",
                    QStringLiteral("Évaluer les valeurs et le code d'initialisation, sans "
                                   "rien enregistrer")),
            &QPushButton::clicked, this, [this] { demanderEssai(FicheMasque::But::Essayer); });
    connect(ajouter(QStringLiteral("Supprimer le masque"), "supprimerMasque",
                    QStringLiteral("Démasquer le bloc et fermer l'éditeur")),
            &QPushButton::clicked, this, &EditeurMasque::suppressionDemandee);
    boutons->addStretch(1);
    connect(ajouter(QStringLiteral("Fermer"), "fermerMasque",
                    QStringLiteral("Fermer sans enregistrer ce qui a changé depuis")),
            &QPushButton::clicked, this, &QDialog::reject);
    // Tant que le moteur n'a pas lu le masque, rien ne s'édite ; mais
    // l'éditeur se ferme.
    ecriture_.removeLast();

    auto* colonne = new QVBoxLayout(this);
    colonne->addWidget(volets_, 1);
    colonne->addWidget(message_);
    colonne->addLayout(boutons);
    montrerParametre();
    volets_->setEnabled(false);
    for (QPushButton* b : ecriture_) b->setEnabled(false);
}

QWidget* EditeurMasque::construireParametres() {
    palette_ = new Palette;
    palette_->setObjectName(QStringLiteral("paletteMasque"));
    palette_->setDragEnabled(true);
    palette_->setToolTip(QStringLiteral("Un clic ajoute ce contrôle après le paramètre "
                                        "choisi ; on peut aussi le tirer dans la liste"));
    for (const Controle& c : kControles) {
        auto* e = new QListWidgetItem(QString::fromUtf8(c.nom), palette_);
        e->setData(Qt::UserRole, QLatin1String(c.type));
    }
    connect(palette_, &QListWidget::itemClicked, this, [this](QListWidgetItem* e) {
        const int rang = liste_->indexOfTopLevelItem(liste_->currentItem());
        ajouterParametre(e->data(Qt::UserRole).toString(), rang < 0 ? -1 : rang + 1);
    });

    auto* liste = new ListeParametres;
    liste_ = liste;
    liste_->setObjectName(QStringLiteral("listeMasque"));
    liste->surControle = [this](const QString& type, int rang) { ajouterParametre(type, rang); };
    liste->surLigne = [this](int ligne, int rang) { rangerParametre(ligne, rang); };
    liste_->setHeaderLabels(
        {QStringLiteral("Type"), QStringLiteral("Libellé"), QStringLiteral("Nom")});
    liste_->setRootIsDecorated(false);
    liste_->setDragDropMode(QAbstractItemView::DragDrop);
    liste_->setDefaultDropAction(Qt::CopyAction);
    liste_->setEditTriggers(QAbstractItemView::DoubleClicked |
                            QAbstractItemView::EditKeyPressed);
    liste_->header()->setSectionResizeMode(1, QHeaderView::Stretch);
    connect(liste_, &QTreeWidget::currentItemChanged, this, &EditeurMasque::montrerParametre);
    connect(liste_, &QTreeWidget::itemChanged, this, &EditeurMasque::surLigneChangee);

    auto* rang = new QHBoxLayout;
    auto bouton = [&](const QString& texte, const char* nom, auto action) {
        auto* b = new QPushButton(texte);
        b->setObjectName(QLatin1String(nom));
        b->setAutoDefault(false);
        connect(b, &QPushButton::clicked, this, action);
        rang->addWidget(b);
    };
    bouton(QStringLiteral("Monter"), "monterParametre", [this] {
        const int k = liste_->indexOfTopLevelItem(liste_->currentItem());
        rangerParametre(k, k - 1);
    });
    bouton(QStringLiteral("Descendre"), "descendreParametre", [this] {
        const int k = liste_->indexOfTopLevelItem(liste_->currentItem());
        rangerParametre(k, k + 2);
    });
    bouton(QStringLiteral("Retirer"), "retirerParametre", [this] { retirerParametre(); });
    rang->addStretch(1);
    auto* milieu = new QWidget;
    auto* colonne = new QVBoxLayout(milieu);
    colonne->setContentsMargins(0, 0, 0, 0);
    colonne->addWidget(liste_, 1);
    colonne->addLayout(rang);

    // Les propriétés du paramètre choisi, en trois groupes comme dans le
    // Property Editor : Definition, Behavior, Dialog.
    proprietes_ = new QWidget;
    auto* groupes = new QVBoxLayout(proprietes_);
    auto groupe = [&](const QString& titre) {
        auto* cadre = new QGroupBox(titre);
        auto* formulaire = new QFormLayout(cadre);
        groupes->addWidget(cadre);
        return formulaire;
    };
    auto champ = [&](QFormLayout* ou, const QString& libelle, const char* nom, QWidget* controle,
                     const QString& aide = QString()) {
        const QString cle = QLatin1String(nom);
        controle->setObjectName(QStringLiteral("masque") + cle);
        controle->setToolTip(aide);
        if (auto* c = qobject_cast<QCheckBox*>(controle)) {
            c->setText(libelle);
            ou->addRow(c);
            connect(c, &QCheckBox::toggled, this,
                    [this, cle, c] { ecrireChamp(cle, lireControle(c)); });
        } else {
            ou->addRow(libelle, controle);
            if (auto* l = qobject_cast<QLineEdit*>(controle))
                connect(l, &QLineEdit::textChanged, this,
                        [this, cle](const QString& t) { ecrireChamp(cle, t); });
            else if (auto* t = qobject_cast<QPlainTextEdit*>(controle))
                connect(t, &QPlainTextEdit::textChanged, this,
                        [this, cle, t] { ecrireChamp(cle, t->toPlainText()); });
            else if (auto* m = qobject_cast<QComboBox*>(controle))
                connect(m, &QComboBox::currentTextChanged, this,
                        [this, cle, m] { ecrireChamp(cle, lireControle(m)); });
        }
        champs_[cle] = controle;
    };
    auto* f = groupe(QStringLiteral("Définition"));
    champ(f, QStringLiteral("Nom"), "Name", new QLineEdit,
          QStringLiteral("Le nom de la variable, que les blocs du masque nomment dans leurs "
                         "paramètres"));
    champ(f, QStringLiteral("Libellé"), "Prompt", new QLineEdit,
          QStringLiteral("Ce que la boîte écrit devant le champ"));
    QVector<QPair<QString, QString>> types;
    for (const Controle& c : kControles)
        types.push_back({QString::fromUtf8(c.nom), QLatin1String(c.type)});
    champ(f, QStringLiteral("Type"), "Type", menu(types));
    auto* choix = new QPlainTextEdit;
    choix->setMaximumHeight(80);
    choix->installEventFilter(this);
    champ(f, QStringLiteral("Choix"), "TypeOptions", choix,
          QStringLiteral("Un choix par ligne ; pour un paramètre promu, un « bloc/Paramètre » "
                         "par ligne"));
    auto* valeur = new QComboBox;
    valeur->setEditable(true);
    valeur->setInsertPolicy(QComboBox::NoInsert);
    champ(f, QStringLiteral("Valeur"), "Value", valeur);
    f = groupe(QStringLiteral("Comportement"));
    champ(f, QStringLiteral("Évaluer"), "Evaluate", new QCheckBox,
          QStringLiteral("La valeur est une expression ; sinon c'est le texte lui-même"));
    champ(f, QStringLiteral("Réglable"), "Tunable",
          menu({{QStringLiteral("pendant la simulation"), QStringLiteral("on")},
                {QStringLiteral("entre deux simulations"), QStringLiteral("run-to-run")},
                {QStringLiteral("non"), QStringLiteral("off")}}));
    champ(f, QStringLiteral("Lecture seule"), "ReadOnly", new QCheckBox);
    champ(f, QStringLiteral("Caché"), "Hidden", new QCheckBox);
    champ(f, QStringLiteral("Jamais enregistré"), "NeverSave", new QCheckBox);
    f = groupe(QStringLiteral("Boîte de dialogue"));
    champ(f, QStringLiteral("Actif"), "Enabled", new QCheckBox);
    champ(f, QStringLiteral("Visible"), "Visible", new QCheckBox);
    champ(f, QStringLiteral("Infobulle"), "ShowTooltip", new QCheckBox);
    auto* rappel = codeEditable(QString());
    rappel->setMaximumHeight(70);
    champ(f, QStringLiteral("Rappel"), "Callback", rappel,
          QStringLiteral("Gardé avec le modèle ; MatLibre ne l'exécute pas"));
    groupes->addStretch(1);
    auto* defilement = new QScrollArea;
    defilement->setWidgetResizable(true);
    defilement->setWidget(proprietes_);

    auto* volet = new QSplitter(Qt::Horizontal);
    volet->addWidget(palette_);
    volet->addWidget(milieu);
    volet->addWidget(defilement);
    volet->setStretchFactor(1, 1);
    volet->setSizes({160, 440, 360});
    return volet;
}

QWidget* EditeurMasque::construireCode() {
    auto* page = new QWidget;
    auto* colonne = new QVBoxLayout(page);
    colonne->addWidget(new QLabel(QStringLiteral(
        "Code d'initialisation, exécuté dans l'espace du masque avant chaque simulation. Les "
        "variables qu'il pose servent aux blocs du masque et à son icône.")));
    variables_ = new QLabel;
    variables_->setWordWrap(true);
    colonne->addWidget(variables_);
    auto* code = codeEditable(QStringLiteral("a = 2*K;"));
    colonne->addWidget(code, 1);
    auto* modifiable = new QCheckBox(QStringLiteral(
        "Autoriser ce code à modifier le contenu du sous-système (bloc de bibliothèque)"));
    colonne->addWidget(modifiable);
    reglages_[QStringLiteral("MaskInitialization")] = code;
    reglages_[QStringLiteral("MaskSelfModifiable")] = modifiable;
    return page;
}

QWidget* EditeurMasque::construireIcone() {
    auto* code = codeEditable(QStringLiteral("disp('mon bloc')"));
    // Un double-clic sur une commande l'écrit dans le code.
    auto* commandes = new QListWidget;
    commandes->setObjectName(QStringLiteral("commandesIcone"));
    commandes->setToolTip(QStringLiteral("Double-clic : écrire cette commande"));
    const char* exemples[] = {"disp('texte')",
                              "text(0.5, 0.5, 'texte')",
                              "fprintf('K = %g', K)",
                              "plot([0 1], [0 1])",
                              "patch([0 1 1 0], [0 0 1 1], [0.8 0.9 1])",
                              "color('blue')",
                              "port_label('input', 1, 'u')",
                              "port_label('output', 1, 'y')",
                              "dpoly([1], [1 2 1])",
                              "droots([-1], [-2 -3], 4)",
                              "image('icone.png')"};
    for (const char* e : exemples) commandes->addItem(QLatin1String(e));
    connect(commandes, &QListWidget::itemDoubleClicked, this, [code](QListWidgetItem* e) {
        QTextCursor c = code->textCursor();
        c.movePosition(QTextCursor::EndOfBlock);
        c.insertText((c.block().text().isEmpty() ? QString() : QStringLiteral("\n")) + e->text());
        code->setTextCursor(c);
        code->setFocus();
    });
    auto* options = new QWidget;
    auto* f = new QFormLayout(options);
    auto option = [&](const QString& libelle, const char* nom,
                      const QVector<QPair<QString, QString>>& choix) {
        auto* m = menu(choix);
        m->setObjectName(QLatin1String(nom));
        f->addRow(libelle, m);
        reglages_[QLatin1String(nom)] = m;
    };
    const auto q = [](const char* t) { return QString::fromUtf8(t); };
    option(q("Cadre du bloc"), "MaskIconFrame", {{q("visible"), q("on")},
                                                 {q("invisible"), q("off")}});
    option(q("Transparence"), "MaskIconOpaque",
           {{q("opaque"), q("opaque")},
            {q("opaque, avec les ports"), q("opaque-with-ports")},
            {q("transparente"), q("transparent")}});
    option(q("Unités"), "MaskIconUnits", {{q("ajustées au dessin"), q("autoscale")},
                                          {q("normalisées, de 0 à 1"), q("normalized")},
                                          {q("pixels"), q("pixels")}});
    option(q("Rotation de l'icône"), "MaskIconRotate", {{q("fixe"), q("none")},
                                                        {q("tourne avec le bloc"), q("port")}});
    option(q("Rotation des ports"), "MaskPortRotate", {{q("par défaut"), q("default")},
                                                       {q("physique"), q("physical")}});
    option(q("Initialisation"), "MaskRunInitForIconRedraw",
           {{q("pas pour redessiner l'icône"), q("off")},
            {q("avant de redessiner l'icône"), q("on")},
            {q("selon l'analyse du code"), q("analyze")}});
    apercu_ = new ToileSimulink;
    apercu_->setObjectName(QStringLiteral("apercuIcone"));
    apercu_->setMinimumSize(200, 160);
    apercu_->setAttribute(Qt::WA_TransparentForMouseEvents);
    apercu_->setFocusPolicy(Qt::NoFocus);

    auto* gauche = new QSplitter(Qt::Vertical);
    gauche->addWidget(code);
    gauche->addWidget(commandes);
    gauche->setStretchFactor(0, 1);
    auto* droite = new QWidget;
    auto* colonne = new QVBoxLayout(droite);
    colonne->addWidget(options);
    colonne->addWidget(new QLabel(QStringLiteral("L'icône enregistrée :")));
    colonne->addWidget(apercu_, 1);
    auto* volet = new QSplitter(Qt::Horizontal);
    volet->addWidget(gauche);
    volet->addWidget(droite);
    volet->setStretchFactor(0, 1);
    volet->setSizes({560, 380});
    reglages_[QStringLiteral("MaskDisplay")] = code;
    return volet;
}

QWidget* EditeurMasque::construireDocumentation() {
    auto* page = new QWidget;
    auto* f = new QFormLayout(page);
    auto* type = new QLineEdit;
    type->setToolTip(QStringLiteral("Le titre de la boîte, suivi de « (masque) »"));
    auto* description = new QPlainTextEdit;
    description->setToolTip(QStringLiteral("Le texte sous le titre de la boîte"));
    auto* aide = new QPlainTextEdit;
    aide->setToolTip(QStringLiteral("Une adresse, une commande web ou eval, ou un texte ; "
                                    "gardé avec le modèle"));
    f->addRow(QStringLiteral("Type"), type);
    f->addRow(QStringLiteral("Description"), description);
    f->addRow(QStringLiteral("Aide"), aide);
    reglages_[QStringLiteral("MaskType")] = type;
    reglages_[QStringLiteral("MaskDescription")] = description;
    reglages_[QStringLiteral("MaskHelp")] = aide;
    return page;
}

bool EditeurMasque::modifie() const {
    if (!recue_) return false;
    const FicheMasque f = fiche();
    return f.reglages != origine_.reglages || f.parametres != origine_.parametres;
}

bool EditeurMasque::peutFermer() {
    return !modifie() ||
           QMessageBox::question(
               this, windowTitle(),
               QStringLiteral("Fermer sans enregistrer les changements du masque ?"),
               QMessageBox::Discard | QMessageBox::Cancel,
               QMessageBox::Cancel) == QMessageBox::Discard;
}

void EditeurMasque::reject() {
    if (peutFermer()) QDialog::reject();
}

void EditeurMasque::renommer(const QString& bloc) {
    bloc_ = bloc;
    origine_.bloc = bloc;
    setWindowTitle(QStringLiteral("Éditeur de masque : %1").arg(bloc));
}

void EditeurMasque::noterEnregistre(const FicheMasque& fiche) {
    origine_.reglages = fiche.reglages;
    origine_.parametres = fiche.parametres;
}

void EditeurMasque::demanderEssai(FicheMasque::But but) {
    corrigerValeurs();
    emit essaiDemande(but);
}

// Les choix d'un menu ont pu changer, et sa valeur ne plus en être un. On
// attend pour le voir que l'utilisateur ait fini de les écrire.
void EditeurMasque::corrigerValeurs() {
    remplissage_ = true;
    for (int k = 0; k < liste_->topLevelItemCount(); ++k) {
        if (!liste_->topLevelItem(k)->data(0, kChoixChanges).toBool()) continue;
        liste_->topLevelItem(k)->setData(0, kChoixChanges, false);
        auto p = parametreDe(liste_->topLevelItem(k));
        QString& v = p[QStringLiteral("Value")];
        v = valeurAdmise(p.value(QStringLiteral("Type")),
                         choixDe(p.value(QStringLiteral("TypeOptions"))), v);
        poserParametre(liste_->topLevelItem(k), p);
    }
    remplissage_ = false;
    if (const QTreeWidgetItem* ligne = liste_->currentItem())
        ecrireControle(champs_[QStringLiteral("Value")],
                       parametreDe(ligne).value(QStringLiteral("Value")));
}

bool EditeurMasque::eventFilter(QObject* objet, QEvent* evenement) {
    if (evenement->type() == QEvent::FocusOut &&
        objet == champs_.value(QStringLiteral("TypeOptions")))
        corrigerValeurs();
    return QDialog::eventFilter(objet, evenement);
}

void EditeurMasque::definirFiche(const FicheMasque& fiche) {
    if (!fiche.erreur.isEmpty()) {
        dire(fiche.erreur, true);
        return;
    }
    if (recue_ && (modifie() || (fiche.reglages == origine_.reglages &&
                                 fiche.parametres == origine_.parametres)))
        return;
    const int choisi = qMax(0, liste_->indexOfTopLevelItem(liste_->currentItem()));
    if (!recue_) dire(QString(), false);
    recue_ = true;
    volets_->setEnabled(true);
    for (QPushButton* b : ecriture_) b->setEnabled(true);
    origine_ = fiche;
    remplissage_ = true;
    for (auto it = reglages_.begin(); it != reglages_.end(); ++it) {
        if (it.value()->objectName().isEmpty()) it.value()->setObjectName(it.key());
        ecrireControle(it.value(), fiche.reglages.value(it.key()));
    }
    liste_->clear();
    for (const auto& p : fiche.parametres) {
        auto* ligne = new QTreeWidgetItem(liste_);
        poserParametre(ligne, p);
        majLigne(ligne);
    }
    remplissage_ = false;
    if (liste_->topLevelItemCount() > 0)
        liste_->setCurrentItem(
            liste_->topLevelItem(qMin(choisi, liste_->topLevelItemCount() - 1)));
    montrerParametre();
    origine_ = this->fiche();
}

FicheMasque EditeurMasque::fiche() const {
    FicheMasque f = origine_;
    for (auto it = reglages_.begin(); it != reglages_.end(); ++it)
        f.reglages[it.key()] = lireControle(it.value());
    f.parametres.clear();
    for (int k = 0; k < liste_->topLevelItemCount(); ++k)
        f.parametres.push_back(parametreDe(liste_->topLevelItem(k)));
    return f;
}

void EditeurMasque::definirBloc(const BlocSchema& bloc) {
    SchemaSimulink schema;
    schema.nom = bloc.nom;
    schema.trouve = true;
    schema.blocs.push_back(bloc);
    apercu_->definirSchema(schema);
    apercu_->ajusterVue();
    apercu_->update();
}

void EditeurMasque::dire(const QString& texte, bool erreur) {
    message_->setStyleSheet(erreur ? QStringLiteral("color: #c62828;") : QString());
    message_->setText(texte);
}

// --- les paramètres ---------------------------------------------------------------

void EditeurMasque::ajouterParametre(const QString& type, int rang) {
    QMap<QString, QString> p = parametreNeuf(type);
    QStringList pris;
    for (int k = 0; k < liste_->topLevelItemCount(); ++k)
        pris << parametreDe(liste_->topLevelItem(k)).value(QStringLiteral("Name"));
    int numero = (int)pris.size() + 1;
    while (pris.contains(QStringLiteral("Parameter%1").arg(numero))) ++numero;
    p[QStringLiteral("Name")] = QStringLiteral("Parameter%1").arg(numero);
    auto* ligne = new QTreeWidgetItem;
    remplissage_ = true;
    poserParametre(ligne, p);
    majLigne(ligne);
    liste_->insertTopLevelItem(rang < 0 ? liste_->topLevelItemCount() : rang, ligne);
    remplissage_ = false;
    liste_->setCurrentItem(ligne);
    montrerParametre();
}

void EditeurMasque::retirerParametre() {
    delete liste_->currentItem();
    montrerParametre();
}

// La ligne LIGNE passe devant celle de rang RANG ; à la fin, s'il n'y en a pas.
void EditeurMasque::rangerParametre(int ligne, int rang) {
    const int n = liste_->topLevelItemCount();
    if (ligne < 0 || ligne >= n || rang < 0 || rang > n) return;
    QTreeWidgetItem* tiree = liste_->takeTopLevelItem(ligne);
    liste_->insertTopLevelItem(rang > ligne ? rang - 1 : rang, tiree);
    liste_->setCurrentItem(tiree);
    montrerParametre();
}

void EditeurMasque::majLigne(QTreeWidgetItem* ligne) {
    const auto p = parametreDe(ligne);
    // Une ligne ne reçoit rien « dans » elle : on la range entre les autres.
    ligne->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsEditable |
                    Qt::ItemIsDragEnabled);
    ligne->setText(0, nomDuType(p.value(QStringLiteral("Type"))));
    ligne->setText(1, p.value(QStringLiteral("Prompt")));
    ligne->setText(2, p.value(QStringLiteral("Name")));
}

// Le libellé et le nom s'écrivent aussi dans la liste ; le type, non.
void EditeurMasque::surLigneChangee(QTreeWidgetItem* ligne, int colonne) {
    if (remplissage_) return;
    auto p = parametreDe(ligne);
    if (p.isEmpty()) return;
    if (colonne == 1) p[QStringLiteral("Prompt")] = ligne->text(1);
    if (colonne == 2) p[QStringLiteral("Name")] = ligne->text(2).trimmed();
    remplissage_ = true;
    poserParametre(ligne, p);
    majLigne(ligne);
    remplissage_ = false;
    montrerParametre();
}

void EditeurMasque::montrerParametre() {
    if (remplissage_) return;
    const QTreeWidgetItem* ligne = liste_->currentItem();
    proprietes_->setEnabled(ligne != nullptr);
    const QMap<QString, QString> p =
        ligne ? parametreDe(ligne) : parametreNeuf(QStringLiteral("edit"));
    remplissage_ = true;
    for (auto it = champs_.begin(); it != champs_.end(); ++it)
        if (it.key() != QLatin1String("Value"))
            ecrireControle(it.value(), p.value(it.key()));
    remplissage_ = false;
    majChoix();
    ecrireControle(champs_[QStringLiteral("Value")],
                   ligne ? p.value(QStringLiteral("Value")) : QString());
    QStringList noms;
    for (int k = 0; k < liste_->topLevelItemCount(); ++k) noms << liste_->topLevelItem(k)->text(2);
    variables_->setText(noms.isEmpty()
                            ? QStringLiteral("Ce masque n'a pas encore de paramètre.")
                            : QStringLiteral("Paramètres : %1").arg(noms.join(
                                  QStringLiteral(", "))));
}

// Les choix d'un menu se proposent dans la valeur ; une case à cocher en a
// deux.
void EditeurMasque::majChoix() {
    const QString type = lireControle(champs_[QStringLiteral("Type")]);
    auto* choix = static_cast<QPlainTextEdit*>(champs_[QStringLiteral("TypeOptions")]);
    auto* valeur = static_cast<QComboBox*>(champs_[QStringLiteral("Value")]);
    choix->setEnabled(aDesChoix(type));
    const QSignalBlocker silence(valeur);
    const QString avant = valeur->currentText();
    valeur->clear();
    if (type == QLatin1String("checkbox"))
        valeur->addItems({QStringLiteral("on"), QStringLiteral("off")});
    else if (aDesChoix(type) && type != QLatin1String("promote"))
        valeur->addItems(choixDe(choix->toPlainText()));
    valeur->setEditText(avant);
}

void EditeurMasque::ecrireChamp(const QString& champ, const QString& valeur) {
    QTreeWidgetItem* ligne = liste_->currentItem();
    if (remplissage_ || !ligne) return;
    auto p = parametreDe(ligne);
    const QString typeAvant = p.value(QStringLiteral("Type"));
    const QStringList choixAvant = choixDe(p.value(QStringLiteral("TypeOptions")));
    p[champ] = champ == QLatin1String("Name") ? valeur.trimmed() : valeur;
    if (champ == QLatin1String("Type") || champ == QLatin1String("TypeOptions")) {
        majChoix();
        const QString type = p.value(QStringLiteral("Type"));
        const QStringList choix = choixDe(p.value(QStringLiteral("TypeOptions")));
        QString& v = p[QStringLiteral("Value")];
        if (type == QLatin1String("promote")) {
            // Promu, ou promu d'ailleurs : il prend la valeur de ce qu'il
            // promeut, au lieu de lui imposer la sienne.
            if (type != typeAvant || choix != choixAvant) v.clear();
        } else if (type != typeAvant) {
            if (v.isEmpty() || typeAvant == QLatin1String("checkbox"))
                v = parametreNeuf(type).value(QStringLiteral("Value"));
            v = valeurAdmise(type, choix, v);
        } else if (v.isEmpty()) {
            v = valeurAdmise(type, choix, v);
        } else if (const int rang = (int)choixAvant.indexOf(v);
                   rang >= 0 && choix.size() == choixAvant.size() && !choix.contains(v)) {
            v = choix[rang];   // on corrige le choix même qui est pris
        }
        ecrireControle(champs_[QStringLiteral("Value")], v);
    }
    remplissage_ = true;
    if (champ == QLatin1String("TypeOptions")) ligne->setData(0, kChoixChanges, true);
    poserParametre(ligne, p);
    majLigne(ligne);
    remplissage_ = false;
}
