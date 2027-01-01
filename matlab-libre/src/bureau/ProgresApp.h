// ProgresApp.h — la boîte d'« uiprogressdlg » : une barre qui avance ou qui va
// et vient, un pourcentage, un bouton d'annulation. CoucheApp.cpp la crée.
#pragma once

#include <QTimer>

#include "WidgetsApp.h"

class QLabel;
class QPushButton;
class QToolButton;

// La barre se peint elle-même : celle du style de Qt n'a pas le même aspect,
// ni la même animation, d'un système à l'autre.
class BarreProgres : public QWidget {
    Q_OBJECT
public:
    explicit BarreProgres(QWidget* parent);
    void regler(double fraction, bool indeterminee);
    // La partie pleine, en pixels.
    QRectF pleine() const;
    bool animee() const { return pas_.isActive(); }

protected:
    void paintEvent(QPaintEvent*) override;
    void showEvent(QShowEvent*) override { animer(); }
    void hideEvent(QHideEvent*) override { pas_.stop(); }

private:
    void animer();
    double fraction_ = 0;
    bool indeterminee_ = false;
    int phase_ = 0;
    QTimer pas_;
};

class ProgresApp : public BoiteApp {
    Q_OBJECT
public:
    ProgresApp(const matlibre::Controle& c, QWidget* parent);
    void montrer(const matlibre::Controle& c) override;
    BarreProgres* barre() const { return barre_; }

signals:
    void annule();
    void ferme();

protected:
    bool event(QEvent* e) override;
    void keyPressEvent(QKeyEvent* e) override;

private:
    BarreProgres* barre_;
    QLabel* pourcentage_;
    QPushButton* annuler_;
    QToolButton* croix_;
};
