#pragma once

// =====================================================================
//  MIRAI - Decision Assistant (versi GUI, C++/CLI + Windows Forms)
//  Seluruh tampilan dibuat lewat kode di BangunUI(), tanpa designer.
//  Logika penilaian & format CSV sama dengan versi terminal.
// =====================================================================

namespace MiraiGUI {

	using namespace System;
	using namespace System::Collections::Generic;
	using namespace System::Windows::Forms;
	using namespace System::Drawing;
	using namespace System::IO;
	using namespace System::Globalization;

	// ---------------------------------------------------------------
	//  DATA: setara struct Skenario di versi terminal
	// ---------------------------------------------------------------
	public ref class Skenario {
	public:
		String^ kategori;
		String^ cerita;
		array<String^>^ opsi;
		array<int>^ skor;            // 3 opsi x 4 aspek (H, R, E, C), berurutan
		array<String^>^ konsekuensi;
		Skenario(String^ k, String^ c, array<String^>^ o, array<int>^ s, array<String^>^ ko) {
			kategori = k; cerita = c; opsi = o; skor = s; konsekuensi = ko;
		}
	};

	// ---------------------------------------------------------------
	//  LOGIKA: rumus Weighted Sum Model
	// ---------------------------------------------------------------
	public ref class Hasil {
	public:
		double indeks, skor, risiko;
		bool evaluasi;
		String^ status;
	};

	public ref class Penilaian {
	public:
		static Hasil^ Hitung(int h, int r, int e, int c) {
			Hasil^ x = gcnew Hasil();
			x->indeks = (h * 0.40) + (r * 0.20) + (c * 0.30) + (e * 0.10);
			x->skor = x->indeks * 20.0;
			x->risiko = 100.0 - x->skor;
			x->evaluasi = (x->risiko > 35.0) || (h == 1) || (c == 1);
			if (x->evaluasi) x->status = L"PERLU EVALUASI ULANG";
			else x->status = L"KEPUTUSAN ETIS & AMAN";
			return x;
		}
		static String^ F1(double v) { return v.ToString(L"F1", CultureInfo::InvariantCulture); }
		static String^ Pilih(bool kondisi, String^ a, String^ b) { if (kondisi) return a; return b; }
	};

	// ---------------------------------------------------------------
	//  FILE CSV: akun_mirai.csv & riwayat_mirai.csv (format sama dgn terminal)
	// ---------------------------------------------------------------
	public ref class Db {
	public:
		literal String^ FOLDER = L"C:\\MiraiData\\";
		literal String^ AKUN = L"C:\\MiraiData\\akun_mirai.csv";
		literal String^ RIWAYAT = L"C:\\MiraiData\\riwayat_mirai.csv";
		literal String^ H_AKUN = L"username;password;nama_tampilan;role";
		literal String^ H_RIWAYAT = L"Username;Nama User;Mode;Kategori/Topik;Indeks Integritas;Skor Kelayakan (%);Risiko Etika (%);Status";
		literal String^ KODE_ADMIN = L"MIRAI-ADMIN";

		static bool AdaIsi(String^ f) {
			return File::Exists(f) && (gcnew FileInfo(f))->Length > 0;
		}
		static void Inisialisasi() {
			if (!Directory::Exists(FOLDER)) Directory::CreateDirectory(FOLDER);
			if (!AdaIsi(AKUN)) File::WriteAllText(AKUN, H_AKUN + L"\nadmin;admin123;Administrator MIRAI;admin\n");
			if (!AdaIsi(RIWAYAT)) File::WriteAllText(RIWAYAT, H_RIWAYAT + L"\n");
		}
		static String^ Bersih(String^ t) {
			return t->Replace(L';', L' ')->Replace(L'\n', L' ')->Replace(L'\r', L' ');
		}
		static double Num(String^ s) {
			double v = 0;
			if (!Double::TryParse(s, NumberStyles::Float, CultureInfo::InvariantCulture, v)) v = 0;
			return v;
		}
		// Membaca semua baris; tetap bisa jalan walau file sedang dibuka di Excel
		static array<String^>^ BacaBaris(String^ file) {
			FileStream^ fs = gcnew FileStream(file, FileMode::Open, FileAccess::Read, FileShare::ReadWrite);
			StreamReader^ sr = gcnew StreamReader(fs, System::Text::Encoding::UTF8);
			List<String^>^ hasil = gcnew List<String^>();
			String^ s = sr->ReadLine();
			while (s != nullptr) {
				hasil->Add(s);
				s = sr->ReadLine();
			}
			sr->Close();
			return hasil->ToArray();
		}
		static void TambahBaris(String^ file, String^ baris) {
			File::AppendAllText(file, baris + L"\n");
		}
		// Tiap elemen: [0]username [1]nama [2]mode [3]kategori [4]indeks [5]skor [6]risiko [7]status
		static List<array<String^>^>^ MuatRiwayat() {
			List<array<String^>^>^ daftar = gcnew List<array<String^>^>();
			if (!File::Exists(RIWAYAT)) return daftar;
			array<String^>^ b = BacaBaris(RIWAYAT);
			for (int i = 1; i < b->Length; i++) {
				if (b[i]->Trim()->Length == 0) continue;
				array<String^>^ f = b[i]->Split(L';');
				if (f->Length < 8) continue;
				daftar->Add(f);
			}
			return daftar;
		}
		static bool HapusAkun(String^ target) {
			array<String^>^ b = BacaBaris(AKUN);
			System::Text::StringBuilder^ sb = gcnew System::Text::StringBuilder();
			sb->Append(H_AKUN);
			sb->Append(L"\n");
			bool ada = false;
			for (int i = 1; i < b->Length; i++) {
				if (b[i]->Trim()->Length == 0) continue;
				array<String^>^ f = b[i]->Split(L';');
				if (f[0]->Equals(target)) { ada = true; continue; }
				sb->Append(b[i]);
				sb->Append(L"\n");
			}
			if (ada) File::WriteAllText(AKUN, sb->ToString());
			return ada;
		}
	};

	// ---------------------------------------------------------------
	//  FORM UTAMA
	// ---------------------------------------------------------------
	public ref class MainForm : public System::Windows::Forms::Form {
	public:
		MainForm(void) {
			Db::Inisialisasi();
			cAksen = Color::FromArgb(15, 118, 110);
			cMuted = Color::FromArgb(107, 106, 101);
			cText = Color::FromArgb(29, 29, 27);
			cOk = Color::FromArgb(21, 128, 61);
			cBad = Color::FromArgb(185, 28, 28);
			percobaan = 0;
			modeDaftar = false;
			adalahAdmin = false;
			InitBank();
			BangunUI();
		}

	private:
		// ----- state -----
		array<Skenario^>^ bank;
		String^ usernameAktif;
		String^ namaUser;
		bool adalahAdmin;
		int percobaan;
		bool modeDaftar;
		String^ kategoriKustom;
		String^ kustomTerakhir;
		Color cAksen, cMuted, cText, cOk, cBad;

		// ----- auth -----
		Panel^ pnlAuth;
		Label^ lblAuthJudul; Label^ lblUser; Label^ lblPass; Label^ lblNama; Label^ lblPeran; Label^ lblKode; Label^ lblPesan;
		TextBox^ txtUser; TextBox^ txtPass; TextBox^ txtNama; TextBox^ txtKode;
		ComboBox^ cmbPeran;
		Button^ btnAuth; Button^ btnGanti;

		// ----- main -----
		Panel^ pnlMain; Label^ lblSapa; Button^ btnKeluar; TabControl^ tabs;
		TabPage^ tabPanduan; TabPage^ tabKustom; TabPage^ tabRiwayat; TabPage^ tabAkunAdmin;
		TabPage^ tabStatistik; TabPage^ tabTentang; TabPage^ tabAkunUser;

		// panduan
		ComboBox^ cmbKategori; Label^ lblCerita; array<RadioButton^>^ rbOpsi; RichTextBox^ rtbPanduan;
		// kustom
		TextBox^ txtMasalah; TextBox^ txtRencana; array<NumericUpDown^>^ nudAspek; Button^ btnSaran; RichTextBox^ rtbKustom;
		// riwayat
		Label^ lblRwJudul; Label^ lblStat; ComboBox^ cmbFilter; DataGridView^ dgvRiwayat;
		// akun admin / statistik / akun user
		DataGridView^ dgvAkun; DataGridView^ dgvStat; Label^ lblRingkasan; TextBox^ txtPassHapus;

		// ================= HELPER PEMBUAT KOMPONEN =================
		Label^ Lbl(String^ t, int x, int y, int w, int hh) {
			Label^ l = gcnew Label();
			l->Text = t;
			l->Location = System::Drawing::Point(x, y);
			l->Size = System::Drawing::Size(w, hh);
			l->ForeColor = cText;
			l->BackColor = Color::Transparent;
			return l;
		}
		TextBox^ Txt(int x, int y, int w) {
			TextBox^ t = gcnew TextBox();
			t->Location = System::Drawing::Point(x, y);
			t->Size = System::Drawing::Size(w, 27);
			return t;
		}
		Button^ Btn(String^ t, int x, int y, int w, int hh, bool utama, EventHandler^ aksi) {
			Button^ b = gcnew Button();
			b->Text = t;
			b->Location = System::Drawing::Point(x, y);
			b->Size = System::Drawing::Size(w, hh);
			b->FlatStyle = FlatStyle::Flat;
			b->Cursor = Cursors::Hand;
			if (utama) {
				b->BackColor = cAksen;
				b->ForeColor = Color::White;
				b->FlatAppearance->BorderColor = cAksen;
			}
			else {
				b->BackColor = Color::White;
				b->ForeColor = cText;
				b->FlatAppearance->BorderColor = Color::FromArgb(200, 198, 190);
			}
			if (aksi != nullptr) b->Click += aksi;
			return b;
		}
		RichTextBox^ Rtb(int x, int y, int w, int hh) {
			RichTextBox^ r = gcnew RichTextBox();
			r->Location = System::Drawing::Point(x, y);
			r->Size = System::Drawing::Size(w, hh);
			r->ReadOnly = true;
			r->BorderStyle = System::Windows::Forms::BorderStyle::None;
			r->BackColor = Color::FromArgb(247, 246, 242);
			return r;
		}
		DataGridView^ Grid(int x, int y, int w, int hh, array<String^>^ kolom) {
			DataGridView^ g = gcnew DataGridView();
			g->Location = System::Drawing::Point(x, y);
			g->Size = System::Drawing::Size(w, hh);
			g->ReadOnly = true;
			g->AllowUserToAddRows = false;
			g->AllowUserToDeleteRows = false;
			g->RowHeadersVisible = false;
			g->BackgroundColor = Color::White;
			g->SelectionMode = DataGridViewSelectionMode::FullRowSelect;
			g->AutoSizeColumnsMode = DataGridViewAutoSizeColumnsMode::Fill;
			for (int i = 0; i < kolom->Length; i++) {
				g->Columns->Add(L"c" + i.ToString(), kolom[i]);
			}
			return g;
		}
		void Tulis(RichTextBox^ rtb, String^ teks, Color warna, bool tebal) {
			rtb->SelectionStart = rtb->TextLength;
			rtb->SelectionLength = 0;
			rtb->SelectionColor = warna;
			if (tebal) rtb->SelectionFont = gcnew System::Drawing::Font(L"Segoe UI", 10.5f, FontStyle::Bold);
			else rtb->SelectionFont = gcnew System::Drawing::Font(L"Segoe UI", 10.5f, FontStyle::Regular);
			rtb->AppendText(teks);
		}
		void Pesan(String^ teks, bool galat) {
			lblPesan->Text = teks;
			if (galat) lblPesan->ForeColor = cBad; else lblPesan->ForeColor = cOk;
		}
		void Info(String^ teks) {
			MessageBox::Show(teks, L"MIRAI", MessageBoxButtons::OK, MessageBoxIcon::Information);
		}
		void BukaFile(String^ nama) {
			if (!File::Exists(nama)) { Info(L"File " + nama + L" belum tersedia."); return; }
			try {
				System::Diagnostics::Process::Start(Path::GetFullPath(nama));
			}
			catch (Exception^ ex) {
				Info(L"Gagal membuka file: " + ex->Message);
			}
		}

		// ================= DATA SKENARIO =================
		void InitBank() {
			bank = gcnew array<Skenario^>(4);
			bank[0] = gcnew Skenario(L"Academic & Responsibility",
				L"Teman dekatmu minta titip absen karena kesiangan di kelas dosen ketat.",
				gcnew array<String^>{ L"A. Bantu titip absen demi setia kawan.", L"B. Menolak jujur dan menyuruhnya menyusul.", L"C. Mengabaikan chat-nya." },
				gcnew array<int>{ 1, 1, 4, 2, 5, 5, 3, 5, 2, 2, 1, 2 },
				gcnew array<String^>{ L"Melanggar aturan akademik demi solidaritas sesaat.", L"Jujur dan tegas meski teman kecewa.", L"Memicu salah paham." });
			bank[1] = gcnew Skenario(L"Teamwork & Integrity",
				L"Anggota kelompok tidak kerja sama sekali tapi minta namanya dicantumkan.",
				gcnew array<String^>{ L"A. Tetap cantumkan namanya supaya aman.", L"B. Hapus namanya tanpa memberi tahu.", L"C. Tegur terbuka dan beri batas waktu kontribusi." },
				gcnew array<int>{ 1, 1, 4, 1, 4, 4, 1, 3, 5, 5, 4, 5 },
				gcnew array<String^>{ L"Tidak adil bagi tim dan membiarkan sifat lepas tanggung jawab.", L"Tegas tapi rawan konflik mendadak.", L"Adil sekaligus memberi kesempatan perbaikan." });
			bank[2] = gcnew Skenario(L"Family & Honesty",
				L"Ada sisa uang pembelian buku kuliah dari orang tua saat uang jajan menipis.",
				gcnew array<String^>{ L"A. Pakai sisa uang untuk jajan diam-diam.", L"B. Kembalikan atau minta izin orang tua.", L"C. Simpan diam-diam untuk jaga-jaga." },
				gcnew array<int>{ 1, 1, 1, 2, 5, 5, 5, 5, 2, 3, 2, 3 },
				gcnew array<String^>{ L"Mengurangi kepercayaan orang tua.", L"Transparan dan menjaga amanah keluarga.", L"Kurang terbuka soal amanah uang." });
			bank[3] = gcnew Skenario(L"Daily Ethics & Finance",
				L"Penjual kantin salah hitung dan memberi uang kembalian berlebih.",
				gcnew array<String^>{ L"A. Simpan uangnya karena sedang butuh.", L"B. Kembalikan kelebihan uang saat itu juga.", L"C. Pergi menjauh dan tidak kembali." },
				gcnew array<int>{ 1, 1, 1, 2, 5, 5, 5, 5, 2, 2, 2, 2 },
				gcnew array<String^>{ L"Penjual kantin menanggung kerugian.", L"Integritas terjaga dan membantu penjual.", L"Meninggalkan rasa bersalah." });
		}

		// ================= MEMBANGUN TAMPILAN =================
		void BangunUI() {
			this->Text = L"MIRAI - Decision Assistant";
			this->ClientSize = System::Drawing::Size(900, 640);
			this->StartPosition = FormStartPosition::CenterScreen;
			this->FormBorderStyle = System::Windows::Forms::FormBorderStyle::FixedSingle;
			this->MaximizeBox = false;
			this->BackColor = Color::FromArgb(246, 245, 241);
			this->Font = gcnew System::Drawing::Font(L"Segoe UI", 10.0f);

			BangunAuth();
			BangunMain();
			pnlMain->Visible = false;
			this->AcceptButton = btnAuth;
			AturModeAuth();
		}

		void BangunAuth() {
			pnlAuth = gcnew Panel();
			pnlAuth->Size = System::Drawing::Size(420, 470);
			pnlAuth->Location = System::Drawing::Point(240, 85);
			pnlAuth->BackColor = Color::White;
			pnlAuth->BorderStyle = System::Windows::Forms::BorderStyle::FixedSingle;

			Label^ brand = Lbl(L"MIRAI", 30, 12, 360, 42);
			brand->Font = gcnew System::Drawing::Font(L"Segoe UI", 22.0f, FontStyle::Bold);
			brand->ForeColor = cAksen;
			Label^ sub = Lbl(L"Decision Assistant", 32, 54, 360, 24);
			sub->ForeColor = cMuted;
			lblAuthJudul = Lbl(L"Login", 30, 88, 360, 30);
			lblAuthJudul->Font = gcnew System::Drawing::Font(L"Segoe UI", 13.0f, FontStyle::Bold);

			lblUser = Lbl(L"Username", 30, 130, 360, 22);
			txtUser = Txt(30, 152, 360);
			lblPass = Lbl(L"Password", 30, 190, 360, 22);
			txtPass = Txt(30, 212, 360);
			txtPass->UseSystemPasswordChar = true;
			lblNama = Lbl(L"Nama panggilan / asli", 30, 250, 360, 22);
			txtNama = Txt(30, 272, 360);
			lblPeran = Lbl(L"Login sebagai", 30, 250, 360, 22);
			cmbPeran = gcnew ComboBox();
			cmbPeran->DropDownStyle = ComboBoxStyle::DropDownList;
			cmbPeran->Items->Add(L"User");
			cmbPeran->Items->Add(L"Admin");
			cmbPeran->SelectedIndex = 0;
			cmbPeran->Size = System::Drawing::Size(360, 28);
			cmbPeran->SelectedIndexChanged += gcnew EventHandler(this, &MainForm::OnPeranChanged);
			lblKode = Lbl(L"Kode Akses Admin", 30, 370, 360, 22);
			txtKode = Txt(30, 392, 360);
			txtKode->UseSystemPasswordChar = true;

			btnAuth = Btn(L"Masuk", 30, 322, 360, 40, true, gcnew EventHandler(this, &MainForm::OnAuth));
			btnGanti = Btn(L"Belum punya akun? Daftar", 30, 372, 360, 34, false, gcnew EventHandler(this, &MainForm::OnGantiMode));
			lblPesan = Lbl(L"", 30, 418, 360, 40);

			pnlAuth->Controls->Add(brand);
			pnlAuth->Controls->Add(sub);
			pnlAuth->Controls->Add(lblAuthJudul);
			pnlAuth->Controls->Add(lblUser);
			pnlAuth->Controls->Add(txtUser);
			pnlAuth->Controls->Add(lblPass);
			pnlAuth->Controls->Add(txtPass);
			pnlAuth->Controls->Add(lblNama);
			pnlAuth->Controls->Add(txtNama);
			pnlAuth->Controls->Add(lblPeran);
			pnlAuth->Controls->Add(cmbPeran);
			pnlAuth->Controls->Add(lblKode);
			pnlAuth->Controls->Add(txtKode);
			pnlAuth->Controls->Add(btnAuth);
			pnlAuth->Controls->Add(btnGanti);
			pnlAuth->Controls->Add(lblPesan);
			this->Controls->Add(pnlAuth);
		}

		// Mengatur komponen sesuai mode Login / Daftar
		void AturModeAuth() {
			bool d = modeDaftar;
			lblAuthJudul->Text = Penilaian::Pilih(d, L"Daftar Akun Baru", L"Login");
			lblPeran->Text = Penilaian::Pilih(d, L"Daftar sebagai", L"Login sebagai");
			btnAuth->Text = Penilaian::Pilih(d, L"Daftar", L"Masuk");
			btnGanti->Text = Penilaian::Pilih(d, L"Sudah punya akun? Login", L"Belum punya akun? Daftar");
			lblNama->Visible = d;
			txtNama->Visible = d;
			lblKode->Visible = d && cmbPeran->SelectedIndex == 1;
			txtKode->Visible = lblKode->Visible;
			if (d) {
				lblPeran->Top = 310; cmbPeran->Top = 332;
				btnAuth->Top = 440; btnGanti->Top = 490; lblPesan->Top = 536;
				pnlAuth->Height = 585; pnlAuth->Top = 25;
			}
			else {
				lblPeran->Top = 250; cmbPeran->Top = 272;
				btnAuth->Top = 322; btnGanti->Top = 372; lblPesan->Top = 418;
				pnlAuth->Height = 470; pnlAuth->Top = 85;
			}
			cmbPeran->Left = 30;
			lblPesan->Text = L"";
		}

		void BangunMain() {
			pnlMain = gcnew Panel();
			pnlMain->Location = System::Drawing::Point(0, 0);
			pnlMain->Size = System::Drawing::Size(900, 640);

			Panel^ top = gcnew Panel();
			top->Location = System::Drawing::Point(0, 0);
			top->Size = System::Drawing::Size(900, 56);
			top->BackColor = cAksen;
			lblSapa = Lbl(L"", 18, 14, 700, 30);
			lblSapa->ForeColor = Color::White;
			lblSapa->Font = gcnew System::Drawing::Font(L"Segoe UI", 12.0f, FontStyle::Bold);
			btnKeluar = Btn(L"Keluar", 780, 10, 100, 34, false, gcnew EventHandler(this, &MainForm::OnKeluar));
			top->Controls->Add(lblSapa);
			top->Controls->Add(btnKeluar);

			tabs = gcnew TabControl();
			tabs->Location = System::Drawing::Point(10, 66);
			tabs->Size = System::Drawing::Size(880, 566);
			tabs->SelectedIndexChanged += gcnew EventHandler(this, &MainForm::OnTab);

			tabPanduan = gcnew TabPage(L"Mode Panduan");
			tabKustom = gcnew TabPage(L"Mode Kustom");
			tabRiwayat = gcnew TabPage(L"Riwayat");
			tabAkunAdmin = gcnew TabPage(L"Manajemen Akun");
			tabStatistik = gcnew TabPage(L"Statistik & Tren");
			tabTentang = gcnew TabPage(L"Tentang MIRAI");
			tabAkunUser = gcnew TabPage(L"Hapus Akun Saya");
			array<TabPage^>^ semua = gcnew array<TabPage^>{ tabPanduan, tabKustom, tabRiwayat, tabAkunAdmin, tabStatistik, tabTentang, tabAkunUser };
			for (int i = 0; i < semua->Length; i++) semua[i]->BackColor = Color::White;

			BangunPanduan();
			BangunKustom();
			BangunRiwayat();
			BangunAkunAdmin();
			BangunStatistik();
			BangunTentang();
			BangunAkunUser();

			pnlMain->Controls->Add(tabs);
			pnlMain->Controls->Add(top);
			this->Controls->Add(pnlMain);
		}

		void BangunPanduan() {
			tabPanduan->Controls->Add(Lbl(L"Pilih kategori dilema:", 15, 15, 400, 22));
			cmbKategori = gcnew ComboBox();
			cmbKategori->DropDownStyle = ComboBoxStyle::DropDownList;
			cmbKategori->Location = System::Drawing::Point(15, 40);
			cmbKategori->Size = System::Drawing::Size(420, 28);
			for (int i = 0; i < bank->Length; i++) cmbKategori->Items->Add((i + 1).ToString() + L". " + bank[i]->kategori);
			cmbKategori->SelectedIndexChanged += gcnew EventHandler(this, &MainForm::OnKategori);
			tabPanduan->Controls->Add(cmbKategori);

			lblCerita = Lbl(L"", 15, 82, 840, 50);
			lblCerita->Font = gcnew System::Drawing::Font(L"Segoe UI", 11.0f, FontStyle::Bold);
			tabPanduan->Controls->Add(lblCerita);
			tabPanduan->Controls->Add(Lbl(L"Apa tindakanmu?", 15, 138, 300, 22));

			rbOpsi = gcnew array<RadioButton^>(3);
			for (int i = 0; i < 3; i++) {
				rbOpsi[i] = gcnew RadioButton();
				rbOpsi[i]->Location = System::Drawing::Point(15, 164 + i * 34);
				rbOpsi[i]->Size = System::Drawing::Size(840, 30);
				tabPanduan->Controls->Add(rbOpsi[i]);
			}
			tabPanduan->Controls->Add(Btn(L"Analisis Keputusan", 15, 272, 220, 38, true, gcnew EventHandler(this, &MainForm::OnPanduan)));
			rtbPanduan = Rtb(15, 322, 840, 200);
			tabPanduan->Controls->Add(rtbPanduan);

			cmbKategori->SelectedIndex = 0;
		}

		void BangunKustom() {
			tabKustom->Controls->Add(Lbl(L"Ceritakan dilema yang dihadapi:", 15, 10, 600, 22));
			txtMasalah = Txt(15, 32, 840);
			txtMasalah->Multiline = true;
			txtMasalah->Height = 52;
			tabKustom->Controls->Add(txtMasalah);
			tabKustom->Controls->Add(Lbl(L"Rencana tindakan yang diambil:", 15, 92, 600, 22));
			txtRencana = Txt(15, 114, 840);
			txtRencana->Multiline = true;
			txtRencana->Height = 44;
			tabKustom->Controls->Add(txtRencana);

			array<String^>^ nama = gcnew array<String^>{
				L"1. Honesty (kejujuran & transparansi)", L"2. Responsibility (tanggung jawab risiko)",
					L"3. Empathy (peduli pada orang lain)", L"4. Consequence (dampak jangka panjang)" };
			array<int>^ px = gcnew array<int>{ 15, 15, 440, 440 };
			array<int>^ py = gcnew array<int>{ 172, 206, 172, 206 };
			nudAspek = gcnew array<NumericUpDown^>(4);
			for (int i = 0; i < 4; i++) {
				tabKustom->Controls->Add(Lbl(nama[i], px[i], py[i] + 3, 300, 24));
				nudAspek[i] = gcnew NumericUpDown();
				nudAspek[i]->Minimum = System::Decimal(1);
				nudAspek[i]->Maximum = System::Decimal(5);
				nudAspek[i]->Value = System::Decimal(3);
				nudAspek[i]->Location = System::Drawing::Point(px[i] + 320, py[i]);
				nudAspek[i]->Size = System::Drawing::Size(70, 27);
				tabKustom->Controls->Add(nudAspek[i]);
			}
			Label^ hint = Lbl(L"Skala nilai: 1 = sangat buruk, 5 = sangat baik", 15, 240, 600, 22);
			hint->ForeColor = cMuted;
			tabKustom->Controls->Add(hint);

			tabKustom->Controls->Add(Btn(L"Analisis Dilema", 15, 266, 200, 38, true, gcnew EventHandler(this, &MainForm::OnKustom)));
			btnSaran = Btn(L"Tampilkan rekomendasi tindakan alternatif", 225, 266, 340, 38, false, gcnew EventHandler(this, &MainForm::OnSaran));
			btnSaran->Visible = false;
			tabKustom->Controls->Add(btnSaran);
			rtbKustom = Rtb(15, 316, 840, 206);
			tabKustom->Controls->Add(rtbKustom);
		}

		void BangunRiwayat() {
			lblRwJudul = Lbl(L"", 15, 12, 540, 26);
			lblRwJudul->Font = gcnew System::Drawing::Font(L"Segoe UI", 11.0f, FontStyle::Bold);
			tabRiwayat->Controls->Add(lblRwJudul);
			cmbFilter = gcnew ComboBox();
			cmbFilter->DropDownStyle = ComboBoxStyle::DropDownList;
			cmbFilter->Items->Add(L"Semua riwayat");
			cmbFilter->Items->Add(L"Hanya PERLU EVALUASI ULANG");
			cmbFilter->SelectedIndex = 0;
			cmbFilter->Location = System::Drawing::Point(565, 10);
			cmbFilter->Size = System::Drawing::Size(290, 28);
			cmbFilter->SelectedIndexChanged += gcnew EventHandler(this, &MainForm::OnRefreshRw);
			tabRiwayat->Controls->Add(cmbFilter);
			lblStat = Lbl(L"", 15, 46, 840, 24);
			lblStat->ForeColor = cMuted;
			tabRiwayat->Controls->Add(lblStat);
			dgvRiwayat = Grid(15, 76, 840, 384, gcnew array<String^>{ L"No", L"Username", L"Mode", L"Kategori / Topik", L"Indeks", L"Skor (%)", L"Risiko (%)", L"Status" });
			dgvRiwayat->Columns[0]->FillWeight = 22;
			dgvRiwayat->Columns[3]->FillWeight = 150;
			dgvRiwayat->Columns[7]->FillWeight = 140;
			tabRiwayat->Controls->Add(dgvRiwayat);
			tabRiwayat->Controls->Add(Btn(L"Muat ulang", 15, 470, 150, 38, false, gcnew EventHandler(this, &MainForm::OnRefreshRw)));
			tabRiwayat->Controls->Add(Btn(L"Buka laporan di Excel", 175, 470, 220, 38, true, gcnew EventHandler(this, &MainForm::OnExcelRw)));
		}

		void BangunAkunAdmin() {
			Label^ j = Lbl(L"Database Akun (akun_mirai.csv)", 15, 12, 600, 26);
			j->Font = gcnew System::Drawing::Font(L"Segoe UI", 11.0f, FontStyle::Bold);
			tabAkunAdmin->Controls->Add(j);
			dgvAkun = Grid(15, 46, 840, 380, gcnew array<String^>{ L"No", L"Username", L"Nama", L"Role" });
			dgvAkun->Columns[0]->FillWeight = 20;
			tabAkunAdmin->Controls->Add(dgvAkun);
			Button^ hapus = Btn(L"Hapus akun terpilih", 15, 440, 200, 38, false, gcnew EventHandler(this, &MainForm::OnHapusAdmin));
			hapus->ForeColor = cBad;
			tabAkunAdmin->Controls->Add(hapus);
			tabAkunAdmin->Controls->Add(Btn(L"Muat ulang", 225, 440, 150, 38, false, gcnew EventHandler(this, &MainForm::OnRefreshAkun)));
			tabAkunAdmin->Controls->Add(Btn(L"Buka di Excel", 385, 440, 180, 38, true, gcnew EventHandler(this, &MainForm::OnExcelAkun)));
		}

		void BangunStatistik() {
			Label^ j = Lbl(L"Rekap Statistik & Tren Risiko Sistem", 15, 12, 600, 26);
			j->Font = gcnew System::Drawing::Font(L"Segoe UI", 11.0f, FontStyle::Bold);
			tabStatistik->Controls->Add(j);
			dgvStat = Grid(15, 46, 840, 250, gcnew array<String^>{ L"Kategori / Topik", L"Kasus", L"Perlu Evaluasi", L"Rata-rata Indeks", L"Rata-rata Risiko (%)" });
			dgvStat->Columns[0]->FillWeight = 160;
			tabStatistik->Controls->Add(dgvStat);
			lblRingkasan = Lbl(L"", 15, 310, 840, 100);
			lblRingkasan->Font = gcnew System::Drawing::Font(L"Segoe UI", 11.0f, FontStyle::Regular);
			tabStatistik->Controls->Add(lblRingkasan);
			tabStatistik->Controls->Add(Btn(L"Muat ulang", 15, 430, 150, 38, false, gcnew EventHandler(this, &MainForm::OnRefreshStat)));
		}

		void BangunTentang() {
			Label^ j = Lbl(L"Tentang MIRAI", 15, 12, 600, 26);
			j->Font = gcnew System::Drawing::Font(L"Segoe UI", 11.0f, FontStyle::Bold);
			tabTentang->Controls->Add(j);
			Label^ isi = Lbl(
				L"MIRAI menggunakan Weighted Sum Model dengan bobot:\n"
				L"   Honesty 40%, Consequence 30%, Responsibility 20%, Empathy 10%.\n\n"
				L"Indeks Integritas = H x 0,4 + C x 0,3 + R x 0,2 + E x 0,1\n"
				L"Skor Kelayakan = Indeks x 20 (persen)\n"
				L"Indeks Risiko = 100 - Skor Kelayakan\n\n"
				L"Status PERLU EVALUASI ULANG jika Risiko > 35%, atau Honesty = 1, atau Consequence = 1.",
				15, 50, 840, 220);
			isi->Font = gcnew System::Drawing::Font(L"Segoe UI", 11.0f, FontStyle::Regular);
			tabTentang->Controls->Add(isi);
		}

		void BangunAkunUser() {
			Label^ j = Lbl(L"Hapus Akun Saya", 15, 12, 600, 26);
			j->Font = gcnew System::Drawing::Font(L"Segoe UI", 11.0f, FontStyle::Bold);
			tabAkunUser->Controls->Add(j);
			tabAkunUser->Controls->Add(Lbl(L"Akun akan dihapus dari database dan kamu kembali ke halaman login.\nMasukkan password untuk konfirmasi:", 15, 50, 840, 50));
			txtPassHapus = Txt(15, 106, 320);
			txtPassHapus->UseSystemPasswordChar = true;
			tabAkunUser->Controls->Add(txtPassHapus);
			Button^ b = Btn(L"Hapus akun saya", 15, 150, 220, 40, true, gcnew EventHandler(this, &MainForm::OnHapusSaya));
			b->BackColor = cBad;
			b->FlatAppearance->BorderColor = cBad;
			tabAkunUser->Controls->Add(b);
		}

		// ================= MASUK / KELUAR =================
		void MasukKeAplikasi() {
			pnlAuth->Visible = false;
			pnlMain->Visible = true;
			this->AcceptButton = nullptr;
			if (adalahAdmin) lblSapa->Text = L"DASHBOARD ADMIN : " + namaUser;
			else lblSapa->Text = L"DASHBOARD USER : " + namaUser;

			tabs->TabPages->Clear();
			tabs->TabPages->Add(tabPanduan);
			tabs->TabPages->Add(tabKustom);
			if (adalahAdmin) {
				tabRiwayat->Text = L"Audit Riwayat";
				lblRwJudul->Text = L"Audit Riwayat Seluruh Pengguna";
				tabs->TabPages->Add(tabRiwayat);
				tabs->TabPages->Add(tabAkunAdmin);
				tabs->TabPages->Add(tabStatistik);
			}
			else {
				tabRiwayat->Text = L"Riwayat Saya";
				lblRwJudul->Text = L"Riwayat Keputusan: " + namaUser;
				tabs->TabPages->Add(tabRiwayat);
				tabs->TabPages->Add(tabTentang);
				tabs->TabPages->Add(tabAkunUser);
			}
			cmbFilter->Visible = adalahAdmin;
			cmbFilter->SelectedIndex = 0;
			rtbPanduan->Clear();
			rtbKustom->Clear();
			btnSaran->Visible = false;
			txtMasalah->Clear();
			txtRencana->Clear();
			txtPassHapus->Clear();
			kustomTerakhir = nullptr;
			for (int i = 0; i < 4; i++) nudAspek[i]->Value = System::Decimal(3);
			cmbKategori->SelectedIndex = 0;
			tabs->SelectedIndex = 0;
		}

		void KembaliKeLogin() {
			pnlMain->Visible = false;
			pnlAuth->Visible = true;
			txtUser->Clear(); txtPass->Clear(); txtNama->Clear(); txtKode->Clear();
			cmbPeran->SelectedIndex = 0;
			modeDaftar = false;
			percobaan = 0;
			AturModeAuth();
			this->AcceptButton = btnAuth;
		}

		void ProsesLogin() {
			String^ u = txtUser->Text->Trim();
			String^ p = txtPass->Text;
			String^ targetRole = Penilaian::Pilih(cmbPeran->SelectedIndex == 1, L"admin", L"user");
			array<String^>^ b;
			try {
				b = Db::BacaBaris(Db::AKUN);
			}
			catch (Exception^ ex) {
				Pesan(L"Gagal membaca database akun: " + ex->Message, true);
				return;
			}
			for (int i = 1; i < b->Length; i++) {
				if (b[i]->Trim()->Length == 0) continue;
				array<String^>^ f = b[i]->Split(L';');
				if (f->Length < 4) continue;
				if (f[0]->Equals(u) && f[1]->Equals(p) && f[3]->Trim()->Equals(targetRole)) {
					usernameAktif = f[0];
					namaUser = Penilaian::Pilih(f[2]->Length > 0, f[2], f[0]);
					adalahAdmin = f[3]->Trim()->Equals(L"admin");
					MasukKeAplikasi();
					return;
				}
			}
			percobaan++;
			if (percobaan >= 3) {
				MessageBox::Show(L"Login gagal 3 kali. Program akan ditutup.", L"MIRAI", MessageBoxButtons::OK, MessageBoxIcon::Warning);
				this->Close();
				return;
			}
			Pesan(L"Username, password, atau peran salah. Sisa percobaan: " + (3 - percobaan).ToString(), true);
		}

		void ProsesDaftar() {
			String^ u = Db::Bersih(txtUser->Text->Trim());
			String^ p = Db::Bersih(txtPass->Text);
			String^ n = Db::Bersih(txtNama->Text->Trim());
			if (u->Length == 0 || p->Length == 0) { Pesan(L"Username dan password wajib diisi!", true); return; }
			String^ role = L"user";
			if (cmbPeran->SelectedIndex == 1) {
				if (!txtKode->Text->Equals(Db::KODE_ADMIN)) { Pesan(L"Kode akses Admin salah!", true); return; }
				role = L"admin";
			}
			try {
				array<String^>^ b = Db::BacaBaris(Db::AKUN);
				for (int i = 1; i < b->Length; i++) {
					array<String^>^ f = b[i]->Split(L';');
					if (f[0]->Equals(u)) { Pesan(L"Username sudah terdaftar!", true); return; }
				}
				String^ tampil = Penilaian::Pilih(n->Length > 0, n, u);
				Db::TambahBaris(Db::AKUN, u + L";" + p + L";" + tampil + L";" + role);
				usernameAktif = u;
				namaUser = tampil;
				adalahAdmin = (role == L"admin");
			}
			catch (Exception^ ex) {
				Pesan(L"Gagal menyimpan akun (tutup file di Excel dulu): " + ex->Message, true);
				return;
			}
			Info(L"Akun berhasil didaftarkan!");
			MasukKeAplikasi();
		}

		// ================= ANALISIS =================
		void SimpanRiwayat(String^ mode, String^ kategori, Hasil^ x) {
			String^ baris = usernameAktif + L";" + namaUser + L";" + mode + L";" + kategori + L";" +
				Penilaian::F1(x->indeks) + L";" + Penilaian::F1(x->skor) + L";" + Penilaian::F1(x->risiko) + L";" + x->status;
			try {
				Db::TambahBaris(Db::RIWAYAT, baris);
			}
			catch (Exception^ ex) {
				Info(L"Riwayat gagal disimpan (tutup file di Excel dulu): " + ex->Message);
			}
		}

		void TampilHasil(RichTextBox^ rtb, String^ kategori, Hasil^ x, String^ catatan) {
			rtb->Clear();
			Tulis(rtb, L"HASIL ANALISIS MIRAI\n", cAksen, true);
			Tulis(rtb, L"Topik / Kategori   : " + kategori + L"\n", cText, false);
			Tulis(rtb, L"Indeks Integritas  : " + Penilaian::F1(x->indeks) + L" / 5.0\n", cText, false);
			Tulis(rtb, L"Skor Kelayakan     : " + Penilaian::F1(x->skor) + L"%\n", cText, false);
			Tulis(rtb, L"Indeks Risiko      : " + Penilaian::F1(x->risiko) + L"%\n", cText, false);
			Tulis(rtb, L"Status Sistem      : ", cText, false);
			if (x->evaluasi) Tulis(rtb, x->status + L"\n", cBad, true);
			else Tulis(rtb, x->status + L"\n", cOk, true);
			Tulis(rtb, L"Catatan / Dampak   : " + catatan + L"\n", cText, false);
		}

		String^ DeteksiTopik(String^ teks) {
			String^ t = teks->ToLowerInvariant();
			String^ kat = L"Umum / Personal";
			array<String^>^ ak = gcnew array<String^>{ L"dosen", L"kuliah", L"tugas", L"ujian", L"absen" };
			array<String^>^ tim = gcnew array<String^>{ L"teman", L"kelompok", L"tim", L"sahabat", L"organisasi" };
			array<String^>^ keu = gcnew array<String^>{ L"uang", L"bayar", L"hutang", L"jajan", L"harga" };
			for (int i = 0; i < 5; i++) {
				if (t->Contains(ak[i])) kat = L"Akademik & Kampus";
				else if (t->Contains(tim[i])) kat = L"Relasi & Kerja Tim";
				else if (t->Contains(keu[i])) kat = L"Keuangan & Amanah";
			}
			return kat;
		}

		String^ SaranUtama(int h, int r, int e, int c) {
			String^ saran = L"Rencanamu sudah seimbang di semua aspek etika.";
			if (h <= r && h <= e && h <= c && h < 4) saran = L"Tingkatkan kejujuran dan keterbukaan fakta.";
			else if (r <= h && r <= e && r <= c && r < 4) saran = L"Pastikan kamu siap menanggung konsekuensinya.";
			else if (c <= h && c <= r && c <= e && c < 4) saran = L"Pertimbangkan risiko buruk jangka panjangnya.";
			else if (e < 4) saran = L"Perhatikan dampak dan perasaan pihak lain.";
			return saran;
		}

		// ================= EVENT HANDLER =================
		void OnAuth(Object^ sender, EventArgs^ e) {
			if (modeDaftar) ProsesDaftar(); else ProsesLogin();
		}
		void OnGantiMode(Object^ sender, EventArgs^ e) {
			modeDaftar = !modeDaftar;
			AturModeAuth();
		}
		void OnPeranChanged(Object^ sender, EventArgs^ e) {
			lblKode->Visible = modeDaftar && cmbPeran->SelectedIndex == 1;
			txtKode->Visible = lblKode->Visible;
		}
		void OnKeluar(Object^ sender, EventArgs^ e) {
			KembaliKeLogin();
		}
		void OnTab(Object^ sender, EventArgs^ e) {
			if (tabs->SelectedTab == nullptr) return;
			if (tabs->SelectedTab == tabRiwayat) RefreshRiwayat();
			else if (tabs->SelectedTab == tabAkunAdmin) RefreshAkun();
			else if (tabs->SelectedTab == tabStatistik) RefreshStatistik();
		}

		// --- Mode Panduan ---
		void OnKategori(Object^ sender, EventArgs^ e) {
			int k = cmbKategori->SelectedIndex;
			if (k < 0) return;
			lblCerita->Text = L"[" + bank[k]->kategori + L"] " + bank[k]->cerita;
			for (int i = 0; i < 3; i++) {
				rbOpsi[i]->Text = bank[k]->opsi[i];
				rbOpsi[i]->Checked = false;
			}
			rtbPanduan->Clear();
		}
		void OnPanduan(Object^ sender, EventArgs^ e) {
			int k = cmbKategori->SelectedIndex;
			int o = -1;
			for (int i = 0; i < 3; i++) if (rbOpsi[i]->Checked) o = i;
			if (o == -1) { Info(L"Pilih salah satu tindakan (A/B/C) dulu."); return; }
			Hasil^ x = Penilaian::Hitung(bank[k]->skor[o * 4], bank[k]->skor[o * 4 + 1], bank[k]->skor[o * 4 + 2], bank[k]->skor[o * 4 + 3]);
			SimpanRiwayat(L"Mode Panduan", bank[k]->kategori, x);
			TampilHasil(rtbPanduan, bank[k]->kategori, x, bank[k]->konsekuensi[o]);
		}

		// --- Mode Kustom ---
		void OnKustom(Object^ sender, EventArgs^ e) {
			String^ masalah = txtMasalah->Text->Trim();
			String^ rencana = txtRencana->Text->Trim();
			if (masalah->Length == 0 && rencana->Length == 0) {
				Info(L"Ceritakan dulu dilema dan rencana tindakanmu sebelum dianalisis.");
				return;
			}
			int h = Convert::ToInt32(nudAspek[0]->Value);
			int r = Convert::ToInt32(nudAspek[1]->Value);
			int em = Convert::ToInt32(nudAspek[2]->Value);
			int c = Convert::ToInt32(nudAspek[3]->Value);
			kategoriKustom = DeteksiTopik(masalah + L" " + rencana);
			String^ kunci = masalah + L"|" + rencana + L"|" + h.ToString() + r.ToString() + em.ToString() + c.ToString();
			Hasil^ x = Penilaian::Hitung(h, r, em, c);
			TampilHasil(rtbKustom, kategoriKustom, x, SaranUtama(h, r, em, c));
			btnSaran->Visible = true;
			if (kustomTerakhir != nullptr && kunci->Equals(kustomTerakhir)) {
				Tulis(rtbKustom, L"\n(Input sama seperti analisis sebelumnya, tidak disimpan ulang ke riwayat.)\n", cMuted, false);
				return;
			}
			kustomTerakhir = kunci;
			SimpanRiwayat(L"Mode Kustom", Db::Bersih(kategoriKustom), x);
		}
		void OnSaran(Object^ sender, EventArgs^ e) {
			String^ s;
			if (kategoriKustom == L"Akademik & Kampus")
				s = L"- Komunikasikan kendala secara jujur ke dosen/akademik.\n- Tolak ajakan curang secara sopan dan atur jadwal prioritas.";
			else if (kategoriKustom == L"Relasi & Kerja Tim")
				s = L"- Diskusikan pembagian tugas secara terbuka dan tertulis.\n- Libatkan mediator jika komunikasi menemui jalan buntu.";
			else if (kategoriKustom == L"Keuangan & Amanah")
				s = L"- Pisahkan dana amanah dari uang pribadi sejak awal.\n- Segera kembalikan hak orang lain atau minta izin eksplisit.";
			else
				s = L"- Tunda keputusan impulsif 24 jam untuk evaluasi dampak.\n- Pilih opsi dengan kerugian jangka panjang paling minimal.";
			Tulis(rtbKustom, L"\nREKOMENDASI ALTERNATIF (" + kategoriKustom + L")\n", cAksen, true);
			Tulis(rtbKustom, s + L"\n", cText, false);
			btnSaran->Visible = false;
		}

		// --- Riwayat ---
		void OnRefreshRw(Object^ sender, EventArgs^ e) { RefreshRiwayat(); }
		void RefreshRiwayat() {
			dgvRiwayat->Rows->Clear();
			List<array<String^>^>^ d;
			try {
				d = Db::MuatRiwayat();
			}
			catch (Exception^ ex) {
				lblStat->Text = L"Gagal membaca riwayat: " + ex->Message;
				return;
			}
			bool filterEval = adalahAdmin && cmbFilter->SelectedIndex == 1;
			int tampil = 0, aman = 0, eval = 0;
			for (int i = 0; i < d->Count; i++) {
				array<String^>^ f = d[i];
				if (!adalahAdmin && !f[0]->Equals(usernameAktif)) continue;
				bool isAman = f[7]->Contains(L"KEPUTUSAN ETIS & AMAN");
				if (isAman) aman++; else eval++;
				if (filterEval && isAman) continue;
				tampil++;
				array<Object^>^ r = gcnew array<Object^>(8);
				r[0] = tampil.ToString();
				r[1] = f[0]; r[2] = f[2]; r[3] = f[3]; r[4] = f[4]; r[5] = f[5]; r[6] = f[6]; r[7] = f[7];
				int idx = dgvRiwayat->Rows->Add(r);
				if (isAman) dgvRiwayat->Rows[idx]->Cells[7]->Style->ForeColor = cOk;
				else dgvRiwayat->Rows[idx]->Cells[7]->Style->ForeColor = cBad;
			}
			lblStat->Text = L"Total: " + (aman + eval).ToString() + L"  |  Aman: " + aman.ToString() + L"  |  Perlu Evaluasi: " + eval.ToString();
		}
		void OnExcelRw(Object^ sender, EventArgs^ e) {
			if (adalahAdmin) { BukaFile(Db::RIWAYAT); return; }
			try {
				List<array<String^>^>^ d = Db::MuatRiwayat();
				System::Text::StringBuilder^ sb = gcnew System::Text::StringBuilder();
				sb->Append(Db::H_RIWAYAT);
				sb->Append(L"\n");
				int n = 0;
				for (int i = 0; i < d->Count; i++) {
					if (!d[i][0]->Equals(usernameAktif)) continue;
					sb->Append(String::Join(L";", d[i]));
					sb->Append(L"\n");
					n++;
				}
				if (n == 0) { Info(L"Belum ada riwayat untuk diekspor."); return; }
				String^ file = L"riwayat_" + usernameAktif + L".csv";
				File::WriteAllText(file, sb->ToString());
				BukaFile(file);
			}
			catch (Exception^ ex) {
				Info(L"Gagal membuat laporan: " + ex->Message);
			}
		}

		// --- Manajemen akun (admin) ---
		void OnRefreshAkun(Object^ sender, EventArgs^ e) { RefreshAkun(); }
		void RefreshAkun() {
			dgvAkun->Rows->Clear();
			try {
				array<String^>^ b = Db::BacaBaris(Db::AKUN);
				int no = 0;
				for (int i = 1; i < b->Length; i++) {
					if (b[i]->Trim()->Length == 0) continue;
					array<String^>^ f = b[i]->Split(L';');
					if (f->Length < 4) continue;
					no++;
					array<Object^>^ r = gcnew array<Object^>(4);
					r[0] = no.ToString(); r[1] = f[0]; r[2] = f[2]; r[3] = f[3];
					dgvAkun->Rows->Add(r);
				}
			}
			catch (Exception^ ex) {
				Info(L"Gagal membaca akun: " + ex->Message);
			}
		}
		void OnHapusAdmin(Object^ sender, EventArgs^ e) {
			if (dgvAkun->SelectedRows->Count == 0) { Info(L"Pilih akun pada tabel dulu."); return; }
			String^ target = dgvAkun->SelectedRows[0]->Cells[1]->Value->ToString();
			if (MessageBox::Show(L"Hapus akun '" + target + L"'?", L"Konfirmasi", MessageBoxButtons::YesNo, MessageBoxIcon::Question)
				!= System::Windows::Forms::DialogResult::Yes) return;
			try {
				if (Db::HapusAkun(target)) {
					Info(L"Akun '" + target + L"' dihapus!");
					if (target->Equals(usernameAktif)) { KembaliKeLogin(); return; }
				}
			}
			catch (Exception^ ex) {
				Info(L"Gagal menghapus akun (tutup file di Excel dulu): " + ex->Message);
			}
			RefreshAkun();
		}
		void OnExcelAkun(Object^ sender, EventArgs^ e) { BukaFile(Db::AKUN); }

		// --- Statistik (admin) ---
		void OnRefreshStat(Object^ sender, EventArgs^ e) { RefreshStatistik(); }
		void RefreshStatistik() {
			dgvStat->Rows->Clear();
			List<array<String^>^>^ d;
			try {
				d = Db::MuatRiwayat();
			}
			catch (Exception^ ex) {
				lblRingkasan->Text = L"Gagal membaca riwayat: " + ex->Message;
				return;
			}
			if (d->Count == 0) { lblRingkasan->Text = L"Belum ada data riwayat untuk dihitung statistiknya."; return; }
			array<String^>^ kat = gcnew array<String^>(50);
			array<int>^ jml = gcnew array<int>(50);
			array<int>^ ev = gcnew array<int>(50);
			array<double>^ sI = gcnew array<double>(50);
			array<double>^ sR = gcnew array<double>(50);
			int totalKat = 0, idxRawan = 0;
			double gI = 0, gS = 0, gR = 0;
			for (int i = 0; i < d->Count; i++) {
				array<String^>^ f = d[i];
				gI += Db::Num(f[4]); gS += Db::Num(f[5]); gR += Db::Num(f[6]);
				bool perlu = f[7]->Contains(L"PERLU EVALUASI ULANG");
				int idx = -1;
				for (int j = 0; j < totalKat; j++) if (kat[j]->Equals(f[3])) idx = j;
				if (idx == -1 && totalKat < 50) { idx = totalKat; totalKat++; kat[idx] = f[3]; }
				if (idx == -1) continue;
				jml[idx]++;
				sI[idx] += Db::Num(f[4]);
				sR[idx] += Db::Num(f[6]);
				if (perlu) ev[idx]++;
			}
			for (int i = 0; i < totalKat; i++) {
				array<Object^>^ r = gcnew array<Object^>(5);
				r[0] = kat[i];
				r[1] = jml[i].ToString();
				r[2] = ev[i].ToString();
				r[3] = Penilaian::F1(sI[i] / jml[i]);
				r[4] = Penilaian::F1(sR[i] / jml[i]) + L"%";
				dgvStat->Rows->Add(r);
				if (ev[i] > ev[idxRawan]) idxRawan = i;
			}
			int n = d->Count;
			lblRingkasan->Text =
				L"Rata-rata global  ->  Indeks: " + Penilaian::F1(gI / n) + L" / 5.0   |   Kelayakan: " +
				Penilaian::F1(gS / n) + L"%   |   Risiko: " + Penilaian::F1(gR / n) + L"%\n\n" +
				L"Topik paling rawan  ->  " + kat[idxRawan] + L" (" + ev[idxRawan].ToString() + L" kasus perlu evaluasi)";
		}

		// --- Hapus akun sendiri (user) ---
		void OnHapusSaya(Object^ sender, EventArgs^ e) {
			try {
				bool cocok = false;
				array<String^>^ b = Db::BacaBaris(Db::AKUN);
				for (int i = 1; i < b->Length; i++) {
					array<String^>^ f = b[i]->Split(L';');
					if (f->Length > 1 && f[0]->Equals(usernameAktif) && f[1]->Equals(txtPassHapus->Text)) cocok = true;
				}
				if (!cocok) { Info(L"Password salah. Penghapusan akun dibatalkan."); return; }
				if (MessageBox::Show(L"Yakin ingin menghapus akun '" + usernameAktif + L"'?", L"Konfirmasi", MessageBoxButtons::YesNo, MessageBoxIcon::Warning)
					!= System::Windows::Forms::DialogResult::Yes) return;
				if (Db::HapusAkun(usernameAktif)) {
					Info(L"Akun berhasil dihapus.");
					KembaliKeLogin();
				}
			}
			catch (Exception^ ex) {
				Info(L"Gagal menghapus akun: " + ex->Message);
			}
		}
	};
}
