#pragma once
#include <QColor>
#include <QFont>
#include <QString>

class QApplication;

struct Token {
    QColor latar;            // --background
    QColor permukaan;        // --surface (kartu, input)
    QColor permukaanRedup;   // --surface-muted (hover, track)
    QColor teks;             // --foreground
    QColor teksSekunder;     // --text-secondary
    QColor teksRedup;        // --text-muted
    QColor garis;            // --border
    QColor garisHalus;       // --border-subtle (pemisah di dalam kartu)
    QColor garisKuat;        // --border-strong (input)
    QColor aksen;            // --accent (baris terpilih, progres, tombol utama)
    QColor aksenKuat;        // --accent-strong (hover tombol utama)
    QColor teksAksen;        // --accent-foreground
    QColor aksenHalus;       // --accent-subtle
    QColor bahaya;           // --danger
    QColor bahayaHalus;
    QColor peringatan;       // --warning
    QColor peringatanHalus;
    bool gelap = false;
};

namespace Tema {

enum class Mode { Sistem, Terang, Gelap };

const Token &token();
Mode modeAktif();

// Terapkan gaya, font bundel/sistem, palet, dan stylesheet aplikasi.
void terapkan(QApplication &app, Mode mode = Mode::Sistem);

// Sinkronkan ulang jika palet/tema sistem berubah saat mode == Mode::Sistem.
bool segarkanSistem(QApplication &app);

QFont fontTampilan();

}  // namespace Tema