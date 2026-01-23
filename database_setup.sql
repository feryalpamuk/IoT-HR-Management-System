
CREATE TABLE Calisanlar (
    Id INT PRIMARY KEY IDENTITY(1,1),
    Ad_Soyad VARCHAR(100),
    Rfid_Uid VARCHAR(50) UNIQUE,
    Maas_Katsayisi DECIMAL(4,2),
    Su_An_Iceride_Mi BIT DEFAULT 0
);

CREATE TABLE Mesailer (
    Id INT PRIMARY KEY IDENTITY(1,1),
    Calisan_Id INT FOREIGN KEY REFERENCES Calisanlar(Id),
    Giris_Saati DATETIME,
    Cikis_Saati DATETIME
);


CREATE TABLE Sistem_Parametreleri (
    Param_Adi VARCHAR(50) PRIMARY KEY,
    Deger DECIMAL(10,2)
);

INSERT INTO Sistem_Parametreleri (Param_Adi, Deger) VALUES ('Asgari_Ucret', 28075.50);


INSERT INTO Calisanlar (Ad_Soyad, Rfid_Uid, Maas_Katsayisi) VALUES ('Feryal', 'F1R2Y3A4', 1.0);
INSERT INTO Calisanlar (Ad_Soyad, Rfid_Uid, Maas_Katsayisi) VALUES ('Hale', 'H5A6L7E8', 1.2);

GO


CREATE VIEW Maas_Bordrosu_Detayli AS
SELECT 
    c.Ad_Soyad,
    -- Toplam çalışma süresini saat cinsinden hesaplar
    CAST(SUM(DATEDIFF(SECOND, m.Giris_Saati, m.Cikis_Saati)) / 3600.0 AS DECIMAL(10,2)) AS Toplam_Mesai_Saat,
    -- Formül: (Asgari Ücret / 225) * Katsayı * Toplam Saat
    CAST(((SELECT Deger FROM Sistem_Parametreleri WHERE Param_Adi = 'Asgari_Ucret') / 225.0) 
         * c.Maas_Katsayisi 
         * (SUM(DATEDIFF(SECOND, m.Giris_Saati, m.Cikis_Saati)) / 3600.0) AS DECIMAL(10,2)) AS Hak_Edilen_Maas
FROM Calisanlar c
JOIN Mesailer m ON c.Id = m.Calisan_Id
WHERE m.Cikis_Saati IS NOT NULL
GROUP BY c.Ad_Soyad, c.Maas_Katsayisi;

GO
