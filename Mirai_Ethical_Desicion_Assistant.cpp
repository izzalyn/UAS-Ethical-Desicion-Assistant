#include <iostream>
#include <string>
#include <fstream>
#include <sstream>
#include <cstdlib>
#include <iomanip>
#include <limits>
using namespace std;

struct Skenario {
    string kategori, cerita, opsi[3];
    int skor[3][4];
    string konsekuensi[3];
};

struct Akun {
    string username, password, namaTampilan, role;
};

struct RiwayatEntry {
    string username, namaUser, mode, kategori, status;
    double indeks, skor, risiko;
};

void bersihkanBuffer() {
    cin.clear();
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
}

int bacaAngkaRentang(const string& prompt, int minVal, int maxVal) {
    int nilai = 0;
    while (true) {
        cout << prompt;
        if (cin >> nilai && nilai >= minVal && nilai <= maxVal) {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return nilai;
        }
        bersihkanBuffer();
        cout << "Input tidak valid! Masukkan angka (" << minVal << "-" << maxVal << ")." << endl;
    }
}

string bersihkanCSV(string teks) {
    for (size_t i = 0; i < teks.length(); i++) {
        if (teks[i] == ';' || teks[i] == '\n' || teks[i] == '\r') teks[i] = ' ';
    }
    return teks;
}

void bukaFileExcel(const string& namaFile) {
    ifstream cek(namaFile);
    if (!cek.good()) {
        cout << "File " << namaFile << " belum tersedia." << endl;
        return;
    }
    cek.close();
    cout << "Membuka " << namaFile << " di aplikasi spreadsheet..." << endl;
    string perintah = "start \"\" \"" + namaFile + "\"";
    system(perintah.c_str());
}

void inisialisasiDatabaseAwal() {
    system("if not exist \"C:\\MiraiData\" mkdir \"C:\\MiraiData\"");
    ifstream cekDb("C:\\MiraiData\\akun_mirai.csv");
    if (!cekDb.good() || cekDb.peek() == ifstream::traits_type::eof()) {
        ofstream initDb("C:\\MiraiData\\akun_mirai.csv");
        initDb << "username;password;nama_tampilan;role\nadmin;admin123;Administrator MIRAI;admin\n";
    }
    cekDb.close();

    ifstream cekRw("C:\\MiraiData\\riwayat_mirai.csv");
    if (!cekRw.good() || cekRw.peek() == ifstream::traits_type::eof()) {
        ofstream initRw("C:\\MiraiData\\riwayat_mirai.csv");
        initRw << "Username;Nama User;Mode;Kategori/Topik;Indeks Integritas;Skor Kelayakan (%);Risiko Etika (%);Status\n";
    }
    cekRw.close();
}

int muatSemuaRiwayat(RiwayatEntry daftar[], int maxData) {
    ifstream fileIn("C:\\MiraiData\\riwayat_mirai.csv");
    if (!fileIn.is_open()) return 0;
    string baris, idxStr, skorStr, risikoStr;
    getline(fileIn, baris);
    int total = 0;
    while (getline(fileIn, baris) && total < maxData) {
        if (baris.empty()) continue;
        stringstream ss(baris);
        getline(ss, daftar[total].username, ';');
        getline(ss, daftar[total].namaUser, ';');
        getline(ss, daftar[total].mode, ';');
        getline(ss, daftar[total].kategori, ';');
        getline(ss, idxStr, ';');
        getline(ss, skorStr, ';');
        getline(ss, risikoStr, ';');
        getline(ss, daftar[total].status, ';');
        daftar[total].indeks = idxStr.empty() ? 0.0 : stod(idxStr);
        daftar[total].skor = skorStr.empty() ? 0.0 : stod(skorStr);
        daftar[total].risiko = risikoStr.empty() ? 0.0 : stod(risikoStr);
        total++;
    }
    return total;
}

bool hapusAkunDariDatabase(const string& targetUsername) {
    ifstream fileIn("C:\\MiraiData\\akun_mirai.csv");
    if (!fileIn.is_open()) return false;
    string header, baris;
    getline(fileIn, header);
    Akun daftar[100];
    int total = 0;
    bool ditemukan = false;

    while (getline(fileIn, baris)) {
        if (baris.empty()) continue;
        stringstream ss(baris);
        Akun temp;
        getline(ss, temp.username, ';');
        getline(ss, temp.password, ';');
        getline(ss, temp.namaTampilan, ';');
        getline(ss, temp.role, ';');
        if (temp.username == targetUsername) {
            ditemukan = true;
            continue;
        }
        if (total < 100) daftar[total++] = temp;
    }
    fileIn.close();
    if (!ditemukan) return false;

    ofstream fileOut("C:\\MiraiData\\akun_mirai.csv");
    fileOut << "username;password;nama_tampilan;role\n";
    for (int i = 0; i < total; i++) {
        fileOut << daftar[i].username << ";" << daftar[i].password << ";"
            << daftar[i].namaTampilan << ";" << daftar[i].role << "\n";
    }
    return true;
}

bool prosesLoginAtauDaftar(string& usernameAktif, string& namaTerdaftar, string& roleAktif) {
    int pilihAuth = bacaAngkaRentang("[1.] Login\n[2.] Daftar Akun Baru\nPilih (1-2): ", 1, 2);

    if (pilihAuth == 2) {
        int pilihRole = bacaAngkaRentang("\nDaftar sebagai:\n[1.] User\n[2.] Admin\nPilih (1-2): ", 1, 2);
        Akun baru;
        if (pilihRole == 2) {
            string kode;
            cout << "Kode Akses Admin (MIRAI-ADMIN): ";
            getline(cin, kode);
            if (kode != "MIRAI-ADMIN") {
                cout << "Kode akses Admin salah!" << endl;
                return false;
            }
            baru.role = "admin";
        }
        else {
            baru.role = "user";
        }

        cout << "Buat Username       : "; getline(cin, baru.username);
        cout << "Buat Password       : "; getline(cin, baru.password);
        cout << "Nama Panggilan/Asli : "; getline(cin, baru.namaTampilan);
        baru.username = bersihkanCSV(baru.username);
        baru.password = bersihkanCSV(baru.password);
        baru.namaTampilan = bersihkanCSV(baru.namaTampilan);

        if (baru.username.empty() || baru.password.empty()) {
            cout << "Username dan password wajib diisi!" << endl;
            return false;
        }

        ifstream cekDup("C:\\MiraiData\\akun_mirai.csv");
        string baris, u;
        getline(cekDup, baris);
        while (getline(cekDup, baris)) {
            stringstream ss(baris);
            getline(ss, u, ';');
            if (u == baru.username) {
                cout << "Username sudah terdaftar!" << endl;
                return false;
            }
        }
        cekDup.close();

        namaTerdaftar = baru.namaTampilan.empty() ? baru.username : baru.namaTampilan;
        ofstream out("C:\\MiraiData\\akun_mirai.csv", ios::app);
        out << baru.username << ";" << baru.password << ";" << namaTerdaftar << ";" << baru.role << "\n";
        usernameAktif = baru.username;
        roleAktif = baru.role;
        cout << "Akun berhasil didaftarkan!" << endl;
        return true;
    }

    int loginAs = bacaAngkaRentang("\nLogin sebagai:\n[1.] User\n[2.] Admin\nPilih (1-2): ", 1, 2);
    string targetRole = (loginAs == 1) ? "user" : "admin";
    string inUser, inPass;
    cout << "Username : "; getline(cin, inUser);
    cout << "Password : "; getline(cin, inPass);

    ifstream fileIn("C:\\MiraiData\\akun_mirai.csv");
    string baris, u, p, n, r;
    getline(fileIn, baris);
    while (getline(fileIn, baris)) {
        if (baris.empty()) continue;
        stringstream ss(baris);
        getline(ss, u, ';'); getline(ss, p, ';'); getline(ss, n, ';'); getline(ss, r, ';');
        if (u == inUser && p == inPass && r == targetRole) {
            usernameAktif = u;
            namaTerdaftar = n.empty() ? u : n;
            roleAktif = r;
            cout << "Login berhasil!" << endl;
            return true;
        }
    }
    cout << "Username atau password salah." << endl;
    return false;
}

string prosesDanSimpanAnalisis(const string& user, const string& nama, const string& mode,
    const string& kategori, int h, int r, int e, int c, const string& catatanTambahan) {
    double indeks = (h * 0.40) + (r * 0.20) + (c * 0.30) + (e * 0.10);
    double kelayakan = indeks * 20.0;
    double risiko = 100.0 - kelayakan;
    bool butuhEval = (risiko > 35.0) || (h == 1) || (c == 1);
    string status = butuhEval ? "PERLU EVALUASI ULANG" : "KEPUTUSAN ETIS & AMAN";

    cout << fixed << setprecision(1);
    cout << "\n === HASIL ANALISIS MIRAI ===" << endl;
    cout << "Topik / Kategori  : " << kategori << endl;
    cout << "Indeks Integritas : " << indeks << " / 5.0" << endl;
    cout << "Skor Kelayakan    : " << kelayakan << "%" << endl;
    cout << "Indeks Risiko     : " << risiko << "%" << endl;
    cout << "Status Sistem     : " << status << endl;
    cout << "Catatan / Dampak  : " << catatanTambahan << endl;

    ofstream fileOut("C:\\MiraiData\\riwayat_mirai.csv", ios::app);
    if (fileOut.is_open()) {
        fileOut << fixed << setprecision(1)
            << user << ";" << nama << ";" << mode << ";" << kategori << ";"
            << indeks << ";" << kelayakan << ";" << risiko << ";" << status << "\n";
    }
    return status;
}

void jalankanModePanduan(const string& usernameAktif, const string& namaUser) {
    Skenario bankSoal[4] = {
        { "Academic & Responsibility", "Teman dekatmu minta titip absen karena kesiangan di kelas dosen ketat.",
         { "A. Bantu titip absen demi setia kawan.", "B. Menolak jujur dan menyuruhnya menyusul.", "C. Mengabaikan chat-nya." },
         { { 1,1,4,2 },{ 5,5,3,5 },{ 2,2,1,2 } },
         { "Melanggar aturan akademik demi solidaritas sesaat.", "Jujur dan tegas meski teman kecewa.", "Memicu salah paham." } },
        { "Teamwork & Integrity", "Anggota kelompok tidak kerja sama sekali tapi minta namanya dicantumkan.",
         { "A. Tetap cantumkan namanya supaya aman.", "B. Hapus namanya tanpa memberi tahu.", "C. Tegur terbuka dan beri batas waktu kontribusi." },
         { { 1,1,4,1 },{ 4,4,1,3 },{ 5,5,4,5 } },
         { "Tidak adil bagi tim dan membiarkan sifat lepas tanggung jawab.", "Tegas tapi rawan konflik mendadak.", "Adil sekaligus memberi kesempatan perbaikan." } },
        { "Family & Honesty", "Ada sisa uang pembelian buku kuliah dari orang tua saat uang jajan menipis.",
         { "A. Pakai sisa uang untuk jajan diam-diam.", "B. Kembalikan atau minta izin orang tua.", "C. Simpan diam-diam untuk jaga-jaga." },
         { { 1,1,1,2 },{ 5,5,5,5 },{ 2,3,2,3 } },
         { "Mengurangi kepercayaan orang tua.", "Transparan dan menjaga amanah keluarga.", "Kurang terbuka soal amanah uang." } },
        { "Daily Ethics & Finance", "Penjual kantin salah hitung dan memberi uang kembalian berlebih.",
         { "A. Simpan uangnya karena sedang butuh.", "B. Kembalikan kelebihan uang saat itu juga.", "C. Pergi menjauh dan tidak kembali." },
         { { 1,1,1,2 },{ 5,5,5,5 },{ 2,2,2,2 } },
         { "Penjual kantin menanggung kerugian.", "Integritas terjaga dan membantu penjual.", "Meninggalkan rasa bersalah." } }
    };

    cout << "\n === PILIH KATEGORI DILEMA === " << endl;
    for (int i = 0; i < 4; i++) cout << i + 1 << ". " << bankSoal[i].kategori << endl;
    int idxKat = bacaAngkaRentang("Pilih kategori (1-4): ", 1, 4) - 1;

    cout << "\n[" << bankSoal[idxKat].kategori << "] " << bankSoal[idxKat].cerita << endl;
    for (int i = 0; i < 3; i++) cout << bankSoal[idxKat].opsi[i] << endl;

    int idxOpsi = -1;
    while (idxOpsi == -1) {
        char aksi;
        cout << "Tindakanmu (A/B/C): ";
        cin >> aksi;
        bersihkanBuffer();
        if (aksi == 'A' || aksi == 'a') idxOpsi = 0;
        else if (aksi == 'B' || aksi == 'b') idxOpsi = 1;
        else if (aksi == 'C' || aksi == 'c') idxOpsi = 2;
        else cout << "Masukkan A, B, atau C." << endl;
    }

    int* s = bankSoal[idxKat].skor[idxOpsi];
    prosesDanSimpanAnalisis(usernameAktif, namaUser, "Mode Panduan", bankSoal[idxKat].kategori,
        s[0], s[1], s[2], s[3], bankSoal[idxKat].konsekuensi[idxOpsi]);
}

void jalankanModeKustom(const string& usernameAktif, const string& namaUser) {
    string masalah, rencana, teksKecil, kategori = "Umum / Personal";
    string keyAkad[5] = { "dosen", "kuliah", "tugas", "ujian", "absen" };
    string keyTim[5] = { "teman", "kelompok", "tim", "sahabat", "organisasi" };
    string keyKeu[5] = { "uang", "bayar", "hutang", "jajan", "harga" };

    cout << "\n === MODE KUSTOM: ANALISIS DILEMA PRIBADI === " << endl;
    cout << "Ceritakan dilema yang dihadapi : "; getline(cin, masalah);
    cout << "Rencana tindakan yang diambil  : "; getline(cin, rencana);

    teksKecil = masalah + " " + rencana;
    for (size_t i = 0; i < teksKecil.length(); i++) {
        if (teksKecil[i] >= 'A' && teksKecil[i] <= 'Z') teksKecil[i] += 32;
    }
    for (int i = 0; i < 5; i++) {
        if (teksKecil.find(keyAkad[i]) != string::npos) kategori = "Akademik & Kampus";
        else if (teksKecil.find(keyTim[i]) != string::npos) kategori = "Relasi & Kerja Tim";
        else if (teksKecil.find(keyKeu[i]) != string::npos) kategori = "Keuangan & Amanah";
    }

    cout << "[Topik terdeteksi: " << kategori << "] Nilai rencanamu (1-5):" << endl;
    int h = bacaAngkaRentang("1. Honesty (Kejujuran & transparansi)       : ", 1, 5);
    int r = bacaAngkaRentang("2. Responsibility (Tanggung jawab risiko)   : ", 1, 5);
    int e = bacaAngkaRentang("3. Empathy (Kepedulian terhadap orang lain) : ", 1, 5);
    int c = bacaAngkaRentang("4. Consequence (Dampak jangka panjang)      : ", 1, 5);

    string saran = "Rencanamu sudah seimbang di semua aspek etika.";
    if (h <= r && h <= e && h <= c && h < 4) saran = "Tingkatkan kejujuran dan keterbukaan fakta.";
    else if (r <= h && r <= e && r <= c && r < 4) saran = "Pastikan kamu siap menanggung konsekuensinya.";
    else if (c <= h && c <= r && c <= e && c < 4) saran = "Pertimbangkan risiko buruk jangka panjangnya.";
    else if (e < 4) saran = "Perhatikan dampak dan perasaan pihak lain.";

    prosesDanSimpanAnalisis(usernameAktif, namaUser, "Mode Kustom", kategori, h, r, e, c, saran);

    char butuhSaran;
    cout << "\nTampilkan rekomendasi tindakan alternatif? (Y/N): ";
    cin >> butuhSaran;
    bersihkanBuffer();
    if (butuhSaran == 'Y' || butuhSaran == 'y') {
        cout << "\n=== REKOMENDASI ALTERNATIF (" << kategori << ") ===" << endl;
        if (kategori == "Akademik & Kampus")
            cout << "- Komunikasikan kendala secara jujur ke dosen/akademik.\n- Tolak ajakan curang secara sopan dan atur jadwal prioritas." << endl;
        else if (kategori == "Relasi & Kerja Tim")
            cout << "- Diskusikan pembagian tugas secara terbuka dan tertulis.\n- Libatkan mediator jika komunikasi menemui jalan buntu." << endl;
        else if (kategori == "Keuangan & Amanah")
            cout << "- Pisahkan dana amanah dari uang pribadi sejak awal.\n- Segera kembalikan hak orang lain atau minta izin eksplisit." << endl;
        else
            cout << "- Tunda keputusan impulsif 24 jam untuk evaluasi dampak.\n- Pilih opsi dengan kerugian jangka panjang paling minimal." << endl;
    }
}

void tampilkanRiwayat(bool isAdmin, const string& usernameAktif, const string& namaUser) {
    RiwayatEntry daftar[300];
    int total = muatSemuaRiwayat(daftar, 300);
    int modeFilter = 1;

    if (isAdmin) {
        modeFilter = bacaAngkaRentang(
            "\n === AUDIT RIWAYAT PENGGUNA ===\n[1.] Semua Riwayat\n[2.] Hanya yang PERLU EVALUASI ULANG\nPilih (1-2): ", 1, 2
        );
    }

    int tampil = 0, aman = 0, eval = 0;
    cout << "\n === DATA RIWAYAT KEPUTUSAN (" << (isAdmin ? "GLOBAL" : namaUser) << ") ===" << endl;
    cout << string(110, '-') << endl;
    cout << left << setw(4) << "No" << setw(14) << "Username" << setw(13) << "Mode"
        << setw(26) << "Kategori / Topik" << right << setw(7) << "Indeks"
        << setw(7) << "Skor" << setw(7) << "Risiko" << "  " << left << "Status" << endl;
    cout << string(110, '-') << endl;

    cout << fixed << setprecision(1);
    for (int i = 0; i < total; i++) {
        if (!isAdmin && daftar[i].username != usernameAktif) continue;
        bool isAman = (daftar[i].status.find("KEPUTUSAN ETIS & AMAN") != string::npos);
        if (isAman) aman++; else eval++;
        if (isAdmin && modeFilter == 2 && isAman) continue;

        tampil++;
        cout << left << setw(4) << tampil << setw(14) << daftar[i].username << setw(13) << daftar[i].mode
            << setw(26) << daftar[i].kategori << right << setw(7) << daftar[i].indeks
            << setw(7) << daftar[i].skor << setw(7) << daftar[i].risiko << "  " << left << daftar[i].status << endl;
    }

    cout << string(110, '-') << endl;
    cout << "Total: " << (aman + eval) << " | Aman: " << aman << " | Perlu Evaluasi: " << eval << endl;

    if ((aman + eval) > 0) {
        int ekspor = bacaAngkaRentang("\nBuka laporan di Excel? ([1.] Ya / [0.] Kembali): ", 0, 1);
        if (ekspor == 1) {
            if (isAdmin) {
                bukaFileExcel("C:\\MiraiData\\riwayat_mirai.csv");
            }
            else {
                string filePribadi = "riwayat_" + usernameAktif + ".csv";
                ofstream dst(filePribadi);
                dst << fixed << setprecision(1)
                    << "Username;Nama User;Mode;Kategori/Topik;Indeks Integritas;Skor Kelayakan (%);Risiko Etika (%);Status\n";
                for (int i = 0; i < total; i++) {
                    if (daftar[i].username == usernameAktif) {
                        dst << daftar[i].username << ";" << daftar[i].namaUser << ";" << daftar[i].mode << ";"
                            << daftar[i].kategori << ";" << daftar[i].indeks << ";" << daftar[i].skor << ";"
                            << daftar[i].risiko << ";" << daftar[i].status << "\n";
                    }
                }
                dst.close();
                bukaFileExcel(filePribadi);
            }
        }
    }
}

void rekapStatistikTrenRisiko() {
    RiwayatEntry daftar[300];
    int total = muatSemuaRiwayat(daftar, 300);
    if (total == 0) {
        cout << "\nBelum ada data riwayat untuk dihitung statistiknya." << endl;
        return;
    }

    string katUnik[50];
    int jmlKasus[50] = { 0 }, jmlEval[50] = { 0 }, totalKat = 0, idxRawan = 0;
    double sumIndeks[50] = { 0 }, sumRisiko[50] = { 0 }, gIndeks = 0, gSkor = 0, gRisiko = 0;

    for (int i = 0; i < total; i++) {
        gIndeks += daftar[i].indeks; gSkor += daftar[i].skor; gRisiko += daftar[i].risiko;
        bool perluEval = (daftar[i].status.find("PERLU EVALUASI ULANG") != string::npos);
        int idx = -1;
        for (int j = 0; j < totalKat; j++) if (katUnik[j] == daftar[i].kategori) idx = j;
        if (idx == -1 && totalKat < 50) { idx = totalKat++; katUnik[idx] = daftar[i].kategori; }
        jmlKasus[idx]++;
        sumIndeks[idx] += daftar[i].indeks;
        sumRisiko[idx] += daftar[i].risiko;
        if (perluEval) jmlEval[idx]++;
    }

    cout << "\n === REKAP STATISTIK & TREN RISIKO SISTEM ===" << endl;
    cout << string(85, '-') << endl;
    cout << left << setw(30) << "Kategori / Topik" << right << setw(10) << "Kasus"
        << setw(14) << "Perlu Eval" << setw(15) << "Rata2 Indeks" << setw(15) << "Rata2 Risiko" << endl;
    cout << string(85, '-') << endl;

    cout << fixed << setprecision(1);
    for (int i = 0; i < totalKat; i++) {
        cout << left << setw(30) << katUnik[i] << right << setw(10) << jmlKasus[i]
            << setw(14) << jmlEval[i] << setw(15) << (sumIndeks[i] / jmlKasus[i])
            << setw(14) << (sumRisiko[i] / jmlKasus[i]) << "%" << endl;
        if (jmlEval[i] > jmlEval[idxRawan]) idxRawan = i;
    }
    cout << string(85, '-') << endl;
    cout << "Rata-rata Global -> Indeks: " << (gIndeks / total) << "/5.0 | Kelayakan: "
        << (gSkor / total) << "% | Risiko: " << (gRisiko / total) << "%" << endl;
    cout << "Topik Paling Rawan -> " << katUnik[idxRawan] << " (" << jmlEval[idxRawan] << " kasus perlu evaluasi)" << endl;
}

bool kelolaAkun(bool isAdmin, const string& usernameAktif) {
    if (!isAdmin) {
        cout << "\n === HAPUS AKUN PRIBADI ===" << endl;
        string pass;
        cout << "Masukkan password untuk konfirmasi hapus akun '" << usernameAktif << "' (atau BATAL): ";
        getline(cin, pass);
        ifstream fileIn("C:\\MiraiData\\akun_mirai.csv");
        string baris, u, p;
        getline(fileIn, baris);
        while (getline(fileIn, baris)) {
            stringstream ss(baris);
            getline(ss, u, ';'); getline(ss, p, ';');
            if (u == usernameAktif && p == pass && hapusAkunDariDatabase(usernameAktif)) {
                cout << "Akun berhasil dihapus. Program keluar." << endl;
                return true;
            }
        }
        cout << "Penghapusan akun dibatalkan / password salah." << endl;
        return false;
    }

    while (true) {
        ifstream fileIn("C:\\MiraiData\\akun_mirai.csv");
        string baris;
        Akun daftar[100];
        int total = 0;
        getline(fileIn, baris);
        cout << "\n === DATABASE AKUN (C:\\MiraiData\\akun_mirai.csv) ===" << endl;
        cout << left << setw(5) << "No" << setw(18) << "Username" << setw(22) << "Nama" << setw(12) << "Role" << endl;
        while (getline(fileIn, baris) && total < 100) {
            if (baris.empty()) continue;
            stringstream ss(baris);
            getline(ss, daftar[total].username, ';');
            getline(ss, daftar[total].password, ';');
            getline(ss, daftar[total].namaTampilan, ';');
            getline(ss, daftar[total].role, ';');
            cout << left << setw(5) << (total + 1) << setw(18) << daftar[total].username
                << setw(22) << daftar[total].namaTampilan << setw(12) << daftar[total].role << endl;
            total++;
        }
        fileIn.close();

        int pil = bacaAngkaRentang("\n[1.] Hapus Akun  [2.] Buka Excel  [0.] Kembali: ", 0, 2);
        if (pil == 0) return false;
        if (pil == 2) bukaFileExcel("C:\\MiraiData\\akun_mirai.csv");
        if (pil == 1 && total > 0) {
            string rentang = (total == 1) ? "ketik 1" : ("1-" + to_string(total));
            int no = bacaAngkaRentang("Nomor akun yang dihapus (" + rentang + ", 0 batal): ", 0, total);
            if (no > 0) {
                string target = daftar[no - 1].username;
                if (hapusAkunDariDatabase(target)) {
                    cout << "Akun '" << target << "' dihapus!" << endl;
                    if (target == usernameAktif) return true;
                }
            }
        }
    }
}

int main() {
    inisialisasiDatabaseAwal();
    string usernameAktif, namaUser, roleUser;
    bool sudahLogin = false;

    cout << "========================================\n      MIRAI - DECISION ASSISTANT\n========================================" << endl;
    for (int i = 1; i <= 3 && !sudahLogin; i++) {
        if (prosesLoginAtauDaftar(usernameAktif, namaUser, roleUser)) sudahLogin = true;
        else if (i < 3) cout << "Sisa percobaan: " << (3 - i) << "\n" << endl;
    }
    if (!sudahLogin) return 0;

    bool berjalan = true;
    while (berjalan) {
        bool isAdmin = (roleUser == "admin");
        string menuPrompt = "\n========================================\n DASHBOARD " +
            string(isAdmin ? "ADMIN : " : "USER : ") + namaUser +
            "\n========================================\n"
            "[1.] Mode Panduan (Simulasi Skenario)\n"
            "[2.] Mode Kustom (Analisis Dilema Pribadi)\n" +
            string(isAdmin ? "[3.] Audit & Rekap Riwayat Semua Pengguna\n[4.] Manajemen Database Akun\n[5.] Rekap Statistik & Tren Risiko Sistem\n"
                : "[3.] Riwayat & Statistik Pribadi Saya\n[4.] Tentang MIRAI & Rumus Penilaian\n[5.] Hapus Akun Saya\n") +
            "[6.] Keluar\nPilihan (1-6): ";

        int menu = bacaAngkaRentang(menuPrompt, 1, 6);
        switch (menu) {
        case 1: jalankanModePanduan(usernameAktif, namaUser); break;
        case 2: jalankanModeKustom(usernameAktif, namaUser); break;
        case 3: tampilkanRiwayat(isAdmin, usernameAktif, namaUser); break;
        case 4:
            if (isAdmin) { if (kelolaAkun(true, usernameAktif)) berjalan = false; }
            else cout << "\nMIRAI menggunakan Weighted Sum Model: Honesty 40%, Consequence 30%, Responsibility 20%, Empathy 10%." << endl;
            break;
        case 5:
            if (isAdmin) rekapStatistikTrenRisiko();
            else if (kelolaAkun(false, usernameAktif)) berjalan = false;
            break;
        case 6:
            cout << "Terima kasih telah menggunakan MIRAI, " << namaUser << "!" << endl;
            berjalan = false;
            break;
        }
    }
    return 0;
}