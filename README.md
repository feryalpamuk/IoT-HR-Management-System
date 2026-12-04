# 📊 Endüstriyel IoT: Akıllı İK ve Dinamik Maaş Yönetim Sistemi

Bu proje; bir personelin kart okutma anından (RFID/Buton), veritabanında maaş tahakkukunun oluşmasına kadar geçen tüm süreci kapsayan uçtan uca bir mühendislik çözümüdür.

## 🖼️ Proje Görünümü
![IK Dashboard](images/dashboard_ss.png)
![IK Dashboard](images/dashboard_ss1.png)
![Sistem Mimarisi](images/proteus_sema1.png)
![Sistem Mimarisi](images/proteus_sema2.png)

## 🛠️ Teknolojiler ve Araçlar
- **Mikrodenetleyici:** PIC16F877A (Embedded C)
- **Simülasyon:** Proteus (RS232 Haberleşme & VSPE)
- **Veritabanı:** Microsoft SQL Server (T-SQL, Dynamic Views)
- **Veri Köprüsü:** Python (Serial, PyODBC)
- **Görselleştirme:** Streamlit & Plotly

## 🚀 Çalışma 
1. **Donanım (Edge):** Personel giriş/çıkış verisi PIC üzerinden seri port (RS232) aracılığıyla gönderilir.
2. **Haberleşme (Middleware):** Python scripti portu dinler ve gelen veriyi SQL Server'a anlık olarak işler.
3. **Finansal Mantık (Backend):** SQL Server üzerinde kurgulanan `VIEW` yapısı, **2026 Asgari Ücret ($28.075,50$)** verisini baz alarak mesai süresine göre anlık hak ediş hesaplar.
4. **İş Zekası (Frontend):** İşletme yöneticisi, Streamlit Dashboard üzerinden personel maliyetlerini ve canlı ofis durumunu takip eder.

## 📂 Proje Yapısı
- `ik_projesi.c`: PIC mikrodenetleyici kaynak kodları.
- `motor_novamax.h`: NovaMax 6V/150 RPM enkoderli DC motor için L298N sürücü kodu (PWM RC2, IN1/IN2 RD6/RD7, enkoder A RC0/T1CKI, PI hız kontrolü, kilitlenme koruması).
- `motor_nano_esp32/motor_nano_esp32.ino`: Arduino Nano ESP32 için enkoderli NovaMax motor sürücüsü; ilk motor kodunun kalibrasyonu (pinler, potansiyometre → duty eşlemesi, 150 ms döngü) korunur, butonla süreli aç (1) / kapa (0) eklenir.
- `ik_proje.py`: Python veri transfer köprüsü.
- `gösterge_paneli.py`: Streamlit web arayüzü kodu.
- `database_setup.sql`: SQL tablo ve dinamik view şemaları.
## ⚙️ Kurulum ve Çalıştırma
1. `database_setup.sql` dosyasını SQL Server'da çalıştırarak veritabanını oluşturun.
2. `ik_proje.py` dosyasını çalıştırarak Proteus ve SQL arasındaki bağı kurun.
3. `streamlit run gösterge_paneli.py` komutuyla analiz panelini başlatın.

NOT: Bu projenin temeli olan ve EERPROM kullanılan akademik çalışma raporuna [buradan](./eski_proje_raporu.pdf) ulaşabilirsiniz.
