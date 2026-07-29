# Menggunakan image base Alpine yang ringan (Sebagai contoh packaging)
FROM alpine:latest

# Membuat direktori kerja
WORKDIR /app

# Menyalin seluruh kode sumber (Source) dan file terkait proyek ke dalam container
COPY . /app/

# (Catatan Opsional): 
# Pada proyek game Unreal Engine 3D (Desktop), Docker biasanya digunakan 
# untuk menjalankan Dedicated Server (Linux), bukan merender GUI game.
# Perintah CMD di bawah hanya sebagai demonstrasi container yang tetap hidup.
CMD ["tail", "-f", "/dev/null"]
