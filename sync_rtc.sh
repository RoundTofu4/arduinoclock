#!/bin/bash

# Sesuaikan dengan path dari `ls -l /dev/serial/by-id/` atau /dev/ttyUSB0
PORT="/dev/serial/by-id/usb-1a86_USB_Serial-if00-port0"

# Fallback ke /dev/ttyUSB0 jika by-id belum disesuaikan
if [ ! -e "$PORT" ] && [ -e "/dev/ttyUSB0" ]; then
  PORT="/dev/ttyUSB0"
fi

if [ ! -e "$PORT" ]; then
  echo "$(date): Port serial Arduino tidak ditemukan"
  exit 1
fi

# Set baudrate 9600, raw mode
stty -F "$PORT" 9600 cs8 -cstopb -parenb raw -echo

# Buka koneksi serial (memicu auto-reset Nano) dan tahan tetap terbuka
exec 3>"$PORT"

# Tunggu bootloader Arduino Nano selesai (~2 detik)
sleep 2

# Ambil waktu SETELAH sleep agar akurat ke detiknya, lalu kirim ke Arduino
NOW=$(date "+T:%Y,%m,%d,%H,%M,%S")
echo "$NOW" >&3
#echo "T:2026,12,06,23,59,50" >&3 #Pakai ini untuk set waktu manual (T:YYYY,MM,DD,hh,mm,ss)

# Tutup file descriptor
exec 3>&-

echo "$(date): Sinkronisasi terkirim -> $NOW (via $PORT)"
