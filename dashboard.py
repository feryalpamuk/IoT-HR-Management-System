import streamlit as st
import pandas as pd
import pyodbc
import plotly.express as px


st.set_page_config(page_title="KOÜ İK Analiz", layout="wide")

def veri_cek():
    conn = pyodbc.connect('DRIVER={SQL Server};SERVER=DESKTOP-H5C2IVB;DATABASE=IK_Sistemi;Trusted_Connection=yes;')
    df_maas = pd.read_sql("SELECT * FROM Maas_Bordrosu_Detayli", conn)
    df_durum = pd.read_sql("SELECT Ad_Soyad, Su_An_Iceride_Mi FROM Calisanlar", conn)
    conn.close()
    return df_maas, df_durum

st.title("📊 İnsan Kaynakları Veri Analiz Paneli")
st.write("Sistemdeki verilerin anlık grafiksel gösterimi")

try:
    df_maas, df_durum = veri_cek()

    k1, k2, k3 = st.columns(3)
    k1.metric("Toplam Çalışan", len(df_durum))
    k2.metric("Ofisteki Kişi Sayısı", int(df_durum['Su_An_Iceride_Mi'].sum()))
    k3.metric("Toplam Tahakkuk (TL)", f"{df_maas['Hak_Edilen_Maas'].sum():,.2f}")

    st.divider()

   
    col1, col2 = st.columns(2)

    with col1:
        st.subheader("💰 Maaş Dağılım Grafiği")
        fig1 = px.bar(df_maas, x='Ad_Soyad', y='Hak_Edilen_Maas', 
                      color='Ad_Soyad', text_auto=True, template="plotly_dark")
        st.plotly_chart(fig1, use_container_width=True)

    with col2:
        st.subheader("⏳ Mesai Süre Oranları")
        fig2 = px.pie(df_maas, values='Toplam_Mesai_Saat', names='Ad_Soyad', 
                      hole=0.4, color_discrete_sequence=px.colors.sequential.RdBu)
        st.plotly_chart(fig2, use_container_width=True)

    
    st.subheader("📑 Detaylı Maaş Listesi")
    st.table(df_maas)

except Exception as e:
    st.warning("Veriler henüz hazır değil veya SQL bağlantısı bekleniyor...")


if st.button('🔄 Verileri Güncelle'):
    st.rerun()