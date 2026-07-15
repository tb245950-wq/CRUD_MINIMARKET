#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <ctime>
#include <cstdlib>
#include <limits>
#include "json.hpp"

using json = nlohmann::json;
using namespace std;

// Struktur Data
struct User {
    string id;
    string username;
    string password;
    string role; // admin, gudang, kasir, pic
    string token;
    bool aktif = true;
};

struct Barang {
    string kode;
    string nama;
    int stok;
    double harga;
    string kategori;
};

struct Log {
    string waktu;
    string pengguna;
    string aksi;
    string keterangan;
};

// Lokasi File Database
const string DB_USER = "user.json";
const string DB_BARANG = "barang.json";
const string DB_LOG = "log.json";

// Fungsi Bantuan
string getWaktuSekarang() {
    time_t now = time(nullptr);
    char buf[80];
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", localtime(&now));
    return string(buf);
}

string buatToken() {
    srand((unsigned int)time(nullptr));
    return "TOKEN-" + to_string(rand() % 900000 + 100000);
}

string buatIDUnik() {
    return "USR-" + to_string(rand() % 9000 + 1000);
}

// Simpan & Baca JSON
void simpanJSON(const string& path, const json& data) {
    ofstream file(path);
    if (file.is_open()) {
        file << data.dump(4);
        file.close();
    }
}

json bacaJSON(const string& path) {
    json data = json::array();
    ifstream file(path);
    if (file.is_open()) {
        file >> data;
        file.close();
    } else {
        simpanJSON(path, data);
    }
    return data;
}

// Catat Log Aktivitas
void catatLog(const string& pengguna, const string& aksi, const string& keterangan) {
    json logData = bacaJSON(DB_LOG);
    logData.push_back({
        {"waktu", getWaktuSekarang()},
        {"pengguna", pengguna},
        {"aksi", aksi},
        {"keterangan", keterangan}
    });
    simpanJSON(DB_LOG, logData);
}

// Cek Username Sudah Ada
bool usernameSudahAda(const string& username) {
    json data = bacaJSON(DB_USER);
    for (const auto& u : data) {
        if (u["username"] == username) return true;
    }
    return false;
}

// =====================================
// Fitur Register / Daftar Akun
// =====================================
void registerAkun() {
    cout << "\n=== DAFTAR AKUN BARU ===" << endl;
    string user, pass, konfirmPass;

    cout << "Username: "; cin >> user;
    if (usernameSudahAda(user)) {
        cout << "❌ Username sudah digunakan!" << endl;
        return;
    }

    cout << "Password: "; cin >> pass;
    cout << "Konfirmasi Password: "; cin >> konfirmPass;
    if (pass != konfirmPass) {
        cout << "❌ Password tidak cocok!" << endl;
        return;
    }

    json data = bacaJSON(DB_USER);
    data.push_back({
        {"id", buatIDUnik()},
        {"username", user},
        {"password", pass},
        {"role", "kasir"}, // default peran untuk pendaftar mandiri
        {"token", ""},
        {"aktif", true}
    });

    simpanJSON(DB_USER, data);
    catatLog(user, "REGISTER", "Akun baru dibuat secara mandiri");
    cout << "✅ Pendaftaran berhasil! Akun dibuat dengan peran: kasir" << endl;
}

// =====================================
// Fitur Reset Password
// =====================================
void resetPassword(const User& aktip) {
    cout << "\n=== RESET PASSWORD ===" << endl;
    string passLama, passBaru, konfirmBaru;

    cout << "Masukkan Password Lama: "; cin >> passLama;
    if (passLama != aktip.password) {
        cout << "❌ Password lama salah!" << endl;
        return;
    }

    cout << "Password Baru: "; cin >> passBaru;
    cout << "Konfirmasi Password Baru: "; cin >> konfirmBaru;
    if (passBaru != konfirmBaru) {
        cout << "❌ Password baru tidak cocok!" << endl;
        return;
    }

    json data = bacaJSON(DB_USER);
    for (auto& u : data) {
        if (u["id"] == aktip.id) {
            u["password"] = passBaru;
            simpanJSON(DB_USER, data);
            catatLog(aktip.username, "RESET PASSWORD", "Password berhasil diubah");
            cout << "✅ Password berhasil diperbarui!" << endl;
            return;
        }
    }
}

// =====================================
// Sistem Login
// =====================================
User login() {
    json users = bacaJSON(DB_USER);
    string user, pass;
    cout << "\n=== LOGIN SISTEM MINIMARKET ===" << endl;
    cout << "Username: "; cin >> user;
    cout << "Password: "; cin >> pass;

    for (auto& u : users) {
        if (u["username"] == user && u["password"] == pass) {
            if (!u["aktif"]) {
                cout << "❌ Akun ini sudah dinonaktifkan!" << endl;
                return {"", "", "", "", ""};
            }
            string token = buatToken();
            u["token"] = token;
            simpanJSON(DB_USER, users);
            catatLog(user, "LOGIN", "Berhasil masuk | Peran: " + string(u["role"]));
            return {
                u["id"],
                u["username"],
                u["password"],
                u["role"],
                token,
                u["aktif"]
            };
        }
    }
    cout << "❌ Username atau Password salah!" << endl;
    return {"", "", "", "", ""};
}

// =====================================
// Manajemen Pengguna (Hanya Admin)
// =====================================
void menuPengguna(const User& aktip) {
    if (aktip.role != "admin") {
        cout << "❌ Hanya Admin yang bisa mengakses menu ini!" << endl;
        return;
    }

    int pilih;
    do {
        cout << "\n=== MANAJEMEN PENGGUNA ===" << endl;
        cout << "1. Buat Akun Baru + Tentukan Peran" << endl;
        cout << "2. Lihat Semua Pengguna" << endl;
        cout << "3. Ubah Data & Peran Pengguna" << endl;
        cout << "4. Aktif/Nonaktif Akun" << endl;
        cout << "5. Hapus Akun" << endl;
        cout << "6. Kembali" << endl;
        cout << "Pilih menu: ";
        cin >> pilih;
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        json data = bacaJSON(DB_USER);
        if (pilih == 1) {
            User u;
            u.id = buatIDUnik();
            cout << "Username: "; cin >> u.username;
            if (usernameSudahAda(u.username)) {
                cout << "❌ Username sudah dipakai!" << endl;
                continue;
            }
            cout << "Password: "; cin >> u.password;
            cout << "Peran (admin/gudang/kasir/pic): "; cin >> u.role;
            u.aktif = true;

            data.push_back({
                {"id", u.id},
                {"username", u.username},
                {"password", u.password},
                {"role", u.role},
                {"token", ""},
                {"aktif", u.aktif}
            });

            simpanJSON(DB_USER, data);
            catatLog(aktip.username, "BUAT AKUN", "ID: " + u.id + " | Peran: " + u.role);
            cout << "✅ Akun berhasil dibuat!" << endl;
        }
        else if (pilih == 2) {
            cout << "\n--- Daftar Pengguna ---" << endl;
            for (const auto& u : data) {
                cout << "ID: " << u["id"]
                     << " | User: " << u["username"]
                     << " | Peran: " << u["role"]
                     << " | Status: " << (u["aktif"] ? "Aktif" : "Nonaktif") << endl;
            }
        }
        else if (pilih == 3) {
            string id;
            cout << "Masukkan ID Pengguna: "; cin >> id;
            bool ketemu = false;
            for (auto& u : data) {
                if (u["id"] == id) {
                    cout << "Username baru: "; cin >> u["username"];
                    cout << "Password baru: "; cin >> u["password"];
                    cout << "Peran baru (admin/gudang/kasir/pic): "; cin >> u["role"];
                    ketemu = true;
                    break;
                }
            }
            if (ketemu) {
                simpanJSON(DB_USER, data);
                catatLog(aktip.username, "UBAH PENGGUNA", "ID: " + id);
                cout << "✅ Data berhasil diperbarui!" << endl;
            } else {
                cout << "❌ ID tidak ditemukan!" << endl;
            }
        }
        else if (pilih == 4) {
            string id;
            cout << "Masukkan ID Pengguna: "; cin >> id;
            for (auto& u : data) {
                if (u["id"] == id) {
                    u["aktif"] = !u["aktif"];
                    simpanJSON(DB_USER, data);
                    catatLog(aktip.username, "UBAH STATUS", "ID: " + id + " -> " + (u["aktif"] ? "Aktif" : "Nonaktif"));
                    cout << "✅ Status diubah menjadi: " << (u["aktif"] ? "Aktif" : "Nonaktif") << endl;
                    break;
                }
            }
        }
        else if (pilih == 5) {
            string id;
            cout << "Masukkan ID Pengguna: "; cin >> id;
            json baru;
            for (const auto& u : data) if (u["id"] != id) baru.push_back(u);
            simpanJSON(DB_USER, baru);
            catatLog(aktip.username, "HAPUS PENGGUNA", "ID: " + id);
            cout << "✅ Akun berhasil dihapus!" << endl;
        }
    } while (pilih != 6);
}

// =====================================
// Manajemen Barang
// =====================================
void menuBarang(const User& aktip) {
    int pilih;
    do {
        cout << "\n=== MANAJEMEN BARANG ===" << endl;
        cout << "1. Lihat Semua Barang" << endl;
        cout << "2. Tambah Barang" << endl;
        cout << "3. Ubah Stok / Harga" << endl;
        cout << "4. Hapus Barang" << endl;
        cout << "5. Kembali" << endl;
        cout << "Pilih menu: ";
        cin >> pilih;
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        json data = bacaJSON(DB_BARANG);
        if (pilih == 1) {
            for (const auto& b : data) {
                cout << "Kode: " << b["kode"]
                     << " | Nama: " << b["nama"]
                     << " | Stok: " << b["stok"]
                     << " | Harga: Rp" << b["harga"]
                     << " | Kategori: " << b["kategori"] << endl;
            }
        }
        else if (pilih == 2) {
            if (aktip.role != "admin" && aktip.role != "gudang") {
                cout << "❌ Tidak punya izin menambah barang!" << endl;
                continue;
            }
            Barang b;
            cout << "Kode Barang: "; cin >> b.kode;
            cout << "Nama Barang: "; cin.ignore(); getline(cin, b.nama);
            cout << "Stok Awal: "; cin >> b.stok;
            cout << "Harga Satuan: "; cin >> b.harga;
            cout << "Kategori: "; cin >> b.kategori;

            data.push_back({
                {"kode", b.kode},
                {"nama", b.nama},
                {"stok", b.stok},
                {"harga", b.harga},
                {"kategori", b.kategori}
            });

            simpanJSON(DB_BARANG, data);
            catatLog(aktip.username, "TAMBAH BARANG", "Kode: " + b.kode);
            cout << "✅ Barang berhasil ditambahkan!" << endl;
        }
        else if (pilih == 3) {
            if (aktip.role == "kasir") {
                cout << "❌ Kasir hanya bisa melihat data!" << endl;
                continue;
            }
            string kode;
            cout << "Masukkan Kode Barang: "; cin >> kode;
            for (auto& b : data) {
                if (b["kode"] == kode) {
                    cout << "Stok baru: "; cin >> b["stok"];
                    cout << "Harga baru: "; cin >> b["harga"];
                    simpanJSON(DB_BARANG, data);
                    catatLog(aktip.username, "UBAH BARANG", "Kode: " + kode);
                    cout << "✅ Data barang diperbarui!" << endl;
                    break;
                }
            }
        }
        else if (pilih == 4) {
            if (aktip.role != "admin") {
                cout << "❌ Hanya Admin yang bisa menghapus barang!" << endl;
                continue;
            }
            string kode;
            cout << "Masukkan Kode Barang: "; cin >> kode;
            json baru;
            for (const auto& b : data) if (b["kode"] != kode) baru.push_back(b);
            simpanJSON(DB_BARANG, baru);
            catatLog(aktip.username, "HAPUS BARANG", "Kode: " + kode);
            cout << "✅ Barang dihapus!" << endl;
        }
    } while (pilih != 5);
}

// =====================================
// Lihat Log Aktivitas
// =====================================
void menuLog(const User& aktip) {
    if (aktip.role != "admin") {
        cout << "❌ Hanya Admin yang bisa melihat log!" << endl;
        return;
    }
    json log = bacaJSON(DB_LOG);
    cout << "\n=== LOG AKTIVITAS ===" << endl;
    for (const auto& l : log) {
        cout << "[" << l["waktu"] << "] "
             << l["pengguna"] << " | "
             << l["aksi"] << " | "
             << l["keterangan"] << endl;
    }
}

// =====================================
// Menu Utama Setelah Login
// =====================================
void menuUtama(const User& aktip) {
    if (aktip.username.empty()) return;
    int pilih;
    do {
        cout << "\n=== MENU UTAMA ===" << endl;
        cout << "Pengguna: " << aktip.username << " | Peran: " << aktip.role << endl;
        cout << "1. Reset Password" << endl;
        cout << "2. Manajemen Pengguna" << endl;
        cout << "3. Manajemen Barang" << endl;
        cout << "4. Lihat Log Aktivitas" << endl;
        cout << "5. Keluar" << endl;
        cout << "Pilih menu: ";
        cin >> pilih;

        switch (pilih) {
            case 1: resetPassword(aktip); break;
            case 2: menuPengguna(aktip); break;
            case 3: menuBarang(aktip); break;
            case 4: menuLog(aktip); break;
            case 5: cout << "👋 Keluar dari sistem." << endl; return;
            default: cout << "Pilihan tidak valid!" << endl;
        }
    } while (true);
}

// =====================================
// Inisialisasi Admin Awal
// =====================================
void inisialisasiAdmin() {
    json data = bacaJSON(DB_USER);
    bool adaAdmin = false;
    for (const auto& u : data) {
        if (u["role"] == "admin") { adaAdmin = true; break; }
    }
    if (!adaAdmin) {
        data.push_back({
            {"id", "A001"},
            {"username", "admin"},
            {"password", "admin123"},
            {"role", "admin"},
            {"token", ""},
            {"aktif", true}
        });
        simpanJSON(DB_USER, data);
        cout << "ℹ️ Akun Admin awal dibuat: Username=admin | Password=admin123" << endl;
    }
}

// =====================================
// Menu Awal Program
// =====================================
void menuAwal() {
    int pilih;
    do {
        cout << "\n=== SISTEM MINIMARKET ===" << endl;
        cout << "1. Login" << endl;
        cout << "2. Daftar Akun Baru" << endl;
        cout << "3. Keluar" << endl;
        cout << "Pilih: ";
        cin >> pilih;

        if (pilih == 1) {
            User pengguna = login();
            if (!pengguna.username.empty()) menuUtama(pengguna);
        } else if (pilih == 2) {
            registerAkun();
        } else if (pilih == 3) {
            cout << "Sampai jumpa!" << endl;
            exit(0);
        }
    } while (true);
}

// =====================================
// Main Program
// =====================================
int main() {
    inisialisasiAdmin();
    menuAwal();
    return 0;
}