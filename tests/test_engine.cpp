#include "../FuzzyEngine.h"
#include <cmath>
#include <cstdio>

using namespace std;

int gagal = 0;
#define CEK(x) do { if (!(x)) { printf("GAGAL baris %d: %s\n", __LINE__, #x); } } while (0)

bool dekat(double a, double b) { return fabs(a - b) < 0.005; }

// Pasangan input bersebelahan yang urutannya terbalik.
int pelanggaran(Metode m) {
    int n = 0;
    for (int d = 0; d <= 14; ++d)
        for (int k = 1; k <= 10; ++k) {
            const double s = evaluasi(d, k, m).skor;
            if (d < 14 && evaluasi(d + 1, k, m).skor > s + 1e-9) ++n;  // makin longgar, skor naik
            if (k < 10 && evaluasi(d, k + 1, m).skor < s - 1e-9) ++n;  // makin sulit, skor turun
        }
    return n;
}

int main() {
    struct Kasus { int hari, sulit; double mamdani, productSum; };
    const Kasus kasus[] = {{-1, 8, 82.02, 82.02}, {3, 7, 69.88, 77.74}, {7, 9, 66.64, 70.38},
                           {2, 2, 50.00, 50.00},  {10, 2, 17.98, 17.98}};
    for (const Kasus &c : kasus) {
        CEK(dekat(evaluasi(c.hari, c.sulit).skor, c.mamdani));
        CEK(dekat(evaluasi(c.hari, c.sulit, Metode::ProductSum).skor, c.productSum));
    }
    CEK(evaluasi(3, 7).label == Label::Sedang);  // 69.88, ambang Tinggi = 70
    CEK(evaluasi(-1, 8).label == Label::Tinggi);
    CEK(evaluasi(10, 2).label == Label::Rendah);

    const Hasil grafik = evaluasi(3, 7);
    CEK(dekat(derajatDeadline(3)[0], grafik.muDeadline[0]));
    CEK(dekat(derajatDeadline(3)[1], grafik.muDeadline[1]));
    CEK(dekat(derajatKesulitan(7)[1], grafik.muKesulitan[1]));
    CEK(derajatDeadline(-1)[0] == derajatDeadline(0)[0]);
    CEK(derajatKesulitan(11)[2] == derajatKesulitan(10)[2]);

    // Clamping
    CEK(evaluasi(-7, 8).skor == evaluasi(0, 8).skor);
    CEK(evaluasi(60, 8).skor == evaluasi(14, 8).skor);

    // Seri diputus oleh sisa hari, lalu kesulitan
    CEK(lebihPrioritas(50, 0, 2, 50, 2, 2));
    CEK(lebihPrioritas(50, 2, 3, 50, 2, 1));

    CEK(pelanggaran(Metode::Mamdani) == 23);    // keterbatasan yang diketahui
    CEK(pelanggaran(Metode::ProductSum) == 0);

    printf(gagal ? "%d test gagal\n" : "Semua test lulus\n", gagal);
    return gagal != 0;
}
