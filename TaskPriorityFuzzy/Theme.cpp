#include "Theme.h"
#include <QStyle>
#include <QApplication>
#include <QDir>
#include <QFontDatabase>
#include <QHash>
#include <QPainter>
#include <QPalette>
#include <QPixmap>
#include <QPolygonF>
#include <QStandardPaths>
#include <QStringList>
#include <QStyleFactory>

namespace {

Token tokenTerang() {
    Token t;
    t.latar = "#FAFAFA";
    t.permukaan = "#FFFFFF";
    t.permukaanRedup = "#F4F4F5";
    t.teks = "#171717";
    t.teksSekunder = "#525252";
    t.teksRedup = "#737373";
    t.garis = "#E5E5E5";
    t.garisHalus = "#EEEEEE";
    t.garisKuat = "#C7C7C7";
    t.aksen = "#171717";
    t.aksenKuat = "#000000";
    t.teksAksen = "#FFFFFF";
    t.aksenHalus = "#E5E5E5";
    t.bahaya = "#B42318";
    t.bahayaHalus = "#FDECEA";
    t.peringatan = "#8A4B08";
    t.peringatanHalus = "#FDF1DC";
    t.gelap = false;
    return t;
}

Token tokenGelap() {
    Token t;
    t.latar = "#0A0A0A";
    t.permukaan = "#141414";
    t.permukaanRedup = "#1C1C1C";
    t.teks = "#EDEDED";
    t.teksSekunder = "#A3A3A3";
    t.teksRedup = "#8C8C8C";
    t.garis = "#2A2A2A";
    t.garisHalus = "#212121";
    t.garisKuat = "#3F3F3F";
    t.aksen = "#F5F5F5";
    t.aksenKuat = "#FFFFFF";
    t.teksAksen = "#0A0A0A";
    t.aksenHalus = "#333333";
    t.bahaya = "#FF8A80";
    t.bahayaHalus = "#3B1C1A";
    t.peringatan = "#F2B84B";
    t.peringatanHalus = "#33270F";
    t.gelap = true;
    return t;
}

Token aktif = tokenTerang();
Tema::Mode modeSaatIni = Tema::Mode::Sistem;
bool gelapSistemTerakhir = false;
bool inisialisasiSelesai = false;

const char *const kTemplat = R"QSS(
QWidget { color: {{teks}}; }
QMainWindow, QWidget#halaman { background: {{latar}}; }
QLabel { background: transparent; }

QLabel#judul { font-size: 28px; color: {{teks}}; }
QLabel#subjudul { font-size: 15px; color: {{teksSekunder}}; }
QLabel#judulKartu { font-size: 17px; color: {{teks}}; }
QLabel#label { font-size: 13px; color: {{teksSekunder}}; }
QLabel#catatan { font-size: 13px; color: {{teksRedup}}; }
QLabel#galat {
    font-size: 12px;
    color: {{bahaya}};
    background: {{bahayaHalus}};
    border: 1px solid {{bahaya}};
    border-radius: 8px;
    padding: 0 8px;
}

QFrame#kartu {
    background: {{permukaan}};
    border: 1px solid {{garis}};
    border-radius: 24px;
}

QLineEdit, QDateEdit, QSpinBox {
    background: {{permukaan}};
    border: 1px solid {{garisKuat}};
    border-radius: 14px;
    padding: 0 12px;
    min-height: 42px;
    selection-background-color: {{aksenHalus}};
    selection-color: {{teks}};
}
QDateEdit::drop-down {
    subcontrol-origin: padding;
    subcontrol-position: center right;
    width: 32px;
    border: none;
    background: transparent;
}
QDateEdit::down-arrow { image: url("{{panahBawah}}"); width: 12px; height: 12px; }
QSpinBox::up-button {
    subcontrol-origin: border;
    subcontrol-position: top right;
    width: 28px;
    border: none;
    background: transparent;
    margin: 4px 4px 0 0;
}
QSpinBox::down-button {
    subcontrol-origin: border;
    subcontrol-position: bottom right;
    width: 28px;
    border: none;
    background: transparent;
    margin: 0 4px 4px 0;
}
QSpinBox::up-button:hover, QSpinBox::down-button:hover {
    background: {{permukaanRedup}};
    border-radius: 6px;
}
QSpinBox::up-arrow { image: url("{{panahAtas}}"); width: 12px; height: 12px; }
QSpinBox::down-arrow { image: url("{{panahBawah}}"); width: 12px; height: 12px; }
QLineEdit:focus, QDateEdit:focus, QSpinBox:focus { border: 1px solid {{aksen}}; }
QLineEdit[galat="true"], QLineEdit[galat="true"]:focus { border: 1px solid {{bahaya}}; }

QPushButton {
    background: {{permukaan}};
    color: {{teks}};
    border: 1px solid {{garisKuat}};
    border-radius: 14px;
    padding: 0 16px;
    min-height: 34px;
}
QPushButton:hover { background: {{permukaanRedup}}; }
QPushButton:pressed { background: {{garisHalus}}; }
QPushButton:focus { border: 1px solid {{aksen}}; }
QPushButton:disabled {
    background: {{permukaan}};
    color: {{teksRedup}};
    border: 1px solid {{garis}};
}

QPushButton#utama {
    background: {{aksen}};
    color: {{teksAksen}};
    border: 1px solid {{aksen}};
    min-height: 42px;
}
QPushButton#utama:hover { background: {{aksenKuat}}; border: 1px solid {{aksenKuat}}; }
QPushButton#utama:pressed { background: {{aksen}}; }
QPushButton#utama:focus { border: 1px solid {{garisKuat}}; }

QFrame#segmen {
    background: {{permukaanRedup}};
    border: 1px solid {{garis}};
    border-radius: 14px;
}
QFrame#indikatorMetode {
    background: {{aksen}};
    border-radius: 11px;
}
QPushButton#segmenTombol {
    background: transparent;
    color: {{teksSekunder}};
    border: 1px solid transparent;
    border-radius: 11px;
    padding: 0 12px;
    min-height: 26px;
}

QTabWidget::pane {
    background: transparent;
    border: none;
    border-top: 1px solid {{garis}};
    margin-top: -1px;
}
QTabBar::tab {
    background: transparent;
    color: {{teksSekunder}};
    border: none;
    border-bottom: 2px solid transparent;
    padding: 8px 14px;
    margin-right: 4px;
    font-size: 13px;
}
QTabBar::tab:hover:!selected {
    color: {{teks}};
    background: {{permukaanRedup}};
    border-top-left-radius: 8px;
    border-top-right-radius: 8px;
}
QTabBar::tab:selected {
    color: {{aksen}};
    border-bottom: 2px solid {{aksen}};
}

QPushButton#segmenTombol:hover:!checked { background: transparent; color: {{teks}}; }
QPushButton#segmenTombol:checked {
    background: transparent;
    color: {{teksAksen}};
    border: 1px solid transparent;
}
QPushButton#segmenTombol:focus { border: 1px solid {{aksen}}; }

QTableWidget {
    background: transparent;
    border: none;
    outline: 0;
    selection-color: {{teks}};
}
QTableWidget::item { padding: 0 12px; border: none; }
QTableWidget::item:hover { background: {{permukaanRedup}}; }
QTableWidget::item:selected { background: {{aksenHalus}}; }
QHeaderView { background: transparent; border: none; }
QHeaderView::section {
    background: transparent;
    color: {{teksSekunder}};
    border: none;
    border-bottom: 1px solid {{garis}};
    padding: 8px 12px;
    font-size: 13px;
}
QTableCornerButton::section { background: transparent; border: none; }

QTextEdit { background: transparent; border: none; }

QScrollBar:vertical { background: transparent; width: 12px; margin: 2px; }
QScrollBar::handle:vertical {
    background: {{garisKuat}};
    border-radius: 4px;
    min-height: 24px;
}
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { background: transparent; }
QScrollBar:horizontal { background: transparent; height: 12px; margin: 2px; }
QScrollBar::handle:horizontal {
    background: {{garisKuat}};
    border-radius: 4px;
    min-width: 24px;
}
QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width: 0; }
QScrollBar::add-page:horizontal, QScrollBar::sub-page:horizontal { background: transparent; }

QToolTip {
    background: {{permukaan}};
    color: {{teks}};
    border: 1px solid {{garis}};
    border-radius: 8px;
    padding: 6px 8px;
}

QMessageBox, QDialog { background: {{permukaan}}; }

QCalendarWidget QWidget { background: {{permukaan}}; color: {{teks}}; }
QCalendarWidget QToolButton {
    font-weight: normal;
    background: transparent;
    border: none;
    border-radius: 8px;
    padding: 4px 8px;
}
QCalendarWidget QToolButton:hover { background: {{permukaanRedup}}; }
QCalendarWidget QToolButton::menu-indicator { image: none; }
QCalendarWidget QToolButton#qt_calendar_prevmonth { qproperty-icon: url("{{panahKiri}}"); }
QCalendarWidget QToolButton#qt_calendar_nextmonth { qproperty-icon: url("{{panahKanan}}"); }
QCalendarWidget QSpinBox { min-height: 28px; border-radius: 8px; }
QCalendarWidget QAbstractItemView:enabled {
    background: {{permukaan}};
    color: {{teks}};
    selection-background-color: {{aksen}};
    selection-color: {{teksAksen}};
    outline: 0;
}
QCalendarWidget QAbstractItemView:disabled { color: {{teksRedup}}; }
)QSS";

QString tulisPanah(const Token &t, char arah) {
    const QString nama = QString("panah-%1-%2").arg(arah).arg(t.gelap ? "gelap" : "terang");
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::CacheLocation) + "/tema";
    QDir().mkpath(dir);
    for (int skala = 1; skala <= 2; ++skala) {
        const double s = skala;
        QPixmap pm(12 * skala, 12 * skala);
        pm.fill(Qt::transparent);
        QPainter p(&pm);
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(QPen(t.teksSekunder, 1.5 * s, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        QPolygonF garis;
        switch (arah) {
        case 'a': garis = {{2.5 * s, 7.5 * s}, {6 * s, 4 * s}, {9.5 * s, 7.5 * s}}; break;
        case 'k': garis = {{7.5 * s, 2.5 * s}, {4 * s, 6 * s}, {7.5 * s, 9.5 * s}}; break;
        case 'n': garis = {{4.5 * s, 2.5 * s}, {8 * s, 6 * s}, {4.5 * s, 9.5 * s}}; break;
        default:  garis = {{2.5 * s, 4.5 * s}, {6 * s, 8 * s}, {9.5 * s, 4.5 * s}}; break;
        }
        p.drawPolyline(garis);
        p.end();
        pm.save(dir + "/" + nama + (skala == 2 ? "@2x" : "") + ".png");
    }
    return QDir::fromNativeSeparators(dir + "/" + nama + ".png");
}

QString buatStyleSheet(const Token &t) {
    const QHash<QString, QString> peta{
        {"panahAtas", tulisPanah(t, 'a')},
        {"panahBawah", tulisPanah(t, 'b')},
        {"panahKiri", tulisPanah(t, 'k')},
        {"panahKanan", tulisPanah(t, 'n')},
        {"latar", t.latar.name()},
        {"permukaan", t.permukaan.name()},
        {"permukaanRedup", t.permukaanRedup.name()},
        {"teks", t.teks.name()},
        {"teksSekunder", t.teksSekunder.name()},
        {"teksRedup", t.teksRedup.name()},
        {"garis", t.garis.name()},
        {"garisHalus", t.garisHalus.name()},
        {"garisKuat", t.garisKuat.name()},
        {"aksen", t.aksen.name()},
        {"aksenKuat", t.aksenKuat.name()},
        {"teksAksen", t.teksAksen.name()},
        {"aksenHalus", t.aksenHalus.name()},
        {"bahaya", t.bahaya.name()},
        {"bahayaHalus", t.bahayaHalus.name()},
        };
    QString css = QString::fromUtf8(kTemplat);
    for (auto it = peta.cbegin(); it != peta.cend(); ++it)
        css.replace("{{" + it.key() + "}}", it.value());
    return css;
}

void muatFontBundel() {
    // Memuat font dari Qt Resource jika dibundel; aman dilewati bila berkas belum ada.
    const QStringList berkas{
        ":/fonts/Inter-Regular.ttf",
        ":/fonts/Inter-Medium.ttf",
        ":/fonts/Geist-Medium.ttf",
    };
    for (const QString &path : berkas)
        QFontDatabase::addApplicationFont(path);
}

void terapkanToken(QApplication &app, bool gelap) {
    aktif = gelap ? tokenGelap() : tokenTerang();
    const Token &t = aktif;

    QPalette p;
    p.setColor(QPalette::Window, t.latar);
    p.setColor(QPalette::WindowText, t.teks);
    p.setColor(QPalette::Base, t.permukaan);
    p.setColor(QPalette::AlternateBase, t.permukaanRedup);
    p.setColor(QPalette::Text, t.teks);
    p.setColor(QPalette::Button, t.permukaan);
    p.setColor(QPalette::ButtonText, t.teks);
    p.setColor(QPalette::ToolTipBase, t.permukaan);
    p.setColor(QPalette::ToolTipText, t.teks);
    p.setColor(QPalette::PlaceholderText, t.teksRedup);
    p.setColor(QPalette::Highlight, t.aksenHalus);
    p.setColor(QPalette::HighlightedText, t.teks);
    p.setColor(QPalette::Disabled, QPalette::Text, t.teksRedup);
    p.setColor(QPalette::Disabled, QPalette::ButtonText, t.teksRedup);
    app.setPalette(p);

    app.setStyleSheet(buatStyleSheet(t));
}

}  // namespace

const Token &Tema::token() { return aktif; }
Tema::Mode Tema::modeAktif() { return modeSaatIni; }

QFont Tema::fontTampilan() {
    QFont f;
    f.setFamilies({"Geist", "Inter", "Segoe UI", "Noto Sans", "Helvetica Neue", "Arial"});
    f.setWeight(QFont::Medium);
    f.setPixelSize(28);
    f.setLetterSpacing(QFont::AbsoluteSpacing, -0.84);
    return f;
}

void Tema::terapkan(QApplication &app, Mode mode) {
    if (!inisialisasiSelesai) {
        gelapSistemTerakhir = app.palette().color(QPalette::Window).lightness() < 128;
        const QString paksa = qEnvironmentVariable("PRIORITAS_TEMA").toLower();
        if (paksa == "gelap") mode = Mode::Gelap;
        else if (paksa == "terang") mode = Mode::Terang;

        muatFontBundel();
        app.setStyle(QStyleFactory::create("Fusion"));

        QFont f;
        f.setFamilies({"Inter", "Segoe UI", "Noto Sans", "Helvetica Neue", "Arial"});
        f.setPixelSize(14);
        app.setFont(f);
        inisialisasiSelesai = true;
    }

    modeSaatIni = mode;
    const bool gelap = mode == Mode::Gelap    ? true
                       : mode == Mode::Terang   ? false
                                              : gelapSistemTerakhir;
    terapkanToken(app, gelap);
}


bool Tema::segarkanSistem(QApplication &app) {
    const QPalette palLama = app.palette();
    app.setPalette(QPalette());
    const bool gelapBaru = app.palette().color(QPalette::Window).lightness() < 128;

    if (gelapBaru == gelapSistemTerakhir || modeSaatIni != Mode::Sistem) {
        gelapSistemTerakhir = gelapBaru;
        app.setPalette(palLama);
        return false;
    }

    gelapSistemTerakhir = gelapBaru;
    terapkanToken(app, gelapSistemTerakhir);
    return true;
}