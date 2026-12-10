#include <iostream>
#include <string>
#include <vector>
#include <algorithm>
#include <fstream>
#include <sstream>
#include <cstdlib>
using namespace std;

// ===== 1. STRUKTUR DATA =====
struct Pasien {
    string id, nama, keluhan, departemen = "Umum";
    int umur = 0, rr = 0, bb = 0, nadi = 0, sistolik = 0, spo2 = 0, gcs = 0;
    double suhu = 0;
    bool pendarahan = 0, hamil = 0, oksigen = 0, bingung = 0, skala2 = 0;
    string kode, alasan = "-", status = "Antrean";
    int skor = 3, news2 = -1;           // news2 -1 = tidak berlaku / belum ada
    string petugas = "-", perawat = "-", dokter = "-", ruangan = "-";
};
struct Dokter { string nama, departemen; bool tugas; };
struct Ruangan { string kode, jenis; };

vector<Pasien> antrean, riwayat;
vector<Dokter> daftarDokter;
const vector<string> DEPT = {"Umum", "Bedah", "Anak", "Jantung", "Saraf"};
const vector<Ruangan> RUANG = {{"R01","Resusitasi"}, {"R02","Resusitasi"}, {"U01","Umum"}, {"U02","Umum"},
    {"B01","Bedah"}, {"A01","Anak"}, {"J01","Jantung"}, {"S01","Saraf"}};

void simpanSemua();

// ===== 2. INPUT AMAN =====
string baris(const string &tanya) {
    string s;
    cout << tanya;
    if (!getline(cin, s)) { simpanSemua(); exit(0); }
    return s;
}
string teks(const string &tanya) {
    string s;
    do { s = baris(tanya); } while (s.find_first_not_of(' ') == string::npos);
    replace(s.begin(), s.end(), ',', ';');   // koma merusak CSV
    return s;
}
double desimal(const string &tanya, double mn, double mx) {
    while (true) {
        string s = baris(tanya);
        replace(s.begin(), s.end(), ',', '.');
        stringstream ss(s);
        double x; char sisa;
        if (ss >> x && !(ss >> sisa) && x >= mn && x <= mx) return x;
        cout << "  Isi angka " << mn << " - " << mx << ".\n";
    }
}
int angka(const string &tanya, int mn, int mx) {
    while (true) {
        double x = desimal(tanya, mn, mx);
        if (x == (int)x) return (int)x;
        cout << "  Harus bilangan bulat.\n";
    }
}
bool yaTidak(const string &tanya) { return angka(tanya + " (1=Ya, 0=Tidak): ", 0, 1) == 1; }
string pilihDept() {
    for (size_t i = 0; i < DEPT.size(); i++) cout << "  " << i + 1 << ". " << DEPT[i] << "\n";
    return DEPT[angka("Departemen: ", 1, DEPT.size()) - 1];
}
string bacaID() {
    string s = teks("Masukkan ID Pasien: ");
    for (char &c : s) c = toupper((unsigned char)c);
    return s;
}

// ===== 3. SKOR NEWS2 (dewasa >= 16 tahun, tidak hamil) =====
int hitungNEWS2(const Pasien &p) {
    if (p.umur < 16 || p.hamil) return -1;
    int n = 0;
    n += p.rr <= 8 ? 3 : p.rr <= 11 ? 1 : p.rr <= 20 ? 0 : p.rr <= 24 ? 2 : 3;
    if (!p.skala2)
        n += p.spo2 <= 91 ? 3 : p.spo2 <= 93 ? 2 : p.spo2 <= 95 ? 1 : 0;
    else if (p.spo2 <= 87)
        n += p.spo2 <= 83 ? 3 : p.spo2 <= 85 ? 2 : 1;
    else if (p.oksigen && p.spo2 >= 93)
        n += p.spo2 <= 94 ? 1 : p.spo2 <= 96 ? 2 : 3;
    n += p.oksigen ? 2 : 0;
    n += p.sistolik <= 90 ? 3 : p.sistolik <= 100 ? 2 : p.sistolik <= 110 ? 1 : p.sistolik <= 219 ? 0 : 3;
    n += p.nadi <= 40 ? 3 : p.nadi <= 50 ? 1 : p.nadi <= 90 ? 0 : p.nadi <= 110 ? 1 : p.nadi <= 130 ? 2 : 3;
    n += p.bingung ? 3 : 0;
    n += p.suhu <= 35.0 ? 3 : p.suhu <= 36.0 ? 1 : p.suhu <= 38.0 ? 0 : p.suhu <= 39.0 ? 1 : 2;
    return n;
}

// ===== 4. KLASIFIKASI WARNA =====
void tambah(string &a, const string &t) { a += (a.empty() ? "" : "; ") + t; }

void klasifikasi(Pasien &p) {
    string m, k;
    if (p.rr == 0) tambah(m, "Tidak bernapas");
    if (p.suhu <= 28) tambah(m, "Suhu <= 28 C");
    if (p.suhu >= 39) tambah(m, "Suhu >= 39 C");
    if (p.spo2 < 90) tambah(m, "SpO2 < 90%");
    if (p.gcs <= 8) tambah(m, "GCS <= 8");
    if (p.sistolik < 90) tambah(m, "Sistolik < 90");
    if (p.sistolik > 200) tambah(m, "Sistolik > 200");
    if (p.nadi < 40) tambah(m, "Nadi < 40");
    if (p.nadi > 130) tambah(m, "Nadi > 130");
    if (p.pendarahan) tambah(m, "Pendarahan");

    if (p.suhu >= 37 && p.suhu < 39 && p.bb >= 40 && p.bb <= 80 && p.spo2 >= 90 && p.spo2 <= 94)
        tambah(k, "Suhu 37-38.9 C dengan BB 40-80 kg dan SpO2 90-94%");
    if (p.gcs >= 9 && p.gcs <= 13) tambah(k, "GCS 9-13");
    if (p.sistolik >= 90 && p.sistolik <= 100) tambah(k, "Sistolik 90-100");
    if (p.sistolik >= 160 && p.sistolik <= 200) tambah(k, "Sistolik 160-200");
    if (p.nadi >= 101 && p.nadi <= 130) tambah(k, "Nadi 101-130");

    if (p.rr == 0 && p.nadi == 0) { p.kode = "HITAM"; p.skor = 4; p.alasan = "Tidak bernapas dan nadi 0"; }
    else if (!m.empty()) { p.kode = "MERAH"; p.skor = 1; p.alasan = m; }
    else if (!k.empty()) { p.kode = "KUNING"; p.skor = 2; p.alasan = k; }
    else { p.kode = "HIJAU"; p.skor = 3; p.alasan = "Tidak memenuhi kriteria MERAH/KUNING"; }
    p.news2 = hitungNEWS2(p);
}

// Urutan: warna, lalu NEWS2 tertinggi, lalu nomor ID (datang lebih dulu).
// Tanpa NEWS2 (anak/hamil/data lama) ditaruh paling depan di warnanya.
void urutkan() {
    stable_sort(antrean.begin(), antrean.end(), [](const Pasien &a, const Pasien &b) {
        if (a.skor != b.skor) return a.skor < b.skor;
        int x = a.news2 < 0 ? 99 : a.news2, y = b.news2 < 0 ? 99 : b.news2;
        if (x != y) return x > y;
        return a.id.size() != b.id.size() ? a.id.size() < b.id.size() : a.id < b.id;
    });
}

string news(const Pasien &p) { return p.news2 < 0 ? "-" : to_string(p.news2); }

void detail(const Pasien &p) {
    cout << "\nID          : " << p.id << "\nNama        : " << p.nama << " (" << p.umur << " th)"
         << "\nKeluhan     : " << p.keluhan << "\nDepartemen  : " << p.departemen
         << "\nKode Triase : " << p.kode << "\nAlasan      : " << p.alasan
         << "\nNEWS2       : " << news(p) << "\nStatus      : " << p.status
         << "\nPetugas     : " << p.petugas << "\nPerawat     : " << p.perawat
         << "\nDokter      : " << p.dokter << "\nRuangan     : " << p.ruangan << "\n";
    if (p.news2 >= 5 && (p.skor == 2 || p.skor == 3))
        cout << "!! NEWS2 >= 5 tetapi warna " << p.kode << ". Minta dokter menilai ulang.\n";
}

// ===== 5. REGISTRASI & TANDA VITAL =====
void inputVital(Pasien &p) {
    cout << "\n=== TANDA VITAL ===\n";
    p.rr = angka("Frekuensi napas per menit (0 = tidak bernapas): ", 0, 80);
    p.suhu = desimal("Suhu (C): ", 0, 50);
    p.bb = angka("Berat badan (kg): ", 1, 300);
    p.nadi = angka("Nadi (bpm): ", 0, 250);
    p.sistolik = angka("Sistolik (mmHg): ", 0, 300);
    p.spo2 = angka("SpO2 (%): ", 0, 100);
    p.oksigen = yaTidak("Memakai oksigen tambahan");
    p.skala2 = yaTidak("Target SpO2 88-92% sesuai instruksi dokter");
    p.gcs = angka("GCS (3-15): ", 3, 15);
    p.bingung = yaTidak("Bingung baru / tidak sadar penuh");
    p.pendarahan = yaTidak("Pendarahan");
    p.petugas = teks("Nama petugas triase: ");
}

string buatID() {
    int mx = 0;
    for (auto *v : {&antrean, &riwayat})
        for (auto &p : *v)
            if (p.id.size() > 1 && p.id[0] == 'P') mx = max(mx, atoi(p.id.c_str() + 1));
    string s = to_string(mx + 1);
    while (s.size() < 3) s = "0" + s;
    return "P" + s;
}

void registrasi() {
    Pasien p;
    p.id = buatID();
    cout << "\n=== REGISTRASI ===\nID Pasien: " << p.id << " (otomatis)\n";
    p.nama = teks("Nama: ");
    p.umur = angka("Umur: ", 0, 130);
    p.hamil = p.umur >= 10 && p.umur <= 55 && yaTidak("Sedang hamil");
    p.keluhan = teks("Keluhan: ");
    p.departemen = pilihDept();
    inputVital(p);
    klasifikasi(p);
    antrean.push_back(p);
    urutkan();
    detail(p);
}

// ===== 6. ANTREAN, DOKTER, RUANGAN =====
void lihatAntrean() {
    cout << "\n0. Semua departemen\n";
    for (size_t i = 0; i < DEPT.size(); i++) cout << i + 1 << ". " << DEPT[i] << "\n";
    int d = angka("Filter: ", 0, DEPT.size()), no = 0;
    cout << "No\tID\tKode\tNEWS2\tDept\tNama\n";
    for (auto &p : antrean)
        if (d == 0 || p.departemen == DEPT[d - 1])
            cout << ++no << "\t" << p.id << "\t" << p.kode << "\t" << news(p) << "\t"
                 << p.departemen << "\t" << p.nama << "\n";
    if (!no) cout << "(kosong)\n";
}

// ID pasien yang sedang memakai dokter/ruangan, "" jika bebas
string dipakai(const string &x) {
    for (auto &p : riwayat)
        if (p.status == "Ditangani" && (p.dokter == x || p.ruangan == x)) return p.id;
    return "";
}
string cariDokter(const Pasien &p) {
    for (auto &d : daftarDokter)
        if (d.tugas && d.departemen == p.departemen && dipakai(d.nama).empty()) return d.nama;
    if (p.skor == 1)     // gawat darurat boleh dokter departemen lain
        for (auto &d : daftarDokter)
            if (d.tugas && dipakai(d.nama).empty()) return d.nama;
    return "";
}
string cariRuang(const Pasien &p) {
    if (p.skor == 1)
        for (auto &r : RUANG)
            if (r.jenis == "Resusitasi" && dipakai(r.kode).empty()) return r.kode;
    for (auto &r : RUANG)
        if (r.jenis == p.departemen && dipakai(r.kode).empty()) return r.kode;
    return "";
}

void panggil() {
    cout << "\n=== PEMANGGILAN ===\n";
    for (size_t i = 0; i < antrean.size(); i++) {
        Pasien p = antrean[i];
        string d = cariDokter(p), r = cariRuang(p);
        if (d.empty() || r.empty()) {
            cout << (p.skor == 1 ? "!! MERAH " : "") << p.id << " ditunda: "
                 << (d.empty() ? "dokter" : "ruangan") << " tidak tersedia.\n";
            continue;
        }
        p.perawat = teks("Nama perawat penanggung jawab " + p.id + ": ");
        p.dokter = d; p.ruangan = r; p.status = "Ditangani";
        riwayat.push_back(p);
        antrean.erase(antrean.begin() + i);
        detail(p);
        return;
    }
    cout << "Tidak ada pasien yang bisa dipanggil.\n";
}

void selesai() {
    string id = bacaID();
    for (auto &p : riwayat)
        if (p.id == id && p.status == "Ditangani") {
            p.status = "Selesai";
            cout << "Selesai. " << p.dokter << " dan ruang " << p.ruangan << " kini tersedia.\n";
            return;
        }
    cout << "Pasien tidak sedang ditangani.\n";
}

void updateVital() {
    string id = bacaID();
    for (auto *v : {&antrean, &riwayat})
        for (auto &p : *v)
            if (p.id == id && p.status != "Selesai" && p.status != "Dipanggil") {
                inputVital(p);
                klasifikasi(p);
                detail(p);
                urutkan();
                return;
            }
    cout << "Pasien aktif tidak ditemukan.\n";
}

void cari() {
    string id = bacaID();
    for (auto *v : {&antrean, &riwayat})
        for (auto &p : *v)
            if (p.id == id) { detail(p); return; }
    cout << "Data tidak ditemukan.\n";
}

void menuDokter() {
    cout << "\nNo\tNama\t\tDept\tStatus\n";
    for (size_t i = 0; i < daftarDokter.size(); i++) {
        Dokter &d = daftarDokter[i];
        string x = dipakai(d.nama);
        cout << i + 1 << "\t" << d.nama << "\t" << d.departemen << "\t"
             << (!x.empty() ? "Menangani " + x : d.tugas ? "Tersedia" : "Tidak bertugas") << "\n";
    }
    int a = angka("1=Ubah status tugas, 2=Tambah dokter, 0=Kembali: ", 0, 2);
    if (a == 1) {
        int n = angka("No dokter: ", 1, daftarDokter.size());
        daftarDokter[n - 1].tugas = !daftarDokter[n - 1].tugas;
        cout << "Status diubah.\n";
    } else if (a == 2) {
        string nama = teks("Nama dokter: ");
        for (auto &d : daftarDokter)
            if (d.nama == nama) { cout << "Nama sudah ada.\n"; return; }
        daftarDokter.push_back({nama, pilihDept(), true});
    }
}

void lihatRuangan() {
    cout << "\nRuang\tJenis\t\tStatus\n";
    for (auto &r : RUANG) {
        string x = dipakai(r.kode);
        cout << r.kode << "\t" << r.jenis << "\t\t" << (x.empty() ? "Kosong" : "Terisi " + x) << "\n";
    }
}

void statistik() {
    cout << "\nMenunggu: " << antrean.size() << " | Sudah dipanggil: " << riwayat.size() << "\n";
    for (string w : {"MERAH", "KUNING", "HIJAU", "HITAM"}) {
        int n = 0;
        for (auto *v : {&antrean, &riwayat}) for (auto &p : *v) n += p.kode == w;
        cout << w << "\t: " << n << "\n";
    }
    for (auto &d : DEPT) {
        int n = 0;
        for (auto &p : antrean) n += p.departemen == d;
        cout << "Antrean " << d << ": " << n << "\n";
    }
}

void tampilRiwayat() {
    if (riwayat.empty()) cout << "Belum ada riwayat.\n";
    for (auto &p : riwayat) detail(p);
}

// ===== 7. CSV =====
void simpan(const string &file, const vector<Pasien> &v) {
    ofstream f(file);
    for (auto &p : v)
        f << p.id << ',' << p.nama << ',' << p.umur << ',' << p.keluhan << ',' << p.departemen << ','
          << p.rr << ',' << p.suhu << ',' << p.bb << ',' << p.nadi << ',' << p.sistolik << ','
          << p.spo2 << ',' << p.gcs << ',' << p.pendarahan << ',' << p.hamil << ',' << p.oksigen << ','
          << p.bingung << ',' << p.skala2 << ',' << p.kode << ',' << p.skor << ',' << p.alasan << ','
          << p.news2 << ',' << p.status << ',' << p.petugas << ',' << p.perawat << ','
          << p.dokter << ',' << p.ruangan << '\n';
}
void simpanSemua() {
    simpan("antrean_igd.csv", antrean);
    simpan("riwayat_igd.csv", riwayat);
    ofstream f("dokter_igd.csv");
    for (auto &d : daftarDokter) f << d.nama << ',' << d.departemen << ',' << d.tugas << '\n';
}
vector<string> pecah(const string &s) {
    vector<string> k; string x; stringstream ss(s);
    while (getline(ss, x, ',')) k.push_back(x);
    return k;
}
void muat(const string &file, vector<Pasien> &v) {
    ifstream f(file);
    string s;
    while (getline(f, s)) {
        vector<string> k = pecah(s);
        Pasien p;
        try {
            if (k.size() == 26) {
                int i = 0;
                p.id = k[i++]; p.nama = k[i++]; p.umur = stoi(k[i++]); p.keluhan = k[i++];
                p.departemen = k[i++]; p.rr = stoi(k[i++]); p.suhu = stod(k[i++]); p.bb = stoi(k[i++]);
                p.nadi = stoi(k[i++]); p.sistolik = stoi(k[i++]); p.spo2 = stoi(k[i++]);
                p.gcs = stoi(k[i++]); p.pendarahan = stoi(k[i++]); p.hamil = stoi(k[i++]);
                p.oksigen = stoi(k[i++]); p.bingung = stoi(k[i++]); p.skala2 = stoi(k[i++]);
                p.kode = k[i++]; p.skor = stoi(k[i++]); p.alasan = k[i++]; p.news2 = stoi(k[i++]);
                p.status = k[i++]; p.petugas = k[i++]; p.perawat = k[i++];
                p.dokter = k[i++]; p.ruangan = k[i++];
            } else if (k.size() == 13 || k.size() == 16) {   // file versi lama
                p.id = k[0]; p.nama = k[1]; p.umur = stoi(k[2]); p.keluhan = k[3];
                p.nadi = stoi(k[5]); p.sistolik = stoi(k[6]); p.spo2 = stoi(k[7]);
                p.gcs = stoi(k[8]); p.pendarahan = stoi(k[9]);
                p.kode = k[10]; p.skor = stoi(k[11]); p.status = k[12];
                if (k.size() == 16) { p.alasan = k[13]; p.suhu = stod(k[14]); p.bb = stoi(k[15]); }
            } else continue;
            v.push_back(p);
        } catch (...) { cout << "Baris rusak dilewati: " << s << "\n"; }
    }
}
void muatDokter() {
    ifstream f("dokter_igd.csv");
    string s;
    while (getline(f, s)) {
        vector<string> k = pecah(s);
        if (k.size() == 3) daftarDokter.push_back({k[0], k[1], k[2] == "1"});
    }
    if (daftarDokter.empty())   // data contoh
        daftarDokter = {{"dr. Anhar","Umum",1}, {"dr. Gilang","Bedah",1}, {"dr. Rizky","Anak",1},
                        {"dr. Hazel","Jantung",1}, {"dr. Niel","Saraf",1}};
}

// ===== 8. PROGRAM UTAMA =====
int main() {
    muat("antrean_igd.csv", antrean);
    muat("riwayat_igd.csv", riwayat);
    muatDokter();
    urutkan();
    void (*aksi[])() = {registrasi, lihatAntrean, panggil, updateVital, cari,
                        tampilRiwayat, selesai, menuDokter, lihatRuangan, statistik};
    while (true) {
        cout << "\n=== SISTEM MANAJEMEN ANTREAN IGD ===\n"
             << "1. Registrasi dan Triase\n2. Lihat Antrean\n3. Panggil Pasien\n"
             << "4. Update Tanda Vital\n5. Cari Pasien\n6. Riwayat Pasien\n"
             << "7. Selesai Tangani\n8. Ketersediaan Dokter\n9. Manajemen Ruangan\n"
             << "10. Statistik IGD\n0. Keluar\n";
        int m = angka("Pilih Menu: ", 0, 10);
        if (m == 0) break;
        aksi[m - 1]();
        simpanSemua();
        baris("\nEnter bila ingin kembali ke menu awal.");
    }
    simpanSemua();
    cout << "Data tersimpan. Program selesai.\n";
}