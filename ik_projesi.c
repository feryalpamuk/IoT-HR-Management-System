#include <16F877A.h>
#include <stdio.h>

// Watchdog Timer aktif
#fuses HS, WDT, NOPROTECT, BROWNOUT, PUT, NOLVP 
#use delay(clock=20000000)

// --- HABERLEÞME: Bilgisayar/SQL Baðlantýsý ---
#use rs232(baud=9600, xmit=PIN_C6, rcv=PIN_C7, parity=N, stop=1)

// Register Tanýmlamalarý
#byte TRISB  = 0x86  
#byte TRISE  = 0x89  
#byte PORTE  = 0x09  
#bit  LED_PIN = PORTE.0 

// --- NovaMax 6V/150RPM enkoderli DC motor (L298N) ---
#include "motor_novamax.h"

// LCD Pinleri
#define LCD_RS PIN_D1 
#define LCD_E  PIN_D0 
#define LCD_D4 PIN_D2 
#define LCD_D5 PIN_D3 
#define LCD_D6 PIN_D4 
#define LCD_D7 PIN_D5 

// --- LCD Sürücü Fonksiyonlarý ---
void lcd_send_nibble(int8 n) {
   output_bit(LCD_D4, bit_test(n,0)); output_bit(LCD_D5, bit_test(n,1));
   output_bit(LCD_D6, bit_test(n,2)); output_bit(LCD_D7, bit_test(n,3));
   output_high(LCD_E); delay_us(10); output_low(LCD_E); delay_us(10);
}
void lcd_send_byte(int1 address, int8 n) {
   output_bit(LCD_RS, address); delay_us(100);
   lcd_send_nibble(n >> 4); lcd_send_nibble(n & 0xf);
}
void lcd_putc(char c) { lcd_send_byte(1, c); }
void lcd_init() {
   output_low(LCD_RS); output_low(LCD_E); delay_ms(30);
   for(int i=0; i<3; i++) { lcd_send_nibble(0x03); delay_ms(10); }
   lcd_send_nibble(0x02); delay_ms(10);
   lcd_send_byte(0, 0x28); lcd_send_byte(0, 0x0C); lcd_send_byte(0, 0x01); delay_ms(5);
}
void lcd_gotoxy(int8 x, int8 y) {
   int8 addr = (y == 1) ? (0x80 + x - 1) : (0xC0 + x - 1);
   lcd_send_byte(0, addr);
}

void main() {
   TRISB = 0x07; // B0, B1, B2 giriþ
   TRISE = 0x00; // E0 çýkýþ (LED)
   lcd_init();
   motor_init();   // Motor surucu: PWM + enkoder + PI (motor durur halde baslar)
   
   // Ýlk Açýlýþ Ekraný
   lcd_putc('\f');
   lcd_gotoxy(1,1);
   printf(lcd_putc, "  KOUE IK SISTEM  ");
   lcd_gotoxy(1,2);
   printf(lcd_putc, " TARAMA BEKLIYOR  ");

   while(TRUE) {
      restart_wdt();

      // --- 1. BUTON: FERYAL GÝRÝÞ/ÇIKIÞ ---
      if(input(PIN_B0)) {
         delay_ms(50);
         if(input(PIN_B0)) { 
            printf("F1R2Y3A4\r\n"); // SQL'e gönder
            
            lcd_putc('\f');
            lcd_gotoxy(1,1);
            printf(lcd_putc, " KART OKUNDU: ");
            lcd_gotoxy(1,2);
            printf(lcd_putc, " FERYAL  ...  ");
            
            LED_PIN = 1; delay_ms(1000); LED_PIN = 0; // Onay LED'i
            
            while(input(PIN_B0)); // Elini çekene kadar bekle
            lcd_putc('\f');
         }
      }

      // --- 2. BUTON: HALE GÝRÝÞ/ÇIKIÞ (ESKÝ MENÜ BUTONU) ---
      if(input(PIN_B1)) {
         delay_ms(50);
         if(input(PIN_B1)) {
            printf("H5A6L7E8\r\n"); // SQL'e gönder
            
            lcd_putc('\f');
            lcd_gotoxy(1,1);
            printf(lcd_putc, " KART OKUNDU: ");
            lcd_gotoxy(1,2);
            printf(lcd_putc, " HALE    ...  ");
            
            LED_PIN = 1; delay_ms(1000); LED_PIN = 0; // Onay LED'i
            
            while(input(PIN_B1)); // Elini çekene kadar bekle
            lcd_putc('\f');
         }
      }

      // --- EKRAN GÜNCELLEME (BEKLEME MODU) ---
      lcd_gotoxy(1,1);
      printf(lcd_putc, "Tarih: 23/01/26 "); 
      lcd_gotoxy(1,2);
      printf(lcd_putc, "PARMAK BEKLIYOR ");
      
      delay_ms(100);
   }
}
