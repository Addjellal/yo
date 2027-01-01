// ProgresApp.cpp — voir ProgresApp.h. Page lue : ProgressDialog.
#include "ProgresApp.h"

#include <QKeyEvent>
#include <QLabel>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QToolButton>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>

using namespace matlibre;

namespace {

const int TOUR = 100;   // les pas d'un aller de la barre indéterminée

}  // namespace

BarreProgres::BarreProgres(QWidget* parent) : QWidget(parent) {
    setFixedHeight(8);
    setMinimumWidth(40);
    pas_.setInterval(20);
    connect(&pas_, &QTimer::timeout, this, [this] {
        phase_ = (phase_ + 1) % TOUR;
        update();
    });
}

void BarreProgres::regler(double fraction, bool indeterminee) {
    fraction_ = fraction;
    indeterminee_ = indeterminee;
    animer();
    update();
}

void BarreProgres::animer() {
    if (indeterminee_ && isVisible()) {
        if (!pas_.isActive()) pas_.start();
    } else {
        pas_.stop();
    }
}

QRectF BarreProgres::pleine() const {
    const double l = width();
    if (!indeterminee_) return QRectF(0, 0, l * fraction_, height());
    const double bout = 1.3 * l * phase_ / TOUR;
    return QRectF(bout - 0.3 * l, 0, 0.3 * l, height()).intersected(QRectF(rect()));
}

void BarreProgres::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const double r = height() / 2.0;
    QPainterPath piste;
    piste.addRoundedRect(QRectF(rect()), r, r);
    p.fillPath(piste, QColor(215, 215, 215));
    p.setClipPath(piste);
    p.fillRect(pleine(), QColor(0, 114, 189));
}

ProgresApp::ProgresApp(const Controle& c, QWidget* parent)
    : BoiteApp(c, parent),
      barre_(new BarreProgres(cadre_)),
      pourcentage_(new QLabel(cadre_)),
      annuler_(new QPushButton(cadre_)),
      croix_(new QToolButton(cadre_)) {
    auto* colonne = static_cast<QVBoxLayout*>(cadre_->layout());
    auto* ligne = new QHBoxLayout;
    ligne->addWidget(barre_, 1);
    ligne->addWidget(pourcentage_);
    colonne->insertLayout(colonne->count() - 1, ligne);
    boutons_->addWidget(annuler_);
    croix_->setText(QStringLiteral("\u2715"));
    croix_->setAutoRaise(true);
    croix_->setFocusPolicy(Qt::NoFocus);
    croix_->hide();
    entete_->addWidget(croix_);
    setFocusPolicy(Qt::StrongFocus);
    connect(annuler_, &QPushButton::clicked, this, [this] {
        // Le programme verra CancelRequested, et fermera la boîte.
        annuler_->setEnabled(false);
        emit annule();
    });
    connect(croix_, &QToolButton::clicked, this, &ProgresApp::ferme);
    montrer(c);
}

void ProgresApp::montrer(const Controle& c) {
    BoiteApp::montrer(c);
    const double x = c.valeur.empty() ? 0 : std::clamp(c.valeur[0], 0.0, 1.0);
    barre_->regler(x, c.app.indetermine);
    pourcentage_->setFont(policeApp(c));
    // 100 % ne s'écrit que quand tout est fait.
    pourcentage_->setText(QStringLiteral("%1%").arg((int)std::floor(100 * x + 1e-9)));
    pourcentage_->setHidden(!c.app.pourcentage || c.app.indetermine);
    annuler_->setFont(policeApp(c));
    annuler_->setText(c.chaine.empty() ? QString() : QString::fromStdString(c.chaine[0]));
    const bool avait = !annuler_->isHidden();
    if (c.app.annulation) annuler_->setEnabled(false);
    else if (c.app.annulable && !avait) annuler_->setEnabled(true);
    annuler_->setHidden(!c.app.annulable);
    if (c.app.annulable && !avait && hasFocus()) annuler_->setFocus();
}

// Ctrl+C n'est pas ici « Copier la figure », le raccourci de la fenêtre.
bool ProgresApp::event(QEvent* e) {
    if (e->type() == QEvent::ShortcutOverride) {
        auto* k = static_cast<QKeyEvent*>(e);
        if (k->matches(QKeySequence::Copy)) {
            e->accept();
            return true;
        }
    }
    return BoiteApp::event(e);
}

void ProgresApp::keyPressEvent(QKeyEvent* e) {
    const int cle = e->key();
    if (e->matches(QKeySequence::Copy)) croix_->show();
    else if (cle == Qt::Key_Escape || cle == Qt::Key_Return || cle == Qt::Key_Enter) {
        // Un bouton caché se laisse presser par « click ».
        if (!annuler_->isHidden()) annuler_->click();
    } else QWidget::keyPressEvent(e);
}
