# IoT-HR-Management-System
Bu proje gömülü sistemler, ilişkisel veritabanı yönetimi ve modern veri görselleştirme tekniklerini bir araya getiren uçtan uca bir mühendislik çözümüdür. Sistem, fiziksel bir giriş-çıkış işleminin (RFID/Buton) tetiklenmesiyle başlar ve bu verinin SQL tabanlı bir finansal analiz paneline (Dashboard) dönüşmesiyle tamamlanır.
# 📊 Endüstriyel IoT: Akıllı İK ve Dinamik Maaş Yönetim Sistemi

Bu proje; bir personelin kart okutma anından (RFID/Buton), veritabanında maaş tahakkukunun oluşmasına kadar geçen tüm süreci kapsayan uçtan uca (end-to-end) bir mühendislik çözümüdür.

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

## 🚀 Çalışma Mantığı
1. **Donanım (Edge):** Personel giriş/çıkış verisi PIC üzerinden seri port (RS232) aracılığıyla gönderilir.
2. **Haberleşme (Middleware):** Python scripti portu dinler ve gelen veriyi SQL Server'a anlık olarak işler.
3. **Finansal Mantık (Backend):** SQL Server üzerinde kurgulanan `VIEW` yapısı, **2026 Asgari Ücret ($28.075,50$)** verisini baz alarak mesai süresine göre anlık hak ediş hesaplar.
4. **İş Zekası (Frontend):** İşletme yöneticisi, Streamlit Dashboard üzerinden personel maliyetlerini ve canlı ofis durumunu takip eder.

## 📂 Proje Yapısı
- `ik_projesi.c`: PIC mikrodenetleyici kaynak kodları.
- `ik_proje.py`: Python veri transfer köprüsü.
- `gösterge_paneli.py`: Streamlit web arayüzü kodu.
- `database_setup.sql`: SQL tablo ve dinamik view şemaları.
