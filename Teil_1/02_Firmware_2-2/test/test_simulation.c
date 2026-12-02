#include "main.h"
#include "lcd_i2c.h"
#include "app.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
GPIO_TypeDef sim_gpioa, sim_gpiob; USART_TypeDef sim_usart1; SysTick_Type sim_systick;
ADC_HandleTypeDef hadc1; I2C_HandleTypeDef hi2c1; UART_HandleTypeDef huart1 = { &sim_usart1, 0x22 };
static uint32_t tick; static int key_pressed, btn_pressed, joy = 0; /* 0 -, 1 hoch, 2 runter, 3 links, 4 rechts */
static int led, buz; static uint32_t cur_ch;
/* LED-Verlauf aufzeichnen */
#define MAXEV 4000
static uint32_t ev_t[MAXEV]; static int ev_v[MAXEV], nev;
void HAL_GPIO_Init(GPIO_TypeDef *p, GPIO_InitTypeDef *g) { (void)p; (void)g; }
void HAL_GPIO_WritePin(GPIO_TypeDef *p, uint16_t pin, GPIO_PinState s) {
    if (p == GPIOB && pin == GPIO_PIN_0) { if (led != (int)s && nev < MAXEV) { ev_t[nev] = tick; ev_v[nev++] = s; } led = s; }
    if (p == GPIOB && pin == GPIO_PIN_1) buz = s;
}
GPIO_PinState HAL_GPIO_ReadPin(GPIO_TypeDef *p, uint16_t pin) {
    if (p == GPIOA && pin == GPIO_PIN_0) return key_pressed ? GPIO_PIN_RESET : GPIO_PIN_SET;
    if (p == GPIOA && pin == GPIO_PIN_5) return btn_pressed ? GPIO_PIN_RESET : GPIO_PIN_SET;
    return GPIO_PIN_SET;
}
HAL_StatusTypeDef HAL_ADC_ConfigChannel(ADC_HandleTypeDef *h, ADC_ChannelConfTypeDef *c) { (void)h; cur_ch = c->Channel; return HAL_OK; }
HAL_StatusTypeDef HAL_ADC_Start(ADC_HandleTypeDef *h) { (void)h; return HAL_OK; }
HAL_StatusTypeDef HAL_ADC_PollForConversion(ADC_HandleTypeDef *h, uint32_t t) { (void)h; (void)t; return HAL_OK; }
/* logische Richtung -> Rohwerte passend zu SWAP_XY=1, INVERT_X=1, INVERT_Y=0 */
uint32_t HAL_ADC_GetValue(ADC_HandleTypeDef *h) { (void)h;
    if (cur_ch == 6) return joy == 1 ? 200 : joy == 2 ? 3900 : 2048;   /* X roh -> y */
    return joy == 3 ? 3900 : joy == 4 ? 200 : 2048;                  /* Y roh -> 4095-x */
}
HAL_StatusTypeDef HAL_ADC_Stop(ADC_HandleTypeDef *h) { (void)h; return HAL_OK; }
HAL_StatusTypeDef HAL_ADCEx_Calibration_Start(ADC_HandleTypeDef *h) { (void)h; return HAL_OK; }
static char uart_out[20000]; static int uart_n;
HAL_StatusTypeDef HAL_UART_Transmit(UART_HandleTypeDef *h, uint8_t *d, uint16_t n, uint32_t t) { (void)h; (void)t; for (int i = 0; i < n && uart_n < 19999; i++) uart_out[uart_n++] = (char)d[i]; return HAL_OK; }
HAL_StatusTypeDef HAL_UART_Receive_IT(UART_HandleTypeDef *h, uint8_t *d, uint16_t n) { (void)d; (void)n; h->RxState = 0x22; return HAL_OK; }
uint32_t HAL_GetTick(void) { return tick; }
void HAL_Delay(uint32_t ms) { tick += ms; }
/* LCD-Nachbildung */
static char fb[2][17]; static int cx, cy, blink; static uint8_t cg[8][8];
HAL_StatusTypeDef lcd_init(I2C_HandleTypeDef *h) { (void)h; memset(fb, ' ', sizeof fb); fb[0][16] = fb[1][16] = 0; return HAL_OK; }
uint8_t lcd_address(void) { return 0x27; }
void lcd_clear(void) { memset(fb, ' ', sizeof fb); fb[0][16] = fb[1][16] = 0; }
void lcd_set_cursor(uint8_t c, uint8_t r) { cx = c; cy = r; }
void lcd_putc(char c) { if (cx < 16) fb[cy][cx] = c; cx++; }
void lcd_print(const char *s) { while (*s) lcd_putc(*s++); }
void lcd_print_line(uint8_t row, const char *s) { int i = 0; lcd_set_cursor(0, row); for (; i < 16 && s[i]; i++) lcd_putc(s[i]); for (; i < 16; i++) lcd_putc(' '); }
void lcd_cursor_blink(uint8_t on) { blink = on; }
void lcd_create_char(uint8_t slot, const uint8_t rows[8]) { memcpy(cg[slot], rows, 8); }
static const char *glyph(unsigned char c) {
    switch (c) { case 0x08: return "·"; case 0x09: return "—"; case 0x0A: return "▏"; case 0x0B: return "▎"; case 0x0C: return "▍";
    case 0x0D: return "▋"; case 0x0E: return "✓"; case 0x0F: return "✗"; case 0xFF: return "█"; case 0x7E: return "→"; }
    static char b[2]; b[0] = (char)c; b[1] = 0; return b;
}
static void show(const char *title) {
    printf("t=%6u %-28s |", tick, title);
    for (int r = 0; r < 2; r++) { for (int i = 0; i < 16; i++) { if (blink && r == cy && i == cx) printf("\033[7m"); printf("%s", glyph((unsigned char)fb[r][i])); if (blink && r == cy && i == cx) printf("\033[0m"); } printf(r ? "|\n" : "|"); }
}
static void run(uint32_t ms) { for (uint32_t i = 0; i < ms; i++) { tick++; sim_systick.VAL = tick * 7919u; app_loop(); } }
static void key(uint32_t on_ms, uint32_t off_ms) { key_pressed = 1; run(on_ms); key_pressed = 0; run(off_ms); }
static void morse(const char *pat, uint32_t unit) {   /* ein Zeichen tasten + Pause */
    for (int i = 0; pat[i]; i++) key(pat[i] == '.' ? unit : 3 * unit, pat[i + 1] ? unit : 3 * unit);
}
static void joyp(int d) { joy = d; run(40); joy = 0; run(60); }
static void btn(uint32_t ms) { btn_pressed = 1; run(ms); btn_pressed = 0; run(60); }
static int fails;
static void expect(int cond, const char *what) { printf("   %s %s\n", cond ? "OK  " : "FEHL", what); if (!cond) fails++; }
static int line_has(int r, const char *s) { return strstr(fb[r], s) != NULL; }
extern const char *morse_encode(char);
int main(int argc, char **argv) {
    (void)argc; (void)argv;
    app_init(); run(50); show("Menue nach Start");
    expect(line_has(0, ">") && line_has(0, "Morse \x7E Text"), "Menue zeigt Eintrag 1 markiert");
    joyp(2); run(50); show("runter");
    expect(fb[1][0] == '>' && line_has(1, "Text \x7E Morse"), "Auswahl auf Eintrag 2");
    joyp(2); run(50); show("runter");
    expect(fb[1][0] == '>' && line_has(1, "Morse-Uebung"), "Auswahl auf Eintrag 3");
    joyp(2); run(50); expect(fb[1][0] == '>' && line_has(1, "Morse-Uebung"), "bleibt am Ende stehen");
    joyp(1); joyp(1); run(50); show("2x hoch");
    expect(fb[0][0] == '>' && line_has(0, "Morse \x7E Text"), "zurueck auf Eintrag 1");

    /* Morse -> Text */
    btn(100); run(100); show("Knopf: Morse->Text Intro");
    expect(line_has(0, "Morse \x7E Text") && line_has(1, "Menue: Knopf 5s"), "Hinweisbildschirm");
    run(1600); show("nach Intro");
    expect(line_has(0, "Morsen"), "Aufforderung zum Morsen");
    key_pressed = 1; run(100); show("Taste 100 ms gehalten");
    expect((unsigned char)fb[0][0] == 0x08, "live: Punkt");
    run(300); show("Taste 400 ms gehalten");
    expect((unsigned char)fb[0][0] == 0x09, "live: wechselt zu Strich");
    expect(led == 1 && buz == 1, "LED und Summer an");
    key_pressed = 0; run(150); morse(".", 150);
    show("-. getastet (N) laeuft");
    run(10);
    nev = 0;
    morse("...", 150); morse("---", 150); morse("...", 150); run(1000);
    show("SOS gemorst");
    expect(line_has(1, "N") && line_has(1, "SOS"), "Text NSOS bzw. N SOS erkannt");
    expect(fb[0][15] == 'S', "letztes Zeichen rechts oben = S");
    printf("   Zeile2: '%s'\n", fb[1]);
    joyp(3); run(50); show("links: loeschen");
    btn(100); run(50); show("Knopf kurz: alles loeschen");
    expect(fb[1][0] == ' ', "Text geloescht");
    /* Menue per 5 s halten */
    btn_pressed = 1; run(1500); show("Knopf 1,5 s");
    expect(line_has(1, "Menue in 4s"), "Countdown 4 s");
    run(2000); show("Knopf 3,5 s");
    expect(line_has(1, "Menue in 2s"), "Countdown 2 s");
    run(1600); show("Knopf 5,1 s");
    expect(fb[0][0] == '>' && line_has(0, "Morse \x7E Text"), "Menue erreicht, noch gedrueckt");
    btn_pressed = 0; run(200); show("losgelassen");
    expect(fb[0][0] == '>' && line_has(0, "Morse \x7E Text"), "Loslassen oeffnet nichts");
    /* Abbruch vor 5 s */
    btn(100); run(1700); btn_pressed = 1; run(3000); btn_pressed = 0; run(200); show("3 s halten, losgelassen");
    expect(line_has(0, "Morsen") || line_has(0, "=") , "bleibt in Morse->Text");
    btn_pressed = 1; run(5100); btn_pressed = 0; run(100);

    /* Text -> Morse */
    joyp(2); btn(100); run(1600); show("Text->Morse");
    expect(fb[0][0] == 'A' && line_has(1, "A:"), "Eingabe beginnt bei A, Vorschau");
    printf("   Vorschau A: %s%s\n", glyph((unsigned char)fb[1][3]), glyph((unsigned char)fb[1][4]));
    /* S = 18 x hoch von A */
    for (int i = 0; i < 18; i++) joyp(1);
    run(50); show("S gewaehlt");
    expect(fb[0][0] == 'S', "S ausgewaehlt");
    joyp(4); for (int i = 0; i < 4; i++) joyp(2); joyp(4); for (int i = 0; i < 4; i++) joyp(1); joyp(4); run(50);
    show("SOS eingegeben");
    expect(strncmp(fb[0], "SOS", 3) == 0, "Text SOS");
    nev = 0; uint32_t t0 = tick;
    btn(100); run(200); show("Senden laeuft");
    run(400); show("Senden laeuft");
    run(5000); show("Senden fertig");
    /* Zeitverlauf pruefen */
    char got[64]; int g = 0; uint32_t start = ev_t[0];
    for (int i = 0; i + 1 < nev; i += 2) { uint32_t on = ev_t[i + 1] - ev_t[i]; got[g++] = on >= 400 ? '-' : '.'; if (i + 2 < nev) { uint32_t off = ev_t[i + 2] - ev_t[i + 1]; if (off >= 400) got[g++] = ' '; } }
    got[g] = 0; printf("   LED-Folge: '%s' (Start %u ms nach Knopf)\n", got, start - t0);
    expect(strcmp(got, "... --- ...") == 0, "Morsezeichen SOS mit Buchstabenpausen");
    int unit_ok = 1; for (int i = 0; i + 1 < nev; i += 2) { uint32_t on = ev_t[i + 1] - ev_t[i]; if (!(on == 150 || on == 450)) unit_ok = 0; }
    expect(unit_ok, "Tondauern exakt 150/450 ms");
    expect(fb[0][0] == 'A' || fb[0][0] == 'S', "nach dem Senden wieder Eingabe");
    btn_pressed = 1; run(5100); btn_pressed = 0; run(100);

    /* Uebung */
    joyp(2); joyp(2); btn(100); run(1600); show("Uebung");
    expect(line_has(0, "Ziel") && line_has(0, "S2"), "Ziel und Stufe 2");
    for (int round = 0; round < 12; round++) {
        char t = fb[0][5];
        if (round == 3) { /* absichtlich falsch */
            morse(".-.-.-", 150); run(400); show("falsch getastet");
            expect((unsigned char)fb[1][0] == 0x0F, "Kreuz bei falsch");
            continue;
        }
        morse(morse_encode(t), 150); run(400);
        if (round < 2 || line_has(1, "Neu")) show("richtig getastet");
        if (line_has(1, "Neu")) { expect(line_has(0, "S3"), "Stufe 3 erreicht"); run(3000); show("nach Vorspielen"); break; }
    }
    printf("   Uebungsstand: '%s'\n", fb[0]);
    key(150, 150); key_pressed = 1; run(380); show("Uebung: live beim Tasten");
    expect((unsigned char)fb[1][0] == 0x08 && (unsigned char)fb[1][1] == 0x09, "Zeile 2 zeigt Punkt + Strich live");
    key_pressed = 0; run(800); show("Uebung: Ergebnis");
    joyp(4); run(200); show("rechts: anhoeren");
    expect((unsigned char)fb[1][0] == 0x7E, "Vorspielen sichtbar");
    run(3000);
    /* PC-Eingabe in Text->Morse wird nur dort angenommen */
    joyp(1); run(50); show("hoch: Stufe +1");
    btn_pressed = 1; run(5100); btn_pressed = 0; run(100); show("zurueck im Menue");
    expect(fb[1][0] == '>' && line_has(1, "Morse-Uebung"), "Menue, Auswahl bleibt auf Uebung");
    printf("\nUART-Ausgabe:\n%.*s\n", uart_n, uart_out);
    printf("\nFehler: %d\n", fails);
    return fails != 0;
}
