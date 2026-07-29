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
> **[🔗 Download Game (Google Drive) - KLIK DI SINI]((https://drive.google.com/drive/folders/1SlXV4_i_Ok62yisecdwkbQJUWEHpq7mv?usp=drive_link))**

## 🎮 Panduan Penggunaan (Cara Bermain)
1. Buka file *Executable* (contoh: `Slash.exe`) yang telah di-*build* (dikemas) untuk sistem operasi Windows.
2. Di **Main Menu**, pilih **New Game** untuk memulai petualangan baru.
3. Gunakan keyboard dan mouse untuk mengontrol karakter (WASD untuk bergerak, Klik Kiri untuk menyerang).
4. Tekan **(H)** untuk memunculkan Tutorial kapan saja.
5. Tekan **(I)** untuk menaikkan level, dan **(Tab)** untuk membuka *Skill*.
6. Dekati **Campfire** lalu tekan **(F)** untuk menyimpan permainan (*Save*).
7. Gunakan mikrofon dan sebutkan nama sihir (contoh: "Fireball") untuk menyerang dengan sihir. Pastikan mengatur sensitivitas mic di menu **Settings (P)** jika diperlukan.

## 🗂️ Struktur Kode Utama (Penjelasan Program)
Sesuai dengan tujuan pengembangan dan fokus penelitian, berikut adalah lokasi file program (*Source Code* C++) inti yang mengatur sistem NPC dinamis dan fitur suara di dalam repositori ini:

1. **Sistem Pengenalan Suara (*Offline Voice Command*)**
   - **Lokasi File:** `Source/Slash/Public/Voice/VoiceCommandComponent.h` dan `Source/Slash/Private/Voice/VoiceCommandComponent.cpp`
   - **Fungsi:** Komponen C++ yang mengatur integrasi dengan pustaka *Vosk API*. Skrip ini bertugas menangkap audio mikrofon pemain, memproses *Noise Gate*, serta melakukan pencocokan kata secara *offline* untuk mengeksekusi *Skill* (seperti merapal sihir).

2. **Logika Kecerdasan Buatan (*AI Behavior Tree Tasks*)**
   - **Lokasi File:** Berada di dalam folder `Source/Slash/Public/AI/` dan `Source/Slash/Private/AI/` (Contoh: `BTT_MeleeAttack.cpp`, `BTT_FindTacticalPath.cpp`, `BTT_GetPatrolPos.cpp`)
   - **Fungsi:** Berisi skrip logika yang digunakan oleh *Behavior Tree* di dalam mesin Unreal. Skrip ini menghitung keputusan NPC secara dinamis, seperti mengalkulasi titik patroli baru, mencari jalur serang, atau mengeksekusi animasi serangan (*Attack*).

3. **Sistem Karakter Musuh (*Dynamic Enemy*)**
   - **Lokasi File:** `Source/Slash/Public/Enemy/Enemy.h` dan `Source/Slash/Private/Enemy/Enemy.cpp`
   - **Fungsi:** Merupakan kelas utama pembungkus (pawang) musuh. Di sini terdapat sistem komunikasi musuh dengan sensor pandangan (*Senses/Sight*), *Blackboard*, serta pengatur transisi animasi ketika mengejar atau terkena pukulan pemain.

---
**Dibuat menggunakan Unreal Engine 5** | Dikembangkan oleh Vicky Marsdya Alviansyah
