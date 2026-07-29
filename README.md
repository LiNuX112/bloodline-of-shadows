# Bloodline of Shadows

## 📖 Deskripsi Aplikasi
**Bloodline of Shadows** adalah sebuah game aksi permainan peran (Action RPG) 3D yang dikembangkan menggunakan mesin **Unreal Engine 5**. Game ini dirancang untuk memberikan pengalaman bermain yang menantang, dinamis, dan imersif. Pemain akan berpetualang, melawan musuh, dan mengungkap misteri dunia di dalamnya. Proyek ini juga merupakan implementasi dari penelitian kecerdasan buatan (AI) modern pada musuh serta fitur pengenalan suara (*Voice Recognition*) secara *offline*.

## ✨ Fitur Utama
1. **Kecerdasan Buatan (NPC Dinamis):** Menggunakan algoritma *Behavior Tree* dan *Blackboard*, musuh memiliki 6 status perilaku adaptif: *Patrol*, *Detect*, *Chase*, *Attack*, *Investigate*, dan *Return to Patrol*.
2. **Offline Voice Command:** Integrasi *Vosk API* memungkinkan pemain merapal sihir (seperti "Fireball" atau "Heal") melalui mikrofon secara instan tanpa latensi internet.
3. **Sistem Progresi Karakter:** Pemain dapat menaikkan level, membuka *skill* baru, dan melakukan *upgrade* senjata di Blacksmith.
4. **Eksplorasi & Quest:** Fitur Misi dari NPC Seeker, sistem *Looting*, dan *Save Point* menggunakan Api Unggun (*Campfire*).

## 📥 Unduh & Mainkan Game (Playable Build)
Karena ukuran *file build* game yang sangat besar (~8 GB), hasil *export/build* game tidak disertakan langsung di repositori Github ini. 
Anda dapat mengunduh game yang sudah siap main (*Playable Windows Build*) melalui tautan Google Drive berikut:
> **[🔗 Download Game (Google Drive) - KLIK DI SINI]((GANTI_DENGAN_LINK_GOOGLE_DRIVE_ANDA_NANTI))**

## 🎮 Panduan Penggunaan (Cara Bermain)
1. Buka file *Executable* (contoh: `Slash.exe`) yang telah di-*build* (dikemas) untuk sistem operasi Windows.
2. Di **Main Menu**, pilih **New Game** untuk memulai petualangan baru.
3. Gunakan keyboard dan mouse untuk mengontrol karakter (WASD untuk bergerak, Klik Kiri untuk menyerang).
4. Tekan **(H)** untuk memunculkan Tutorial kapan saja.
5. Tekan **(I)** untuk menaikkan level, dan **(Tab)** untuk membuka *Skill*.
6. Dekati **Campfire** lalu tekan **(F)** untuk menyimpan permainan (*Save*).
7. Gunakan mikrofon dan sebutkan nama sihir (contoh: "Fireball") untuk menyerang dengan sihir. Pastikan mengatur sensitivitas mic di menu **Settings (P)** jika diperlukan.

## 🐳 Panduan Menjalankan Aplikasi Menggunakan Docker
> **Catatan Teknis:** *Bloodline of Shadows* adalah aplikasi *game desktop 3D* bersistem operasi Windows. Penggunaan Docker pada proyek ini dikonfigurasikan khusus untuk menjalankan *Dedicated Server* / Distribusi File, bukan untuk *rendering* grafis langsung (karena keterbatasan GUI pada *container* standar).

**Prasyarat:**
- Docker Desktop terinstal pada sistem operasi Windows.
- OS Windows (karena build game berbasis Windows).

**Langkah-langkah Build & Run:**
1. Buka terminal/Command Prompt di direktori utama (root) repositori ini.
2. Bangun (*build*) *image* Docker menggunakan perintah:
   ```bash
   docker build -t bloodline-of-shadows .
   ```
3. Jalankan *container* dari image yang telah dibuat:
   ```bash
   docker run -d -p 8080:8080 bloodline-of-shadows
   ```
*(Catatan: Sesuaikan perintah eksekusi di dalam `Dockerfile` dengan kebutuhan rilis server/game Anda).*

---
**Dibuat menggunakan Unreal Engine 5** | Dikembangkan oleh Vicky Marsdya Alviansyah
