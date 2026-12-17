#pragma once
#include <QDate>
#include <QMainWindow>
#include <QString>
#include <QVector>
#include "FuzzyEngine.h"

class QButtonGroup;
class QDateEdit;
class QEvent;
class QFrame;
class QLabel;
class QLineEdit;
class QPropertyAnimation;
class QResizeEvent;
class QPushButton;
class QSpinBox;
class QStackedWidget;
class QSplitter;
class QTableWidget;
class QTabWidget;
class QTimer;
class QVariantAnimation;
class GrafikKeanggotaan;
class TeksJejak;

struct Tugas {
    QString nama;
    QDate deadline;
    int kesulitan;
    bool selesai = false;
};

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

protected:
    void changeEvent(QEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private slots:
    void tambahAtauSimpan();
    void batalEdit();
    void hapusTerpilih();
    void tandaiSelesai();
    void aktifkanKembali();
    void kosongkan();
    void muatDataUji();
    void gantiMetode(int id);
    void gantiTema();
    void barisDipilih(int baris);
    void mulaiEdit(int baris, int kolom);

private:
    void segarkan(const Tugas *pilihTugas = nullptr, bool pilihSelesai = false);
    void perbaruiRingkasan();
    void tampilkanJejak(int indeksTugas);
    void aturPanelPerhitungan(bool buka);
    void perbaruiIndikatorMetode();
    void perbaruiGayaTema();
    void aturPosisiGalat();
    int indeksTerpilih() const;
    QTableWidget *tabelAktif() const;
    void perbaruiTombol();
    void tampilkanGalat(const QString &pesan);
    void muat();
    void simpan();
    void setModeEdit(bool aktif);
    bool konfirmasi(const QString &judul, const QString &pertanyaan,
                    const QString &info, const QString &labelYa);
    QString pathData() const;

    QVector<Tugas> daftar;
    int indeksEdit = -1;
    Metode metode = Metode::Mamdani;
    bool sedangGantiTema = false;

    QLabel *lblJudulInput;
    QLabel *lblGalat;
    QTimer *timerGalat = nullptr;
    QLabel *lblJumlahAktif = nullptr;
    QLabel *lblJumlahPrioritasTinggi = nullptr;
    QLabel *lblTenggatTerdekat = nullptr;
    QLineEdit *txtNama;
    QDateEdit *dateDeadline;
    QSpinBox *spinKesulitan;
    QPushButton *btnAksi;
    QPushButton *btnBatal;
    QPushButton *btnTema;
    QPropertyAnimation *animasiSegmen = nullptr;
    QVariantAnimation *animasiSkor = nullptr;
    QVariantAnimation *animasiSorot = nullptr;
    QFrame *indikatorMetode = nullptr;
    QTableWidget *tabelSorot = nullptr;
    int barisSorot = -1;
    QButtonGroup *grupMetode = nullptr;
    QTabWidget *tabDaftar;
    QStackedWidget *tumpukan;
    QTableWidget *tabel;
    QStackedWidget *tumpukanSelesai;
    QTableWidget *tabelSelesai;
    QVector<int> indeksAktif;
    QVector<int> indeksSelesai;
    QPushButton *btnTandaiSelesai;
    QPushButton *btnAktifkanKembali;
    QPushButton *btnHapus;
    QPushButton *btnKosong;
    QPushButton *btnUji;

    QFrame *kartuRingkasan = nullptr;
    QPushButton *btnPanelPerhitungan = nullptr;
    QFrame *kartuPerhitungan = nullptr;
    QSplitter *pemisahUtama = nullptr;
    QPropertyAnimation *animasiPanelPerhitungan = nullptr;
    bool perhitunganTerbuka = false;
    QTabWidget *tabPerhitungan;
    GrafikKeanggotaan *grafikKeanggotaan;
    TeksJejak *txtKeanggotaan;
    TeksJejak *txtAturan;
    TeksJejak *txtHasil;
};