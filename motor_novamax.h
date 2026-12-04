// =====================================================================
//  NovaMax Enkoderli Mikro DC Motor (6V / 150 RPM) - L298N Surucu
//  Hedef: PIC16F877A @ 20 MHz, CCS C
//
//  Bu dosya ik_projesi.c icindeki mevcut ayarlari DEGISTIRMEZ:
//    - #fuses (HS, WDT, ...), #use delay(clock=20000000)
//    - #use rs232(9600, C6/C7)
//    - TRISB = 0x07, TRISE = 0x00, LCD pinleri (D0..D5), LED (E0)
//    - Timer0 / prescaler: dokunulmaz. (PIC16F877A'da prescaler Timer0
//      ile WDT arasinda ortaktir; Timer0'a verilseydi WDT suresi ~18 ms'ye
//      duser ve mevcut delay_ms(1000) cagrilari reset'e yol acardi.)
//
//  Baglanti (yalnizca bos pinler kullanildi):
//    RC2 / CCP1  -> L298N ENA  (PWM, ENA jumper'i SOKULMELI)
//    RD6         -> L298N IN1
//    RD7         -> L298N IN2
//    RC0 / T1CKI <- Enkoder kanal A (Timer1 donanim sayaci)
//    Enkoder kanal B: kullanilmiyor (yon, komut edilen yondan bilinir)
//    Enkoder VCC 5V, GND ortak. Cikis open-collector ise 10k pull-up.
//    L298N OUT1/OUT2 -> Motor M+ / M-
// =====================================================================

#ifndef MOTOR_NOVAMAX_H
#define MOTOR_NOVAMAX_H

// --- Pinler ---
#define MOTOR_IN1      PIN_D6
#define MOTOR_IN2      PIN_D7
#define MOTOR_PWM_PIN  PIN_C2
#define MOTOR_ENC_A    PIN_C0

// --- Motor parametreleri (NovaMax datasheet) ---
#define MOTOR_RPM_MAX        150     // 6V'ta yuksuz devir (rpm)
#define MOTOR_NOMINAL_MV     6000    // Normal calisma voltaji
#define MOTOR_ABS_MAX_MV     12000   // Maksimum calisma voltaji

// --- Enkoder (datasheet'te verilmiyor: N20 tipi 7 PPR, 1:100 disli) ---
// Motoru elle 1 tur cevirip Timer1 sayacini okuyarak dogrulayin.
#define ENC_PPR_MOTOR        7       // Motor mili basina kanal A darbesi
#define MOTOR_GEAR_RATIO     100     // Disli orani
#define ENC_PPR_OUT          ((int32)ENC_PPR_MOTOR * MOTOR_GEAR_RATIO) // cikis mili/tur

// --- Guc katmani ---
#define MOTOR_SUPPLY_MV      12000   // L298N +12V girisine verilen gerilim
#define L298_DROP_MV         2000    // L298N toplam dusumu (~1.8-3.2V)

// Motor uclarindaki ortalama gerilim 6V'u gecmesin:
// duty_max = (6V + dusum) / besleme * 1023
#if ((MOTOR_NOMINAL_MV + L298_DROP_MV) >= MOTOR_SUPPLY_MV)
   #define MOTOR_DUTY_MAX    1023
#else
   #define MOTOR_DUTY_MAX    (int16)(((int32)(MOTOR_NOMINAL_MV + L298_DROP_MV) * 1023) / MOTOR_SUPPLY_MV)
#endif

// --- Zamanlama ---
// Timer2: 20MHz/4 /16 prescale, PR2=255 -> PWM = 1.22 kHz (10 bit duty)
// Postscaler 16 -> kesme her 13.107 ms; 8 kesme = 104.86 ms olcum penceresi
#define MOTOR_WINDOW_TICKS   8
#define MOTOR_WINDOW_X10MS   1049    // 104.9 ms * 10

// Pencere basina darbe <-> rpm donusumu (int32 tasmaz)
#define RPM_TO_PULSES(r)  (int16)(((int32)(r) * ENC_PPR_OUT * MOTOR_WINDOW_X10MS) / 600000)
#define PULSES_TO_RPM(p)  (int16)(((int32)(p) * 600000) / (ENC_PPR_OUT * MOTOR_WINDOW_X10MS))

// --- PI denetleyici (darbe/pencere biriminde) ---
#define MOTOR_KP_NUM         4
#define MOTOR_KP_DEN         1
#define MOTOR_KI_NUM         1
#define MOTOR_KI_DEN         1
#define MOTOR_INTEG_LIMIT    400
#define MOTOR_RAMP_STEP      20      // pencere basina hedef artisi (yumusak kalkis)

// --- Kilitlenme (stall) korumasi: durdurma akimi 2A = L298N kanal limiti ---
#define MOTOR_STALL_WINDOWS  5       // ~0.5 s donmuyorsa motoru kes

#define MOTOR_FWD   0
#define MOTOR_REV   1

// --- Durum (ISR ile paylasilan) ---
int16 motor_target_pulses = 0;   // istenen hiz (darbe/pencere)
int1  motor_target_dir    = MOTOR_FWD;
int16 motor_ramp_pulses   = 0;   // rampa uygulanmis anlik hedef
int1  motor_active_dir    = MOTOR_FWD;
int16 motor_meas_pulses   = 0;   // son olculen hiz (darbe/pencere)
int16 motor_duty          = 0;
signed int16 motor_integ  = 0;
int16 motor_last_t1       = 0;
int8  motor_tick          = 0;
int8  motor_stall_cnt     = 0;
int1  motor_fault         = 0;   // 1: kilitlenme algilandi, motor kesildi

// ---------------------------------------------------------------------
void motor_apply(int16 duty, int1 dir) {
   if (duty == 0) {
      set_pwm1_duty((int16)0);
      output_low(MOTOR_IN1);
      output_low(MOTOR_IN2);
      return;
   }
   if (dir == MOTOR_FWD) { output_high(MOTOR_IN1); output_low(MOTOR_IN2); }
   else                  { output_low(MOTOR_IN1);  output_high(MOTOR_IN2); }
   set_pwm1_duty(duty);
}

// Her 104.9 ms'de bir: olc, rampa, yon degisimi, PI, koruma
void motor_control_step(void) {
   int16 now, ff;
   signed int16 err, out;

   now = get_timer1();
   motor_meas_pulses = now - motor_last_t1;   // 16-bit sarma dogal calisir
   motor_last_t1 = now;

   if (motor_fault) { motor_duty = 0; motor_apply(0, motor_active_dir); return; }

   // Yon degisimi: once dur, tamamen durunca yon degistir
   if (motor_target_dir != motor_active_dir) {
      motor_ramp_pulses = 0; motor_integ = 0; motor_duty = 0;
      motor_apply(0, motor_active_dir);
      if (motor_meas_pulses == 0) motor_active_dir = motor_target_dir;
      return;
   }

   // Yumusak kalkis / durus rampasi
   if (motor_ramp_pulses + MOTOR_RAMP_STEP < motor_target_pulses)
      motor_ramp_pulses += MOTOR_RAMP_STEP;
   else if (motor_ramp_pulses > motor_target_pulses + MOTOR_RAMP_STEP)
      motor_ramp_pulses -= MOTOR_RAMP_STEP;
   else
      motor_ramp_pulses = motor_target_pulses;

   if (motor_ramp_pulses == 0) {
      motor_integ = 0; motor_duty = 0; motor_stall_cnt = 0;
      motor_apply(0, motor_active_dir);
      return;
   }

   // On besleme + PI
   ff  = (int16)(((int32)motor_ramp_pulses * MOTOR_DUTY_MAX) / RPM_TO_PULSES(MOTOR_RPM_MAX));
   err = (signed int16)motor_ramp_pulses - (signed int16)motor_meas_pulses;

   motor_integ += err;
   if (motor_integ >  MOTOR_INTEG_LIMIT) motor_integ =  MOTOR_INTEG_LIMIT;
   if (motor_integ < -MOTOR_INTEG_LIMIT) motor_integ = -MOTOR_INTEG_LIMIT;

   out = (signed int16)ff
       + (err * MOTOR_KP_NUM) / MOTOR_KP_DEN
       + (motor_integ * MOTOR_KI_NUM) / MOTOR_KI_DEN;
   if (out < 0) out = 0;
   if (out > MOTOR_DUTY_MAX) out = MOTOR_DUTY_MAX;
   motor_duty = (int16)out;

   // Kilitlenme: guc veriliyor ama enkoder darbe yok
   if (motor_meas_pulses == 0 && motor_duty > (MOTOR_DUTY_MAX / 2)) {
      if (++motor_stall_cnt >= MOTOR_STALL_WINDOWS) {
         motor_fault = 1; motor_duty = 0;
      }
   } else {
      motor_stall_cnt = 0;
   }

   motor_apply(motor_duty, motor_active_dir);
}

#int_timer2
void motor_isr_timer2(void) {
   if (++motor_tick >= MOTOR_WINDOW_TICKS) {
      motor_tick = 0;
      motor_control_step();
   }
}

// ---------------------------------------------------------------------
// Genel API
// ---------------------------------------------------------------------
void motor_init(void) {
   output_low(MOTOR_IN1);
   output_low(MOTOR_IN2);
   output_low(MOTOR_PWM_PIN);           // RC2 cikis (CCP1 PWM icin sart)
   output_float(MOTOR_ENC_A);           // RC0 giris (T1CKI)

   setup_timer_1(T1_EXTERNAL_SYNC | T1_DIV_BY_1);  // enkoder A sayaci
   set_timer1(0);
   motor_last_t1 = 0;

   setup_ccp1(CCP_PWM);
   setup_timer_2(T2_DIV_BY_16, 255, 16);  // 1.22 kHz PWM, 13.1 ms kesme
   set_pwm1_duty((int16)0);

   enable_interrupts(INT_TIMER2);
   enable_interrupts(GLOBAL);
}

// rpm: 0..MOTOR_RPM_MAX, dir: MOTOR_FWD / MOTOR_REV
void motor_set_rpm(int16 rpm, int1 dir) {
   if (rpm > MOTOR_RPM_MAX) rpm = MOTOR_RPM_MAX;
   disable_interrupts(GLOBAL);
   motor_target_pulses = RPM_TO_PULSES(rpm);
   motor_target_dir    = dir;
   enable_interrupts(GLOBAL);
}

// Rampali durus (serbest birakma)
void motor_stop(void) {
   disable_interrupts(GLOBAL);
   motor_target_pulses = 0;
   enable_interrupts(GLOBAL);
}

// Ani fren: L298N IN1=IN2=1, ENA=%100 (motor uclari kisa devre).
// Sonraki kontrol adiminda (<=105 ms) motor serbest birakilir.
void motor_brake(void) {
   disable_interrupts(GLOBAL);
   motor_target_pulses = 0; motor_ramp_pulses = 0;
   motor_integ = 0; motor_duty = 0;
   output_high(MOTOR_IN1); output_high(MOTOR_IN2);
   set_pwm1_duty((int16)1023);
   enable_interrupts(GLOBAL);
}

int16 motor_get_rpm(void) {
   int16 p;
   disable_interrupts(GLOBAL);
   p = motor_meas_pulses;
   enable_interrupts(GLOBAL);
   return PULSES_TO_RPM(p);
}

int1 motor_has_fault(void) { return motor_fault; }

void motor_clear_fault(void) {
   disable_interrupts(GLOBAL);
   motor_fault = 0; motor_stall_cnt = 0;
   motor_target_pulses = 0; motor_ramp_pulses = 0; motor_integ = 0;
   enable_interrupts(GLOBAL);
}

#endif
