// ChampDate.cpp — le widget d'« uidatepicker ».
#include "ChampDate.h"

#include <QCalendarWidget>
#include <QKeyEvent>
#include <QLocale>
#include <QPainter>
#include <QScreen>
#include <QTextCharFormat>
#include <QToolButton>
#include <algorithm>
#include <cmath>

namespace {

const QDate REPERE(2000, 1, 1);
const double JOUR_REPERE = 730486;   // datenum(2000, 1, 1)

double jourDe(const QDate& d) { return JOUR_REPERE + (double)REPERE.daysTo(d); }

// Qt n'a pas d'an 0 : ses dates commencent à l'an 1.
QDate dateDe(double jour) {
    return std::max(REPERE.addDays((qint64)(jour - JOUR_REPERE)), QDate(1, 1, 1));
}

// Un calendrier dont les jours exclus sont grisés.
class Calendrier : public QCalendarWidget {
public:
    explicit Calendrier(ChampDate* champ) : QCalendarWidget(champ), champ_(champ) {}
    void actualiser() { updateCells(); }

protected:
    void paintCell(QPainter* p, const QRect& r, QDate jour) const override {
        if (!champ_->exclu(jour)) {
            QCalendarWidget::paintCell(p, r, jour);
            return;
        }
        p->save();
        p->setPen(palette().color(QPalette::Disabled, QPalette::Text));
        p->drawText(r, Qt::AlignCenter, QString::number(jour.day()));
        p->restore();
    }

private:
    ChampDate* champ_;
};

}  // namespace

ChampDate::ChampDate(QWidget* parent)
    : QLineEdit(parent), bouton_(new QToolButton(this)), calendrier_(new Calendrier(this)) {
    bouton_->setArrowType(Qt::DownArrow);
    bouton_->setAutoRaise(true);
    bouton_->setCursor(Qt::ArrowCursor);
    bouton_->setFocusPolicy(Qt::NoFocus);
    calendrier_->setWindowFlags(Qt::Popup);
    calendrier_->setVerticalHeaderFormat(QCalendarWidget::NoVerticalHeader);
    calendrier_->setLocale(QLocale::c());   // les noms anglais, comme datetime
    calendrier_->setFirstDayOfWeek(Qt::Sunday);
    QTextCharFormat sobre;   // ni samedi ni dimanche en rouge
    for (int j = 1; j <= 7; ++j)
        calendrier_->setWeekdayTextFormat((Qt::DayOfWeek)j, sobre);
    calendrier_->hide();
    connect(bouton_, &QToolButton::clicked, this, &ChampDate::deplier);
    connect(calendrier_, &QCalendarWidget::clicked, this, &ChampDate::prendre);
    connect(calendrier_, &QCalendarWidget::activated, this, &ChampDate::prendre);
}

void ChampDate::montrer(const matlibre::Controle& c) {
    c_ = c;
    const QString t = c.chaine.empty() ? QString() : QString::fromStdString(c.chaine[0]);
    if (text() != t) setText(t);
    static_cast<Calendrier*>(calendrier_)->actualiser();
}

bool ChampDate::exclu(const QDate& jour) const {
    const double n = jourDe(jour);
    const auto& semaine = c_.app.joursExclus;
    const auto& dates = c_.app.datesExclues;
    return n < c_.minimum || n > c_.maximum ||
           std::count(semaine.begin(), semaine.end(), jour.dayOfWeek() % 7 + 1) ||
           std::count(dates.begin(), dates.end(), n);
}

void ChampDate::deplier() {
    if (calendrier_->isVisible()) {
        calendrier_->hide();
        return;
    }
    calendrier_->setDateRange(dateDe(c_.minimum), dateDe(c_.maximum));
    const QDate jour = c_.valeur.empty() ? QDate::currentDate() : dateDe(c_.valeur[0]);
    calendrier_->setSelectedDate(jour);
    calendrier_->showSelectedDate();
    calendrier_->adjustSize();
    // Sous le champ ; au-dessus si l'écran s'arrête avant.
    QPoint ou = mapToGlobal(QPoint(0, height()));
    if (const QScreen* ecran = screen()) {
        const QRect place = ecran->availableGeometry();
        if (ou.y() + calendrier_->height() > place.bottom())
            ou.setY(mapToGlobal(QPoint(0, 0)).y() - calendrier_->height());
        ou.setX(std::max(place.left(), std::min(ou.x(), place.right() - calendrier_->width())));
    }
    calendrier_->move(ou);
    calendrier_->show();
    calendrier_->setFocus();
}

void ChampDate::prendre(const QDate& jour) {
    // « clicked » puis « activated » disent parfois le même geste.
    if (!calendrier_->isVisible() || exclu(jour)) return;
    calendrier_->hide();
    emit choisi(jourDe(jour));
}

void ChampDate::resizeEvent(QResizeEvent* e) {
    QLineEdit::resizeEvent(e);
    const int cote = std::max(0, height() - 4);
    bouton_->setGeometry(width() - cote - 2, 2, cote, cote);
    setTextMargins(0, 0, cote, 0);
}

void ChampDate::keyPressEvent(QKeyEvent* e) {
    if (e->key() == Qt::Key_Down && (e->modifiers() & Qt::AltModifier)) deplier();
    else QLineEdit::keyPressEvent(e);
}
