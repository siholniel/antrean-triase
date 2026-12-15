#include <iostream>
#include <iomanip>
#include <string>
#include <vector>
#include <algorithm>
#include <fstream>
#include <sstream>
#include <cstdlib>
#include <ctime>
using namespace std;

// ===== 1. STRUKTUR DATA =====
struct Pasien {
    string id, nama, keluhan, departemen = "Umum", waktuMasuk = "-";
    int umur = 0, rr = 0, bb = 0, nadi = 0, sistolik = 0, spo2 = 0, gcs = 0;
    double suhu = 0;
    bool pendarahan = 0, hamil = 0, oksigen = 0, bingung = 0, skala2 = 0;
    string kode, alasan = "-", status = "Antrean";
    int skor = 3, news2 = -1;
    string petugas = "-", perawat = "-", dokter = "-", ruangan = "-";
    string diagnosa = "-", asal = "-";
    bool keIGD = 0;
    string arahan = "-";
    string resep = "-";      // resep obat untuk pasien HIJAU/KUNING yang dipulangkan
};
struct Dokter { string nama, departemen; bool tugas; };
struct Ruangan { string kode, jenis; };

vector<Pasien> antrean, riwayat;
vector<Dokter> daftarDokter;
const vector<string> DEPT = {"Umum", "Bedah", "Anak", "Jantung", "Saraf", "Gigi", "Forensik"};
const vector<Ruangan> RUANG = {
    {"R01","IGD"}, {"R02","IGD"}, {"I01","ICU"}, {"I02","ICU"}, 
    {"U01","Umum"}, {"U02","Umum"}, {"B01","Bedah"}, {"A01","Anak"}, 
    {"J01","Jantung"}, {"S01","Saraf"}, {"G01","Gigi"},
    {"O01","Observasi"}, {"O02","Observasi"}, {"O03","Observasi"},
    {"RI01","Rawat Inap"}, {"RI02","Rawat Inap"}, {"RI03","Rawat Inap"}, {"RI04","Rawat Inap"}
};

// true  = petugas memasukkan & menyelesaikan pasien IGD sendiri (Monitor Data IGD)
// false = ruang IGD diatur otomatis berdasarkan NEWS2
bool igdManual = true;

void simpanSemua();

// ===== 2. UTILITAS & INPUT AMAN =====
string waktuSekarang() {
    time_t now = time(0);
    tm *ltm = localtime(&now);
    char buf[20];
    strftime(buf, sizeof(buf), "%d/%m %H:%M", ltm);
    return string(buf);
}

string keKecil(string s) {
    for (char &c : s) c = tolower((unsigned char)c);
    return s;
}

string baris(const string &tanya) {
    string s;
    cout << tanya;
    if (!getline(cin, s)) { simpanSemua(); exit(0); }
    return s;
}

string teks(const string &tanya) {
    string s;
    do { s = baris(tanya); } while (s.find_first_not_of(' ') == string::npos);
    replace(s.begin(), s.end(), ',', ';');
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
vector<string> semuaUnit() { vector<string> u = DEPT; u.push_back("IGD"); u.push_back("ICU"); return u; }

string pilihDept(bool denganICU = false) {
    vector<string> u = denganICU ? semuaUnit() : DEPT;
    for (size_t i = 0; i < u.size(); i++) cout << "  " << i + 1 << ". " << u[i] << "\n";
    return u[angka("Departemen: ", 1, u.size()) - 1];
}

string formatID(string s) {
    for (char &c : s) c = toupper((unsigned char)c);
    bool angkaSaja = !s.empty() && s.find_first_not_of("0123456789") == string::npos;
    if (angkaSaja && s.size() < 5) s = string(5 - s.size(), '0') + s;
    return s;
}

string bacaID() { return formatID(teks("Masukkan ID Pasien: ")); }

// ===== 3. SKOR NEWS2 =====
int hitungNEWS2(const Pasien &p) {
    if (p.umur < 16 || p.hamil || (p.rr == 0 && p.nadi == 0)) return -1;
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
        tambah(k, "Suhu 37-38.9 C (BB 40-80, SpO2 90-94%)");
    if (p.gcs >= 9 && p.gcs <= 13) tambah(k, "GCS 9-13");
    if (p.sistolik >= 90 && p.sistolik <= 100) tambah(k, "Sistolik 90-100");
    if (p.sistolik >= 160 && p.sistolik <= 200) tambah(k, "Sistolik 160-200");
    if (p.nadi >= 101 && p.nadi <= 130) tambah(k, "Nadi 101-130");

    if (p.rr == 0 && p.nadi == 0) { p.kode = "HITAM"; p.skor = 4; p.alasan = "Tidak bernapas dan nadi 0 (DOA)"; }
    else if (!m.empty()) { p.kode = "MERAH"; p.skor = 1; p.alasan = m; }
    else if (!k.empty()) { p.kode = "KUNING"; p.skor = 2; p.alasan = k; }
    else { p.kode = "HIJAU"; p.skor = 3; p.alasan = "Stabil / tidak memenuhi kriteria MERAH/KUNING"; }
    p.news2 = hitungNEWS2(p);
}

void urutkan() {
    stable_sort(antrean.begin(), antrean.end(), [](const Pasien &a, const Pasien &b) {
        if (a.skor != b.skor) return a.skor < b.skor;
        int x = a.news2 < 0 ? 99 : a.news2, y = b.news2 < 0 ? 99 : b.news2;
        if (x != y) return x > y;
        return a.id.size() != b.id.size() ? a.id.size() < b.id.size() : a.id < b.id;
    });
}

void tetapkanUnit(Pasien &p) {
    if (p.skor == 1) p.departemen = "IGD";
}

string news(const Pasien &p) { return p.news2 < 0 ? "-" : to_string(p.news2); }
string jenisRuang(const string &kode) {
    for (auto &r : RUANG) if (r.kode == kode) return r.jenis;
    return "";
}

void detail(const Pasien &p) {
    cout << "\n----------------------------------------\n"
         << "ID          : " << p.id << " (Masuk: " << p.waktuMasuk << ")\n"
         << "Nama        : " << p.nama << " (" << p.umur << " th)\n"
         << "Keluhan     : " << p.keluhan << "\n"
         << "Departemen  : " << p.departemen << "\n"
         << "Kode Triase : " << p.kode << " | NEWS2: " << news(p) << "\n"
         << "Alasan      : " << p.alasan << "\n"
         << "Status      : " << p.status << "\n"
         << "Petugas     : " << p.petugas << " | Perawat: " << p.perawat << "\n"
         << "Dokter      : " << p.dokter << " | Ruangan: " << p.ruangan
         << (p.ruangan == "-" ? "" : " (" + jenisRuang(p.ruangan) + ")") << "\n";
    if (p.diagnosa != "-") cout << "Diagnosa    : " << p.diagnosa << "\n";
    if (p.arahan != "-") cout << "Arahan      : " << p.arahan << "\n";
    if (p.resep != "-") cout << "Resep       : " << p.resep << "\n";
    if (p.asal != "-") cout << "Rujukan dari: " << p.asal << "\n";
    if (p.news2 >= 5 && (p.skor == 2 || p.skor == 3))
        cout << "!! PERINGATAN: NEWS2 >= 5 pada warna " << p.kode << ". Pertimbangkan pindah ke IGD!\n";
    cout << "----------------------------------------\n";
}

// ===== 5. REGISTRASI & TANDA VITAL =====
void inputVital(Pasien &p) {
    cout << "\n=== TANDA VITAL ===\n";
    p.rr = angka("Frekuensi napas/menit (0 = henti napas): ", 0, 80);
    p.nadi = angka("Nadi/bpm (0 = henti jantung): ", 0, 250);
    if (p.rr == 0 && p.nadi == 0) {
        p.petugas = teks("Nama petugas triase: ");
        return; // Hemat waktu: jika sudah DOA tidak perlu tanya berat badan dll
    }
    p.suhu = desimal("Suhu (C): ", 0, 50);
    p.bb = angka("Berat badan (kg): ", 1, 300);
    p.sistolik = angka("Sistolik (mmHg): ", 0, 300);
    p.spo2 = angka("SpO2 (%): ", 0, 100);
    p.oksigen = yaTidak("Memakai oksigen tambahan");
    p.skala2 = yaTidak("Target SpO2 88-92% (pasien PPOK)");
    p.gcs = angka("GCS (3-15): ", 3, 15);
    p.bingung = yaTidak("Bingung baru / penurunan kesadaran");
    p.pendarahan = yaTidak("Pendarahan aktif");
    p.petugas = teks("Nama petugas triase: ");
}

string buatID() {
    int mx = 0;
    for (auto *v : {&antrean, &riwayat})
        for (auto &p : *v) {
            const char *angka = p.id.c_str() + (!p.id.empty() && p.id[0] == 'P' ? 1 : 0);
            mx = max(mx, atoi(angka));
        }
    if (mx >= 99999) { cout << "ID penuh (maks 99999).\n"; exit(1); }
    string s = to_string(mx + 1);
    return string(5 - s.size(), '0') + s;
}

void registrasi() {
    Pasien p;
    p.id = buatID();
    p.waktuMasuk = waktuSekarang();
    cout << "\n=== REGISTRASI (ID: " << p.id << ") ===\n";
    p.nama = teks("Nama: ");
    p.umur = angka("Umur: ", 0, 130);
    p.hamil = p.umur >= 10 && p.umur <= 55 && yaTidak("Sedang hamil");
    p.keluhan = teks("Keluhan: ");
    p.departemen = pilihDept();
    inputVital(p);
    klasifikasi(p);
    
    // Pasien HITAM (DOA) langsung dicatat selesai/meninggal tanpa antre ICU
    if (p.skor == 4) {
        p.departemen = "Forensik/Jenazah";
        p.status = "Meninggal.";
        riwayat.push_back(p);
        detail(p);
        cout << ">> Pasien berkode HITAM dicatat ke riwayat (tidak memakan slot ICU).\n";
        return;
    }

    tetapkanUnit(p);
    antrean.push_back(p);
    urutkan();
    detail(p);
}

// ===== 6. ANTREAN, DOKTER, RUANGAN =====
void lihatAntrean() {
    cout << "\n0. Semua departemen\n";
    vector<string> u = semuaUnit();
    for (size_t i = 0; i < u.size(); i++) cout << i + 1 << ". " << u[i] << "\n";
    int d = angka("Filter: ", 0, u.size()), no = 0;

    cout << "\n" << left << setw(4) << "No" << setw(8) << "ID" << setw(9) << "Kode" 
         << setw(7) << "NEWS2" << setw(12) << "Dept" << setw(13) << "Masuk" << "Nama\n"
         << string(70, '-') << "\n";
    for (auto &p : antrean) {
        if (d == 0 || p.departemen == u[d - 1]) {
            cout << left << setw(4) << ++no << setw(8) << p.id << setw(9) << p.kode 
                 << setw(7) << news(p) << setw(12) << p.departemen << setw(13) << p.waktuMasuk << p.nama << "\n";
        }
    }
    if (!no) cout << "(antrean kosong)\n";
}

string dipakai(const string &x) {
    for (auto &p : riwayat) {
        bool ruangAktif = p.status == "Ditangani" || p.status == "Dimonitor" || p.status == "Rawat Inap";
        if (p.status == "Ditangani" && p.dokter == x) return p.id;
        if (ruangAktif && p.ruangan == x) return p.id;
    }
    return "";
}
bool igd(const Pasien &p) { return p.departemen == "IGD"; }
bool unitKhusus(const Pasien &p) { return p.departemen == "IGD" || p.departemen == "ICU"; }

string dokterBebas(const string &unit) {
    for (auto &d : daftarDokter)
        if (d.tugas && d.departemen == unit && dipakai(d.nama).empty()) return d.nama;
    return "";
}
string ruangBebas(const string &jenis) {
    for (auto &r : RUANG)
        if (r.jenis == jenis && dipakai(r.kode).empty()) return r.kode;
    return "";
}

bool tempatkan(Pasien &p, bool tanyaPerawat, string &gagal) {
    string d = dokterBebas(p.departemen), r = ruangBebas(p.departemen);
    if (d.empty() || r.empty()) { gagal = d.empty() ? "dokter" : "ruangan"; return false; }
    if (tanyaPerawat) p.perawat = teks("Nama perawat penanggung jawab " + p.id + ": ");
    else if (p.perawat == "-") p.perawat = p.petugas;
    p.dokter = d; p.ruangan = r; p.status = "Ditangani";
    riwayat.push_back(p);
    return true;
}

string ringkas(const Pasien &p) {
    return ">> " + p.id + " (" + p.kode + ") masuk ke " + jenisRuang(p.ruangan) + " [" +
           p.ruangan + "] ditangani " + p.dokter + "\n";
}

int prio(const Pasien &p) { return p.news2 < 0 ? 99 : p.news2; }
bool lebihPenting(const Pasien &a, const Pasien &b) {
    if (prio(a) != prio(b)) return prio(a) > prio(b);
    if (a.skor != b.skor) return a.skor < b.skor;
    return a.id.size() != b.id.size() ? a.id.size() < b.id.size() : a.id < b.id;
}

// Mode OTOMATIS saja. Mode MANUAL: petugas memakai menu Monitor Data IGD.
void kelolaIGD() {
    if (igdManual) return;
    while (true) {
        Pasien *best = nullptr; bool dariAntrean = false; size_t bi = 0;
        for (size_t i = 0; i < antrean.size(); i++)
            if (igd(antrean[i]) && (!best || lebihPenting(antrean[i], *best))) { best = &antrean[i]; dariAntrean = true; bi = i; }
        for (size_t i = 0; i < riwayat.size(); i++)
            if (riwayat[i].status == "Dimonitor" && (!best || lebihPenting(riwayat[i], *best))) { best = &riwayat[i]; dariAntrean = false; bi = i; }
        if (!best) return;

        string ruang = ruangBebas("IGD"), dokter = dokterBebas("IGD");
        if (!ruang.empty()) {
            if (dokter.empty()) return;
            if (dariAntrean) {
                Pasien c = antrean[bi];
                antrean.erase(antrean.begin() + bi);
                if (c.perawat == "-") c.perawat = c.petugas;
                c.dokter = dokter; c.ruangan = ruang; c.status = "Ditangani";
                riwayat.push_back(c);
                cout << ">> " << c.id << " (NEWS2 " << news(c) << ") masuk IGD [" << ruang << "], " << dokter << "\n";
            } else {
                riwayat[bi].dokter = dokter; riwayat[bi].ruangan = ruang; riwayat[bi].status = "Ditangani";
                cout << ">> " << riwayat[bi].id << " kembali ke IGD [" << ruang << "], " << dokter << "\n";
            }
            continue;
        }

        int d = -1;
        for (size_t i = 0; i < riwayat.size(); i++)
            if (riwayat[i].status == "Ditangani" && jenisRuang(riwayat[i].ruangan) == "IGD" &&
                (d < 0 || lebihPenting(riwayat[d], riwayat[i]))) d = i;
        if (d < 0 || !lebihPenting(*best, riwayat[d])) return;

        if (dariAntrean) {
            string obs = ruangBebas("Observasi");
            if (obs.empty()) return;
            Pasien c = antrean[bi];
            antrean.erase(antrean.begin() + bi);
            if (c.perawat == "-") c.perawat = c.petugas;
            c.dokter = riwayat[d].dokter; c.ruangan = riwayat[d].ruangan; c.status = "Ditangani";
            cout << ">> " << c.id << " (NEWS2 " << news(c) << ") mengambil ruang " << c.ruangan << ". "
                 << riwayat[d].id << " (NEWS2 " << news(riwayat[d]) << ") dipindah ke Observasi [" << obs << "].\n";
            riwayat[d].dokter = "-"; riwayat[d].ruangan = obs; riwayat[d].status = "Dimonitor";
            riwayat.push_back(c);
        } else {
            string obs = riwayat[bi].ruangan;
            cout << ">> " << riwayat[bi].id << " (NEWS2 " << news(riwayat[bi]) << ") bertukar ke ruang " << riwayat[d].ruangan
                 << ". " << riwayat[d].id << " dipindah ke Observasi [" << obs << "].\n";
            riwayat[bi].dokter = riwayat[d].dokter; riwayat[bi].ruangan = riwayat[d].ruangan; riwayat[bi].status = "Ditangani";
            riwayat[d].dokter = "-"; riwayat[d].ruangan = obs; riwayat[d].status = "Dimonitor";
        }
    }
}

void isiOtomatis() {
    kelolaIGD();
    for (size_t i = 0; i < antrean.size();) {
        Pasien p = antrean[i]; string g;
        if (p.departemen == "ICU" && tempatkan(p, false, g)) {
            antrean.erase(antrean.begin() + i);
            cout << ringkas(p);
        } else {
            if (p.departemen == "ICU") cout << "!! PASIEN " << p.id << " menunggu " << g << " ICU.\n";
            else if (igd(p)) cout << "!! " << p.kode << " " << p.id << " (NEWS2 " << news(p) << ") menunggu "
                                  << (igdManual ? "dimasukkan petugas (menu 13 > 1)." : "ruang/dokter IGD.") << "\n";
            i++;
        }
    }
}

void panggil() {
    cout << "\n=== PEMANGGILAN PASIEN POLI ===\n";
    for (size_t i = 0; i < antrean.size(); i++) {
        Pasien p = antrean[i]; string g;
        if (unitKhusus(p)) continue;
        if (!tempatkan(p, true, g)) {
            cout << p.id << " (" << p.departemen << ") ditunda: " << g << " penuh/tidak bertugas.\n";
            continue;
        }
        antrean.erase(antrean.begin() + i);
        detail(p);
        return;
    }
    cout << "Tidak ada pasien poli yang siap dipanggil.\n";
}

void rujuk() {
    string id = bacaID();
    int idx = -1;
    for (size_t i = 0; i < riwayat.size(); i++)
        if (riwayat[i].id == id && riwayat[i].status == "Ditangani") idx = i;
    if (idx < 0) { cout << "Pasien tidak sedang ditangani.\n"; return; }
    Pasien lama = riwayat[idx];
    cout << "Pasien: " << lama.nama << " | Departemen saat ini: " << lama.departemen << "\n";
    string diag = teks("Diagnosa: ");
    cout << "Rujuk ke:\n";
    string tujuan = pilihDept();
    if (tujuan == lama.departemen) { cout << "Pasien sudah berada di departemen itu.\n"; return; }
    
    riwayat[idx].diagnosa = diag;
    riwayat[idx].status = "Dirujuk ke " + tujuan;
    Pasien baru = lama;
    baru.diagnosa = diag; baru.asal = lama.departemen; baru.departemen = tujuan;
    baru.status = "Antrean"; baru.dokter = "-"; baru.ruangan = "-";
    string g;
    if (tempatkan(baru, false, g)) cout << ringkas(baru);
    else {
        antrean.push_back(baru);
        urutkan();
        cout << "Dokter/ruang " << tujuan << " penuh (" << g << "). " << id << " masuk antrean " << tujuan << ".\n";
    }
}

void pindahKeIGD() {
    string id = bacaID();
    for (size_t i = 0; i < antrean.size(); i++) {
        if (antrean[i].id != id) continue;
        Pasien &p = antrean[i];
        if (unitKhusus(p)) { cout << "Pasien sudah berada di jalur IGD/ICU.\n"; return; }
        cout << "Pasien: " << p.nama << " (" << p.kode << " - Dept " << p.departemen << ")\n";
        string alasan = teks("Alasan eskalasi ke IGD: ");
        string oleh = teks("Nama petugas/dokter yang memutuskan: ");
        p.keIGD = true;
        tambah(p.alasan, "Eskalasi ke IGD dari " + p.departemen + " oleh " + oleh + ": " + alasan);
        p.departemen = "IGD";
        cout << ">> Pasien dipindahkan ke antrean prioritas IGD.\n";
        return;
    }
    cout << "Pasien tidak ditemukan di antrean.\n";
}

// ----- Monitor & kelola data IGD -----
void tampilMonitorIGD() {
    cout << "\n=== MONITOR RUANG IGD & OBSERVASI ===\n";
    for (string jenis : {"IGD", "Observasi"}) {
        cout << "\n[" << jenis << "]\n"
             << left << setw(8) << "Ruang" << setw(8) << "ID" << setw(7) << "NEWS2" << setw(20) << "Dokter" << "Nama\n"
             << string(60, '-') << "\n";
        for (auto &r : RUANG) {
            if (r.jenis != jenis) continue;
            bool isi = false;
            for (auto &p : riwayat)
                if ((p.status == "Ditangani" || p.status == "Dimonitor") && p.ruangan == r.kode) {
                    cout << left << setw(8) << r.kode << setw(8) << p.id << setw(7) << news(p) 
                         << setw(20) << p.dokter << p.nama << "\n";
                    isi = true;
                }
            if (!isi) cout << left << setw(8) << r.kode << "(kosong)\n";
        }
    }
    cout << "\n[Menunggu Masuk IGD] (urut prioritas NEWS2)\n";
    vector<const Pasien*> tunggu;
    for (auto &p : antrean) if (igd(p)) tunggu.push_back(&p);
    sort(tunggu.begin(), tunggu.end(), [](const Pasien *a, const Pasien *b) { return lebihPenting(*a, *b); });
    for (auto *p : tunggu) cout << "- " << p->id << " | " << p->kode << " | NEWS2: " << news(*p) << " | " << p->nama << "\n";
    if (tunggu.empty()) cout << "(tidak ada)\n";
}

// Manual: petugas memilih pasien yang menunggu, ruang, dan dokter
void masukkanManual() {
    vector<size_t> tunggu;
    for (size_t i = 0; i < antrean.size(); i++) if (igd(antrean[i])) tunggu.push_back(i);
    if (tunggu.empty()) { cout << "Tidak ada pasien yang menunggu masuk IGD.\n"; return; }
    sort(tunggu.begin(), tunggu.end(), [](size_t a, size_t b) { return lebihPenting(antrean[a], antrean[b]); });

    cout << "\nPasien menunggu (urut prioritas):\n";
    for (size_t k = 0; k < tunggu.size(); k++) {
        auto &p = antrean[tunggu[k]];
        cout << k + 1 << ". " << p.id << " | " << p.kode << " | NEWS2 " << news(p) << " | " << p.nama << "\n";
    }
    int pilih = angka("Pilih nomor pasien: ", 1, tunggu.size());
    if (pilih > 1 && !yaTidak("Ada pasien lain dengan prioritas lebih tinggi yang menunggu. Tetap lanjut"))
        return;
    size_t bi = tunggu[pilih - 1];

    vector<string> ruangBebasList;
    for (auto &r : RUANG)
        if ((r.jenis == "IGD" || r.jenis == "Observasi") && dipakai(r.kode).empty()) ruangBebasList.push_back(r.kode);
    if (ruangBebasList.empty()) { cout << "Semua ruang IGD dan observasi penuh. Selesaikan pasien lebih dulu.\n"; return; }
    cout << "\nRuang tersedia:\n";
    for (size_t k = 0; k < ruangBebasList.size(); k++)
        cout << k + 1 << ". " << ruangBebasList[k] << " (" << jenisRuang(ruangBebasList[k]) << ")\n";
    string ruang = ruangBebasList[angka("Pilih ruang: ", 1, ruangBebasList.size()) - 1];

    Pasien c = antrean[bi];
    if (jenisRuang(ruang) == "IGD") {
        vector<string> dk;
        for (auto &d : daftarDokter)
            if (d.tugas && d.departemen == "IGD" && dipakai(d.nama).empty()) dk.push_back(d.nama);
        if (dk.empty()) { cout << "Tidak ada dokter IGD yang tersedia.\n"; return; }
        cout << "\nDokter IGD tersedia:\n";
        for (size_t k = 0; k < dk.size(); k++) cout << k + 1 << ". " << dk[k] << "\n";
        c.dokter = dk[angka("Pilih dokter: ", 1, dk.size()) - 1];
        c.status = "Ditangani";
    } else {
        c.dokter = "-";
        c.status = "Dimonitor";
    }
    c.perawat = teks("Nama perawat penanggung jawab: ");
    c.ruangan = ruang;
    antrean.erase(antrean.begin() + bi);
    riwayat.push_back(c);
    cout << ">> " << c.id << " dimasukkan ke " << jenisRuang(ruang) << " [" << ruang << "]"
         << (c.dokter == "-" ? ", dipantau perawat" : ", " + c.dokter) << ".\n";
}

// Manual: selesaikan pasien yang ada di ruang IGD / observasi
void selesaikanManual() {
    vector<size_t> isi;
    for (size_t i = 0; i < riwayat.size(); i++) {
        string j = jenisRuang(riwayat[i].ruangan);
        if ((riwayat[i].status == "Ditangani" || riwayat[i].status == "Dimonitor") && (j == "IGD" || j == "Observasi"))
            isi.push_back(i);
    }
    if (isi.empty()) { cout << "Tidak ada pasien di ruang IGD/observasi.\n"; return; }
    cout << "\nPasien di IGD/observasi:\n";
    for (size_t k = 0; k < isi.size(); k++) {
        auto &p = riwayat[isi[k]];
        cout << k + 1 << ". [" << p.ruangan << "] " << p.id << " | NEWS2 " << news(p) << " | " << p.nama << " | " << p.status << "\n";
    }
    size_t i = isi[angka("Pilih nomor pasien yang diselesaikan: ", 1, isi.size()) - 1];
    if (!yaTidak("Selesaikan pasien " + riwayat[i].id + " (" + riwayat[i].nama + ")")) return;
    riwayat[i].diagnosa = teks("Diagnosa akhir / catatan: ");
    riwayat[i].status = "Selesai";
    cout << ">> " << riwayat[i].id << " selesai. Ruang " << riwayat[i].ruangan
         << (riwayat[i].dokter == "-" ? "" : " dan " + riwayat[i].dokter) << " kini bebas.\n";
}

// Manual: pasien observasi masuk ke ruang IGD yang kosong
void observasiKeIGD() {
    vector<size_t> obs;
    for (size_t i = 0; i < riwayat.size(); i++) if (riwayat[i].status == "Dimonitor") obs.push_back(i);
    if (obs.empty()) { cout << "Tidak ada pasien di observasi.\n"; return; }
    sort(obs.begin(), obs.end(), [](size_t a, size_t b) { return lebihPenting(riwayat[a], riwayat[b]); });
    for (size_t k = 0; k < obs.size(); k++) {
        auto &p = riwayat[obs[k]];
        cout << k + 1 << ". [" << p.ruangan << "] " << p.id << " | NEWS2 " << news(p) << " | " << p.nama << "\n";
    }
    size_t i = obs[angka("Pilih nomor pasien: ", 1, obs.size()) - 1];
    string ruang = ruangBebas("IGD"), dokter = dokterBebas("IGD");
    if (ruang.empty() || dokter.empty()) {
        cout << "Belum ada ruang IGD kosong atau dokter IGD tersedia.\n";
        return;
    }
    riwayat[i].ruangan = ruang; riwayat[i].dokter = dokter; riwayat[i].status = "Ditangani";
    cout << ">> " << riwayat[i].id << " dipindah ke IGD [" << ruang << "], " << dokter << ".\n";
}

void dataIGD() {
    while (true) {
        tampilMonitorIGD();
        cout << "\nMode IGD: " << (igdManual ? "MANUAL (petugas memasukkan & menyelesaikan pasien)"
                                             : "OTOMATIS (ruang diatur berdasarkan NEWS2)") << "\n"
             << "1. Masukkan pasien menunggu ke ruang IGD/observasi\n"
             << "2. Selesaikan pasien di IGD/observasi\n"
             << "3. Pindahkan pasien observasi ke ruang IGD\n"
             << "4. Ubah mode manual/otomatis\n"
             << "0. Kembali ke menu utama\n";
        int a = angka("Pilih: ", 0, 4);
        if (a == 0) return;
        if (a == 1) masukkanManual();
        else if (a == 2) selesaikanManual();
        else if (a == 3) observasiKeIGD();
        else { igdManual = !igdManual; cout << ">> Mode IGD sekarang: " << (igdManual ? "MANUAL" : "OTOMATIS") << "\n"; }
        isiOtomatis();
        simpanSemua();
    }
}

// ----- Resep obat & pulang (HIJAU / KUNING) -----
// Satu obat per putaran; item dipisah " | " dan tanpa koma agar aman di CSV.
string inputResep() {
    string hasil;
    int no = 0;
    do {
        cout << "\n-- Obat ke-" << ++no << " --\n";
        string obat = teks("Nama obat & kekuatan (mis. Paracetamol 500 mg): ");
        string aturan = teks("Aturan pakai (mis. 3x1 sesudah makan): ");
        string jumlah = teks("Jumlah (mis. 10 tablet): ");
        hasil += (hasil.empty() ? "" : " | ") + to_string(no) + ". " + obat + " - " + aturan + " - " + jumlah;
    } while (yaTidak("Tambah obat lagi"));
    return hasil;
}

void cetakResep(const Pasien &p) {
    cout << "\n=========== RESEP OBAT ===========\n"
         << "Tanggal : " << waktuSekarang() << "\n"
         << "Pasien  : " << p.nama << " (ID " << p.id << ", " << p.umur << " th)\n"
         << "Dokter  : " << p.dokter << "\n"
         << "Diagnosa: " << p.diagnosa << "\n"
         << "----------------------------------\n";
    string sisa = p.resep;
    size_t pos;
    while ((pos = sisa.find(" | ")) != string::npos) { cout << sisa.substr(0, pos) << "\n"; sisa = sisa.substr(pos + 3); }
    cout << sisa << "\n==================================\n";
}

void resepPulang() {
    string id = bacaID();
    int idx = -1; bool bukanHK = false;
    for (size_t i = 0; i < riwayat.size(); i++)
        if (riwayat[i].id == id && riwayat[i].status == "Ditangani") {
            if (riwayat[i].kode == "HIJAU" || riwayat[i].kode == "KUNING") idx = i;
            else bukanHK = true;
        }
    if (idx < 0) {
        cout << (bukanHK ? "Pasien MERAH tidak dipulangkan lewat menu ini. Gunakan menu 14 (Arahan Dokter IGD).\n"
                         : "Pasien HIJAU/KUNING yang sedang ditangani tidak ditemukan.\n");
        return;
    }
    Pasien &p = riwayat[idx];
    cout << "Pasien: " << p.nama << " (" << p.kode << ") | Dokter: " << p.dokter << " | Ruang: " << p.ruangan << "\n";
    string diagnosa = p.diagnosa != "-" ? p.diagnosa : teks("Diagnosa dokter: ");
    string resep = "Tanpa obat";
    if (yaTidak("Dokter menganjurkan resep obat")) resep = inputResep();

    cout << "\nDiagnosa: " << diagnosa << "\nResep   : " << resep << "\n";
    if (!yaTidak("Simpan resep dan pulangkan pasien")) { cout << "Dibatalkan.\n"; return; }
    p.diagnosa = diagnosa; p.resep = resep;
    p.arahan = "Pulang (" + p.dokter + ")";
    p.status = "Pulang";
    cetakResep(p);
    cout << ">> Pasien dipulangkan. Ruang " << p.ruangan << " dan " << p.dokter << " kini bebas.\n";
}

void arahanDokter() {
    string id = bacaID();
    int idx = -1;
    for (size_t i = 0; i < riwayat.size(); i++) {
        string j = jenisRuang(riwayat[i].ruangan);
        if (riwayat[i].id == id && (riwayat[i].status == "Ditangani" || riwayat[i].status == "Dimonitor") &&
            (j == "IGD" || j == "Observasi")) idx = i;
    }
    if (idx < 0) { cout << "Pasien tidak sedang berada di IGD/Observasi.\n"; return; }
    cout << "Pasien: " << riwayat[idx].nama << " | NEWS2: " << news(riwayat[idx]) << " | Ruang: " << riwayat[idx].ruangan << "\n";
    string oleh = teks("Nama dokter pemberi arahan: ");
    cout << "1. Pulang\n2. Rawat Inap\n3. Pindah ke ICU\n0. Batal\n";
    int a = angka("Arahan dokter: ", 0, 3);
    if (a == 1) {
        riwayat[idx].arahan = "Pulang (" + oleh + ")";
        riwayat[idx].status = "Pulang";
        cout << ">> Pasien dipulangkan. Ruang " << riwayat[idx].ruangan << " kembali tersedia.\n";
        if ((riwayat[idx].kode == "HIJAU" || riwayat[idx].kode == "KUNING") && yaTidak("Pasien " + riwayat[idx].kode + ": beri resep obat")) {
            riwayat[idx].resep = inputResep();
            cetakResep(riwayat[idx]);
        }
    } else if (a == 2) {
        string bed = ruangBebas("Rawat Inap");
        if (bed.empty()) { cout << "!! Tempat tidur rawat inap penuh. Pasien tetap di IGD.\n"; return; }
        riwayat[idx].arahan = "Rawat Inap (" + oleh + ")";
        riwayat[idx].status = "Rawat Inap";
        riwayat[idx].dokter = "-";
        riwayat[idx].ruangan = bed;
        cout << ">> Pasien dipindahkan ke Rawat Inap [" << bed << "].\n";
    } else if (a == 3) {
        Pasien baru = riwayat[idx];
        baru.asal = "IGD"; baru.departemen = "ICU"; baru.arahan = "ICU (" + oleh + ")";
        baru.dokter = "-"; baru.ruangan = "-"; baru.status = "Antrean";
        string g;
        if (!tempatkan(baru, false, g)) { cout << "!! ICU penuh (" << g << "). Pasien tetap di IGD.\n"; return; }
        riwayat[idx].arahan = baru.arahan;
        riwayat[idx].status = "Dipindah ke ICU";
        cout << ringkas(baru);
    }
}

void selesai() {
    string id = bacaID();
    for (auto &p : riwayat)
        if (p.id == id && (p.status == "Ditangani" || p.status == "Dimonitor" || p.status == "Rawat Inap")) {
            if (p.diagnosa == "-") p.diagnosa = teks("Diagnosa akhir / catatan pulang: ");
            p.status = "Selesai";
            cout << ">> Selesai. Ruang " << p.ruangan << (p.dokter == "-" ? "" : " dan " + p.dokter) << " kini bebas.\n";
            return;
        }
    cout << "Pasien aktif tidak ditemukan.\n";
}

void updateVital() {
    string id = bacaID();
    for (auto *v : {&antrean, &riwayat})
        for (auto &p : *v)
            if (p.id == id && (p.status == "Antrean" || p.status == "Ditangani" || p.status == "Dimonitor")) {
                inputVital(p);
                klasifikasi(p);
                if (p.status == "Antrean") tetapkanUnit(p);
                detail(p);
                urutkan();
                return;
            }
    cout << "Pasien aktif tidak ditemukan.\n";
}

void cari() {
    string kueri = teks("Masukkan ID atau potongan Nama Pasien: ");
    string idCari = formatID(kueri);
    string namaCari = keKecil(kueri);
    bool ketemu = false;

    for (auto *v : {&antrean, &riwayat})
        for (auto &p : *v)
            if (p.id == idCari || keKecil(p.nama).find(namaCari) != string::npos) {
                detail(p);
                ketemu = true;
            }
    if (!ketemu) cout << "Data pasien tidak ditemukan.\n";
}

void menuDokter() {
    cout << "\n" << left << setw(4) << "No" << setw(24) << "Nama Dokter" << setw(12) << "Departemen" << "Status\n"
         << string(60, '-') << "\n";
    for (size_t i = 0; i < daftarDokter.size(); i++) {
        Dokter &d = daftarDokter[i];
        string x = dipakai(d.nama);
        cout << left << setw(4) << i + 1 << setw(24) << d.nama << setw(12) << d.departemen
             << (!x.empty() ? "Menangani " + x : d.tugas ? "Tersedia" : "Tidak bertugas") << "\n";
    }
    int a = angka("\n1=Ubah status tugas, 2=Tambah dokter, 0=Kembali: ", 0, 2);
    if (a == 1) {
        int n = angka("No dokter: ", 1, daftarDokter.size());
        daftarDokter[n - 1].tugas = !daftarDokter[n - 1].tugas;
        cout << "Status diubah.\n";
    } else if (a == 2) {
        string nama = teks("Nama dokter: ");
        for (auto &d : daftarDokter)
            if (keKecil(d.nama) == keKecil(nama)) { cout << "Nama sudah ada.\n"; return; }
        daftarDokter.push_back({nama, pilihDept(true), true});
        cout << "Dokter ditambahkan.\n";
    }
}

void lihatRuangan() {
    cout << "\n" << left << setw(8) << "Ruang" << setw(15) << "Jenis" << "Status\n"
         << string(40, '-') << "\n";
    for (auto &r : RUANG) {
        string x = dipakai(r.kode);
        cout << left << setw(8) << r.kode << setw(15) << r.jenis << (x.empty() ? "Kosong" : "Terisi (" + x + ")") << "\n";
    }
}

void statistik() {
    cout << "\n=== STATISTIK RUMAH SAKIT ===\n"
         << "Menunggu di Antrean : " << antrean.size() << "\n"
         << "Tercatat di Riwayat : " << riwayat.size() << "\n\n[Berdasarkan Triase]\n";
    for (string w : {"MERAH", "KUNING", "HIJAU", "HITAM"}) {
        int n = 0;
        for (auto *v : {&antrean, &riwayat}) for (auto &p : *v) n += p.kode == w;
        cout << left << setw(10) << w << ": " << n << "\n";
    }
    cout << "\n[Antrean per Unit]\n";
    for (auto &d : semuaUnit()) {
        int n = 0;
        for (auto &p : antrean) n += p.departemen == d;
        cout << left << setw(10) << d << ": " << n << "\n";
    }
}

void tampilRiwayat() {
    if (riwayat.empty()) cout << "Belum ada riwayat.\n";
    for (auto &p : riwayat) detail(p);
}

// ===== 7. CSV =====
void simpan(const string &file, const vector<Pasien> &v) {
    ofstream f(file);
    f << "ID,Nama,Umur,Keluhan,Departemen,RR,Suhu,BB,Nadi,Sistolik,SpO2,GCS,Pendarahan,Hamil,Oksigen,Bingung,Skala2,Kode,Skor,Alasan,NEWS2,Status,Petugas,Perawat,Dokter,Ruangan,Diagnosa,Asal,KeIGD,Arahan,WaktuMasuk,Resep\n";
    for (auto &p : v)
        f << p.id << ',' << p.nama << ',' << p.umur << ',' << p.keluhan << ',' << p.departemen << ','
          << p.rr << ',' << p.suhu << ',' << p.bb << ',' << p.nadi << ',' << p.sistolik << ','
          << p.spo2 << ',' << p.gcs << ',' << p.pendarahan << ',' << p.hamil << ',' << p.oksigen << ','
          << p.bingung << ',' << p.skala2 << ',' << p.kode << ',' << p.skor << ',' << p.alasan << ','
          << p.news2 << ',' << p.status << ',' << p.petugas << ',' << p.perawat << ','
          << p.dokter << ',' << p.ruangan << ',' << p.diagnosa << ',' << p.asal << ',' << p.keIGD << ',' 
          << p.arahan << ',' << p.waktuMasuk << ',' << p.resep << '\n';
}

void simpanSemua() {
    simpan("antrean_igd.csv", antrean);
    simpan("riwayat_igd.csv", riwayat);
    ofstream f("dokter_igd.csv");
    f << "Nama,Departemen,Tugas\n";
    for (auto &d : daftarDokter) f << d.nama << ',' << d.departemen << ',' << d.tugas << '\n';
    ofstream g("pengaturan_igd.txt");
    g << igdManual << '\n';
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
        if (s.rfind("ID,Nama,", 0) == 0) continue; // Lewati baris header CSV
        vector<string> k = pecah(s);
        Pasien p;
        try {
            if (k.size() >= 26 && k.size() <= 32) {
                int i = 0;
                p.id = k[i++]; p.nama = k[i++]; p.umur = stoi(k[i++]); p.keluhan = k[i++];
                p.departemen = k[i++]; p.rr = stoi(k[i++]); p.suhu = stod(k[i++]); p.bb = stoi(k[i++]);
                p.nadi = stoi(k[i++]); p.sistolik = stoi(k[i++]); p.spo2 = stoi(k[i++]);
                p.gcs = stoi(k[i++]); p.pendarahan = stoi(k[i++]); p.hamil = stoi(k[i++]);
                p.oksigen = stoi(k[i++]); p.bingung = stoi(k[i++]); p.skala2 = stoi(k[i++]);
                p.kode = k[i++]; p.skor = stoi(k[i++]); p.alasan = k[i++]; p.news2 = stoi(k[i++]);
                p.status = k[i++]; p.petugas = k[i++]; p.perawat = k[i++];
                p.dokter = k[i++]; p.ruangan = k[i++];
                if (k.size() >= 28) { p.diagnosa = k[i++]; p.asal = k[i++]; }
                if (k.size() >= 29) p.keIGD = stoi(k[i++]);
                if (k.size() >= 30) p.arahan = k[i++];
                if (k.size() >= 31) p.waktuMasuk = k[i++];
                if (k.size() == 32) p.resep = k[i++];
            } else if (k.size() == 13 || k.size() == 16) {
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
        if (s.rfind("Nama,Departemen,", 0) == 0) continue;
        vector<string> k = pecah(s);
        if (k.size() == 3) daftarDokter.push_back({k[0], k[1], k[2] == "1"});
    }
    if (daftarDokter.empty())
        daftarDokter = {{"dr. Anhar","Umum",1}, {"dr. Gilang","Bedah",1}, {"dr. Rizky","Anak",1},
                        {"dr. Hazel","Jantung",1}, {"dr. Niel","Saraf",1}};
    for (auto &u : semuaUnit()) {
        int perlu = u == "IGD" ? 2 : 1, ada = 0;
        for (auto &d : daftarDokter) ada += d.departemen == u;
        for (int k = ada; k < perlu; k++)
            daftarDokter.push_back({"dr. " + u + " (Jaga " + to_string(k + 1) + ")", u, true});
    }
}

// ===== 8. PROGRAM UTAMA =====
int main() {
    muat("antrean_igd.csv", antrean);
    muat("riwayat_igd.csv", riwayat);
    for (auto &p : antrean)
        if (!unitKhusus(p) && (p.skor == 1 || p.keIGD))
            p.departemen = "IGD";
    muatDokter();
    ifstream pengaturan("pengaturan_igd.txt");
    int modeTersimpan;
    if (pengaturan >> modeTersimpan) igdManual = modeTersimpan;
    urutkan();
    void (*aksi[])() = {registrasi, lihatAntrean, panggil, updateVital, cari,
                        tampilRiwayat, selesai, menuDokter, lihatRuangan, statistik, rujuk, pindahKeIGD, dataIGD, arahanDokter, resepPulang};
    while (true) {
        cout << "\n=== SISTEM MANAJEMEN ANTREAN IGD ===\n"
             << "1.  Registrasi dan Triase\n"
             << "2.  Lihat Antrean\n"
             << "3.  Panggil Pasien Poli\n"
             << "4.  Update Tanda Vital\n"
             << "5.  Cari Pasien (ID / Nama)\n"
             << "6.  Riwayat Pasien\n"
             << "7.  Selesai Tangani\n"
             << "8.  Ketersediaan Dokter\n"
             << "9.  Manajemen Ruangan\n"
             << "10. Statistik Rumah Sakit\n"
             << "11. Diagnosa dan Rujuk Spesialis\n"
             << "12. Eskalasi Pasien Antrean ke IGD\n"
             << "13. Monitor & Kelola Data IGD\n"
             << "14. Arahan Dokter IGD\n"
             << "15. Resep Obat & Pulangkan (Hijau/Kuning)\n"
             << "0.  Keluar\n";
        int m = angka("Pilih Menu: ", 0, 15);
        if (m == 0) break;
        aksi[m - 1]();
        isiOtomatis();
        simpanSemua();
        baris("\nTekan Enter untuk kembali ke menu.");
    }
    simpanSemua();
    cout << "Data tersimpan. Program selesai.\n";
}