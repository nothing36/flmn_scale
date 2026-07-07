// set up display and touch screen
#include "display.h"
#include "FT6336U.h"

#define I2C_SDA 16
#define I2C_SCL 15
#define RST_N_PIN 18
#define INT_N_PIN 17

FT6336U ft6336u(I2C_SDA, I2C_SCL, RST_N_PIN, INT_N_PIN);
FT6336U_TouchPointType tp;
Display screen;

// themes
#define COL_BG        lv_color_hex(0x0c0f10)
#define COL_TEXT      lv_color_hex(0xe8eeec)
#define COL_MUTE      lv_color_hex(0x6f7a78)
#define COL_MUTE2     lv_color_hex(0x5f6a68)
#define COL_TEAL      lv_color_hex(0x7fd6c9)
#define COL_TEAL_DIM  lv_color_hex(0x20302e)
#define COL_TICK      lv_color_hex(0x31413f)
#define COL_TICK_MAJ  lv_color_hex(0x3f5150)
#define COL_SPOOL     lv_color_hex(0xE8542A)
#define COL_DIV       lv_color_hex(0x182022)
#define COL_RAIL_TXT  lv_color_hex(0xc9d4d1)
#define COL_RAIL_ICO  lv_color_hex(0x96a09d)

// FNK0104 landscape conf
#define SCR_W    320
#define SCR_H    240
#define RAIL_W   72
#define LEFT_W   (SCR_W - RAIL_W)   // 248
#define GAUGE_W  220
#define GAUGE_X  14
#define GAUGE_Y  186

// live objects the simulator updates
lv_obj_t *weight_label;
lv_obj_t *remaining_label;
lv_obj_t *gauge_fill;
lv_obj_t *gauge_needle;

// touch screen functionality
void touch_read_cb(lv_indev_drv_t *drv, lv_indev_data_t *data) {
    tp = ft6336u.scan();
    if (tp.touch_count > 0) {
        data->state = LV_INDEV_STATE_PRESSED;
        data->point.x = tp.tp[0].x;
        data->point.y = tp.tp[0].y;
    } else {
        data->state = LV_INDEV_STATE_RELEASED;
    }
}

// rail button events (Tare / Spools / Setup)
static void rail_event_cb(lv_event_t *e) {
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_CLICKED) {
        const char *name = (const char *)lv_event_get_user_data(e);
        Serial.printf("rail pressed: %s\n", name);
    }
}

// push a new reading into the UI (weight in grams)
void update_weight(int grams) {
    lv_label_set_text_fmt(weight_label, "%d", grams);

    int meters = (int)(grams / 2.98f);           // rough PLA 1.75mm length
    lv_label_set_text_fmt(remaining_label, "%d m left", meters);

    float pct = grams / 1000.0f;                 // of a 1 kg spool
    if (pct < 0.02f) pct = 0.02f;
    if (pct > 1.0f)  pct = 1.0f;
    int fill_w = (int)(GAUGE_W * pct);

    lv_obj_set_width(gauge_fill, fill_w);
    lv_obj_set_x(gauge_needle, fill_w - 1);      // needle rides the fill edge
}

// cycles a range of weights so you can preview it live
static void weight_sim_timer_cb(lv_timer_t *t) {
    static const int weights[] = { 742, 815, 623, 940, 512, 688, 355, 902, 130 };
    static const int count = sizeof(weights) / sizeof(weights[0]);
    static uint8_t idx = 0;

    update_weight(weights[idx]);
    idx = (idx + 1) % count;
}

// small styled unit chip ("g")
static lv_obj_t *make_unit_chip(lv_obj_t *parent, const char *txt) {
    lv_obj_t *chip = lv_label_create(parent);
    lv_label_set_text(chip, txt);
    lv_obj_set_style_text_color(chip, COL_BG, 0);
    lv_obj_set_style_text_font(chip, &lv_font_montserrat_14, 0);
    lv_obj_set_style_bg_color(chip, COL_TEAL, 0);
    lv_obj_set_style_bg_opa(chip, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_hor(chip, 6, 0);
    lv_obj_set_style_pad_ver(chip, 3, 0);
    lv_obj_set_style_radius(chip, 6, 0);
    return chip;
}

// one rail button: stacked icon + label, teal fill when primary
static void make_rail_button(lv_obj_t *rail, const char *icon, const char *txt,
                             bool primary, const char *name) {
    lv_obj_t *btn = lv_btn_create(rail);
    lv_obj_set_size(btn, RAIL_W, SCR_H / 3);     // 72 x 80
    lv_obj_set_style_radius(btn, 0, 0);
    lv_obj_set_style_shadow_width(btn, 0, 0);
    // divider between stacked buttons
    lv_obj_set_style_border_side(btn, LV_BORDER_SIDE_BOTTOM, 0);
    lv_obj_set_style_border_color(btn, COL_DIV, 0);
    lv_obj_set_style_border_width(btn, 1, 0);

    lv_obj_set_style_bg_opa(btn, primary ? LV_OPA_COVER : LV_OPA_TRANSP, 0);
    if (primary) lv_obj_set_style_bg_color(btn, COL_TEAL, 0);

    // stack icon over text
    lv_obj_set_flex_flow(btn, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(btn, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_row(btn, 4, 0);

    lv_obj_t *ico = lv_label_create(btn);
    lv_label_set_text(ico, icon);
    lv_obj_set_style_text_color(ico, primary ? COL_BG : COL_RAIL_ICO, 0);

    lv_obj_t *lbl = lv_label_create(btn);
    lv_label_set_text(lbl, txt);
    lv_obj_set_style_text_font(lbl, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(lbl, primary ? COL_BG : COL_RAIL_TXT, 0);

    lv_obj_add_event_cb(btn, rail_event_cb, LV_EVENT_CLICKED, (void *)name);
}

// tick-ruler gauge (the instrument bar at the bottom)
static void make_gauge(lv_obj_t *parent) {
    lv_obj_t *g = lv_obj_create(parent);
    lv_obj_remove_style_all(g);
    lv_obj_set_size(g, GAUGE_W, 22);
    lv_obj_set_pos(g, GAUGE_X, GAUGE_Y);

    // minor + major ticks
    for (int i = 0; i <= 24; i++) {
        bool major = (i % 4 == 0);
        lv_obj_t *tk = lv_obj_create(g);
        lv_obj_remove_style_all(tk);
        lv_obj_set_size(tk, 1, major ? 9 : 6);
        lv_obj_set_pos(tk, (int)(i * (GAUGE_W - 1) / 24.0f), major ? 11 : 13);
        lv_obj_set_style_bg_color(tk, major ? COL_TICK_MAJ : COL_TICK, 0);
        lv_obj_set_style_bg_opa(tk, LV_OPA_COVER, 0);
    }

    // baseline track
    lv_obj_t *track = lv_obj_create(g);
    lv_obj_remove_style_all(track);
    lv_obj_set_size(track, GAUGE_W, 2);
    lv_obj_set_pos(track, 0, 9);
    lv_obj_set_style_bg_color(track, COL_TEAL_DIM, 0);
    lv_obj_set_style_bg_opa(track, LV_OPA_COVER, 0);

    // filled portion
    gauge_fill = lv_obj_create(g);
    lv_obj_remove_style_all(gauge_fill);
    lv_obj_set_size(gauge_fill, 100, 2);
    lv_obj_set_pos(gauge_fill, 0, 9);
    lv_obj_set_style_bg_color(gauge_fill, COL_TEAL, 0);
    lv_obj_set_style_bg_opa(gauge_fill, LV_OPA_COVER, 0);

    // needle
    gauge_needle = lv_obj_create(g);
    lv_obj_remove_style_all(gauge_needle);
    lv_obj_set_size(gauge_needle, 3, 8);
    lv_obj_set_pos(gauge_needle, 0, 1);
    lv_obj_set_style_bg_color(gauge_needle, COL_TEAL, 0);
    lv_obj_set_style_bg_opa(gauge_needle, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(gauge_needle, 1, 0);
}

// build the whole 2A screen
void create_main_screen() {
    lv_obj_t *scr = lv_scr_act();
    lv_obj_set_style_bg_color(scr, COL_BG, 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    // ---- left content panel (0..248) ----
    lv_obj_t *left = lv_obj_create(scr);
    lv_obj_remove_style_all(left);
    lv_obj_set_size(left, LEFT_W, SCR_H);
    lv_obj_set_pos(left, 0, 0);
    lv_obj_clear_flag(left, LV_OBJ_FLAG_SCROLLABLE);

    // spool color dot
    lv_obj_t *dot = lv_obj_create(left);
    lv_obj_remove_style_all(dot);
    lv_obj_set_size(dot, 12, 12);
    lv_obj_set_pos(dot, 12, 14);
    lv_obj_set_style_radius(dot, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(dot, COL_SPOOL, 0);
    lv_obj_set_style_bg_opa(dot, LV_OPA_COVER, 0);

    // filament name
    lv_obj_t *name = lv_label_create(left);
    lv_label_set_text(name, "Polymaker Orange");
    lv_obj_set_style_text_font(name, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_color(name, COL_TEXT, 0);
    lv_obj_set_pos(name, 30, 10);

    // material / diameter
    lv_obj_t *sub = lv_label_create(left);
    lv_label_set_text(sub, "PLA | 1.75 MM");
    lv_obj_set_style_text_font(sub, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(sub, COL_MUTE, 0);
    lv_obj_set_pos(sub, 30, 30);

    // unit chip (top right of left panel)
    lv_obj_t *chip = make_unit_chip(left, "g");
    lv_obj_set_pos(chip, 216, 12);

    // big weight number
    weight_label = lv_label_create(left);
    lv_label_set_text(weight_label, "742");
    lv_obj_set_style_text_font(weight_label, &lv_font_montserrat_48, 0);
    lv_obj_set_style_text_color(weight_label, COL_TEXT, 0);
    lv_obj_align(weight_label, LV_ALIGN_CENTER, -3, 0);

    // unit next to the number
    lv_obj_t *big_unit = lv_label_create(left);
    lv_label_set_text(big_unit, "g");
    lv_obj_set_style_text_font(big_unit, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_color(big_unit, COL_TEAL, 0);
    lv_obj_align_to(big_unit, weight_label, LV_ALIGN_OUT_RIGHT_TOP, 5, 5);

    // gauge + remaining readout
    make_gauge(left);

    remaining_label = lv_label_create(left);
    lv_label_set_text(remaining_label, "249 m left");
    lv_obj_set_style_text_font(remaining_label, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(remaining_label, COL_TEAL, 0);
    lv_obj_align(remaining_label, LV_ALIGN_BOTTOM_MID, 0, -8);

    lv_obj_t *cap0 = lv_label_create(left);
    lv_label_set_text(cap0, "0");
    lv_obj_set_style_text_font(cap0, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(cap0, COL_MUTE2, 0);
    lv_obj_set_pos(cap0, GAUGE_X, 214);

    lv_obj_t *cap1 = lv_label_create(left);
    lv_label_set_text(cap1, "1 kg");
    lv_obj_set_style_text_font(cap1, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(cap1, COL_MUTE2, 0);
    lv_obj_set_pos(cap1, GAUGE_X + GAUGE_W - 28, 214);

    // ---- right nav rail (248..320) ----
    lv_obj_t *rail = lv_obj_create(scr);
    lv_obj_remove_style_all(rail);
    lv_obj_set_size(rail, RAIL_W, SCR_H);
    lv_obj_set_pos(rail, LEFT_W, 0);
    lv_obj_clear_flag(rail, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_flex_flow(rail, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_all(rail, 0, 0);
    lv_obj_set_style_pad_row(rail, 0, 0);
    lv_obj_set_style_border_side(rail, LV_BORDER_SIDE_LEFT, 0);
    lv_obj_set_style_border_color(rail, COL_DIV, 0);
    lv_obj_set_style_border_width(rail, 1, 0);

    make_rail_button(rail, LV_SYMBOL_MINUS,    "Tare",   true,  "tare");
    make_rail_button(rail, LV_SYMBOL_REFRESH,  "Spools", false, "spools");
    make_rail_button(rail, LV_SYMBOL_SETTINGS, "Setup",  false, "setup");
}

void setup() {
    Serial.begin(115200);

    screen.init();
    ft6336u.begin();

    // register touch input with LVGL
    static lv_indev_drv_t indev_drv;
    lv_indev_drv_init(&indev_drv);
    indev_drv.type = LV_INDEV_TYPE_POINTER;
    indev_drv.read_cb = touch_read_cb;
    lv_indev_drv_register(&indev_drv);

    // build the scale UI
    create_main_screen();

    // preview: cycle a range of weights every 2.5s
    lv_timer_create(weight_sim_timer_cb, 2500, NULL);
}

void loop() {
    screen.routine();
    delay(5);
}
