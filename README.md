**TaskPriorityFuzzy**  
Aplikasi desktop **Penentu Prioritas Tugas Mahasiswa** berbasis **Fuzzy Logic Mamdani** yang dibangun menggunakan C++17 dan Qt Widgets.  
- **Mata Kuliah:** Kecerdasan Buatan (ILK3107) — Program Studi S1 Ilmu Komputer, Universitas Sumatera Utara  
- **Pendekatan AI:** Fuzzy Inference System (FIS) Mamdani (dengan metode *Product-Sum* sebagai pembanding)  
**1. Fitur Utama**  
- **Input Tugas Dinamis:** Memasukkan nama tugas, tanggal tenggat (*deadline* berbasis `QDateEdit`), serta tingkat kesulitan skala `1–10`. Sisa hari dihitung otomatis terhadap tanggal hari ini dan diperbarui secara berkala.  
- **Inferensi Fuzzy Mamdani & Pembanding:** Menghitung skor prioritas pada rentang `0–100` dengan 9 aturan *IF-THEN* dan defuzzifikasi *centroid* (1.000 interval titik tengah), dilengkapi pemilih cepat antara metode **Mamdani** dan **Product-Sum**.  
- **Daftar Terurut Otomatis:** Mengurutkan tugas dari prioritas tertinggi ke terendah beserta pemutus seri (*tie-breaker*: sisa hari lebih dekat, lalu tingkat kesulitan lebih tinggi).  
- **Ringkasan Tugas:** Menampilkan jumlah tugas aktif, jumlah prioritas tinggi menurut metode fuzzy terpilih, dan tenggat terdekat; tugas selesai tidak dihitung. Ringkasan disembunyikan saat panel perhitungan dibuka.  
- **Panel Transparansi AI (*Explainable AI*):** Menampilkan grafik fungsi keanggotaan sisa hari dan kesulitan berdampingan dengan penanda input, nilai derajat keanggotaan (\mu), daftar aturan aktif beserta nilai \alpha-predikat, hasil agregasi, dan perhitungan *centroid* untuk setiap tugas yang dipilih. Panel perhitungan selebar area utama di bawah form dan tabel, tertutup saat aplikasi dibuka, dan dapat ditampilkan atau disembunyikan melalui tombol **Tampilkan perhitungan**.  
- **Manajemen & Persistensi Data:** Mendukung ubah tugas (*double-click* atau Enter pada baris tabel), hapus tugas (tombol Delete pada baris tabel), tandai selesai dengan penyimpanan di tab riwayat (tanpa ikut peringkat aktif), pulihkan tugas ke daftar aktif, muat 5 skenario data uji dalam satu klik, serta penyimpanan otomatis ke `tugas.json` (direktori `AppDataLocation`). Tugas baru atau yang baru diubah otomatis dipilih dan digulir ke tampilan.  
- **Antarmuka Adaptif:** Desain mengikuti tema sistem operasi (terang/gelap), memakai aksen monokrom (hitam pada tema terang dan putih/abu pada tema gelap) serta warna merah/kuning khusus lencana status prioritas. Pesan nama kosong muncul sebagai toast non-modal dekat kolom nama selama 3 detik, tanpa mengubah tata letak, dan langsung hilang saat pengguna mulai mengetik. Ikon daftar tugas Lucide `list-checks` tampil sebagai identitas aplikasi. Animasi singkat pada bilah skor, pemilih metode, panel perhitungan, dan tugas baru berjalan otomatis.  
**2. Struktur Proyek**  
```  
TaskPriorityFuzzy/  
 ├── TaskPriorityFuzzy.pro       # Konfigurasi proyek qmake (C++17 + Qt Widgets + Qt SVG)  
 ├── resources.qrc               # Registrasi ikon aplikasi ke Qt Resource  
 ├── assets/  
 │   ├── task-priority.svg       # Ikon aplikasi dari Lucide (list-checks)  
 │   └── LUCIDE-LICENSE.txt      # Sumber dan lisensi ikon  
 ├── main.cpp                    # Entry point aplikasi dan inisialisasi tema  
 ├── FuzzyEngine.h               # Deklarasi struktur hasil dan fungsi mesin inferensi  
 ├── FuzzyEngine.cpp             # Implementasi fuzzifikasi, 9 aturan, agregasi, & centroid  
 ├── MainWindow.h                # Deklarasi antarmuka utama dan slot interaksi  
 ├── MainWindow.cpp              # Implementasi tabel terurut, panel jejak AI, & JSON I/O  
 ├── Theme.h                     # Token warna semantik dan konfigurasi tipografi  
 ├── Theme.cpp                   # Stylesheet tema terang dan gelap  
 ├── tests/  
 │   └── test_engine.cpp         # Pengujian otomatis mesin inferensi tanpa dependensi Qt  
 └── README.md                   # Dokumentasi proyek dan panduan pengujian  
   
```  

Ikon `list-checks` diambil dari [Lucide](https://github.com/lucide-icons/lucide) dan berlisensi ISC; atribusi serta lisensi disertakan di `assets/LUCIDE-LICENSE.txt`.
**3. Petunjuk Kompilasi & Menjalankan Aplikasi**  
**Prasyarat**  
- Kompiler C++17 (`GCC 9+`, `Clang`, atau `MSVC 2019+`)  
- Qt Framework (`Qt 5.15+` atau `Qt 6.x`) dengan modul `Widgets` dan `Svg`  
**Opsi A: Menggunakan Qt Creator (Windows / Linux / macOS)**  
1. Buka aplikasi **Qt Creator**.  
2. Pilih menu **File**\rightarrow**Open File or Project...**, lalu pilih berkas `TaskPriorityFuzzy.pro`.  
3. Pilih kit desktop yang tersedia (misalnya *Desktop Qt 5.15.2* atau *Desktop Qt 6.x*), lalu klik **Configure Project**.  
4. Tekan **`Ctrl + R`** (atau klik ikon **Run**) untuk mengompilasi dan menjalankan aplikasi.  
**Opsi B: Menggunakan Terminal / Command Line (Linux)**  
```  
qmake TaskPriorityFuzzy.pro  
 make -j$(nproc)  
 ./TaskPriorityFuzzy  
   
```  
*(Opsional: Untuk memaksa tampilan tema terang atau gelap lewat terminal, jalankan dengan `PRIORITAS_TEMA=gelap ./TaskPriorityFuzzy` atau `PRIORITAS_TEMA=terang ./TaskPriorityFuzzy`.)*  
**Opsi C: Menjalankan Pengujian Otomatis Mesin AI (Tanpa Qt)**  
Modul `FuzzyEngine` ditulis dalam C++17 standar tanpa ketergantungan header Qt sehingga dapat diuji langsung melalui terminal:  
```  
g++ -std=c++17 tests/test_engine.cpp FuzzyEngine.cpp -o test_engine  
 ./test_engine  
   
```  
Keluaran yang diharapkan:  
```  
Semua test lulus  
   
```  
  
---  
**4. Spesifikasi Model Fuzzy Logic**  
**A. Fungsi Keanggotaan Input & Output**  
Nilai masukan sisa hari dibatasi (*clamped*) pada rentang \[0, 14\] dan tingkat kesulitan pada rentang \[1, 10\].  
  
|  |  |  |  |  
| - | - | - | - |  
| **Variabel** |  **Himpunan Linguistik** |  **Bentuk Kurva** |  **Parameter Titik (a, b, c, d)** |  
| **Sisa Hari**\[0, 14\] |  Mendesak |  Trapesium |  (0,\ 0,\ 2,\ 4) |  
|   |  Sedang |  Segitiga |  (2,\ 5,\ 8) |  
|   |  Lama |  Trapesium |  (6,\ 9,\ 14,\ 14) |  
| **Kesulitan**\[1, 10\] |  Mudah |  Trapesium |  (1,\ 1,\ 3,\ 5) |  
|   |  Sedang |  Segitiga |  (3,\ 5.5,\ 8) |  
|   |  Sulit |  Trapesium |  (6,\ 8,\ 10,\ 10) |  
| **Skor Output**\[0, 100\] |  Rendah |  Trapesium |  (0,\ 0,\ 25,\ 45) |  
|   |  Sedang |  Segitiga |  (30,\ 50,\ 70) |  
|   |  Tinggi |  Trapesium |  (55,\ 75,\ 100,\ 100) |  
  
   
**B. Basis Pengetahuan (9 Aturan IF-THEN)**  
  
|  |  |  |  |  
| - | - | - | - |  
| **Sisa Hari \ Kesulitan** |  **Mudah** |  **Sedang** |  **Sulit** |  
| **Mendesak** |  **R3:** Sedang |  **R2:** Tinggi |  **R1:** Tinggi |  
| **Sedang** |  **R6:** Rendah |  **R5:** Sedang |  **R4:** Tinggi |  
| **Lama** |  **R9:** Rendah |  **R8:** Rendah |  **R7:** Sedang |  
  
   
**C. Inferensi & Pemetaan Keputusan**  
- **Mamdani (Standar):** Operator `AND` menggunakan \min, implikasi menggunakan \min, dan agregasi menggunakan \max.  
- **Product-Sum (Pembanding):** Implikasi menggunakan perkalian (\alpha \cdot \mu\_{\text{out}}) dan agregasi menggunakan penjumlahan.  
- **Defuzzifikasi:** Metode *centroid* menggunakan integrasi titik tengah sebanyak 1.000 interval pada \[0, 100\].  
- **Label Akhir:** Skor \ge 70{,}00 \rightarrow**Tinggi**; Skor 40{,}00\text{--}69{,}99 \rightarrow**Sedang**; Skor < 40{,}00 \rightarrow**Rendah**.  
  
---  
**5. Contoh Masukan dan Keluaran (Data Uji)**  
Untuk mencoba aplikasi secara cepat, klik tombol **Muat data uji** di bagian kanan bawah jendela. Aplikasi akan mengisi 5 skenario tugas (dengan tanggal *deadline* otomatis disesuaikan terhadap tanggal hari ini) dan menghasilkan urutan prioritas berikut:  
  
|  |  |  |  |  |  |  |  
| - | - | - | - | - | - | - |  
| **Peringkat** |  **Nama Tugas (Input)** |  **Sisa Hari (Input)** |  **Kesulitan (Input)** |  **Skor Mamdani** |  **Label Mamdani** |  **Skor Product-Sum** |  
| **1** |  Tugas Lewat Tenggat *(Edge Case)* |  `-1` hari |  `8` |  `82.02` |  **Tinggi** |  `82.02` |  
| **2** |  Laporan Praktikum Basis Data |  `3` hari |  `7` |  `69.88` |  **Sedang** |  `77.74` |  
| **3** |  Tubes Kecerdasan Buatan |  `7` hari |  `9` |  `66.64` |  **Sedang** |  `70.38` |  
| **4** |  Resume Jurnal Mingguan |  `2` hari |  `2` |  `50.00` |  **Sedang** |  `50.00` |  
| **5** |  Kuis Online Kewarganegaraan |  `10` hari |  `2` |  `17.98` |  **Rendah** |  `17.98` |  
  
   
**Catatan Pembacaan Hasil**  
- Pada peringkat ke-2 dan ke-3, **Laporan Praktikum Basis Data** dan **Tubes Kecerdasan Buatan** ditempatkan di atas **Resume Jurnal Mingguan** meskipun tenggat waktunya lebih lama, karena tingkat kesulitannya tinggi sehingga perlu dikerjakan atau dicicil lebih awal.  
- Klik baris mana pun pada tabel untuk melihat grafik dan rincian nilai derajat keanggotaan, aturan \text{R1--R9} yang aktif, dan perhitungan *centroid* pada panel **Perhitungan skor** di sebelah kiri. Gunakan tombol panah kiri/kanan saat pemilih metode berfokus untuk berpindah antara Mamdani dan Product-Sum.  
