#include <iostream>
#include <string>
#include <vector>
#include <algorithm>
#include <fstream>
#include <sstream>
using namespace std;

// ======================================
// 1. STRUKTUR DATA PASIEN
// ======================================

struct Pasien {
    string id;
    string nama;
    int umur;
    string keluhan;

    bool bernapas;
    int suhu;
    int beratBadan;
    int nadi;
    int sistolik;
    int spo2;
    int gcs;
    bool pendarahan;

    string kode;
    int skor;
    string status;
};

vector<Pasien> antrean;
vector<Pasien> riwayat;


// ======================================
// 2. KLASIFIKASI TRIASE
// ======================================

void klasifikasi(Pasien &p) {

    if (!p.bernapas && p.nadi == 0) {
        p.kode = "HITAM";
        p.skor = 4;
    }
    else if (
        p.suhu <= 28 || p.suhu >= 39 ||
        p.beratBadan >= 100 && p.beratBadan <= 80 &&
        p.spo2 < 90 ||
        p.gcs <= 8 ||
        p.sistolik < 90 || p.sistolik > 200 ||
        p.nadi < 40 || p.nadi > 130 ||
        p.pendarahan == true
    ) {
        p.kode = "MERAH";
        p.skor = 1;
    }
    else if (
        p.suhu >= 37 && p.suhu <= 38 &&
        p.beratBadan >= 40 && p.beratBadan <= 80 &&
        (p.spo2 >= 90 && p.spo2 <= 94) ||
        (p.gcs >= 9 && p.gcs <= 13) ||
        (p.sistolik >= 90 && p.sistolik <= 100) ||
        (p.sistolik >= 160 && p.sistolik <= 200) ||
        (p.nadi >= 101 && p.nadi <= 130)
    ) {
        p.kode = "KUNING";
        p.skor = 2;
    }
    else {
        p.kode = "HIJAU";
        p.skor = 3;
    }
}

/*void kategoriUmur(Pasien &p) {

    switch(p.umur) {
    case 1:
        if (p.umur <= 15) {
        string = "Anak";
        break;
    }
    case 2:
        if (p.umur > 15 && p.umur <= 18) {
        string = "Remaja";
        break;
    }
    case 3:
        if (p.umur > 18 && p.umur <= 59) {
        string = "Dewasa";
        break;
    }
    case 4:
    if (p.umur > 60) {
        string = "Lansia";
        break;
    }
    default:
    cout << "Masukkan ulang umur.";
    cin >> p.umur;
}*/


/*void kategoriBeratBadan(Pasien &p) {
    switch(p.beratBadan) {
        case 1:
        if(p.umur <= 10 && )
    }
}*/


// ======================================
// 3. PENGURUTAN ANTREAN
// ======================================

void prioritySorting() {

    stable_sort(
        antrean.begin(),
        antrean.end(),
        [](const Pasien &a, const Pasien &b) {
            return a.skor < b.skor;
        }
    );
}


// ======================================
// 4. CEK ID PASIEN
// ======================================

bool idSudahAda(string id) {

    for (int i = 0; i < antrean.size(); i++) {
        if (antrean[i].id == id) {
            return true;
        }
    }

    for (int i = 0; i < riwayat.size(); i++) {
        if (riwayat[i].id == id) {
            return true;
        }
    }

    return false;
}


// ======================================
// 5. INPUT TANDA VITAL
// ======================================

void inputTandaVital(Pasien &p) {

    int jawab;

    cout << "\n=== DATA TANDA VITAL ===\n";

    cout << "Bernapas (1=Ya, 0=Tidak): ";
    cin >> jawab;
    p.bernapas = (jawab == 1);

    cout << "Suhu (0 - 50°C): ";
    cin >> p.suhu;

    cout << "Berat Badan (0 - 200kg): ";
    cin >> p.beratBadan;
    
    cout << "Nadi (0 - 250bpm): ";
    cin >> p.nadi;

    cout << "Sistolik (0 - 300mmHg): ";
    cin >> p.sistolik;

    cout << "SpO2 (0 - 100%): ";
    cin >> p.spo2;

    cout << "GCS (0 - 15): ";
    cin >> p.gcs;

    cout << "Pendarahan (1=Ya, 0=Tidak): ";
    cin >> jawab;
    p.pendarahan = (jawab == 1);
}


// ======================================
// 6. REGISTRASI PASIEN
// ======================================

void registrasi() {

    Pasien p;

    cout << "\n=== REGISTRASI PASIEN ===\n";

    cout << "ID Pasien: ";
    cin >> p.id;

    if (idSudahAda(p.id)) {
        cout << "ID pasien sudah terdaftar!\n";
        return;
    }

    cin.ignore();

    cout << "Nama Pasien: ";
    getline(cin, p.nama);

    cout << "Umur: ";
    cin >> p.umur;
    cin.ignore();

    cout << "Keluhan: ";
    getline(cin, p.keluhan);

    inputTandaVital(p);

    klasifikasi(p);

    p.status = "Antrean";

    antrean.push_back(p);

    prioritySorting();
    // Penyimpanan dilakukan setelah fungsi CSV tersedia
    cout << "\n=== HASIL REGISTRASI ===\n";
    cout << "ID Pasien   : " << p.id << endl;
    cout << "Nama        : " << p.nama << endl;
    cout << "Kode Triase : " << p.kode << endl;
    cout << "Skor        : " << p.skor << endl;
    cout << "Suhu        : " << p.suhu << endl;

    cout << "\nPasien berhasil didaftarkan!\n";
}


// ======================================
// 7. MENAMPILKAN ANTREAN
// ======================================

void tampilkanAntrean() {

    cout << "\n=== DAFTAR ANTREAN IGD ===\n";

    if (antrean.empty()) {
        cout << "Tidak ada pasien dalam antrean.\n";
        return;
    }

    cout << "---------------------------------------------\n";
    cout << "No\tID\tNama\t\tKode\n";
    cout << "---------------------------------------------\n";

    for (int i = 0; i < antrean.size(); i++) {

        cout << i + 1 << "\t"
             << antrean[i].id << "\t"
             << antrean[i].nama << "\t\t"
             << antrean[i].kode << endl;
    }

    cout << "---------------------------------------------\n";
    cout << "Total pasien: " << antrean.size() << endl;
}


// ======================================
// 8. MEMANGGIL PASIEN
// ======================================

void panggilPasien() {

    cout << "\n=== PEMANGGILAN PASIEN ===\n";

    if (antrean.empty()) {
        cout << "Tidak ada pasien dalam antrean.\n";
        return;
    }

    Pasien p = antrean[0];

    cout << "\nPasien yang dipanggil:\n";
    cout << "ID          : " << p.id << endl;
    cout << "Nama        : " << p.nama << endl;
    cout << "Umur        : " << p.umur << endl;
    cout << "Keluhan     : " << p.keluhan << endl;
    cout << "Kode Triase : " << p.kode << endl;

    p.status = "Dipanggil";

    riwayat.push_back(p);

    antrean.erase(antrean.begin());

    cout << "\nPasien berhasil dipindahkan ke riwayat.\n";
}


// ======================================
// 9. UPDATE TANDA VITAL
// ======================================

void updateTandaVital() {

    string cariID;
    bool ditemukan = false;

    cout << "\n=== UPDATE TANDA VITAL ===\n";
    cout << "Masukkan ID Pasien: ";
    cin >> cariID;

    for (int i = 0; i < antrean.size(); i++) {

        if (antrean[i].id == cariID) {

            ditemukan = true;

            cout << "\nPasien ditemukan!\n";
            cout << "Nama: " << antrean[i].nama << endl;

            inputTandaVital(antrean[i]);

            klasifikasi(antrean[i]);

            string kodeBaru = antrean[i].kode;
            int skorBaru = antrean[i].skor;

            prioritySorting();

            cout << "\nData berhasil diperbarui!\n";
            cout << "Kode Triase Baru: " << kodeBaru << endl;
            cout << "Skor Baru: " << skorBaru << endl;

            break;
        }
    }

    if (!ditemukan) {
        cout << "\nPasien tidak ditemukan dalam antrean.\n";
    }
}


// ======================================
// 10. MENAMPILKAN RIWAYAT
// ======================================

void tampilkanRiwayat() {

    cout << "\n=== RIWAYAT PASIEN ===\n";

    if (riwayat.empty()) {
        cout << "Belum ada riwayat pasien.\n";
        return;
    }

    for (int i = 0; i < riwayat.size(); i++) {

        cout << "\nPasien ke-" << i + 1 << endl;
        cout << "ID          : " << riwayat[i].id << endl;
        cout << "Nama        : " << riwayat[i].nama << endl;
        cout << "Kode Triase : " << riwayat[i].kode << endl;
        cout << "Status      : " << riwayat[i].status << endl;
    }
}


// ======================================
// 11. PENCARIAN PASIEN
// ======================================

void cariPasien() {

    string cariID;
    bool ditemukan = false;

    cout << "\n=== PENCARIAN DATA PASIEN ===\n";
    cout << "Masukkan ID Pasien: ";
    cin >> cariID;

    for (int i = 0; i < antrean.size(); i++) {

        if (antrean[i].id == cariID) {

            cout << "\nPasien ditemukan di ANTREAN AKTIF!\n";

            cout << "ID          : " << antrean[i].id << endl;
            cout << "Nama        : " << antrean[i].nama << endl;
            cout << "Umur        : " << antrean[i].umur << endl;
            cout << "Keluhan     : " << antrean[i].keluhan << endl;
            cout << "Kode Triase : " << antrean[i].kode << endl;
            cout << "Skor        : " << antrean[i].skor << endl;
            cout << "Status      : " << antrean[i].status << endl;

            ditemukan = true;
            break;
        }
    }

    if (!ditemukan) {

        for (int i = 0; i < riwayat.size(); i++) {

            if (riwayat[i].id == cariID) {

                cout << "\nPasien ditemukan di RIWAYAT!\n";

                cout << "ID          : " << riwayat[i].id << endl;
                cout << "Nama        : " << riwayat[i].nama << endl;
                cout << "Umur        : " << riwayat[i].umur << endl;
                cout << "Keluhan     : " << riwayat[i].keluhan << endl;
                cout << "Kode Triase : " << riwayat[i].kode << endl;
                cout << "Skor        : " << riwayat[i].skor << endl;
                cout << "Status      : " << riwayat[i].status << endl;

                ditemukan = true;
                break;
            }
        }
    }

    if (!ditemukan) {
        cout << "\nData pasien tidak ditemukan.\n";
    }
}


// ======================================
// 12. SIMPAN ANTREAN KE CSV
// ======================================

void simpanAntrean() {

    ofstream file("antrean_igd.csv");

    for (int i = 0; i < antrean.size(); i++) {

        file << antrean[i].id << ","
             << antrean[i].nama << ","
             << antrean[i].umur << ","
             << antrean[i].keluhan << ","
             << antrean[i].bernapas << ","
             << antrean[i].nadi << ","
             << antrean[i].sistolik << ","
             << antrean[i].spo2 << ","
             << antrean[i].gcs << ","
             << antrean[i].pendarahan << ","
             << antrean[i].kode << ","
             << antrean[i].skor << ","
             << antrean[i].status << endl;
    }

    file.close();
}


// ======================================
// 13. SIMPAN RIWAYAT KE CSV
// ======================================

void simpanRiwayat() {

    ofstream file("riwayat_igd.csv");

    for (int i = 0; i < riwayat.size(); i++) {

        file << riwayat[i].id << ","
             << riwayat[i].nama << ","
             << riwayat[i].umur << ","
             << riwayat[i].keluhan << ","
             << riwayat[i].bernapas << ","
             << riwayat[i].nadi << ","
             << riwayat[i].sistolik << ","
             << riwayat[i].spo2 << ","
             << riwayat[i].gcs << ","
             << riwayat[i].pendarahan << ","
             << riwayat[i].kode << ","
             << riwayat[i].skor << ","
             << riwayat[i].status << endl;
    }

    file.close();
}


// ======================================
// 14. MEMBACA DATA PASIEN DARI CSV
// ======================================

bool bacaPasien(string baris, Pasien &p) {

    string data;
    stringstream ss(baris);

    try {
        if (!getline(ss, p.id, ',')) return false;
        if (!getline(ss, p.nama, ',')) return false;

        if (!getline(ss, data, ',')) return false;
        p.umur = stoi(data);

        if (!getline(ss, p.keluhan, ',')) return false;

        if (!getline(ss, data, ',')) return false;
        p.bernapas = stoi(data);

        if (!getline(ss, data, ',')) return false;
        p.nadi = stoi(data);

        if (!getline(ss, data, ',')) return false;
        p.sistolik = stoi(data);

        if (!getline(ss, data, ',')) return false;
        p.spo2 = stoi(data);

        if (!getline(ss, data, ',')) return false;
        p.gcs = stoi(data);

        if (!getline(ss, data, ',')) return false;
        p.pendarahan = stoi(data);

        if (!getline(ss, p.kode, ',')) return false;

        if (!getline(ss, data, ',')) return false;
        p.skor = stoi(data);

        if (!getline(ss, p.status)) return false;
    }
    catch (...) {
        return false;
    }

    return true;
}


// ======================================
// 15. MEMUAT DATA DARI CSV
// ======================================

void muatData() {

    string baris;
    Pasien p;

    ifstream fileAntrean("antrean_igd.csv");

    while (getline(fileAntrean, baris)) {

        if (bacaPasien(baris, p)) {
            antrean.push_back(p);
        }
    }

    fileAntrean.close();

    ifstream fileRiwayat("riwayat_igd.csv");

    while (getline(fileRiwayat, baris)) {

        if (bacaPasien(baris, p)) {
            riwayat.push_back(p);
        }
    }

    fileRiwayat.close();

    prioritySorting();
}


// ======================================
// 16. PROGRAM UTAMA
// ======================================

int main() {
 
    int pilihan;

    muatData();

    do {

        cout << "\n====================================\n";
        cout << " SISTEM MANAJEMEN ANTREAN IGD\n";
        cout << "====================================\n";

        cout << "1. Registrasi dan Triase Pasien\n";
        cout << "2. Lihat Antrean\n";
        cout << "3. Panggil Pasien\n";
        cout << "4. Update Tanda Vital\n";
        cout << "5. Cari Data Pasien dan Riwayat\n";
        cout << "6. Lihat Seluruh Riwayat Pasien\n";
        cout << "0. Keluar\n";

        cout << "------------------------------------\n";
        cout << "Pilih Menu: ";
        cin >> pilihan;

        switch (pilihan) {

            case 1:
                registrasi();
                simpanAntrean();
                break;

            case 2:
                tampilkanAntrean();
                break;

            case 3:
                panggilPasien();
                simpanAntrean();
                simpanRiwayat();
                break;

            case 4:
                updateTandaVital();
                simpanAntrean();
                break;

            case 5:
                cariPasien();
                break;

            case 6:
                tampilkanRiwayat();
                break;

            case 0:
                simpanAntrean();
                simpanRiwayat();

                cout << "\nData berhasil disimpan.\n";
                cout << "Program selesai.\n";
                break;

            default:
                cout << "\nPilihan tidak valid!\n";
        }

    } while (pilihan != 0);

    return 0;
}
