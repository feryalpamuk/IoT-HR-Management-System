import serial
import pyodbc
import time
import os


try:
    conn = pyodbc.connect(
        'DRIVER={SQL Server};'
        'SERVER=DESKTOP-H5C2IVB;' 
        'DATABASE=IK_Sistemi;'
        'Trusted_Connection=yes;'
    )
    cursor = conn.cursor()
except Exception as e:
    print(f" SQL Baglanti Hatasi: {e}")
    exit()


def dashboard_guncelle(mesaj="Sistem Beklemede..."):
   
    os.system('cls' if os.name == 'nt' else 'clear')
    
    print("="*55)
    print("      KOCAELI UNIVERSITESI - IK YONETIM PANELI       ")
    print("="*55)
    print(f" SON ISLEM: {mesaj}")
    print(f" TARIH/SAAT: {time.strftime('%d/%m/%Y %H:%M:%S')}")
    print("-" * 55)
    
   
    print("\n[ OFIS CANLI DURUM ]")
    cursor.execute("SELECT Ad_Soyad, CASE WHEN Su_An_Iceride_Mi = 1 THEN '🏢 ICERIDE' ELSE '🏠 DISARIDA' END FROM Calisanlar")
    for ad, durum in cursor.fetchall():
        print(f" > {ad:<10} : {durum}")

  
    print("\n[ MAAS BORDROSU (Asgari Ucret: 28.075,50 TL) ]")
    print(f"{'Isim':<10} | {'Toplam Saat':<12} | {'Hak Edilen (TL)':<15}")
    print("-" * 50)
    try:
        cursor.execute("SELECT * FROM Maas_Bordrosu_Detayli")
        for row in cursor.fetchall():
            print(f"{row[0]:<10} | {row[1]:<12.2f} | {row[2]:<15.2f}")
    except:
        print(" > Maas verisi henuz olusmadi (Cikis yapilmasi bekleniyor).")
    
    print("\n" + "="*55)
    print(" Proteus'tan (COM2) veri bekleniyor...")

try:
   
    ser = serial.Serial('COM2', 9600, timeout=1)
    dashboard_guncelle("Sistem Basariyla Baslatildi")
    
    while True:
        if ser.in_waiting > 0:
            
            rfid_id = ser.readline().decode('utf-8').strip()
            
            if rfid_id:
                
                cursor.execute("SELECT Id, Ad_Soyad, Su_An_Iceride_Mi FROM Calisanlar WHERE Rfid_Uid = ?", (rfid_id,))
                res = cursor.fetchone()

                if res:
                    c_id, ad, iceride = res
                    if not iceride:
                       
                        cursor.execute("INSERT INTO Mesailer (Calisan_Id, Giris_Saati) VALUES (?, GETDATE())", (c_id,))
                        cursor.execute("UPDATE Calisanlar SET Su_An_Iceride_Mi = 1 WHERE Id = ?", (c_id,))
                        islem_notu = f"GIRIS YAPILDI: {ad}"
                    else:
                       
                        cursor.execute("UPDATE Mesailer SET Cikis_Saati = GETDATE() WHERE Calisan_Id = ? AND Cikis_Saati IS NULL", (c_id,))
                        cursor.execute("UPDATE Calisanlar SET Su_An_Iceride_Mi = 0 WHERE Id = ?", (c_id,))
                        islem_notu = f"CIKIS YAPILDI: {ad}"
                    
                    conn.commit()
                    dashboard_guncelle(islem_notu)
                else:
                    dashboard_guncelle(f"BILINMEYEN KART OKUTULDU: {rfid_id}")

        time.sleep(0.1)

except Exception as e:
    print(f"⚠️ SERI PORT HATASI: {e}")
    print("Lutfen VSPE'nin acik ve 'Ready' oldugundan emin olun.")