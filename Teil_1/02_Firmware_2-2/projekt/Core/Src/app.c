/*
 * app.c
 * Morsecode-Encoder/-Decoder, Firmware 2.2
 *
 * Menue mit drei Modi:
 *   Morse -> Text   Morsetaste wird dekodiert, Text in Zeile 2
 *   Text -> Morse   Text per Joystick oder PC eingeben und ausgeben
 *   Morse-Uebung    Koch-Methode, naechstes Zeichen ab 9 von 10 richtig
 *
 * Joystick-Knopf 5 s halten -> zurueck ins Menue.
 * PC: USART1, 115200 8N1.
 */
#include "app.h"
#include "main.h"
#include "lcd_i2c.h"
#include "morse.h"
#include <string.h>
#include <ctype.h>

extern ADC_HandleTypeDef  hadc1;
extern I2C_HandleTypeDef  hi2c1;
extern UART_HandleTypeDef huart1;

/* Pins (Platine Rev. 2.1) */
#define KEY_PORT  GPIOA
#define KEY_PIN   GPIO_PIN_0        /* Morsetaste S1, gedrueckt = Low */
#define JSW_PORT  GPIOA
#define JSW_PIN   GPIO_PIN_5        /* Joystick-Taster an ENC1 Pin 3 */
#define LED_PORT  GPIOB
#define LED_PIN   GPIO_PIN_0        /* LED D1, High = an */
#define BUZ_PORT  GPIOB
#define BUZ_PIN   GPIO_PIN_1        /* Summer BZ1 ueber Q1, High = Ton */
#define JOY_X_CH  ADC_CHANNEL_6     /* PA6 = ENC1 Pin 5 = VRx */
#define JOY_Y_CH  ADC_CHANNEL_7     /* PA7 = ENC1 Pin 4 = VRy */

/* Zeiten und Grenzwerte */
#define UNIT_MS          150u          /* Grundeinheit = Dauer eines Punkts */
#define DEBOUNCE_MS       20u
#define DOT_DASH_MS      (2u * UNIT_MS) /* kuerzer = Punkt, laenger = Strich */
#define LETTER_GAP_MS    (2u * UNIT_MS) /* Zeichenende (Norm: 3 Einheiten) */
#define WORD_GAP_MS      (5u * UNIT_MS) /* Wortende (Norm: 7 Einheiten) */

#define SHORT_PRESS_MS  1000u          /* kurzer Druck */
#define MENU_HOLD_MS    5000u          /* halten -> Menue */
#define INTRO_MS        1500u          /* Hinweis beim Moduswechsel */
#define RESULT_MS       1500u          /* Anzeige richtig/falsch */
#define LEVELUP_MS      2500u

#define JOY_LOW          1000u   /* ADC 0..4095, Mitte ca. 2048 */
#define JOY_HIGH         3100u
/* Einbaulage des Joysticks im Gehaeuse Rev. C */
#define JOY_INVERT_X        1
#define JOY_INVERT_Y        0
#define JOY_SWAP_XY         1
#define JOY_POLL_MS        10u
#define REPEAT_DELAY_MS   450u
#define REPEAT_RATE_MS    160u

#define TX_MAX             32u   /* max. Laenge des zu sendenden Textes */
#define RX_MAX             64u
#define PATTERN_MAX         7u
#define LCD_REFRESH_MS     40u
#define BAR_CHARS           6u   /* Tondauer-Balken: 6 Zeichen = 30 Pixel */

static const char CHARSET[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 .,?/=-@";
#define CHARSET_LEN ((uint8_t)(sizeof(CHARSET) - 1u))

/* Zeichenreihenfolge Koch-Methode */
static const char KOCH[] = "KMURESNAPTLWI.JZ=FOY,VG5/Q92H38B?47C1D60X";
#define KOCH_LEN   ((uint8_t)(sizeof(KOCH) - 1u))
#define KOCH_START 2u
#define KOCH_WIN   10u           /* letzte 10 Versuche zaehlen */
#define KOCH_PASS   9u           /* davon richtig -> naechste Stufe */

/* Eigene LCD-Zeichen, Codes 0x08..0x0F = CGRAM 0..7 */
#define CH_DOT   '\x08'          /* Punkt */
#define CH_DASH  '\x09'          /* Strich */
#define CH_BAR1  0x0Au           /* Balken 1..4 Pixel breit: 0x0A..0x0D */
#define CH_OK    '\x0E'          /* Haken */
#define CH_BAD   '\x0F'          /* Kreuz */
#define CH_FULL  '\xFF'          /* voller Block aus dem Zeichensatz */
#define CH_ARROW '\x7E'          /* Pfeil nach rechts aus dem Zeichensatz */

static const uint8_t GLYPHS[8][8] = {
    {0x00, 0x00, 0x0E, 0x0E, 0x0E, 0x00, 0x00, 0x00},   /* Punkt */
    {0x00, 0x00, 0x00, 0x1F, 0x1F, 0x00, 0x00, 0x00},   /* Strich */
    {0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10},   /* Balken 1 Pixel */
    {0x18, 0x18, 0x18, 0x18, 0x18, 0x18, 0x18, 0x18},   /* Balken 2 Pixel */
    {0x1C, 0x1C, 0x1C, 0x1C, 0x1C, 0x1C, 0x1C, 0x1C},   /* Balken 3 Pixel */
    {0x1E, 0x1E, 0x1E, 0x1E, 0x1E, 0x1E, 0x1E, 0x1E},   /* Balken 4 Pixel */
    {0x00, 0x01, 0x03, 0x16, 0x1C, 0x08, 0x00, 0x00},   /* Haken */
    {0x00, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x00, 0x00},   /* Kreuz */
};

/* Zustand */
typedef enum { M_MENU = 0, M_DECODE, M_ENCODE, M_TRAIN } Mode;

static const char *const MENU_ITEMS[3] = {
    "Morse \x7E Text",
    "Text \x7E Morse",
    "Morse-Uebung",
};

static Mode     mode;
static uint8_t  menu_sel;
static uint32_t intro_until;         /* 0 = kein Hinweisbildschirm */

/* Ausgabe */
static uint8_t  out_on;

/* Morsetaste / Decoder */
static uint8_t  key_down;            /* entprellter Zustand, 1 = gedrueckt */
static uint8_t  key_raw;
static uint32_t key_raw_t;           /* Zeit der letzten Rohflanke */
static uint32_t key_edge_t;          /* Zeit der letzten gueltigen Flanke */
static char     pattern[PATTERN_MAX + 1u];
static uint8_t  pat_len;
static uint8_t  letter_pending;
static uint8_t  word_pending;
static char     last_pat[PATTERN_MAX + 1u];   /* zuletzt erkanntes Zeichen */
static char     last_chr;

/* Morse -> Text */
static char     rx_buf[RX_MAX + 1u];
static uint8_t  rx_len;
static uint32_t egg_until;

/* Text -> Morse */
static char     tx_buf[TX_MAX + 1u];
static uint8_t  tx_len;
static uint8_t  cand;                /* Index in CHARSET */

/* Senden (Morsecode ausgeben) */
static char     snd_txt[TX_MAX + 1u];
static uint8_t  snd_len, snd_ci, snd_ei;
static uint8_t  snd_on, snd_active;
static uint32_t snd_next;
static uint8_t  snd_show_ci, snd_show_n;  /* Anzeige: Zeichen, Elemente */

/* Joystick */
static uint8_t  jsw_down, jsw_raw, jsw_fired;
static uint32_t jsw_raw_t, jsw_press_t;
static uint8_t  jsw_countdown;       /* angezeigte Restsekunden, 0 = keine */
static uint8_t  joy_dir;
static uint32_t joy_next, joy_poll_t;

/* Morse-Uebung (Koch) */
static uint8_t  tr_level;
static char     tr_target;
static uint16_t tr_hist;             /* Bit i = Versuch i richtig */
static uint8_t  tr_hist_n;
static char     tr_msg[LCD_COLS + 1u];
static uint32_t tr_msg_until;
static uint32_t rng_state = 0x1234567u;

/* Anzeige */
static uint8_t  dirty0, dirty1;
static uint8_t  blink_on;
static uint32_t lcd_t;

/* PC-Empfang, Ringpuffer */
static uint8_t           uart_byte;
static volatile uint8_t  uart_ring[64];
static volatile uint8_t  uart_head, uart_tail;

enum { J_NONE = 0, J_UP, J_DOWN, J_LEFT, J_RIGHT };

/* Hilfsfunktionen */
static void out_set(uint8_t on)
{
    out_on = on;
    HAL_GPIO_WritePin(LED_PORT, LED_PIN, on ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(BUZ_PORT, BUZ_PIN, on ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

static void uart_print(const char *s)
{
    HAL_UART_Transmit(&huart1, (uint8_t *)s, (uint16_t)strlen(s), 50);
}

static void uart_putc(char c)
{
    HAL_UART_Transmit(&huart1, (uint8_t *)&c, 1, 10);
}

static int ends_with(const char *s, uint8_t len, const char *suffix)
{
    size_t n = strlen(suffix);
    return (len >= n) && (memcmp(s + len - n, suffix, n) == 0);
}

static void dirty_all(void)
{
    dirty0 = 1;
    dirty1 = 1;
}

/* Zeile, in der die Morsetaste live mitverfolgt wird */
static void dirty_tracking(void)
{
    if (mode == M_TRAIN) {
        dirty1 = 1;
    } else {
        dirty0 = 1;
    }
}

/* Zeile mit Leerzeichen fuellen */
static void line_clear(char *l)
{
    memset(l, ' ', LCD_COLS);
    l[LCD_COLS] = '\0';
}

/* Text ab Spalte col einsetzen */
static void line_put(char *l, uint8_t col, const char *s)
{
    while (*s != '\0' && col < LCD_COLS) {
        l[col++] = *s++;
    }
}

static char sym(char e)
{
    return (e == '-') ? CH_DASH : CH_DOT;
}

/* Muster wie ".-." als Punkt/Strich ab Spalte col */
static uint8_t put_pattern(char *l, uint8_t col, const char *p, uint8_t n)
{
    for (uint8_t i = 0; i < n && p[i] != '\0' && col < LCD_COLS; i++) {
        l[col++] = sym(p[i]);
    }
    return col;
}

static uint8_t put_uint(char *l, uint8_t col, uint8_t v)
{
    char d[3];
    uint8_t n = 0;
    do {
        d[n++] = (char)('0' + (v % 10u));
        v = (uint8_t)(v / 10u);
    } while (v != 0u && n < 3u);
    while (n > 0u && col < LCD_COLS) {
        l[col++] = d[--n];
    }
    return col;
}

static char show_char(char c)          /* Leerzeichen sichtbar machen */
{
    return (c == ' ') ? '_' : c;
}

static uint32_t rng_next(void)
{
    uint32_t x = rng_state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    rng_state = x;
    return x;
}

/* Senden */
static void snd_stop(void)
{
    snd_active = 0;
    snd_on = 0;
    out_set(0);
}

static void snd_begin_element(uint32_t now)
{
    const char *p = morse_encode(snd_txt[snd_ci]);
    snd_on = 1;
    snd_show_ci = snd_ci;
    snd_show_n = (uint8_t)(snd_ei + 1u);
    out_set(1);
    snd_next = now + ((p[snd_ei] == '-') ? 3u : 1u) * UNIT_MS;
    dirty_all();
}

/* naechstes sendbares Zeichen suchen, Rueckgabe: Pause davor
 * in Einheiten (3 = Buchstabe, 7 = Wort, 0 = Textende) */
static uint8_t snd_seek(uint8_t gap)
{
    while (snd_ci < snd_len) {
        char c = snd_txt[snd_ci];
        if (c == ' ') {
            gap = 7u;
        } else if (morse_encode(c) != NULL) {
            return gap;
        }
        snd_ci++;
    }
    return 0u;
}

static void snd_start(const char *text, uint32_t now)
{
    uint8_t n = (uint8_t)strlen(text);
    if (n == 0u) {
        return;
    }
    if (n > TX_MAX) {
        n = TX_MAX;
    }
    memcpy(snd_txt, text, n);
    snd_txt[n] = '\0';
    snd_len = n;
    snd_ci = 0;
    snd_ei = 0;
    if (snd_seek(3u) == 0u) {
        return;                                /* nichts zu senden */
    }
    snd_active = 1;
    key_down = 0;                              /* Decoder aus beim Senden */
    pat_len = 0;
    letter_pending = 0;
    snd_begin_element(now);
}

static void snd_update(uint32_t now)
{
    if (!snd_active || (int32_t)(now - snd_next) < 0) {
        return;
    }
    if (snd_on) {                              /* Ton aus */
        const char *p = morse_encode(snd_txt[snd_ci]);
        uint8_t gap;
        snd_on = 0;
        out_set(0);
        snd_ei++;
        if (p[snd_ei] != '\0') {
            gap = 1u;                          /* Pause im Zeichen */
        } else {
            snd_ei = 0;
            snd_ci++;
            gap = snd_seek(3u);
            if (gap == 0u) {                   /* fertig */
                snd_active = 0;
                key_edge_t = now;
                dirty_all();
                if (mode == M_ENCODE) {
                    tx_len = 0;
                    tx_buf[0] = '\0';
                }
                return;
            }
        }
        snd_next = now + (uint32_t)gap * UNIT_MS;
    } else {                                   /* Ton an */
        snd_begin_element(now);
    }
}

/* Uebung */
static void tr_new_target(void)
{
    char prev = tr_target;
    for (uint8_t tries = 0; tries < 4u; tries++) {
        uint32_t r = rng_next();
        if ((r % 10u) < 4u) {
            tr_target = KOCH[tr_level - 1u];   /* neuestes Zeichen oefter */
        } else {
            tr_target = KOCH[(r >> 8) % tr_level];
        }
        if (tr_target != prev) {
            break;
        }
    }
    dirty0 = 1;
}

static void tr_set_level(uint8_t level, uint32_t now)
{
    uint8_t col;
    if (level < KOCH_START) {
        level = KOCH_START;
    }
    if (level > KOCH_LEN) {
        level = KOCH_LEN;
    }
    tr_level = level;
    tr_hist = 0;
    tr_hist_n = 0;
    tr_new_target();

    line_clear(tr_msg);
    line_put(tr_msg, 0, "Stufe ");
    col = put_uint(tr_msg, 6, tr_level);
    col++;
    for (uint8_t i = 0; i < tr_level && col < LCD_COLS; i++) {
        tr_msg[col++] = KOCH[i];
    }
    tr_msg_until = now + RESULT_MS;
    dirty_all();
}

static uint8_t tr_ok_count(void)
{
    uint8_t n = 0;
    for (uint8_t i = 0; i < tr_hist_n; i++) {
        n = (uint8_t)(n + ((tr_hist >> i) & 1u));
    }
    return n;
}

static void tr_check(char c, uint32_t now)
{
    uint8_t ok = (c == tr_target);
    char target = tr_target;

    tr_hist = (uint16_t)(((tr_hist << 1) | ok) & ((1u << KOCH_WIN) - 1u));
    if (tr_hist_n < KOCH_WIN) {
        tr_hist_n++;
    }

    line_clear(tr_msg);
    if (ok) {
        tr_msg[0] = CH_OK;
        line_put(tr_msg, 2, "richtig");
    } else {                                   /* "x R  K=-.-" */
        tr_msg[0] = CH_BAD;
        tr_msg[2] = c;
        tr_msg[5] = target;
        tr_msg[6] = '=';
        put_pattern(tr_msg, 7, morse_encode(target), PATTERN_MAX);
    }
    tr_msg_until = now + RESULT_MS;

    if (tr_hist_n >= KOCH_WIN && tr_ok_count() >= KOCH_PASS && tr_level < KOCH_LEN) {
        char nc[2];
        tr_level++;
        tr_hist = 0;
        tr_hist_n = 0;
        tr_target = KOCH[tr_level - 1u];       /* zuerst das neue Zeichen */
        line_clear(tr_msg);
        line_put(tr_msg, 0, "Neu: ");
        tr_msg[5] = tr_target;
        put_pattern(tr_msg, 7, morse_encode(tr_target), PATTERN_MAX);
        tr_msg_until = now + LEVELUP_MS;
        nc[0] = tr_target;
        nc[1] = '\0';
        snd_start(nc, now);                    /* neues Zeichen vorspielen */
    } else {
        tr_new_target();
    }
    dirty_all();
}

/* Decoder */
static void decoder_reset(uint32_t now)
{
    key_down = 0;
    key_raw = 0;
    key_raw_t = now;
    key_edge_t = now;
    pat_len = 0;
    letter_pending = 0;
    word_pending = 0;
}

static void rx_append(char c)
{
    if (rx_len == RX_MAX) {                       /* aeltestes Zeichen raus */
        memmove(rx_buf, rx_buf + 1, RX_MAX - 1u);
        rx_len--;
    }
    rx_buf[rx_len++] = c;
    rx_buf[rx_len] = '\0';
    uart_putc(c);
    dirty1 = 1;

    if (ends_with(rx_buf, rx_len, "WHAT IS REAL")) {
        egg_until = HAL_GetTick() + 4000u;
        uart_print("\r\nHow do you define real?\r\n");
        dirty_all();
    }
}

static void finish_letter(uint32_t now)
{
    char c;
    pattern[pat_len] = '\0';
    c = morse_decode(pattern);
    memcpy(last_pat, pattern, (size_t)pat_len + 1u);
    last_chr = c;
    pat_len = 0;
    letter_pending = 0;
    dirty0 = 1;

    if (mode == M_DECODE) {
        rx_append(c);
        word_pending = 1;
    } else if (mode == M_TRAIN) {
        tr_check(c, now);
    }
}

static void decoder_update(uint32_t now)
{
    uint8_t raw = (HAL_GPIO_ReadPin(KEY_PORT, KEY_PIN) == GPIO_PIN_RESET);

    if (raw != key_raw) {
        key_raw = raw;
        key_raw_t = now;
    }
    if (raw != key_down && (now - key_raw_t) >= DEBOUNCE_MS) {
        uint32_t duration = key_raw_t - key_edge_t;
        key_down = raw;
        key_edge_t = key_raw_t;               /* Zeit der Rohflanke */
        out_set(key_down);                    /* Ton und LED */
        if (intro_until != 0u) {
            intro_until = 0;
            dirty_all();
        }
        dirty_tracking();

        if (!key_down) {                      /* losgelassen */
            if (pat_len < PATTERN_MAX) {
                pattern[pat_len++] = (duration < DOT_DASH_MS) ? '.' : '-';
            }
            letter_pending = 1;
            if (pat_len == PATTERN_MAX) {
                finish_letter(now);           /* zu lang -> '?' */
            }
        } else {
            word_pending = 0;
            if (mode == M_TRAIN) {
                tr_msg_until = 0;             /* Ergebnis ausblenden */
                dirty1 = 1;
            }
        }
    }

    if (key_down) {
        dirty_tracking();                     /* Balken waechst mit */
    } else {
        uint32_t gap = now - key_edge_t;
        if (letter_pending && gap >= LETTER_GAP_MS) {
            finish_letter(now);
        }
        if (mode == M_DECODE && word_pending && gap >= WORD_GAP_MS) {
            rx_append(' ');
            word_pending = 0;
        }
    }
}

/* Moduswechsel */
static void enter_mode(Mode m, uint32_t now)
{
    snd_stop();
    decoder_reset(now);
    mode = m;
    last_pat[0] = '\0';
    last_chr = 0;
    tr_msg_until = 0;
    egg_until = 0;
    intro_until = (m == M_MENU) ? 0u : now + INTRO_MS;

    if (m == M_DECODE) {
        uart_print("\r\n[Morse -> Text]\r\n");
    } else if (m == M_ENCODE) {
        uart_print("\r\n[Text -> Morse] Text eingeben, Enter sendet\r\n");
    } else if (m == M_TRAIN) {
        rng_state ^= now ^ (SysTick->VAL << 7) ^ 0x9E3779B9u;
        if (rng_state == 0u) {
            rng_state = 0x1234567u;
        }
        if (tr_level < KOCH_START) {
            tr_level = KOCH_START;
        }
        tr_new_target();
        uart_print("\r\n[Morse-Uebung]\r\n");
    }
    dirty_all();
}

/* kurzer Druck auf den Joystick-Knopf */
static void on_button(uint32_t now)
{
    switch (mode) {
    case M_MENU:
        enter_mode((Mode)(menu_sel + 1u), now);
        break;
    case M_DECODE:
        rx_len = 0;
        rx_buf[0] = '\0';
        last_pat[0] = '\0';
        last_chr = 0;
        dirty_all();
        break;
    case M_ENCODE:
        if (!snd_active && tx_len > 0u) {
            uart_print("\r\n[Sende] ");
            uart_print(tx_buf);
            uart_print("\r\n");
            snd_start(tx_buf, now);
        }
        break;
    case M_TRAIN:
        if (!snd_active) {
            char t[2] = { tr_target, '\0' };
            tr_msg_until = 0;                  /* Ergebnis ausblenden */
            snd_start(t, now);
        }
        break;
    }
}

static void on_dir(uint8_t dir, uint32_t now)
{
    switch (mode) {
    case M_MENU:
        if (dir == J_UP && menu_sel > 0u) {
            menu_sel--;
        } else if (dir == J_DOWN && menu_sel < 2u) {
            menu_sel++;
        } else if (dir == J_RIGHT) {
            enter_mode((Mode)(menu_sel + 1u), now);
            return;
        }
        break;
    case M_DECODE:
        if (dir == J_LEFT && rx_len > 0u) {
            rx_buf[--rx_len] = '\0';
        }
        break;
    case M_ENCODE:
        if (snd_active) {
            return;
        }
        switch (dir) {
        case J_UP:    cand = (uint8_t)((cand + 1u) % CHARSET_LEN);               break;
        case J_DOWN:  cand = (uint8_t)((cand + CHARSET_LEN - 1u) % CHARSET_LEN); break;
        case J_RIGHT:
            if (tx_len < TX_MAX) {
                tx_buf[tx_len++] = CHARSET[cand];
                tx_buf[tx_len] = '\0';
            }
            break;
        case J_LEFT:
            if (tx_len > 0u) {
                tx_buf[--tx_len] = '\0';
            }
            break;
        default: break;
        }
        break;
    case M_TRAIN:
        if (snd_active) {
            return;
        }
        if (dir == J_UP) {
            tr_set_level((uint8_t)(tr_level + 1u), now);
        } else if (dir == J_DOWN) {
            tr_set_level((uint8_t)(tr_level - 1u), now);
        } else if (dir == J_LEFT) {
            tr_new_target();
            tr_msg_until = 0;
        } else if (dir == J_RIGHT) {
            on_button(now);
        }
        break;
    }
    intro_until = 0;
    dirty_all();
}

/* Joystick */
static uint16_t adc_read(uint32_t channel)
{
    ADC_ChannelConfTypeDef cfg = {0};
    uint16_t value = 2048u;

    cfg.Channel = channel;
    cfg.Rank = ADC_REGULAR_RANK_1;
    cfg.SamplingTime = ADC_SAMPLETIME_55CYCLES_5;
    HAL_ADC_ConfigChannel(&hadc1, &cfg);
    HAL_ADC_Start(&hadc1);
    if (HAL_ADC_PollForConversion(&hadc1, 2) == HAL_OK) {
        value = (uint16_t)HAL_ADC_GetValue(&hadc1);
    }
    HAL_ADC_Stop(&hadc1);
    return value;
}

static uint8_t joy_read_dir(void)
{
    int32_t x = (int32_t)adc_read(JOY_X_CH);
    int32_t y = (int32_t)adc_read(JOY_Y_CH);
#if JOY_SWAP_XY
    int32_t t = x; x = y; y = t;
#endif
#if JOY_INVERT_X
    x = 4095 - x;
#endif
#if JOY_INVERT_Y
    y = 4095 - y;
#endif
    int32_t dx = x - 2048, dy = y - 2048;
    if ((dy < 0 ? -dy : dy) >= (dx < 0 ? -dx : dx)) {
        if (y < (int32_t)JOY_LOW)  return J_UP;
        if (y > (int32_t)JOY_HIGH) return J_DOWN;
    } else {
        if (x < (int32_t)JOY_LOW)  return J_LEFT;
        if (x > (int32_t)JOY_HIGH) return J_RIGHT;
    }
    return J_NONE;
}

static void joystick_update(uint32_t now)
{
    /* Knopf: kurz = Aktion, 5 s = Menue */
    uint8_t raw = (HAL_GPIO_ReadPin(JSW_PORT, JSW_PIN) == GPIO_PIN_RESET);
    if (raw != jsw_raw) {
        jsw_raw = raw;
        jsw_raw_t = now;
    }
    if (raw != jsw_down && (now - jsw_raw_t) >= DEBOUNCE_MS) {
        jsw_down = raw;
        if (jsw_down) {
            jsw_press_t = jsw_raw_t;
            jsw_fired = 0;
        } else {
            if (!jsw_fired && (jsw_raw_t - jsw_press_t) < SHORT_PRESS_MS) {
                on_button(now);
            }
            if (jsw_countdown != 0u) {
                jsw_countdown = 0;
                dirty1 = 1;
            }
        }
    }
    if (jsw_down && !jsw_fired) {
        uint32_t held = now - jsw_press_t;
        if (held >= MENU_HOLD_MS) {
            jsw_fired = 1;
            jsw_countdown = 0;
            if (mode != M_MENU) {
                enter_mode(M_MENU, now);
            }
        } else if (held >= SHORT_PRESS_MS && mode != M_MENU) {
            uint8_t left = (uint8_t)((MENU_HOLD_MS - held + 999u) / 1000u);
            if (left != jsw_countdown) {
                jsw_countdown = left;
                dirty1 = 1;
            }
        }
    }

    if ((now - joy_poll_t) < JOY_POLL_MS) {
        return;
    }
    joy_poll_t = now;

    uint8_t dir = joy_read_dir();
    if (dir != joy_dir) {
        joy_dir = dir;
        if (dir != J_NONE) {
            on_dir(dir, now);
            joy_next = now + REPEAT_DELAY_MS;
        }
    } else if (dir == J_UP || dir == J_DOWN || (dir == J_LEFT && mode != M_TRAIN)) {
        if ((int32_t)(now - joy_next) >= 0) {
            on_dir(dir, now);
            joy_next = now + REPEAT_RATE_MS;
        }
    }
}

/* PC */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART1) {
        uint8_t next = (uint8_t)((uart_head + 1u) % sizeof(uart_ring));
        if (next != uart_tail) {
            uart_ring[uart_head] = uart_byte;
            uart_head = next;
        }
        HAL_UART_Receive_IT(&huart1, &uart_byte, 1);
    }
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART1) {
        HAL_UART_Receive_IT(&huart1, &uart_byte, 1);   /* nach Fehler neu starten */
    }
}

static void pc_update(uint32_t now)
{
    /* Empfang wieder starten, falls er nach einem Fehler stehen geblieben ist */
    if (huart1.RxState == HAL_UART_STATE_READY) {
        HAL_UART_Receive_IT(&huart1, &uart_byte, 1);
    }

    while (uart_tail != uart_head) {
        char c = (char)uart_ring[uart_tail];
        uart_tail = (uint8_t)((uart_tail + 1u) % sizeof(uart_ring));
        if (mode != M_ENCODE || snd_active) {
            continue;                             /* nur in Text -> Morse */
        }
        if (c == '\r' || c == '\n') {
            on_button(now);
        } else if (c == '\b' || c == 0x7F) {
            if (tx_len > 0u) {
                tx_buf[--tx_len] = '\0';
            }
        } else {
            c = (char)toupper((unsigned char)c);
            if (tx_len < TX_MAX && (c == ' ' || morse_encode(c) != NULL)) {
                tx_buf[tx_len++] = c;
                tx_buf[tx_len] = '\0';
            }
        }
        dirty_all();
    }
}

/* Anzeige */
/* Zeile 1 in Morse -> Text und Uebung: Muster, Tondauer-Balken, Zeichen */
static void compose_tracking(char *l, uint32_t now, uint8_t with_result)
{
    char p[PATTERN_MAX + 1u];
    uint8_t n = pat_len;

    line_clear(l);
    memcpy(p, pattern, n);
    if (key_down && n < PATTERN_MAX) {        /* Taste gerade gedrueckt */
        p[n++] = ((now - key_edge_t) < DOT_DASH_MS) ? '.' : '-';
    }
    p[n] = '\0';

    if (n > 0u) {
        put_pattern(l, 0, p, n);
        if (key_down) {
            uint32_t px = ((now - key_edge_t) * (BAR_CHARS * 5u)) / (2u * DOT_DASH_MS);
            if (px > BAR_CHARS * 5u) {
                px = BAR_CHARS * 5u;
            }
            for (uint8_t i = 0; i < BAR_CHARS; i++) {
                uint32_t f = (px > i * 5u) ? px - i * 5u : 0u;
                l[8u + i] = (f >= 5u) ? CH_FULL : (f == 0u ? ' ' : (char)(CH_BAR1 + f - 1u));
            }
        }
        if (with_result) {
            l[14] = '=';
            l[15] = show_char(morse_decode(p));
        }
    } else if (last_chr != 0 && with_result) { /* letztes Zeichen anzeigen */
        put_pattern(l, 0, last_pat, PATTERN_MAX);
        l[14] = '=';
        l[15] = show_char(last_chr);
    }
}

static void compose(uint32_t now, char *l0, char *l1, uint8_t *cur_col, uint8_t *cur_row)
{
    line_clear(l0);
    line_clear(l1);
    *cur_col = 0xFFu;
    *cur_row = 0;

    if (mode == M_MENU) {
        uint8_t top = (menu_sel == 0u) ? 0u : (uint8_t)(menu_sel - 1u);
        for (uint8_t r = 0; r < 2u; r++) {
            char *l = r ? l1 : l0;
            uint8_t idx = (uint8_t)(top + r);
            l[0] = (idx == menu_sel) ? '>' : ' ';
            line_put(l, 2, MENU_ITEMS[idx]);
        }
        return;
    }

    if (intro_until != 0u) {                  /* Hinweis */
        line_put(l0, 0, MENU_ITEMS[mode - 1]);
        line_put(l1, 0, "Menue: Knopf 5s");
        return;
    }

    switch (mode) {
    case M_DECODE:
        if (egg_until != 0u) {
            line_put(l0, 0, "How do you");
            line_put(l1, 0, "define real?");
            return;
        }
        compose_tracking(l0, now, 1);
        if (pat_len == 0u && !key_down && last_chr == 0) {
            line_put(l0, 0, "Morsen ...");
        }
        {
            uint8_t skip = (rx_len > LCD_COLS) ? (uint8_t)(rx_len - LCD_COLS) : 0u;
            line_put(l1, 0, &rx_buf[skip]);
        }
        break;

    case M_ENCODE:
        if (snd_active) {                     /* aktuelles Zeichen blinkt */
            uint8_t start = (snd_show_ci > LCD_COLS - 1u) ? (uint8_t)(snd_show_ci - (LCD_COLS - 1u)) : 0u;
            char c = snd_txt[snd_show_ci];
            line_put(l0, 0, &snd_txt[start]);
            *cur_col = (uint8_t)(snd_show_ci - start);
            *cur_row = 0;
            l1[0] = c;
            l1[1] = ':';
            put_pattern(l1, 3, morse_encode(c), snd_show_n);
        } else {                              /* Eingabe */
            uint8_t start = (tx_len > LCD_COLS - 1u) ? (uint8_t)(tx_len - (LCD_COLS - 1u)) : 0u;
            uint8_t n = (uint8_t)(tx_len - start);
            char c = CHARSET[cand];
            line_put(l0, 0, &tx_buf[start]);
            l0[n] = show_char(c);
            *cur_col = n;
            *cur_row = 0;
            l1[0] = show_char(c);
            l1[1] = ':';
            if (c == ' ') {
                line_put(l1, 3, "Wortpause");
            } else {
                put_pattern(l1, 3, morse_encode(c), PATTERN_MAX);
            }
        }
        break;

    case M_TRAIN: {
        uint8_t col;
        line_put(l0, 0, "Ziel ");
        l0[5] = tr_target;
        /* rechts Stufe und Treffer, z. B. "S12 9/10" */
        {
            char r[10];
            uint8_t k = 0;
            memset(r, ' ', sizeof r);
            r[k++] = 'S';
            k = put_uint(r, k, tr_level);
            k++;
            k = put_uint(r, k, tr_ok_count());
            r[k++] = '/';
            k = put_uint(r, k, tr_hist_n);
            col = (uint8_t)(LCD_COLS - k);
            memcpy(&l0[col], r, k);
        }
        if (tr_msg_until != 0u) {
            line_put(l1, 0, tr_msg);
        } else if (snd_active) {
            l1[0] = CH_ARROW;
            put_pattern(l1, 2, morse_encode(snd_txt[snd_show_ci]), snd_show_n);
        } else if (pat_len == 0u && !key_down) {
            line_put(l1, 0, "rechts: anhoeren");
        } else {
            compose_tracking(l1, now, 0);
        }
        break;
    }

    default:
        break;
    }

    if (jsw_countdown != 0u) {                /* Countdown */
        line_clear(l1);
        line_put(l1, 0, "Menue in  s");
        l1[9] = (char)('0' + jsw_countdown);
        *cur_col = 0xFFu;
    }
}

static void lcd_update(uint32_t now)
{
    char l0[LCD_COLS + 1u], l1[LCD_COLS + 1u];
    uint8_t cur_col, cur_row;

    if (lcd_address() == 0u || (now - lcd_t) < LCD_REFRESH_MS) {
        return;
    }
    /* abgelaufene Anzeigen beenden */
    if (intro_until != 0u && (int32_t)(now - intro_until) >= 0) {
        intro_until = 0;
        dirty_all();
    }
    if (tr_msg_until != 0u && (int32_t)(now - tr_msg_until) >= 0) {
        tr_msg_until = 0;
        dirty1 = 1;
    }
    if (egg_until != 0u && (int32_t)(now - egg_until) >= 0) {
        egg_until = 0;
        dirty_all();
    }
    if (!dirty0 && !dirty1) {
        return;
    }
    lcd_t = now;

    compose(now, l0, l1, &cur_col, &cur_row);
    if (dirty0) {
        lcd_print_line(0, l0);
    }
    if (dirty1) {
        lcd_print_line(1, l1);
    }
    dirty0 = 0;
    dirty1 = 0;

    if (cur_col != 0xFFu) {
        lcd_set_cursor(cur_col, cur_row);
        if (!blink_on) {
            lcd_cursor_blink(1);
            blink_on = 1;
        }
    } else if (blink_on) {
        lcd_cursor_blink(0);
        blink_on = 0;
    }
}

/* Start */
/* GPIOs hier selbst einstellen, unabhaengig von der CubeMX-Konfiguration */
static void pins_init(void)
{
    GPIO_InitTypeDef g = {0};

    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();

    g.Pin = KEY_PIN;                       /* Morsetaste, Pull-up R3 */
    g.Mode = GPIO_MODE_INPUT;
    g.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(KEY_PORT, &g);

    g.Pin = JSW_PIN;                       /* Joystick-Taster, interner Pull-up */
    g.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(JSW_PORT, &g);

    g.Pin = GPIO_PIN_6 | GPIO_PIN_7;       /* Joystick-Achsen analog */
    g.Mode = GPIO_MODE_ANALOG;
    g.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOA, &g);

    g.Pin = LED_PIN | BUZ_PIN;             /* LED, Summer */
    g.Mode = GPIO_MODE_OUTPUT_PP;
    g.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(LED_PORT, &g);
}

void app_init(void)
{
    pins_init();
    out_set(0);
    HAL_ADCEx_Calibration_Start(&hadc1);
    HAL_UART_Receive_IT(&huart1, &uart_byte, 1);

    uart_print("\r\nMorsecode-Encoder/-Decoder Rev. 2.1\r\n");

    if (lcd_init(&hi2c1) == HAL_OK) {
        for (uint8_t i = 0; i < 8u; i++) {
            lcd_create_char(i, GLYPHS[i]);
        }
        lcd_print_line(0, "Morse-Encoder");
        lcd_print_line(1, "& Decoder  2.1");
        uart_print("Display gefunden\r\n");
        HAL_Delay(1500);
        lcd_clear();
    } else {
        uart_print("Kein Display gefunden - Kabel an U4 pruefen\r\n");
        for (int i = 0; i < 3; i++) {           /* 3x blinken = kein Display */
            HAL_GPIO_WritePin(LED_PORT, LED_PIN, GPIO_PIN_SET);
            HAL_Delay(120);
            HAL_GPIO_WritePin(LED_PORT, LED_PIN, GPIO_PIN_RESET);
            HAL_Delay(120);
        }
    }

    cand = 0;                                    /* Start bei 'A' */
    tr_level = KOCH_START;
    menu_sel = 0;
    /* beim Einschalten gedrueckter Knopf zaehlt nicht */
    jsw_raw = jsw_down = (HAL_GPIO_ReadPin(JSW_PORT, JSW_PIN) == GPIO_PIN_RESET);
    jsw_fired = 1;
    enter_mode(M_MENU, HAL_GetTick());
    uart_print("Menue: hoch/runter waehlen, rechts oder Knopf oeffnen\r\n");
}

void app_loop(void)
{
    uint32_t now = HAL_GetTick();

    joystick_update(now);
    if ((mode == M_DECODE || mode == M_TRAIN) && !snd_active) {
        decoder_update(now);
    }
    pc_update(now);
    snd_update(now);
    lcd_update(now);
}
