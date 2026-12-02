// =====================================================================
//  Handgehaeuse Morsecode-Encoder/-Decoder  (Platine Rev. 2.1)
//  Parametrisches OpenSCAD-Modell, Werkstoff PETG, FDM ohne Stuetzstruktur
//
//  Koordinatensystem (Gehaeuse):
//    X  = Breite, links -> rechts     (0 ... W)
//    Y  = Laenge, unten (Griff) -> oben (Display)   (0 ... L)
//    Z  = Hoehe, Boden -> Bedienseite  (0 ... H)
//  Platinenkoordinaten (KiCad, u nach rechts, v nach unten, Ursprung
//  linke obere Platinenecke) werden mit pcb2case() umgerechnet.
//
//  Teile:  part = "unterschale" | "oberschale" | "baugruppe" | "explosion"
//          | "komponenten" | "schnitt"
// =====================================================================

part = "baugruppe";
$fn  = 48;

// ---------------- Hauptmasse ----------------------------------------
W      = 115;     // Aussenbreite (Rev. B: +12,5 je Seite, Platz fuer Dupont-Stecker am Display)
L      = 132;     // Aussenlaenge
H      = 34;      // Gesamthoehe
t_wall = 2.4;     // Wandstaerke (6 Perimeter a 0,4 mm)
t_floor= 2.0;     // Bodenstaerke
t_top  = 2.4;     // Deckplatte
r_out  = 6;       // Eckradius aussen
chamf  = 1.5;     // Fase an der Deckkante
z_split= 14;      // Trennebene Unter-/Oberschale
lip_h  = 2.0;     // Zentrierrand der Oberschale (ragt unter z_split)
lip_t  = 1.0;
clr    = 0.15;    // Spiel je Seite fuer Passungen

z_top_in = H - t_top;          // Unterseite Deckplatte = 31.6

// ---------------- Platine ------------------------------------------
pcb_w = 70;  pcb_l = 80;  pcb_t = 1.6;
gap_left = 0.8;                       // USB-Buchse buendig mit Wandinnenseite
pcb_x0 = t_wall + gap_left;           // 3.2
pcb_y0 = 10.4;                        // Unterkante Platine (Raum fuer Schraubdome)
z_pcb  = 5.5;                         // Unterseite Platine (3,5 mm Freiraum fuer THT-Pins)
z_pcb_top = z_pcb + pcb_t;            // 7.1

function pcb2case(u, v) = [pcb_x0 + u, pcb_y0 + pcb_l - v];

// Bauteillagen auf der Platine (aus MorsecodeEncoderDecoder.kicad_pcb)
S1   = pcb2case(15.15, 72.90);   // Morsetaste TS-1187A, 5,1x5,1x1,5
SW1  = pcb2case( 5.85, 72.90);   // Reset
D1   = pcb2case(67.06, 77.00);   // LED 0805
BZ1  = pcb2case(53.20, 66.00);   // Summer 12 mm, Hoehe 9,5
J1   = pcb2case( 0.00, 34.90);   // Micro-USB (Mitte Buchse)
ENC1 = pcb2case(43.92, 76.00);   // 5-pol. Stiftleiste Joystick (Mitte)
U4   = pcb2case(67.00, 31.71);   // 4-pol. Display
J3   = pcb2case(67.00, 45.52);   // SWD
JP1  = pcb2case(67.00, 20.23);   // BOOT0
EGG  = pcb2case(34.90, 11.40);   // Rueckseitentext

sw_h     = 1.5;     // Hoehe Taster
key_gap  = 0.30;    // Luft Stoessel -> Taster (Toleranzkette siehe Doku)

// ---------------- Display LCD1602 + I2C-Adapter ---------------------
lcd_w = 80; lcd_l = 36; lcd_t = 1.6;
lcd_hole_dx = 75; lcd_hole_dy = 31; lcd_hole_d = 3.0;
bez_w = 71.2; bez_l = 24.2; bez_h = 9.0;       // Rahmen ueber Platine (LED-Hintergrundlicht)
view_w = 64.5; view_l = 16.0;
lcd_c   = [W/2, 110];                           // Mitte Modul
pocket_d = 1.0;                                 // Tasche fuer Rahmen in Deckplatte
z_lcd_top = z_top_in + pocket_d - bez_h;        // 25.6
bp_w = 42; bp_l = 20; bp_h = 12;                // I2C-Adapter Huellmass

// ---------------- Joystick KY-023 ----------------------------------
joy_w = 34; joy_l = 26; joy_t = 1.6;            // Platine (X x Y)
// Rev. C: Joystick rechts fuer den rechten Daumen (wie die Tasten beim GameBoy),
// komplett neben der Platine, Stiftleiste zeigt nach oben (+Y) zum freien Bereich.
joy_c   = [95, 36];                             // Knueppelmitte im Gehaeuse = Platinenmitte KY-023
joy_rot = -90;                                  // lokales -X (Stiftleiste) -> Gehaeuse +Y
// lokale Koordinaten der Joystickplatine (Ursprung Knueppelmitte, X laengs 34, Stiftleiste bei -X)
joy_x0 = -joy_w/2;   joy_y0 = -joy_l/2;
joy_stick = [0, 0];
z_joy_top = 21.6;                               // Oberseite Joystickplatine
joy_body = 18; joy_body_h = 12.0;               // Mechanik Huellmass (Rahmen)
joy_hole_d = 28;                                // Rev. B: Mechanik (Rahmen ~18x18, Diagonale ~25,5) passt durch
joy_hook_w = 5;  joy_hook_dx = [4.8, 24.2];     // je zwei Haken pro Laengsseite, ausserhalb der Oeffnung

// ---------------- Morsetaste (Biegezunge) ---------------------------
tongue_x0 = 13.5; tongue_x1 = 27.5;             // Breite 14
tongue_y0 = 12.0; tongue_y1 = 40.0;             // freies Ende / Einspannung
material  = "PETG";                             // "PETG" oder "PLA"
tongue_t  = material == "PLA" ? 1.4 : 1.6;       // Dicke der Zunge (PLA ist steifer)
slot_w    = 0.8;
plunger_d = 4.0;

// ---------------- Lichtleiter, Reset -------------------------------
lp_d = 3.0;  lp_bore = 3.1;  lp_tube = 5.6;  z_lp_end = 10.0;
rst_d = 1.6; rst_tube = 4.5; z_rst_end = z_pcb_top + sw_h + 2.0;

// ---------------- Verschraubung ------------------------------------
screws   = [[8, 6], [W-8, 6]];
boss_d   = 7.5;
ins_d    = 4.0;   ins_depth = 6.5;      // Gewindeeinsatz M3 x 5,7 (Bohrung im Druck)
scr_d    = 3.4;   cb_d = 6.0; cb_depth = 3.2;
hooks_x  = [10, W-10];                  // Einhaengehaken an der Displayseite
hook_w   = 8;

// ---------------- Lueftung -----------------------------------------
vent_w = 2.0; vent_pitch = 5.0;
vent_z0 = 17.0; vent_z1 = 29.0;
vent_y0 = 20; vent_n = 14;              // 20 ... 85

// ---------------- Platinenauflage / Niederhalter -------------------
// (u, v) in Platinenkoordinaten
pcb_rest = [[1.5,1.5],[68.5,1.5],[1.5,78.5],[68.5,78.5],
            [35,1.2],[35,78.8],[1.2,20],[1.2,60],[68.8,10],[68.8,60],
            [15.15,72.9],[5.85,72.9]];
pcb_hold = [[1.2,1.2],[68.8,1.2],[1.2,78.8],[62,79.0],
            [35,0.9],[35,79.1],[0.9,20],[0.9,60],[69.1,10],[69.1,60]];

usb_open  = [9.0, 4.2];     // Durchbruch (Y x Z) fuer den Metallkragen
usb_pock  = [13.0, 9.5];    // aeussere Absenkung fuer die Steckerumspritzung
usb_pock_d= 1.4;
z_usb     = z_pcb_top + 1.25;

easter_window = false;      // optionales Fenster zum Rueckseitentext

// =====================================================================
//  Hilfsformen
// =====================================================================
module rrect(w, l, r) {                       // abgerundetes Rechteck
    translate([r, r]) offset(r = r) square([w - 2*r, l - 2*r]);
}
module body(h, inset = 0) {
    translate([inset, inset])
        linear_extrude(h) rrect(W - 2*inset, L - 2*inset, max(r_out - inset, 0.5));
}
module outer_shell() {                         // Aussenkontur mit Fase oben
    hull() {
        body(H - chamf);
        translate([0, 0, H - chamf]) translate([chamf, chamf])
            linear_extrude(chamf) rrect(W - 2*chamf, L - 2*chamf, r_out - chamf);
    }
}
module inner_space() {
    translate([0, 0, t_floor]) body(z_top_in - t_floor, t_wall);
}

// =====================================================================
//  UNTERSCHALE
// =====================================================================
module unterschale() {
    difference() {
        union() {
            difference() {
                intersection() { outer_shell(); cube([W, L, z_split]); }
                inner_space();
            }
            // Schraubdome
            for (p = screws) translate([p[0], p[1], 0]) cylinder(d = boss_d, h = z_split);
            // Platinenauflagen mit Quetschnoppen (0,2 mm Uebermass)
            for (q = pcb_rest) let(p = pcb2case(q[0], q[1]))
                translate([p[0], p[1], 0]) {
                    translate([-1.75, -1.75, 0]) cube([3.5, 3.5, z_pcb]);
                    translate([0, 0, z_pcb - 0.01]) cylinder(d1 = 0.9, d2 = 0.5, h = 0.21);
                }
            // seitliche Anschlaege: rechts, unten, oben
            for (y = [pcb_y0 + 5, pcb_y0 + 45])
                translate([pcb_x0 + pcb_w + clr, y - 2, 0]) cube([1.6, 4, z_pcb_top + 1.4]);
            for (x = [pcb_x0 + 22, pcb_x0 + 57])
                translate([x - 2, pcb_y0 - clr - 1.6, 0]) cube([4, 1.6, z_pcb_top + 1.4]);
            for (x = [pcb_x0 + 17, pcb_x0 + 57])
                translate([x - 2, pcb_y0 + pcb_l + clr, 0]) cube([4, 1.6, z_pcb_top + 1.4]);
            // linke Wand: Anlagerippen (fuellen den 0,8-mm-Spalt)
            for (y = [pcb_y0 + 12, pcb_y0 + 54])
                translate([t_wall - 0.01, y - 1.5, t_floor]) cube([gap_left - 0.05 + 0.01, 3, z_pcb_top + 1.4 - t_floor]);
        }
        // Schraubloecher mit Senkung von unten
        // (Bruecken-Trick: zwei gekreuzte Stege statt freier Ringflaeche -> ohne Stuetzen druckbar)
        for (p = screws) translate([p[0], p[1], 0]) {
            translate([0, 0, cb_depth + 0.6 - 0.01]) cylinder(d = scr_d, h = z_split);
            translate([0, 0, -1]) cylinder(d = cb_d, h = cb_depth + 1);
            translate([-scr_d/2, -cb_d/2, cb_depth - 0.01]) cube([scr_d, cb_d, 0.31]);
            translate([-scr_d/2, -scr_d/2, cb_depth + 0.29]) cube([scr_d, scr_d, 0.32]);
        }
        // USB-Durchbruch links
        translate([-1, J1[1] - usb_open[0]/2, z_usb - usb_open[1]/2]) cube([t_wall + 2, usb_open[0], usb_open[1]]);
        translate([-1, J1[1] - usb_pock[0]/2, z_usb - usb_pock[1]/2]) cube([usb_pock_d + 1, usb_pock[0], usb_pock[1]]);
        // Rastfenster fuer die Einhaengehaken
        for (x = hooks_x) translate([x - hook_w/2 - 0.3, L - t_wall - 1, 8.6]) cube([hook_w + 0.6, t_wall + 2, 2.0]);
        // optionales Fenster zum Rueckseitentext
        if (easter_window) translate([EGG[0] - 19, EGG[1] - 4.5, -1]) cube([38, 9, t_floor + 2]);
    }
}

// =====================================================================
//  OBERSCHALE  (Druck mit der Deckplatte nach unten)
// =====================================================================
module tongue_slot_2d() {     // U-foermiger Schlitz um die Biegezunge
    difference() {
        translate([tongue_x0 - slot_w, tongue_y0 - slot_w]) square([tongue_x1 - tongue_x0 + 2*slot_w, tongue_y1 - tongue_y0 + slot_w]);
        translate([tongue_x0, tongue_y0]) square([tongue_x1 - tongue_x0, tongue_y1 - tongue_y0 + 1]);
    }
}
module oberschale() {
    union() {
        oberschale_basis();
        // Stoessel der Morsetaste (haengt nur an der Zunge)
        translate([S1[0], S1[1], z_pcb_top + sw_h + key_gap]) {
            cylinder(d = plunger_d, h = H - tongue_t - (z_pcb_top + sw_h + key_gap) + 0.01);
            translate([0, 0, -0.01]) cylinder(d1 = 2.6, d2 = plunger_d, h = 0.7);
        }
    }
}
module oberschale_basis() {
    difference() {
        union() {
            difference() {
                intersection() { outer_shell(); translate([0, 0, z_split]) cube([W, L, H]); }
                inner_space();
            }
            // Zentrierrand, greift innen in die Unterschale
            translate([0, 0, z_split - lip_h]) difference() {
                body(lip_h + 0.01, t_wall + clr);
                translate([0, 0, -1]) body(lip_h + 2, t_wall + clr + lip_t);
            }
            // Stuetzfase: verbindet den Zentrierrand mit der Wand (45 Grad, im Druck ohne Stuetzen)
            ledge_w = clr + lip_t;
            translate([0, 0, z_split]) difference() {
                body(ledge_w + 0.01, t_wall - 0.01);
                hull() {
                    translate([0, 0, -0.01]) body(0.01, t_wall + ledge_w);
                    translate([0, 0, ledge_w + 0.01]) body(0.01, t_wall - 0.02);
                }
            }
            // Einhaengehaken an der Displayseite
            for (x = hooks_x) translate([x - hook_w/2, L - t_wall - clr - 1.4, 7.6]) {
                cube([hook_w, 1.4, z_split - 7.6 + 0.01]);
                // Rastnase mit 45-Grad-Anlauf
                translate([0, 1.4, 1.0]) hull() {
                    cube([hook_w, 0.01, 2.0]);
                    translate([0, 0, 0.8]) cube([hook_w, 0.8, 1.2]);
                }
            }
            // Schraubdome mit Einschmelzmutter
            for (p = screws) translate([p[0], p[1], z_split]) cylinder(d = boss_d, h = z_top_in - z_split + 0.01);
            // Fuehrungsrohr Reset
            translate([SW1[0], SW1[1], z_rst_end]) cylinder(d = rst_tube, h = z_top_in - z_rst_end + 0.01);
            // Lichtleiterhalter
            translate([D1[0], D1[1], z_lp_end]) cylinder(d = lp_tube, h = z_top_in - z_lp_end + 0.01);
            // Displaydome mit Heissverstemm-Zapfen
            for (sx = [-1, 1], sy = [-1, 1])
                translate([lcd_c[0] + sx*lcd_hole_dx/2, lcd_c[1] + sy*lcd_hole_dy/2, 0]) {
                    translate([0, 0, z_lcd_top]) cylinder(d = 6, h = z_top_in - z_lcd_top + 0.01);
                    translate([0, 0, z_lcd_top - lcd_t - 1.6]) cylinder(d = 2.5, h = lcd_t + 1.6 + 0.01);
                }
            // Joystickaufnahme: Eckwinkel + Schnapphaken
            joystick_holder();
            // Niederhalter fuer die Platine (Bezug fuer den Tasterabstand!)
            for (q = pcb_hold) let(p = pcb2case(q[0], q[1]))
                translate([p[0], p[1], z_pcb_top]) {
                    cylinder(d1 = 1.8, d2 = 3.2, h = 3);
                    translate([0, 0, 3 - 0.01]) cylinder(d = 3.2, h = z_top_in - z_pcb_top - 3 + 0.02);
                }
        }
        // ---- Durchbrueche der Deckplatte ----
        translate([0, 0, z_top_in - 0.5]) linear_extrude(t_top + 1) tongue_slot_2d();
        // Zunge von innen auf 1,6 mm abduennen
        translate([tongue_x0, tongue_y0, z_top_in - 0.01]) cube([tongue_x1 - tongue_x0, tongue_y1 - tongue_y0, t_top - tongue_t + 0.01]);
        // Displayfenster + Tasche
        translate([lcd_c[0] - (view_w + 1.5)/2, lcd_c[1] - (view_l + 1.5)/2, z_top_in - 1]) cube([view_w + 1.5, view_l + 1.5, t_top + 2]);
        translate([lcd_c[0] - (bez_w + 0.8)/2, lcd_c[1] - (bez_l + 0.8)/2, z_top_in - 1]) cube([bez_w + 0.8, bez_l + 0.8, pocket_d + 1]);
        // Fase am Displayfenster (aussen)
        translate([lcd_c[0], lcd_c[1], H - 0.8]) hull() {
            translate([-(view_w + 1.5)/2, -(view_l + 1.5)/2, 0]) cube([view_w + 1.5, view_l + 1.5, 0.01]);
            translate([-(view_w + 3.1)/2, -(view_l + 3.1)/2, 0.8]) cube([view_w + 3.1, view_l + 3.1, 0.01]);
        }
        // Joystickoeffnung
        translate([joy_c[0], joy_c[1], z_top_in - 1]) cylinder(d = joy_hole_d, h = t_top + 2);
        translate([joy_c[0], joy_c[1], H - 0.8]) cylinder(d1 = joy_hole_d, d2 = joy_hole_d + 1.6, h = 0.81);
        // Lichtleiter- und Resetbohrung (gedruckt, nicht gebohrt)
        translate([D1[0], D1[1], z_lp_end - 1]) cylinder(d = lp_bore, h = H);
        translate([SW1[0], SW1[1], z_rst_end - 1]) cylinder(d = rst_d, h = H);
        translate([SW1[0], SW1[1], H - 0.6]) cylinder(d1 = rst_d, d2 = rst_d + 1.2, h = 0.61);
        // Gewindeeinsatz-Bohrungen
        for (p = screws) translate([p[0], p[1], z_split - 0.01]) cylinder(d = ins_d, h = ins_depth);
        // Lueftungsschlitze links (Zuluft) und rechts (Abluft)
        for (i = [0 : vent_n - 1]) {
            y = vent_y0 + i * vent_pitch;
            translate([-1, y, vent_z0]) cube([t_wall + 2, vent_w, vent_z1 - vent_z0]);
            translate([W - t_wall - 1, y, vent_z0]) cube([t_wall + 2, vent_w, vent_z1 - vent_z0]);
        }
        // Lippe an Schraubdomen und USB-Bereich freischneiden
        for (p = screws) translate([p[0], p[1], z_split - lip_h - 1]) cylinder(d = boss_d + 0.6, h = lip_h + 1);
        translate([-1, J1[1] - usb_pock[0]/2 - 1, z_split - lip_h - 1]) cube([t_wall + lip_t + 2, usb_pock[0] + 2, lip_h + 1]);
        // Beschriftung (0,4 mm vertieft)
        translate([4.6, SW1[1] + 7.5, H - 0.4]) rotate(90) linear_extrude(1)
            text("RST", size = 2.4, font = "DejaVu Sans:style=Bold", halign = "center", valign = "center");
        translate([W/2, 83, H - 0.4]) linear_extrude(1)
            text("MORSE  ENCODER / DECODER", size = 3.6, font = "DejaVu Sans:style=Bold", halign = "center", valign = "center");
        // Griffmulde auf der Zunge
        translate([S1[0] + 2.2, S1[1] - 0.5, H + 13.6]) sphere(r = 14, $fn = 96);
    }
}

module joy_place() { translate([joy_c[0], joy_c[1], 0]) rotate(joy_rot) children(); }
module joystick_holder() joy_place() joystick_holder_lokal();
module joystick_holder_lokal() {
    // Eckwinkel: Anlage auf der Platinenoberseite + seitliche Fuehrung
    for (cx = [0, 1], cy = [0, 1]) {
        x = joy_x0 + cx * joy_w; y = joy_y0 + cy * joy_l;
        sx = cx ? 1 : -1; sy = cy ? 1 : -1;
        translate([x, y, 0]) {
            // Auflagewinkel (innen, 3 mm auf die Platine)
            translate([cx ? -3 : 0, cy ? -3 : 0, z_joy_top]) cube([3, 3, z_top_in - z_joy_top + 0.01]);
            // Fuehrung aussen, reicht bis unter die Platinenunterkante
            translate([cx ? clr : -clr - 1.6, cy ? -4 : 0, z_joy_top - joy_t - 0.6]) cube([1.6, 4, z_top_in - z_joy_top + joy_t + 0.6 + 0.01]);
            translate([cx ? -4 : 0, cy ? clr : -clr - 1.6, z_joy_top - joy_t - 0.6]) cube([4, 1.6, z_top_in - z_joy_top + joy_t + 0.6 + 0.01]);
            translate([cx ? clr : -clr - 1.6, cy ? clr : -clr - 1.6, z_joy_top - joy_t - 0.6]) cube([1.6, 1.6, z_top_in - z_joy_top + joy_t + 0.6 + 0.01]);
        }
    }
    // Schnapphaken an den Laengsseiten
    z_hb = z_joy_top - joy_t - 1.6;                 // Unterkante Haken
    for (cy = [0, 1], dx = joy_hook_dx) {
        y = cy ? joy_y0 + joy_l + clr : joy_y0 - clr - 1.4;
        translate([joy_x0 + dx, y, z_hb]) {
            cube([joy_hook_w, 1.4, z_top_in - z_hb + 0.01]);
            // Nase greift 0,8 mm unter die Platine, Anlaufschraege unten
            translate([0, cy ? -0.8 : 1.4, 0]) hull() {
                translate([0, cy ? 0.79 : 0, 0]) cube([joy_hook_w, 0.01, 1.55]);
                translate([0, 0, 0.8]) cube([joy_hook_w, 0.8, 0.75]);
            }
        }
    }
}

// =====================================================================
//  KOMPONENTEN (Huellkoerper fuer Kollisionspruefung und Darstellung)
// =====================================================================
module c_pcb() {
    color("darkgreen") translate([pcb_x0, pcb_y0, z_pcb]) cube([pcb_w, pcb_l, pcb_t]);
    // THT-Pins unterseitig (Huelle 2,5 mm)
    color("silver") for (p = [BZ1 + [-3.8, 0], BZ1 + [3.8, 0]]) translate([p[0] - 0.5, p[1] - 0.5, z_pcb - 2.5]) cube([1, 1, 2.5]);
}
module c_parts() {
    color("black") {
        translate([S1[0] - 2.55, S1[1] - 2.55, z_pcb_top]) cube([5.1, 5.1, sw_h]);
        translate([SW1[0] - 2.55, SW1[1] - 2.55, z_pcb_top]) cube([5.1, 5.1, sw_h]);
        translate([BZ1[0], BZ1[1], z_pcb_top]) cylinder(d = 12, h = 9.5);
        // Stiftleisten mit Dupont-Buchsen (Huelle bis z = 24)
        translate([ENC1[0] - 6.35, ENC1[1] - 1.3, z_pcb_top]) cube([12.7, 2.6, 16.5]);
        translate([U4[0] - 1.3, U4[1] - 5.1, z_pcb_top]) cube([2.6, 10.2, 16.5]);
        translate([J3[0] - 1.3, J3[1] - 5.1, z_pcb_top]) cube([2.6, 10.2, 16.5]);
        translate([JP1[0] - 1.3, JP1[1] - 2.6, z_pcb_top]) cube([2.6, 5.2, 10.5]);
        // ICs, Kleinteile pauschal 1,8 mm
        translate([pcb_x0 + 10, pcb_y0 + 30, z_pcb_top]) cube([40, 18, 1.8]);
    }
    color("silver") translate([pcb_x0 - 0.75, J1[1] - 3.75, z_pcb_top]) cube([5, 7.5, 2.5]);
    color("red") translate([D1[0] - 1, D1[1] - 0.6, z_pcb_top]) cube([2, 1.2, 0.8]);
}
module c_lcd() {
    translate([lcd_c[0] - lcd_w/2, lcd_c[1] - lcd_l/2, z_lcd_top - lcd_t]) {
        difference() {
            color("seagreen") cube([lcd_w, lcd_l, lcd_t]);
            for (sx = [0, 1], sy = [0, 1]) translate([2.5 + sx*lcd_hole_dx, 2.5 + sy*lcd_hole_dy, -1]) cylinder(d = lcd_hole_d, h = 5);
        }
        color("dimgray") translate([(lcd_w - bez_w)/2, (lcd_l - bez_l)/2, lcd_t]) cube([bez_w, bez_l, bez_h]);
        color("royalblue") translate([(lcd_w - view_w)/2, (lcd_l - view_l)/2, lcd_t + bez_h - 0.05]) cube([view_w, view_l, 0.1]);
        // I2C-Adapter auf der Rueckseite (oben, wo die 16-pol. Leiste sitzt)
        color("navy") translate([8, lcd_l - bp_l - 1, -bp_h + 0.01]) cube([bp_w, bp_l, bp_h]);
    }
}
module c_joystick() joy_place() c_joystick_lokal();
module c_joystick_lokal() {
    translate([joy_x0, joy_y0, z_joy_top - joy_t]) color("firebrick") cube([joy_w, joy_l, joy_t]);
    // Winkelstiftleiste links + Dupont-Buchse
    color("black") translate([joy_x0 - 6 - 14, joy_stick[1] - 6.4, z_joy_top - joy_t - 1.3]) cube([20, 12.8, 2.6]);
    color("silver") translate([joy_stick[0], joy_stick[1], 0]) {
        translate([-joy_body/2, -joy_body/2, z_joy_top]) cube([joy_body, joy_body, joy_body_h - 0.5]);
        translate([0, 0, z_joy_top]) cylinder(d = 18, h = joy_body_h + 2);
        translate([0, 0, z_joy_top]) cylinder(d = 4, h = 20);
    }
    color("dimgray") translate([joy_stick[0], joy_stick[1], z_joy_top + 18]) cylinder(d = 20, h = 6);
    // Loetpins unten
    color("silver") translate([joy_stick[0] - 10, joy_stick[1] - 10, z_joy_top - joy_t - 1.5]) cube([20, 20, 1.5]);
}
module c_extras() {
    color("white", 0.8) translate([D1[0], D1[1], z_pcb_top + 0.8 + 0.7]) cylinder(d = lp_d, h = H - (z_pcb_top + 1.5));
    // Gewindeeinsaetze in der Oberschale, Zylinderschrauben M3x16 von unten
    color("gold") for (p = screws) translate([p[0], p[1], z_split + 0.3]) cylinder(d = 3.9, h = 5.7);
    color("dimgray") for (p = screws) translate([p[0], p[1], 0]) {
        translate([0, 0, 0.2]) cylinder(d = 5.5, h = cb_depth - 0.2);
        translate([0, 0, cb_depth]) cylinder(d = 2.9, h = 16);
    }
}
feet = [[20, 8], [W-20, 8], [12, L-8], [W-12, L-8]];
module c_feet() { color("black") for (p = feet) translate([p[0], p[1], -2.5]) cylinder(d = 8, h = 2.5); }
module komponenten() { c_pcb(); c_parts(); c_lcd(); c_joystick(); c_extras(); }

// =====================================================================
//  Ausgabe
// =====================================================================
if (part == "unterschale") unterschale();
if (part == "oberschale")  oberschale();
if (part == "oberschale_druck") translate([0, L, H]) rotate([180, 0, 0]) oberschale();
if (part == "komponenten") komponenten();
if (part == "k_pcb") c_pcb();
if (part == "k_parts") c_parts();
if (part == "k_lcd") c_lcd();
if (part == "k_joy") c_joystick();
if (part == "k_extras") c_extras();
if (part == "k_feet") c_feet();
if (part == "baugruppe") {
    color("lightgray") unterschale();
    color("orange", 0.55) oberschale();
    komponenten();
}
if (part == "ansicht") {
    color([0.85, 0.86, 0.88]) unterschale();
    color([0.93, 0.52, 0.18]) oberschale();
    komponenten();
}
if (part == "druckbett") {
    color([0.85, 0.86, 0.88]) unterschale();
    color([0.93, 0.52, 0.18]) translate([W + 12, L, H]) rotate([180, 0, 0]) oberschale();
}
if (part == "offen") {
    color([0.85, 0.86, 0.88]) unterschale();
    komponenten();
}
if (part == "explosion") {
    color([0.85, 0.86, 0.88]) unterschale();
    translate([0, 0, 10]) komponenten();
    color([0.93, 0.52, 0.18]) translate([0, 0, 52]) oberschale();
}
if (part == "schnitt") {
    intersection() {
        union() { color([0.85, 0.86, 0.88]) unterschale(); color([0.93, 0.52, 0.18]) oberschale(); komponenten(); }
        translate([S1[0], -1, -1]) cube([W, L + 2, H + 30]);
    }
}
