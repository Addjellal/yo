// ImagesApp.h — « uiimage » et « uihyperlink » : une image et un lien, que
// l'on clique. CoucheApp.cpp les crée et ouvre leur adresse.
#pragma once

#include <QPixmap>
#include <QPointer>

#include "WidgetsApp.h"

class QMovie;

// Ouvre une adresse dans l'application qui lui convient. Seul le web l'est
// toujours ; FICHIERS permet aussi « file: » et « mailto: », que montre la
// page uihyperlink. Toute autre adresse est oubliée.
void ouvrirAdresse(const QString& adresse, bool fichiers);

// L'image que porte un contrôle : ses pixels, ou son fichier.
QPixmap imageDe(const matlibre::Controle& c);

// Où dessiner une image de TAILLE dans ZONE, selon ScaleMethod et les deux
// alignements. Elle peut déborder : la zone la coupe.
QRectF placeImage(const QSizeF& taille, const QRectF& zone, const matlibre::Controle& c);

// Un clic du bouton gauche, relâché sur le widget.
class CliquableApp : public WidgetPeint {
    Q_OBJECT
public:
    using WidgetPeint::WidgetPeint;

signals:
    void clique(const QString& adresse);

protected:
    void surChangement() override;
    void mousePressEvent(QMouseEvent* e) override;
    void mouseReleaseEvent(QMouseEvent* e) override;
    void cliquer() { emit clique(QString::fromStdString(c_.app.adresse)); }

private:
    bool presse_ = false;
};

class ImageApp : public CliquableApp {
    Q_OBJECT
public:
    using CliquableApp::CliquableApp;
    // L'image de maintenant, celle d'office si ImageSource n'en donne pas.
    QPixmap image() const;

protected:
    void surChangement() override;
    void paintEvent(QPaintEvent*) override;

private:
    // Ce que l'on montre déjà. Un fichier de même nom ne se relit pas : « If you
    // need to update the contents of an image while the app is running, specify
    // the ImageSource property as a truecolor image array instead of a file
    // name » (page uiimage, Tips).
    std::string fichier_;
    std::shared_ptr<const matlibre::PixelsApp> pixels_;
    QPixmap image_;
    QPointer<QMovie> film_;   // un GIF animé
};

class LienApp : public CliquableApp {
    Q_OBJECT
public:
    explicit LienApp(QWidget* parent) : CliquableApp(parent) {
        setFocusPolicy(Qt::StrongFocus);
    }
    QColor couleur() const;

protected:
    void paintEvent(QPaintEvent*) override;
    void keyPressEvent(QKeyEvent* e) override;
};
