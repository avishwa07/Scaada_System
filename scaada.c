#include <reg51.h>

// ---- ADC ----
sbit ADDA = P2^5;
sbit ADDB = P2^6;
sbit ADDC = P2^7;
sbit ALE  = P3^4;
sbit EOC  = P3^5;
#define ADC_DATA P1

// ---- LCD ----
sbit RS = P3^6;
sbit EN = P3^7;

// ---- OUTPUT ----
sbit BUZZER    = P2^4;
sbit RED_LED   = P3^3;
sbit GREEN_LED = P3^2;

// ---- DELAY ----
void delay_us(unsigned int us){ while(us--); }
void delay_ms(unsigned int ms){
    unsigned int i,j;
    for(i=0;i<ms;i++)
        for(j=0;j<112;j++);
}

// ---- SAFE BIT OPS ON P2 ----
// P2.0–P2.3: LCD
// P2.4: buzzer
// P2.5–P2.7: ADC addr

void set_adc_addr(unsigned char ch){
    unsigned char t = P2;
    t &= 0x1F;          // clear P2.5–P2.7
    t |= (ch << 5);     // set address
    P2 = t;
}

void lcd_put4(unsigned char n){
    unsigned char t = P2;
    t &= 0xF0;          // keep P2.4–P2.7
    t |= (n & 0x0F);    // put nibble on P2.0–P2.3
    P2 = t;

    EN = 1; delay_ms(1);
    EN = 0; delay_ms(1);
}

// ---- LCD ----
void lcd_cmd(unsigned char c){
    RS=0;
    lcd_put4(c>>4);
    lcd_put4(c);
}

void lcd_data(unsigned char d){
    RS=1;
    lcd_put4(d>>4);
    lcd_put4(d);
}

void lcd_init(){
    delay_ms(20);
    lcd_put4(0x02);     // 4-bit init
    lcd_cmd(0x28);      // 2 line
    lcd_cmd(0x0C);      // display on
    lcd_cmd(0x06);      // entry mode
    lcd_cmd(0x01);      // clear
    delay_ms(2);
}

void lcd_print(char *s){ while(*s) lcd_data(*s++); }

void lcd_num(unsigned char n){
    lcd_data((n/100)+'0');
    lcd_data(((n/10)%10)+'0');
    lcd_data((n%10)+'0');
}

// ---- ADC ----
unsigned char read_adc(unsigned char ch){
    set_adc_addr(ch);

    ADDA = ch & 1;
    ADDB = (ch>>1)&1;
    ADDC = (ch>>2)&1;

    ALE=1; delay_us(10);
    ALE=0;

    while(EOC==0);
    return ADC_DATA;
}

// ---- ALERT ----
void alert_mode(){
    int i;
    GREEN_LED = 0;

    for(i=0;i<20;i++){
        RED_LED = 1;

        // high tone
        BUZZER = 1; delay_us(150);
        BUZZER = 0; delay_us(150);

        RED_LED = 0;
        delay_ms(100);

        RED_LED = 1;

        // low tone
        BUZZER = 1; delay_us(400);
        BUZZER = 0; delay_us(400);

        RED_LED = 0;
        delay_ms(100);
    }
}

// ---- MAIN ----
void main(){
    unsigned char t,l,o,p;

    GREEN_LED=1; RED_LED=0; BUZZER=0;
    lcd_init();

    while(1){
        t = read_adc(0);   // LM35
        l = read_adc(1);   // LDR
        o = read_adc(3);   // Optical
        p = read_adc(4);   // Pot

        if(t>40 || l>30 || o>100 || p>127){
            lcd_cmd(0x01);
            lcd_cmd(0x80); lcd_print("!!! ALERT !!!");
            alert_mode();
            lcd_cmd(0x01);
        } else {
            GREEN_LED=1; RED_LED=0; BUZZER=0;

            lcd_cmd(0x80);
            lcd_print("T:"); lcd_num(t);
            lcd_print(" L:"); lcd_num(l);

            lcd_cmd(0xC0);
            lcd_print("O:"); lcd_num(o);
            lcd_print(" P:"); lcd_num(p);

            delay_ms(300);
        }
    }
}