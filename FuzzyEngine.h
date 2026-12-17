#pragma once
#include <array>


enum class Metode { Mamdani, ProductSum };
enum class Label { Rendah, Sedang, Tinggi };

struct Hasil {
    std::array<double, 3> muDeadline;   // Mendesak, Sedang, Lama
    std::array<double, 3> muKesulitan;  // Mudah, Sedang, Sulit
    std::array<double, 9> alpha;        // R1..R9
    std::array<double, 3> bobot;        // Rendah, Sedang, Tinggi
    double momen;  // integral z * mu(z)
    double luas;   // integral mu(z)
    double skor;
    Label label;
};

Hasil evaluasi(int sisaHari, int kesulitan, Metode metode = Metode::Mamdani);

// Derajat keanggotaan dalam urutan Mendesak/Sedang/Lama dan Mudah/Sedang/Sulit.
std::array<double, 3> derajatDeadline(double sisaHari);
std::array<double, 3> derajatKesulitan(double kesulitan);

// true jika tugas A harus berada di atas tugas B.
bool lebihPrioritas(double skorA, int hariA, int sulitA,
                    double skorB, int hariB, int sulitB);
