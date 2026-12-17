#include "MainWindow.h"
#include "FuzzyEngine.h"
#include "Theme.h"
#include <QSvgRenderer>
#include <QtWidgets>
#include <algorithm>
#include <array>
using namespace std;

namespace {

const char *const kLabel[] = {"Rendah", "Sedang", "Tinggi"};
constexpr int kKolSkor = 5;
constexpr int kKolLabel = 6;
constexpr int kTinggiBaris = 44;
constexpr int kRoleSorot = Qt::UserRole + 1;

const QLocale kLokal(QLocale::Indonesian, QLocale::Indonesia);
const QString kIkonAplikasi = ":/icons/task-priority.svg";

QPixmap gambarIkonAplikasi(const QSize &ukuran) {
    QPixmap pixmap(ukuran);
    pixmap.fill(Qt::transparent);
    QSvgRenderer renderer(kIkonAplikasi);
    QPainter painter(&pixmap);
    renderer.render(&painter);
    return pixmap;
}

QIcon ikonAplikasi() {
    QIcon ikon;
    for (int ukuran : {16, 24, 32, 48, 64, 128})
        ikon.addPixmap(gambarIkonAplikasi(QSize(ukuran, ukuran)));
    return ikon;
}

QString angka(double v) { return QString::number(v, 'f', 2); }
QString tanggal(const QDate &d) { return kLokal.toString(d, "d MMM yyyy"); }

QString teksSisa(int hari) {
    if (hari < 0) return QString("Lewat %1 hari").arg(-hari);
    if (hari == 0) return "Hari ini";
    if (hari == 1) return "Besok";
    return QString("%1 hari").arg(hari);
}

QString kalimatSisa(int hari) {
    if (hari < 0) return QString("Lewat %1 hari").arg(-hari);
    if (hari == 0) return "Deadline hari ini";
    if (hari == 1) return "Deadline besok";
    return QString("Sisa %1 hari").arg(hari);
}

QLabel *buatLabel(const QString &id, const QString &teks) {
    auto *l = new QLabel(teks);
    l->setObjectName(id);
    return l;
}

QPushButton *buatTombol(const QString &teks, const QString &id = QString()) {
    auto *b = new QPushButton(teks);
    if (!id.isEmpty()) b->setObjectName(id);
    b->setFocusPolicy(Qt::TabFocus);
    b->setCursor(Qt::PointingHandCursor);
    return b;
}

QFrame *buatKartu(QVBoxLayout **isi) {
    auto *kartu = new QFrame;
    kartu->setObjectName("kartu");
    auto *l = new QVBoxLayout(kartu);
    l->setContentsMargins(20, 20, 20, 20);
    l->setSpacing(14);
    *isi = l;
    return kartu;
}

QVBoxLayout *buatMedan(QLabel *label, QWidget *isi) {
    label->setBuddy(isi);
    auto *v = new QVBoxLayout;
    v->setContentsMargins(0, 0, 0, 0);
    v->setSpacing(8);
    v->addWidget(label);
    v->addWidget(isi);
    return v;
}

class BarisDelegate : public QStyledItemDelegate {
public:
    using QStyledItemDelegate::QStyledItemDelegate;

    void setKemajuanSkor(qreal kemajuan) {
        kemajuanSkor = clamp(kemajuan, 0.0, 1.0);
    }

    QSize sizeHint(const QStyleOptionViewItem &opt, const QModelIndex &idx) const override {
        QSize s = QStyledItemDelegate::sizeHint(opt, idx);
        if (idx.column() == kKolSkor) {
            s.setWidth(max(s.width(), 120));
        } else if (idx.column() == kKolLabel) {
            QFont f = opt.font;
            f.setPixelSize(13);
            s.setWidth(QFontMetrics(f).horizontalAdvance(idx.data(Qt::DisplayRole).toString()) + 20 + 24);
        }
        s.setHeight(kTinggiBaris);
        return s;
    }

    void paint(QPainter *p, const QStyleOptionViewItem &asli, const QModelIndex &idx) const override {
        QStyleOptionViewItem opt = asli;
        initStyleOption(&opt, idx);
        opt.state &= ~QStyle::State_HasFocus;
        const Token &k = Tema::token();
        const bool dipilih = opt.state & QStyle::State_Selected;
        const int kol = idx.column();

        if (kol == kKolSkor || kol == kKolLabel) {
            QStyleOptionViewItem kosong = opt;
            kosong.text.clear();
            const QWidget *w = opt.widget;
            QStyle *gaya = w ? w->style() : QApplication::style();
            gaya->drawControl(QStyle::CE_ItemViewItem, &kosong, p, w);
        } else {
            QStyledItemDelegate::paint(p, opt, idx);
        }

        const qreal sorot = idx.data(kRoleSorot).toReal();
        if (sorot > 0) {
            QColor warnaSorot = k.aksen;
            warnaSorot.setAlphaF(0.18 * clamp(sorot, 0.0, 1.0));
            p->fillRect(opt.rect, warnaSorot);
        }

        p->save();
        p->setRenderHint(QPainter::Antialiasing);

        if (kol == kKolSkor) {
            const QRect r = opt.rect.adjusted(12, 0, -12, 0);
            const QString teks = idx.data(Qt::DisplayRole).toString();
            const int lebarTeks = QFontMetrics(opt.font).horizontalAdvance(QStringLiteral("100.00"));
            p->setFont(opt.font);
            p->setPen(k.teks);
            p->drawText(QRect(r.right() - lebarTeks + 1, r.top(), lebarTeks, r.height()),
                        Qt::AlignRight | Qt::AlignVCenter, teks);
            const int lebarBilah = r.width() - lebarTeks - 12;
            if (lebarBilah > 16) {
                const QRect jalur(r.left(), r.center().y() - 2, lebarBilah, 4);
                QRect isi = jalur;
                isi.setWidth(qRound(lebarBilah * idx.data(Qt::UserRole).toDouble()
                                    * kemajuanSkor / 100.0));
                p->setPen(Qt::NoPen);
                p->setBrush(dipilih ? k.garisKuat : k.garis);
                p->drawRoundedRect(jalur, 2, 2);
                p->setBrush(k.aksen);
                p->drawRoundedRect(isi, 2, 2);
            }
        } else if (kol == kKolLabel) {
            const int level = idx.data(Qt::UserRole).toInt();
            QColor latar = k.permukaanRedup, huruf = k.teksSekunder;
            if (level == 1) { latar = k.peringatanHalus; huruf = k.peringatan; }
            if (level == 2) { latar = k.bahayaHalus; huruf = k.bahaya; }
            if (dipilih && level <= 0) latar = k.garis;
            QFont f = opt.font;
            f.setPixelSize(13);
            const QString teks = idx.data(Qt::DisplayRole).toString();
            const int lebar = QFontMetrics(f).horizontalAdvance(teks) + 20;
            const int tinggi = 24;
            const QRect lencana(opt.rect.left() + 12, opt.rect.center().y() - tinggi / 2 + 1, lebar, tinggi);
            p->setPen(Qt::NoPen);
            p->setBrush(latar);
            p->drawRoundedRect(lencana, tinggi / 2.0, tinggi / 2.0);
            p->setFont(f);
            p->setPen(huruf);
            p->drawText(lencana, Qt::AlignCenter, teks);
        }

        if (kol == 0 && dipilih)
            p->fillRect(QRect(opt.rect.left(), opt.rect.top(), 2, opt.rect.height()), k.aksen);

        p->setPen(k.garisHalus);
        p->drawLine(opt.rect.left(), opt.rect.bottom(), opt.rect.right(), opt.rect.bottom());
        p->restore();
    }

private:
    qreal kemajuanSkor = 1.0;
};

}  // namespace

class TeksJejak : public QTextEdit {
public:
    explicit TeksJejak(QWidget *parent = nullptr) : QTextEdit(parent) {
        setReadOnly(true);
        setFrameShape(QFrame::NoFrame);
        setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    }
};

class GrafikKeanggotaan : public QWidget {
public:
    explicit GrafikKeanggotaan(QWidget *parent = nullptr) : QWidget(parent) {
        setFixedHeight(148);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        setAccessibleName("Grafik fungsi keanggotaan sisa hari dan kesulitan");
    }

    void setInput(double hari, double kesulitan) {
        hari_ = hari;
        kesulitan_ = kesulitan;
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        const Token &k = Tema::token();
        const array<QColor, 3> warna = k.gelap
            ? array<QColor, 3>{k.aksen, QColor("#A3A3A3"), QColor("#525252")}
            : array<QColor, 3>{k.aksen, QColor("#737373"), QColor("#A3A3A3")};
        const QStringList labelHari{"Mendesak", "Sedang", "Lama"};
        const QStringList labelSulit{"Mudah", "Sedang", "Sulit"};

        const int lebarPlot = width() / 2;
        gambarPlot(p, QRect(0, 0, lebarPlot, height()), "Sisa hari", hari_, 0, 14,
                   labelHari, warna, [](double x) { return derajatDeadline(x); });
        gambarPlot(p, QRect(lebarPlot, 0, width() - lebarPlot, height()),
                   "Kesulitan", kesulitan_, 1, 10, labelSulit, warna,
                   [](double x) { return derajatKesulitan(x); });
    }

private:
    template <typename Fungsi>
    void gambarPlot(QPainter &p, const QRect &bagian, const QString &judul, double input,
                    double minimum, double maksimum, const QStringList &label,
                    const array<QColor, 3> &warna, Fungsi derajat) const {
        const Token &k = Tema::token();
        const double nilai = clamp(input, minimum, maksimum);
        p.setPen(k.teks);
        p.drawText(bagian.adjusted(8, 4, -8, 0), Qt::AlignLeft | Qt::AlignTop,
                   QString("%1 - input %2").arg(judul, QString::number(input, 'g', 4)));

        const int lebarLabel = max(52, (bagian.width() - 20) / 3);
        for (int i = 0; i < 3; ++i) {
            const int x = bagian.left() + 8 + i * lebarLabel;
            p.setPen(QPen(warna[i], 2));
            p.drawLine(x, bagian.top() + 32, x + 12, bagian.top() + 32);
            p.setPen(k.teksSekunder);
            p.drawText(QRect(x + 16, bagian.top() + 24, lebarLabel - 16, 16),
                       Qt::AlignLeft | Qt::AlignVCenter, label[i]);
        }

        const QRectF plot(bagian.left() + 34, bagian.top() + 48,
                          max(1, bagian.width() - 48), bagian.height() - 68);
        auto koordinatX = [&](double x) {
            return plot.left() + (x - minimum) / (maksimum - minimum) * plot.width();
        };
        auto koordinatY = [&](double y) { return plot.bottom() - y * plot.height(); };
        p.setPen(QPen(k.garisHalus, 1));
        p.drawLine(QPointF(plot.left(), plot.top()), QPointF(plot.right(), plot.top()));
        p.drawLine(QPointF(plot.left(), plot.bottom()), QPointF(plot.right(), plot.bottom()));
        p.setPen(k.teksRedup);
        p.drawText(QRectF(0, plot.top() - 7, 24, 14), Qt::AlignRight | Qt::AlignVCenter, "1");
        p.drawText(QRectF(0, plot.bottom() - 7, 24, 14), Qt::AlignRight | Qt::AlignVCenter, "0");
        p.drawText(QRectF(plot.left() - 6, plot.bottom() + 2, 30, 14),
                   Qt::AlignLeft | Qt::AlignVCenter, QString::number(minimum, 'g', 3));
        p.drawText(QRectF(plot.right() - 26, plot.bottom() + 2, 30, 14),
                   Qt::AlignRight | Qt::AlignVCenter, QString::number(maksimum, 'g', 3));

        for (int himpunan = 0; himpunan < 3; ++himpunan) {
            QPainterPath kurva;
            constexpr int langkah = 140;
            for (int i = 0; i <= langkah; ++i) {
                const double x = minimum + (maksimum - minimum) * i / langkah;
                const QPointF titik(koordinatX(x), koordinatY(derajat(x)[himpunan]));
                if (i == 0) kurva.moveTo(titik);
                else kurva.lineTo(titik);
            }
            p.setBrush(Qt::NoBrush);
            p.setPen(QPen(warna[himpunan], 2));
            p.drawPath(kurva);
            const QPointF titikInput(koordinatX(nilai), koordinatY(derajat(nilai)[himpunan]));
            p.setBrush(warna[himpunan]);
            p.drawEllipse(titikInput, 3, 3);
        }

        p.setPen(QPen(k.teksSekunder, 1, Qt::DashLine));
        const double xInput = koordinatX(nilai);
        p.drawLine(QPointF(xInput, plot.top()), QPointF(xInput, plot.bottom()));
    }

    double hari_ = 0;
    double kesulitan_ = 1;
};

namespace {

QString blokNilai(const QString &nama, const QStringList &label, const array<double, 3> &nilai) {
    const Token &k = Tema::token();
    const QString fg = k.teks.name(), sek = k.teksSekunder.name();
    QString r = QString("<p style='margin:6px 0 0 0; font-size:13px; color:%1;'>%2</p>").arg(fg, nama);
    r += "<table width='100%' cellspacing='0' cellpadding='2'><tr>";
    for (const QString &n : label)
        r += QString("<td width='33%' style='color:%1; font-size:12px;'>%2</td>").arg(sek, n);
    r += "</tr><tr>";
    for (double v : nilai)
        r += QString("<td style='color:%1; font-size:13px;'>%2</td>").arg(fg, angka(v));
    return r + "</tr></table>";
}

QString htmlKeanggotaan(const Hasil &h) {
    return "<div>"
           + blokNilai("Derajat deadline (μ)", {"Mendesak", "Sedang", "Lama"}, h.muDeadline)
           + blokNilai("Derajat kesulitan (μ)", {"Mudah", "Sedang", "Sulit"}, h.muKesulitan)
           + "</div>";
}

QString htmlAturan(const Hasil &h) {
    const Token &k = Tema::token();
    const QString fg = k.teks.name(), sek = k.teksSekunder.name();
    QStringList aktif;
    for (int i = 0; i < 9; ++i)
        if (h.alpha[i] > 0.0) aktif << QString("R%1: %2").arg(i + 1).arg(angka(h.alpha[i]));

    QString s = "<div>";
    s += QString("<p style='margin:4px 0 0 0; color:%1; font-size:13px;'>Aturan aktif (α)</p>").arg(sek);
    s += QString("<p style='margin:6px 0 12px 0; font-size:14px; color:%1;'>%2</p>")
             .arg(fg, aktif.join(",  "));
    s += QString("<p style='margin:10px 0 0 0; color:%1; font-size:13px;'>Agregasi keluaran</p>").arg(sek);
    s += blokNilai("Bobot himpunan", {"Rendah", "Sedang", "Tinggi"}, h.bobot);
    s += "</div>";
    return s;
}

QString htmlHasil(const Tugas &t, int hari, const Hasil &h) {
    const Token &k = Tema::token();
    const QString fg = k.teks.name(), sek = k.teksSekunder.name();
    QString s = "<div>";
    s += QString("<p style='margin:4px 0 0 0; font-size:15px; color:%1;'>%2</p>")
             .arg(fg, t.nama.toHtmlEscaped());
    s += QString("<p style='margin:4px 0 12px 0; font-size:13px; color:%1;'>%2, kesulitan %3</p>")
             .arg(sek, kalimatSisa(hari)).arg(t.kesulitan);
    s += QString("<p style='margin:10px 0 0 0; color:%1; font-size:13px;'>Defuzzifikasi centroid</p>").arg(sek);
    s += QString("<p style='margin:6px 0 0 0; font-size:13px; color:%1;'>Momen / Luas = %2 / %3</p>")
             .arg(sek, angka(h.momen), angka(h.luas));
    s += QString("<p style='margin:12px 0 0 0; font-size:24px; color:%1;'>%2 "
                 "<span style='font-size:14px; color:%3;'>(%4)</span></p>")
             .arg(fg, angka(h.skor), sek, kLabel[static_cast<int>(h.label)]);
    s += "</div>";
    return s;
}

QString labelModeTema(Tema::Mode m) {
    switch (m) {
    case Tema::Mode::Terang: return "Tema: Terang";
    case Tema::Mode::Gelap:  return "Tema: Gelap";
    default:                 return "Tema: Sistem";
    }
}

}  // namespace

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    setWindowTitle("Prioritas tugas");
    setWindowIcon(ikonAplikasi());
    resize(1320, 800);
    setMinimumSize(1140, 680);

    auto *pusat = new QWidget(this);
    pusat->setObjectName("halaman");
    setCentralWidget(pusat);
    auto *halaman = new QVBoxLayout(pusat);
    halaman->setContentsMargins(32, 24, 32, 32);
    halaman->setSpacing(20);

    // --- Judul halaman & tombol tema ---
    auto *barisJudul = new QHBoxLayout;
    auto *logo = new QLabel;
    logo->setObjectName("logoAplikasi");
    logo->setFixedSize(44, 44);
    logo->setAlignment(Qt::AlignCenter);
    logo->setPixmap(gambarIkonAplikasi(QSize(36, 36)));
    auto *blokJudul = new QVBoxLayout;
    blokJudul->setSpacing(4);
    auto *judul = buatLabel("judul", "Prioritas tugas");
    judul->setFont(Tema::fontTampilan());
    blokJudul->addWidget(judul);
    blokJudul->addWidget(buatLabel(
        "subjudul", "Urutan pengerjaan dihitung dari sisa hari dan tingkat kesulitan."));
    barisJudul->addWidget(logo, 0, Qt::AlignTop);
    barisJudul->addLayout(blokJudul);
    barisJudul->addStretch();

    btnTema = buatTombol(labelModeTema(Tema::modeAktif()));
    btnTema->setToolTip("Ganti tema tampilan (Sistem, Terang, atau Gelap).");
    barisJudul->addWidget(btnTema, 0, Qt::AlignTop);
    halaman->addLayout(barisJudul);

    auto *areaAtas = new QWidget;
    areaAtas->setMinimumHeight(320);
    auto *isiHalaman = new QHBoxLayout(areaAtas);
    isiHalaman->setSpacing(24);

    // --- Kolom kiri: form tugas ---
    auto *kolomKiri = new QVBoxLayout;
    kolomKiri->setSpacing(20);

    QVBoxLayout *isiInput = nullptr;
    QFrame *kartuInput = buatKartu(&isiInput);
    lblJudulInput = buatLabel("judulKartu", "Tugas baru");
    isiInput->addWidget(lblJudulInput);

    txtNama = new QLineEdit;
    txtNama->setPlaceholderText("Laporan Praktikum Basis Data");
    lblGalat = new QLabel(pusat);
    lblGalat->setObjectName("galat");
    lblGalat->setFocusPolicy(Qt::NoFocus);
    lblGalat->setAttribute(Qt::WA_TransparentForMouseEvents);
    lblGalat->setVisible(false);
    lblGalat->setWordWrap(true);
    lblGalat->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    timerGalat = new QTimer(this);
    timerGalat->setSingleShot(true);
    connect(timerGalat, &QTimer::timeout, lblGalat, &QWidget::hide);
    auto *medanNama = buatMedan(buatLabel("label", "Nama tugas"), txtNama);
    isiInput->addLayout(medanNama);

    dateDeadline = new QDateEdit(QDate::currentDate().addDays(3));
    dateDeadline->setCalendarPopup(true);
    dateDeadline->setLocale(kLokal);
    dateDeadline->setDisplayFormat("d MMM yyyy");
    dateDeadline->calendarWidget()->setVerticalHeaderFormat(QCalendarWidget::NoVerticalHeader);

    spinKesulitan = new QSpinBox;
    spinKesulitan->setRange(1, 10);
    spinKesulitan->setValue(5);
    auto *barisMedan = new QHBoxLayout;
    barisMedan->setSpacing(16);
    barisMedan->addLayout(buatMedan(buatLabel("label", "Deadline"), dateDeadline), 3);
    barisMedan->addLayout(buatMedan(buatLabel("label", "Kesulitan (1 sampai 10)"), spinKesulitan), 2);
    isiInput->addLayout(barisMedan);

    btnAksi = buatTombol("Tambah tugas", "utama");
    btnBatal = buatTombol("Batalkan edit");
    btnBatal->setVisible(false);
    auto *barisTombol = new QHBoxLayout;
    barisTombol->setSpacing(8);
    barisTombol->addWidget(btnAksi);
    barisTombol->addWidget(btnBatal);
    barisTombol->addStretch();
    isiInput->addLayout(barisTombol);

    kolomKiri->addWidget(kartuInput, 0, Qt::AlignTop);

    QVBoxLayout *isiRingkasan = nullptr;
    kartuRingkasan = buatKartu(&isiRingkasan);
    isiRingkasan->addWidget(buatLabel("judulKartu", "Ringkasan"));
    isiRingkasan->addStretch();

    auto tambahMetrik = [&](const QString &nama, const QString &id, QLabel **nilai) {
        auto *metrik = new QVBoxLayout;
        metrik->setSpacing(4);
        metrik->addWidget(buatLabel("label", nama));
        *nilai = buatLabel(id, "-");
        (*nilai)->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        (*nilai)->setWordWrap(true);
        QFont font = (*nilai)->font();
        font.setPixelSize(16);
        font.setWeight(QFont::DemiBold);
        (*nilai)->setFont(font);
        metrik->addWidget(*nilai);
        isiRingkasan->addLayout(metrik);
        isiRingkasan->addStretch();
    };
    tambahMetrik("Tugas aktif", "ringkasanJumlahAktif", &lblJumlahAktif);
    tambahMetrik("Prioritas tinggi", "ringkasanPrioritasTinggi", &lblJumlahPrioritasTinggi);
    tambahMetrik("Deadline terdekat", "ringkasanTenggatTerdekat", &lblTenggatTerdekat);
    kolomKiri->addWidget(kartuRingkasan, 1);

    auto *wadahKiri = new QWidget;
    wadahKiri->setFixedWidth(360);
    wadahKiri->setLayout(kolomKiri);
    kolomKiri->setContentsMargins(0, 0, 0, 0);

    // --- Kolom kanan: tabel urutan ---
    QVBoxLayout *isiTabel = nullptr;
    QFrame *kartuTabel = buatKartu(&isiTabel);
    kartuTabel->setMinimumHeight(320);

    auto *kepalaTabel = new QHBoxLayout;
    kepalaTabel->addWidget(buatLabel("judulKartu", "Urutan pengerjaan"));
    kepalaTabel->addStretch();
    btnPanelPerhitungan = buatTombol("Tampilkan perhitungan");
    btnPanelPerhitungan->setObjectName("btnPanelPerhitungan");
    btnPanelPerhitungan->setCheckable(true);
    btnPanelPerhitungan->setAccessibleName("Tampilkan atau sembunyikan panel perhitungan");
    btnPanelPerhitungan->setToolTip("Buka rincian keanggotaan, aturan, dan hasil.");
    kepalaTabel->addWidget(btnPanelPerhitungan);

    auto *segmen = new QFrame;
    segmen->setObjectName("segmen");
    auto *layoutSegmen = new QHBoxLayout(segmen);
    layoutSegmen->setContentsMargins(3, 3, 3, 3);
    layoutSegmen->setSpacing(2);
    indikatorMetode = new QFrame(segmen);
    indikatorMetode->setObjectName("indikatorMetode");
    indikatorMetode->setAttribute(Qt::WA_TransparentForMouseEvents);
    indikatorMetode->lower();
    grupMetode = new QButtonGroup(this);
    grupMetode->setExclusive(true);
    auto buatSegmen = [&](const QString &teks, Metode m, const QString &petunjuk) {
        auto *b = buatTombol(teks, "segmenTombol");
        b->setCheckable(true);
        b->setToolTip(petunjuk);
        grupMetode->addButton(b, static_cast<int>(m));
        layoutSegmen->addWidget(b);
        return b;
    };
    buatSegmen("Mamdani", Metode::Mamdani, "Metode standar: aturan digabung dengan nilai maksimum.")
        ->setChecked(true);
    buatSegmen("Product-sum", Metode::ProductSum, "Metode pembanding: bobot aturan dijumlahkan.");
    animasiSegmen = new QPropertyAnimation(indikatorMetode, "geometry", this);
    animasiSegmen->setDuration(190);
    animasiSegmen->setEasingCurve(QEasingCurve::OutCubic);
    connect(grupMetode, &QButtonGroup::idClicked, this, [this](int) {
        perbaruiIndikatorMetode();
    });

    auto pilihSegmen = [this](Metode target) {
        QAbstractButton *tombol = grupMetode->button(static_cast<int>(target));
        if (!tombol) return;
        tombol->setFocus();
        if (!tombol->isChecked()) tombol->click();
    };
    auto *panahKiri = new QShortcut(QKeySequence(Qt::Key_Left), segmen);
    auto *panahKanan = new QShortcut(QKeySequence(Qt::Key_Right), segmen);
    panahKiri->setContext(Qt::WidgetWithChildrenShortcut);
    panahKanan->setContext(Qt::WidgetWithChildrenShortcut);
    connect(panahKiri, &QShortcut::activated, this, [pilihSegmen] { pilihSegmen(Metode::Mamdani); });
    connect(panahKanan, &QShortcut::activated, this, [pilihSegmen] { pilihSegmen(Metode::ProductSum); });
    kepalaTabel->addWidget(segmen);
    isiTabel->addLayout(kepalaTabel);

    auto *catatan = buatLabel("catatan", "Klik dua kali atau tekan Enter pada baris untuk mengubah tugas.");
    catatan->setWordWrap(true);
    isiTabel->addWidget(catatan);

    auto buatTabel = [](const QString &namaAksesibel) {
        auto *t = new QTableWidget(0, 7);
        t->setHorizontalHeaderLabels(
            {"No", "Nama", "Deadline", "Sisa", "Sulit", "Skor", "Prioritas"});
        t->setAccessibleName(namaAksesibel);
        t->setItemDelegate(new BarisDelegate(t));
        t->verticalHeader()->hide();
        t->verticalHeader()->setDefaultSectionSize(kTinggiBaris);
        t->horizontalHeader()->setHighlightSections(false);
        t->horizontalHeader()->setSectionsClickable(false);
        auto *kepalaKolom = t->horizontalHeader();
        kepalaKolom->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        kepalaKolom->setSectionResizeMode(QHeaderView::Fixed);
        kepalaKolom->setSectionResizeMode(1, QHeaderView::Stretch);
        kepalaKolom->setSectionResizeMode(2, QHeaderView::ResizeToContents);
        kepalaKolom->setSectionResizeMode(3, QHeaderView::ResizeToContents);
        t->setColumnWidth(0, 40);
        t->setColumnWidth(4, 56);
        t->setColumnWidth(kKolSkor, 120);
        t->setColumnWidth(kKolLabel, 104);
        t->setSelectionBehavior(QAbstractItemView::SelectRows);
        t->setSelectionMode(QAbstractItemView::SingleSelection);
        t->setEditTriggers(QAbstractItemView::NoEditTriggers);
        t->setShowGrid(false);
        t->setFrameShape(QFrame::NoFrame);
        t->setWordWrap(false);
        t->setTextElideMode(Qt::ElideRight);
        return t;
    };
    tabel = buatTabel("Daftar tugas aktif menurut prioritas");
    tabelSelesai = buatTabel("Riwayat tugas selesai");

    auto buatKeadaanKosong = [](const QString &judul, const QString &pesan) {
        auto *kosong = new QWidget;
        auto *layoutKosong = new QVBoxLayout(kosong);
        layoutKosong->setSpacing(8);
        layoutKosong->addStretch();
        auto *judulKosong = buatLabel("judulKartu", judul);
        judulKosong->setAlignment(Qt::AlignCenter);
        auto *isiKosong = buatLabel("catatan", pesan);
        isiKosong->setAlignment(Qt::AlignCenter);
        isiKosong->setWordWrap(true);
        layoutKosong->addWidget(judulKosong);
        layoutKosong->addWidget(isiKosong);
        layoutKosong->addStretch();
        return kosong;
    };

    tumpukan = new QStackedWidget;
    tumpukan->addWidget(buatKeadaanKosong(
        "Belum ada tugas", "Tambahkan tugas lewat form di kiri, atau pilih Muat data uji untuk mencoba."));
    tumpukan->addWidget(tabel);
    tumpukanSelesai = new QStackedWidget;
    tumpukanSelesai->addWidget(buatKeadaanKosong(
        "Belum ada tugas selesai", "Tugas yang ditandai selesai akan tersimpan di sini."));
    tumpukanSelesai->addWidget(tabelSelesai);
    tabDaftar = new QTabWidget;
    tabDaftar->setDocumentMode(true);
    tabDaftar->addTab(tumpukan, "Aktif");
    tabDaftar->addTab(tumpukanSelesai, "Riwayat selesai");
    isiTabel->addWidget(tabDaftar, 1);

    btnUji = buatTombol("Muat data uji");
    btnKosong = buatTombol("Hapus semua tugas");
    btnTandaiSelesai = buatTombol("Tandai selesai");
    btnAktifkanKembali = buatTombol("Kembalikan ke aktif");
    btnHapus = buatTombol("Hapus tugas");
    auto *kakiTabel = new QHBoxLayout;
    kakiTabel->setSpacing(8);
    kakiTabel->addStretch();
    kakiTabel->addWidget(btnUji);
    kakiTabel->addWidget(btnKosong);
    kakiTabel->addWidget(btnTandaiSelesai);
    kakiTabel->addWidget(btnAktifkanKembali);
    kakiTabel->addWidget(btnHapus);
    isiTabel->addLayout(kakiTabel);

    isiHalaman->addWidget(wadahKiri);
    isiHalaman->addWidget(kartuTabel, 1);

    QVBoxLayout *isiJejak = nullptr;
    kartuPerhitungan = buatKartu(&isiJejak);
    kartuPerhitungan->setObjectName("kartuPerhitungan");
    kartuPerhitungan->setMinimumHeight(0);
    isiJejak->addWidget(buatLabel("judulKartu", "Perhitungan skor"));

    tabPerhitungan = new QTabWidget;
    tabPerhitungan->setDocumentMode(true);
    auto *halamanKeanggotaan = new QWidget;
    auto *layoutKeanggotaan = new QHBoxLayout(halamanKeanggotaan);
    layoutKeanggotaan->setContentsMargins(0, 0, 0, 0);
    layoutKeanggotaan->setSpacing(20);
    grafikKeanggotaan = new GrafikKeanggotaan;
    txtKeanggotaan = new TeksJejak;
    txtKeanggotaan->setMinimumWidth(240);
    layoutKeanggotaan->addWidget(grafikKeanggotaan, 2);
    layoutKeanggotaan->addWidget(txtKeanggotaan, 1);

    txtAturan = new TeksJejak;
    txtHasil = new TeksJejak;
    tabPerhitungan->addTab(halamanKeanggotaan, "Keanggotaan");
    tabPerhitungan->addTab(txtAturan, "Aturan");
    tabPerhitungan->addTab(txtHasil, "Hasil");
    isiJejak->addWidget(tabPerhitungan, 1);

    pemisahUtama = new QSplitter(Qt::Vertical);
    pemisahUtama->setChildrenCollapsible(false);
    pemisahUtama->setHandleWidth(8);
    pemisahUtama->addWidget(areaAtas);
    pemisahUtama->addWidget(kartuPerhitungan);
    pemisahUtama->setStretchFactor(0, 5);
    pemisahUtama->setStretchFactor(1, 3);
    kartuPerhitungan->hide();
    pemisahUtama->setSizes({720, 0});
    halaman->addWidget(pemisahUtama, 1);

    animasiPanelPerhitungan = new QPropertyAnimation(kartuPerhitungan, "maximumHeight", this);
    animasiPanelPerhitungan->setDuration(220);
    animasiPanelPerhitungan->setEasingCurve(QEasingCurve::OutCubic);
    connect(animasiPanelPerhitungan, &QPropertyAnimation::finished, this, [this] {
        kartuPerhitungan->setMaximumHeight(QWIDGETSIZE_MAX);
        if (!btnPanelPerhitungan->isChecked()) {
            kartuPerhitungan->hide();
            pemisahUtama->setSizes({pemisahUtama->height(), 0});
            kartuRingkasan->show();
        }
    });

    animasiSkor = new QVariantAnimation(this);
    animasiSkor->setDuration(220);
    animasiSkor->setStartValue(0.0);
    animasiSkor->setEndValue(1.0);
    animasiSkor->setEasingCurve(QEasingCurve::OutCubic);
    connect(animasiSkor, &QVariantAnimation::valueChanged, this, [this](const QVariant &nilai) {
        auto *delegate = static_cast<BarisDelegate *>(tabel->itemDelegate());
        delegate->setKemajuanSkor(nilai.toReal());
        tabel->viewport()->update();
    });

    animasiSorot = new QVariantAnimation(this);
    animasiSorot->setDuration(220);
    animasiSorot->setStartValue(1.0);
    animasiSorot->setEndValue(0.0);
    animasiSorot->setEasingCurve(QEasingCurve::OutCubic);
    connect(animasiSorot, &QVariantAnimation::valueChanged, this, [this](const QVariant &nilai) {
        if (!tabelSorot || barisSorot < 0 || barisSorot >= tabelSorot->rowCount()) return;
        for (int kolom = 0; kolom < tabelSorot->columnCount(); ++kolom)
            if (QTableWidgetItem *item = tabelSorot->item(barisSorot, kolom))
                item->setData(kRoleSorot, nilai.toReal());
        tabelSorot->viewport()->update();
    });
    connect(animasiSorot, &QVariantAnimation::finished, this, [this] {
        tabelSorot = nullptr;
        barisSorot = -1;
    });

    QTimer::singleShot(0, this, [this] { perbaruiIndikatorMetode(); });

    // --- Koneksi sinyal ---
    connect(btnTema, &QPushButton::clicked, this, &MainWindow::gantiTema);
    connect(btnPanelPerhitungan, &QPushButton::toggled, this,
            &MainWindow::aturPanelPerhitungan);
    connect(btnAksi, &QPushButton::clicked, this, &MainWindow::tambahAtauSimpan);
    connect(txtNama, &QLineEdit::returnPressed, this, &MainWindow::tambahAtauSimpan);
    connect(txtNama, &QLineEdit::textChanged, this, [this] { tampilkanGalat(QString()); });
    connect(btnBatal, &QPushButton::clicked, this, &MainWindow::batalEdit);
    connect(btnHapus, &QPushButton::clicked, this, &MainWindow::hapusTerpilih);
    connect(btnTandaiSelesai, &QPushButton::clicked, this, &MainWindow::tandaiSelesai);
    connect(btnAktifkanKembali, &QPushButton::clicked, this, &MainWindow::aktifkanKembali);
    connect(btnKosong, &QPushButton::clicked, this, &MainWindow::kosongkan);
    connect(btnUji, &QPushButton::clicked, this, &MainWindow::muatDataUji);
    connect(grupMetode, &QButtonGroup::idClicked, this, &MainWindow::gantiMetode);
    connect(tabel, &QTableWidget::currentCellChanged, this,
            [this](int baris, int, int, int) { barisDipilih(baris); });
    connect(tabelSelesai, &QTableWidget::currentCellChanged, this,
            [this](int baris, int, int, int) { barisDipilih(baris); });
    connect(tabDaftar, &QTabWidget::currentChanged, this,
            [this](int) { barisDipilih(-1); });
    connect(tabel, &QTableWidget::cellDoubleClicked, this, &MainWindow::mulaiEdit);

    for (QTableWidget *t : {tabel, tabelSelesai}) {
        auto *hapusPintasan = new QShortcut(QKeySequence(Qt::Key_Delete), t);
        hapusPintasan->setContext(Qt::WidgetShortcut);
        connect(hapusPintasan, &QShortcut::activated, this, &MainWindow::hapusTerpilih);
    }
    for (QKeySequence tombol : {QKeySequence(Qt::Key_Return), QKeySequence(Qt::Key_Enter)}) {
        auto *editPintasan = new QShortcut(tombol, tabel);
        editPintasan->setContext(Qt::WidgetShortcut);
        connect(editPintasan, &QShortcut::activated, this, [this] {
            mulaiEdit(tabel->currentRow(), tabel->currentColumn());
        });
    }

    auto *esc = new QShortcut(QKeySequence(Qt::Key_Escape), this);
    connect(esc, &QShortcut::activated, this, [this] {
        if (indeksEdit >= 0) batalEdit();
    });

    auto *timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, [this] { segarkan(); });
    timer->start(60 * 60 * 1000);

    perbaruiGayaTema();
    muat();
    segarkan();
}

void MainWindow::changeEvent(QEvent *event) {
    QMainWindow::changeEvent(event);
    if (sedangGantiTema) return;
    if (event->type() == QEvent::ApplicationPaletteChange || event->type() == QEvent::ThemeChange) {
        sedangGantiTema = true;
        if (Tema::segarkanSistem(*qApp)) perbaruiGayaTema();
        sedangGantiTema = false;
    }
}

void MainWindow::resizeEvent(QResizeEvent *event) {
    QMainWindow::resizeEvent(event);
    if (lblGalat && lblGalat->isVisible())
        QTimer::singleShot(0, this, [this] { aturPosisiGalat(); });
    if (indikatorMetode)
        QTimer::singleShot(0, this, [this] { perbaruiIndikatorMetode(); });
}

void MainWindow::aturPosisiGalat() {
    if (!lblGalat || !txtNama || !centralWidget()) return;
    lblGalat->setMaximumWidth(min(txtNama->width(), 320));
    lblGalat->adjustSize();
    const QPoint posisiNama = txtNama->mapTo(centralWidget(), QPoint(0, 0));
    const QPoint posisi(posisiNama.x() + txtNama->width() - lblGalat->width(),
                        posisiNama.y() - lblGalat->height() - 4);
    lblGalat->move(posisi);
    lblGalat->raise();
}

void MainWindow::perbaruiIndikatorMetode() {
    if (!grupMetode || !animasiSegmen || !indikatorMetode) return;
    QAbstractButton *terpilih = grupMetode->button(grupMetode->checkedId());
    if (!terpilih || terpilih->geometry().isEmpty()) return;
    const QRect tujuan = terpilih->geometry();
    animasiSegmen->stop();
    if (indikatorMetode->geometry() != tujuan) {
        animasiSegmen->setStartValue(indikatorMetode->geometry());
        animasiSegmen->setEndValue(tujuan);
        animasiSegmen->start();
    } else {
        indikatorMetode->setGeometry(tujuan);
    }
}

void MainWindow::aturPanelPerhitungan(bool buka) {
    if (!kartuPerhitungan || !pemisahUtama || !btnPanelPerhitungan) return;
    if (animasiPanelPerhitungan) animasiPanelPerhitungan->stop();

    perhitunganTerbuka = buka;
    btnPanelPerhitungan->setText(buka ? "Sembunyikan perhitungan" : "Tampilkan perhitungan");
    btnPanelPerhitungan->setToolTip(
        buka ? "Tutup rincian agar tabel mendapat lebih banyak ruang."
             : "Buka rincian keanggotaan, aturan, dan hasil.");

    const int tinggiTersedia = pemisahUtama->height();
    const int tinggiPanel = min(260, max(220, tinggiTersedia / 3));
    if (buka) {
        kartuRingkasan->hide();
        kartuPerhitungan->setMinimumHeight(0);
        kartuPerhitungan->setMaximumHeight(0);
        kartuPerhitungan->show();
        pemisahUtama->setSizes(
            {max(0, tinggiTersedia - tinggiPanel), tinggiPanel});
        animasiPanelPerhitungan->setStartValue(0);
        animasiPanelPerhitungan->setEndValue(tinggiPanel);
    } else {
        const int tinggiAwal = kartuPerhitungan->height();
        kartuPerhitungan->setMaximumHeight(tinggiAwal);
        animasiPanelPerhitungan->setStartValue(tinggiAwal);
        animasiPanelPerhitungan->setEndValue(0);
        kartuRingkasan->show();
    }
    animasiPanelPerhitungan->start();
}

void MainWindow::gantiTema() {
    const Tema::Mode berikutnya = Tema::modeAktif() == Tema::Mode::Sistem ? Tema::Mode::Terang
                                  : Tema::modeAktif() == Tema::Mode::Terang ? Tema::Mode::Gelap
                                                                            : Tema::Mode::Sistem;
    sedangGantiTema = true;
    Tema::terapkan(*qApp, berikutnya);
    perbaruiGayaTema();
    sedangGantiTema = false;
}

void MainWindow::perbaruiGayaTema() {
    btnTema->setText(labelModeTema(Tema::modeAktif()));
    QTextCharFormat biasa;
    biasa.setForeground(Tema::token().teks);
    QCalendarWidget *kal = dateDeadline->calendarWidget();
    kal->setWeekdayTextFormat(Qt::Saturday, biasa);
    kal->setWeekdayTextFormat(Qt::Sunday, biasa);
    segarkan();
}

bool MainWindow::konfirmasi(const QString &judul, const QString &pertanyaan,
                            const QString &info, const QString &labelYa) {
    QMessageBox kotak(QMessageBox::Question, judul, pertanyaan, QMessageBox::NoButton, this);
    kotak.setInformativeText(info);
    QPushButton *ya = kotak.addButton(labelYa, QMessageBox::DestructiveRole);
    QPushButton *batal = kotak.addButton("Batal", QMessageBox::RejectRole);
    for (QPushButton *b : {ya, batal})
        b->setMinimumWidth(max(96, b->fontMetrics().horizontalAdvance(b->text()) + 56));
    kotak.setDefaultButton(batal);
    kotak.setEscapeButton(batal);
    kotak.exec();
    return kotak.clickedButton() == ya;
}

void MainWindow::tampilkanGalat(const QString &pesan) {
    if (timerGalat) timerGalat->stop();
    if (pesan.isEmpty()) {
        lblGalat->clear();
        lblGalat->hide();
    } else {
        lblGalat->setText(pesan);
        aturPosisiGalat();
        lblGalat->show();
        lblGalat->raise();
        timerGalat->start(3000);
    }
    txtNama->setProperty("galat", !pesan.isEmpty());
    txtNama->setAccessibleDescription(pesan);
    txtNama->style()->unpolish(txtNama);
    txtNama->style()->polish(txtNama);
}

QTableWidget *MainWindow::tabelAktif() const {
    return tabDaftar->currentIndex() == 0 ? tabel : tabelSelesai;
}

int MainWindow::indeksTerpilih() const {
    const int baris = tabelAktif()->currentRow();
    const QVector<int> &indeks = tabDaftar->currentIndex() == 0 ? indeksAktif : indeksSelesai;
    return baris >= 0 && baris < indeks.size() ? indeks[baris] : -1;
}

void MainWindow::perbaruiTombol() {
    const bool ada = !daftar.isEmpty();
    btnKosong->setEnabled(ada);
    btnKosong->setToolTip(ada ? QString() : "Belum ada tugas untuk dihapus.");
    const bool aktif = tabDaftar->currentIndex() == 0;
    const bool terpilih = indeksTerpilih() >= 0;
    btnTandaiSelesai->setVisible(aktif);
    btnAktifkanKembali->setVisible(!aktif);
    btnTandaiSelesai->setEnabled(aktif && terpilih && indeksEdit < 0);
    btnAktifkanKembali->setEnabled(!aktif && terpilih && indeksEdit < 0);
    btnHapus->setEnabled(terpilih);
    btnHapus->setToolTip(terpilih ? QString() : "Pilih tugas di tabel dulu.");
}

void MainWindow::setModeEdit(bool aktif) {
    tampilkanGalat(QString());
    if (aktif) {
        lblJudulInput->setText("Ubah tugas");
        btnAksi->setText("Simpan perubahan");
        btnBatal->setVisible(true);
    } else {
        lblJudulInput->setText("Tugas baru");
        btnAksi->setText("Tambah tugas");
        btnBatal->setVisible(false);
        indeksEdit = -1;
        txtNama->clear();
        dateDeadline->setDate(QDate::currentDate().addDays(3));
        spinKesulitan->setValue(5);
    }
    perbaruiTombol();
}

void MainWindow::tambahAtauSimpan() {
    const QString nama = txtNama->text().trimmed();
    if (nama.isEmpty()) {
        tampilkanGalat("Nama tugas tidak boleh kosong.");
        txtNama->setFocus();
        return;
    }

    const Tugas target{nama, dateDeadline->date(), spinKesulitan->value(), false};
    if (indeksEdit >= 0 && indeksEdit < daftar.size()) {
        daftar[indeksEdit] = target;
        setModeEdit(false);
    } else {
        daftar.append(target);
        txtNama->clear();
        dateDeadline->setDate(QDate::currentDate().addDays(3));
        spinKesulitan->setValue(5);
    }
    simpan();
    segarkan(&target);
    txtNama->setFocus();
}

void MainWindow::batalEdit() { setModeEdit(false); }

void MainWindow::mulaiEdit(int baris, int /*kolom*/) {
    if (baris < 0 || baris >= indeksAktif.size()) return;
    const int indeks = indeksAktif[baris];
    const Tugas &t = daftar[indeks];
    txtNama->setText(t.nama);
    dateDeadline->setDate(t.deadline);
    spinKesulitan->setValue(t.kesulitan);
    indeksEdit = indeks;
    setModeEdit(true);
    txtNama->setFocus();
}

void MainWindow::hapusTerpilih() {
    const int indeks = indeksTerpilih();
    if (indeks < 0) return;
    if (!konfirmasi("Hapus tugas", "Hapus \"" + daftar[indeks].nama + "\"?",
                    "Tugas ini dihapus dari daftar.", "Hapus tugas"))
        return;
    if (indeksEdit == indeks) setModeEdit(false);
    else if (indeksEdit > indeks) --indeksEdit;
    daftar.removeAt(indeks);
    indeksAktif.clear();
    indeksSelesai.clear();
    tabel->setCurrentCell(-1, -1);
    tabelSelesai->setCurrentCell(-1, -1);
    simpan();
    segarkan();
}

void MainWindow::tandaiSelesai() {
    const int indeks = indeksTerpilih();
    if (indeks < 0 || daftar[indeks].selesai || indeksEdit >= 0) return;
    daftar[indeks].selesai = true;
    const Tugas target = daftar[indeks];
    simpan();
    segarkan(&target, true);
}

void MainWindow::aktifkanKembali() {
    const int indeks = indeksTerpilih();
    if (indeks < 0 || !daftar[indeks].selesai || indeksEdit >= 0) return;
    daftar[indeks].selesai = false;
    const Tugas target = daftar[indeks];
    simpan();
    segarkan(&target);
}

void MainWindow::kosongkan() {
    if (daftar.isEmpty()) return;
    if (!konfirmasi("Hapus semua tugas",
                    QString("Hapus %1 tugas dari daftar?").arg(daftar.size()),
                    "Semua tugas dihapus dan tidak bisa dikembalikan.", "Hapus semua tugas"))
        return;
    daftar.clear();
    indeksAktif.clear();
    indeksSelesai.clear();
    tabel->setCurrentCell(-1, -1);
    tabelSelesai->setCurrentCell(-1, -1);
    setModeEdit(false);
    simpan();
    segarkan();
}

void MainWindow::muatDataUji() {
    if (!daftar.isEmpty()
        && !konfirmasi("Muat data uji", "Ganti seluruh daftar dengan data uji?",
                       QString("%1 tugas yang ada sekarang dihapus.").arg(daftar.size()),
                       "Ganti daftar"))
        return;
    const QDate t = QDate::currentDate();
    daftar = {{"Resume Jurnal Mingguan", t.addDays(2), 2},
              {"Tubes Kecerdasan Buatan", t.addDays(7), 9},
              {"Laporan Praktikum Basis Data", t.addDays(3), 7},
              {"Kuis Online Kewarganegaraan", t.addDays(10), 2},
              {"Tugas Lewat Tenggat", t.addDays(-1), 8}};
    setModeEdit(false);
    const Tugas target = daftar.front();
    simpan();
    segarkan(&target);
}

void MainWindow::gantiMetode(int id) {
    metode = static_cast<Metode>(id);
    segarkan();
}

void MainWindow::barisDipilih(int baris) {
    Q_UNUSED(baris);
    tampilkanJejak(indeksTerpilih());
    perbaruiTombol();
}

void MainWindow::segarkan(const Tugas *pilihTugas, bool pilihSelesai) {
    const Token &k = Tema::token();
    const QDate hariIni = QDate::currentDate();
    auto sisa = [&](const Tugas &t) { return static_cast<int>(hariIni.daysTo(t.deadline)); };
    auto tugasSama = [](const Tugas &a, const Tugas &b) {
        return a.nama == b.nama && a.deadline == b.deadline
            && a.kesulitan == b.kesulitan && a.selesai == b.selesai;
    };

    Tugas target{};
    bool adaTarget = pilihTugas != nullptr;
    bool targetSelesai = pilihSelesai;
    if (pilihTugas) {
        target = *pilihTugas;
    } else {
        const int indeksLama = indeksTerpilih();
        if (indeksLama >= 0) {
            target = daftar[indeksLama];
            targetSelesai = target.selesai;
            adaTarget = true;
        }
    }

    QVector<Tugas> urutanAktifSebelum;
    for (const Tugas &t : daftar)
        if (!t.selesai) urutanAktifSebelum.append(t);

    if (animasiSkor) animasiSkor->stop();
    if (animasiSorot) animasiSorot->stop();
    tabelSorot = nullptr;
    barisSorot = -1;

    stable_sort(daftar.begin(), daftar.end(), [&](const Tugas &a, const Tugas &b) {
        if (a.selesai != b.selesai) return !a.selesai;
        if (a.selesai) return false;
        return lebihPrioritas(evaluasi(sisa(a), a.kesulitan, metode).skor, sisa(a), a.kesulitan,
                              evaluasi(sisa(b), b.kesulitan, metode).skor, sisa(b), b.kesulitan);
    });

    indeksAktif.clear();
    indeksSelesai.clear();
    for (int i = 0; i < daftar.size(); ++i)
        (daftar[i].selesai ? indeksSelesai : indeksAktif).append(i);
    perbaruiRingkasan();
    bool urutanBerubah = urutanAktifSebelum.size() != indeksAktif.size();
    for (int i = 0; !urutanBerubah && i < indeksAktif.size(); ++i)
        urutanBerubah = !tugasSama(urutanAktifSebelum[i], daftar[indeksAktif[i]]);

    auto isiTabel = [&](QTableWidget *tabelTujuan, const QVector<int> &indeks, bool selesai) {
        const QSignalBlocker blocker(tabelTujuan);
        tabelTujuan->setRowCount(0);
        tabelTujuan->setRowCount(indeks.size());
        for (int baris = 0; baris < indeks.size(); ++baris) {
            const Tugas &t = daftar[indeks[baris]];
            const Hasil h = selesai ? Hasil{} : evaluasi(sisa(t), t.kesulitan, metode);
            const int hari = sisa(t);

            const QStringList sel{QString::number(baris + 1),
                                  t.nama,
                                  tanggal(t.deadline),
                                  teksSisa(hari),
                                  QString::number(t.kesulitan),
                                  selesai ? QString("-") : angka(h.skor),
                                  selesai ? QString("Selesai")
                                          : QString(kLabel[static_cast<int>(h.label)])};
            for (int c = 0; c < sel.size(); ++c) {
                auto *item = new QTableWidgetItem(sel[c]);
                if (c == 0 || c == 2 || c == 4) item->setForeground(k.teksSekunder);
                item->setData(kRoleSorot, 0.0);
                tabelTujuan->setItem(baris, c, item);
            }
            tabelTujuan->item(baris, 1)->setToolTip(t.nama);
            if (!selesai && hari < 0) tabelTujuan->item(baris, 3)->setForeground(k.bahaya);
            tabelTujuan->item(baris, kKolSkor)->setData(Qt::UserRole, h.skor);
            tabelTujuan->item(baris, kKolLabel)->setData(
                Qt::UserRole, selesai ? -1 : static_cast<int>(h.label));
        }
    };

    isiTabel(tabel, indeksAktif, false);
    isiTabel(tabelSelesai, indeksSelesai, true);
    tumpukan->setCurrentIndex(indeksAktif.isEmpty() ? 0 : 1);
    tumpukanSelesai->setCurrentIndex(indeksSelesai.isEmpty() ? 0 : 1);

    const int tabTujuan = adaTarget ? (targetSelesai ? 1 : 0) : tabDaftar->currentIndex();
    tabDaftar->setCurrentIndex(tabTujuan);
    const QVector<int> &indeksTujuan = tabTujuan == 0 ? indeksAktif : indeksSelesai;
    QTableWidget *tabelTujuan = tabelAktif();
    int barisTujuan = -1;
    if (adaTarget) {
        for (int baris = 0; baris < indeksTujuan.size(); ++baris)
            if (tugasSama(daftar[indeksTujuan[baris]], target)) barisTujuan = baris;
    }
    if (barisTujuan < 0 && !indeksTujuan.isEmpty()) barisTujuan = 0;
    tabelTujuan->clearSelection();
    if (barisTujuan >= 0) {
        tabelTujuan->selectRow(barisTujuan);
        tabelTujuan->scrollToItem(tabelTujuan->item(barisTujuan, 0),
                                  QAbstractItemView::PositionAtCenter);
        tampilkanJejak(indeksTujuan[barisTujuan]);
    } else {
        tabelTujuan->setCurrentCell(-1, -1);
        tampilkanJejak(-1);
    }

    if (urutanBerubah && !indeksAktif.isEmpty()) {
        animasiSkor->start();
    } else {
        static_cast<BarisDelegate *>(tabel->itemDelegate())->setKemajuanSkor(1.0);
        tabel->viewport()->update();
    }

    if (pilihTugas && barisTujuan >= 0) {
        tabelSorot = tabelTujuan;
        barisSorot = barisTujuan;
        for (int kolom = 0; kolom < tabelSorot->columnCount(); ++kolom)
            if (QTableWidgetItem *item = tabelSorot->item(barisSorot, kolom))
                item->setData(kRoleSorot, 1.0);
        animasiSorot->start();
    }
    perbaruiTombol();
}

void MainWindow::perbaruiRingkasan() {
    lblJumlahAktif->setText(QString::number(indeksAktif.size()));

    int jumlahPrioritasTinggi = 0;
    int indeksTenggatTerdekat = -1;
    const QDate hariIni = QDate::currentDate();
    for (int indeks : indeksAktif) {
        const Tugas &t = daftar[indeks];
        const int sisaHari = static_cast<int>(hariIni.daysTo(t.deadline));
        if (evaluasi(sisaHari, t.kesulitan, metode).label == Label::Tinggi)
            ++jumlahPrioritasTinggi;
        if (indeksTenggatTerdekat < 0
            || t.deadline < daftar[indeksTenggatTerdekat].deadline)
            indeksTenggatTerdekat = indeks;
    }

    lblJumlahPrioritasTinggi->setText(QString::number(jumlahPrioritasTinggi));
    if (indeksTenggatTerdekat < 0) {
        lblTenggatTerdekat->setText("Belum ada");
        return;
    }

    const QDate deadline = daftar[indeksTenggatTerdekat].deadline;
    const int sisaHari = static_cast<int>(hariIni.daysTo(deadline));
    lblTenggatTerdekat->setText(QString("%1\n%2").arg(tanggal(deadline), teksSisa(sisaHari)));
}

void MainWindow::tampilkanJejak(int baris) {
    const Token &k = Tema::token();
    if (baris < 0 || baris >= daftar.size()) {
        grafikKeanggotaan->setInput(0, 1);
        const QString kosong = QString("<p style='color:%1; font-size:13px;'>"
                                       "Pilih tugas di tabel untuk melihat cara skornya dihitung.</p>")
                                   .arg(k.teksRedup.name());
        txtKeanggotaan->setHtml(kosong);
        txtAturan->setHtml(kosong);
        txtHasil->setHtml(kosong);
        return;
    }
    const Tugas &t = daftar[baris];
    const int hari = static_cast<int>(QDate::currentDate().daysTo(t.deadline));
    grafikKeanggotaan->setInput(hari, t.kesulitan);
    if (t.selesai) {
        const QString selesaiHtml = QString("<p style='color:%1; font-size:13px;'>"
                                            "Tugas ini selesai dan tidak disertakan dalam perhitungan prioritas aktif.</p>")
                                        .arg(k.teksSekunder.name());
        txtKeanggotaan->setHtml(selesaiHtml);
        txtAturan->setHtml(selesaiHtml);
        txtHasil->setHtml(selesaiHtml);
        return;
    }
    const Hasil h = evaluasi(hari, t.kesulitan, metode);
    txtKeanggotaan->setHtml(htmlKeanggotaan(h));
    txtAturan->setHtml(htmlAturan(h));
    txtHasil->setHtml(htmlHasil(t, hari, h));
}

QString MainWindow::pathData() const {
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dir);
    return dir + "/tugas.json";
}

void MainWindow::muat() {
    QFile f(pathData());
    if (!f.exists()) return;
    QJsonParseError err{};
    QJsonDocument doc;
    if (f.open(QIODevice::ReadOnly))
        doc = QJsonDocument::fromJson(f.readAll(), &err);
    if (!doc.isArray()) {
        QFile::copy(f.fileName(), f.fileName() + ".rusak");
        QMessageBox::warning(this, "Data tugas",
                             "Data tugas tidak bisa dibaca, jadi daftar dimulai dari kosong. "
                             "Salinan file lama ada di " + f.fileName() + ".rusak");
        return;
    }
    for (const QJsonValue &v : doc.array()) {
        const QJsonObject o = v.toObject();
        const Tugas t{o["nama"].toString(),
                      QDate::fromString(o["deadline"].toString(), Qt::ISODate),
                      o["kesulitan"].toInt(),
                      o["selesai"].toBool(false)};
        if (!t.nama.isEmpty() && t.deadline.isValid())
            daftar.append(t);
    }
}

void MainWindow::simpan() {
    QJsonArray arr;
    for (const Tugas &t : daftar)
        arr.append(QJsonObject{{"nama", t.nama},
                               {"deadline", t.deadline.toString(Qt::ISODate)},
                               {"kesulitan", t.kesulitan},
                               {"selesai", t.selesai}});
    QSaveFile f(pathData());
    const QByteArray data = QJsonDocument(arr).toJson();
    if (!f.open(QIODevice::WriteOnly) || f.write(data) != data.size() || !f.commit())
        QMessageBox::warning(this, "Data tugas",
                             "Tugas tidak tersimpan: " + f.errorString()
                                 + ". Periksa ruang penyimpanan, lalu coba lagi.");
}