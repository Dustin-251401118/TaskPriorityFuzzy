#include "FuzzyEngine.h"
#include <algorithm>
#include <cmath>

using namespace std;

namespace {

// Trapesium (a, b, c, d). Segitiga = trapesium dengan b == c.
double trapesium(double x, double a, double b, double c, double d) {
    if (x >= b && x <= c) return 1.0;
    if (x <= a || x >= d) return 0.0;
    return x < b ? (x - a) / (b - a) : (d - x) / (d - c);
}

struct Aturan { int deadline; int kesulitan; Label keluaran; };

constexpr array<Aturan, 9> kAturan{{
    {0, 2, Label::Tinggi}, {0, 1, Label::Tinggi}, {0, 0, Label::Sedang},  // R1-R3
    {1, 2, Label::Tinggi}, {1, 1, Label::Sedang}, {1, 0, Label::Rendah},  // R4-R6
    {2, 2, Label::Sedang}, {2, 1, Label::Rendah}, {2, 0, Label::Rendah},  // R7-R9
}};

}  // namespace

array<double, 3> derajatDeadline(double sisaHari) {
    const double x = clamp(sisaHari, 0.0, 14.0);
    return {trapesium(x, 0, 0, 2, 4),
            trapesium(x, 2, 5, 5, 8),
            trapesium(x, 6, 9, 14, 14)};
}

array<double, 3> derajatKesulitan(double kesulitan) {
    const double y = clamp(kesulitan, 1.0, 10.0);
    return {trapesium(y, 1, 1, 3, 5),
            trapesium(y, 3, 5.5, 5.5, 8),
            trapesium(y, 6, 8, 10, 10)};
}

Hasil evaluasi(int sisaHari, int kesulitan, Metode metode) {
    Hasil h{};
    h.muDeadline = derajatDeadline(sisaHari);
    h.muKesulitan = derajatKesulitan(kesulitan);

    for (size_t i = 0; i < kAturan.size(); ++i) {
        const Aturan &r = kAturan[i];
        h.alpha[i] = min(h.muDeadline[r.deadline], h.muKesulitan[r.kesulitan]);
        double &w = h.bobot[static_cast<int>(r.keluaran)];
        w = metode == Metode::Mamdani ? max(w, h.alpha[i]) : w + h.alpha[i];
    }

    // Integrasi titik tengah: 1000 interval selebar 0.1 pada [0, 100].
    constexpr double dz = 0.1;
    for (int n = 0; n < 1000; ++n) {
        const double z = (n + 0.5) * dz;
        const array<double, 3> set{trapesium(z, 0, 0, 25, 45),
                                        trapesium(z, 30, 50, 50, 70),
                                        trapesium(z, 55, 75, 100, 100)};
        double mu = 0.0;
        for (int i = 0; i < 3; ++i) {
            mu = metode == Metode::Mamdani
                     ? max(mu, min(h.bobot[i], set[i]))
                     : mu + h.bobot[i] * set[i];
        }
        h.momen += z * mu * dz;
        h.luas += mu * dz;
    }

    // Setiap input mengaktifkan minimal satu aturan, jadi luas > 0.
    h.skor = h.momen / h.luas;
    h.label = h.skor >= 70.0 ? Label::Tinggi
            : h.skor >= 40.0 ? Label::Sedang
                             : Label::Rendah;
    return h;
}

bool lebihPrioritas(double skorA, int hariA, int sulitA,
                    double skorB, int hariB, int sulitB) {
    // Skor dibandingkan sampai 2 desimal, sama dengan yang tampil di tabel.
    const long a = lround(skorA * 100), b = lround(skorB * 100);
    if (a != b) return a > b;
    if (hariA != hariB) return hariA < hariB;
    return sulitA > sulitB;
}
