// Chess for Retro-Go. The game itself is ../chess.ino, which can still be built as an Arduino sketch.
#include "M5Stack.h"

#define AUDIO_SAMPLE_RATE 32000

SerialStub Serial;
M5Stack M5;

// Called by chess.ino in place of the hardware
signed char retro_go_dpad(void);
void retro_go_load(void);
void retro_go_save(void);
bool retro_go_resuming(void);
void tone_volume(uint16_t frequency, uint32_t duration);

// The Arduino IDE generates these
void beep(int leng);
void definecolors();
uint16_t getColor(uint8_t red, uint8_t green, uint8_t blue);
void clearstatus();
void setup();
void initboard();
void initscreen();
void loop();
void load_moves();
signed char dpad_raw();
signed char dpad_pressed();
int find_move(int from_i,int from_j,int to_i,int to_j,int type);
void draw_frame(int i,int j,uint16_t color,boolean thick);
void draw_square(int i,int j);
void select_square(int i,int j);
void hide_last_move();
void show_promotion();
void play_move(int v);
void board_input(signed char d);
void menu_input(signed char d);
void menu_action();
void gui();
void animate_step(int nstep, boolean hide);
void show_status();
void show_fig(int i,int j);
void show_board();
boolean load_usb();
String str_step(int i);
void show_steps();
void show_menu();
boolean getdiagrowcheckw(signed char dj,signed char di);
boolean getdiagrowcheckb(signed char dj,signed char di);
boolean getstreightrowcheckw(signed char dj,signed char di);
boolean getstreightrowcheckb(signed char dj,signed char di);
boolean get_check(signed char king);
boolean getpole(signed char j,signed char i);
void addstep(signed char j1,signed char i1,signed char j2,signed char i2,signed char type);
void getrowstepsw(signed char j,signed char i,signed char dj,signed char di);
void getrowstepsb(signed char j,signed char i,signed char dj,signed char di);
void getonestepw(signed char j,signed char i,signed char dj,signed char di);
void getonestepb(signed char j,signed char i,signed char dj,signed char di);
void sort_variants(int from, int to);
void load_variants(int nstep);
void movestep(int nstep);
void backstep(int nstep);
void get_wrocks(int nstep);
void get_brocks(int nstep);
void add_rok(signed char j,signed char i,int nstep);
int addrowstepsw(signed char j,signed char i,signed char dj,signed char di,signed char dc);
int addrowstepsb(signed char j,signed char i,signed char dj,signed char di,signed char dc);
int addonestepw(signed char j,signed char i,signed char dj,signed char di);
int addonestepb(signed char j,signed char i,signed char dj,signed char di);
int activity();
int evaluate(int nstep);
void add_cut(int ind);
int quiescence(int start, int nstep, int alpha, int beta );
int alphaBeta(int start, int nstep, int alpha, int beta, int depthleft);
void kingpositions();
int get_endspiel();
boolean is_drawn();
int solve_step();

#include "../chess.ino"

typedef struct
{
    char magic[4];
    int16_t cur_step;
    int8_t limit, sound, rotate;
    int8_t reserved[3];
    signed char pole[8][8];
    step_type steps[]; // cur_step entries
} save_t;

static const char SAVE_MAGIC[4] = {'C', 'H', 'S', '1'};

static rg_app_t *app;
static uint32_t gamepad = 0;
// A game can't be replaced in the middle of a search, these are applied by the main loop
static save_t *pending_game = NULL;
static bool pending_reset = false;

unsigned long millis(void)
{
    return rg_system_timer() / 1000;
}

static void flush_display(void)
{
    if (!M5.Lcd.dirty)
        return;
    M5.Lcd.dirty = false;
    rg_display_submit(M5.Lcd.surface, 0);
}

void delay(unsigned long ms)
{
    flush_display();
    rg_system_tick(0);
    rg_task_delay(ms);
}

void Screen::drawChar(unsigned char c)
{
    for (int i = 0; i < 6; i++)
    {
        int line = i < 5 ? font5x7[c * 5 + i] : 0;
        for (int j = 0; j < 8; j++, line >>= 1)
        {
            if (line & 1)
                fillRect(cursor_x + i * text_size, cursor_y + j * text_size, text_size, text_size, text_color);
            else if (text_background >= 0)
                fillRect(cursor_x + i * text_size, cursor_y + j * text_size, text_size, text_size, text_background);
        }
    }
    cursor_x += 6 * text_size;
}

// This is called from the main loop but also constantly from within the search
void M5Stack::update(void)
{
    static int64_t last_flush = 0, last_yield = 0;
    static bool start_armed = false;
    int64_t now = rg_system_timer();

    if (now - last_flush > 33000)
    {
        flush_display();
        rg_system_tick(0);
        last_flush = now;
    }
    if (now - last_yield > 200000)
    {
        rg_task_delay(1);
        last_yield = now;
    }

    gamepad = rg_input_read_gamepad();

    if (gamepad & (RG_KEY_MENU | RG_KEY_OPTION))
    {
        if (gamepad & RG_KEY_MENU)
            rg_gui_game_menu();
        else
            rg_gui_options_menu();
        gamepad = 0;
        start_armed = false;
        Lcd.dirty = true;
        // Don't count the time spent in the menu as thinking time
        unsigned long elapsed = (rg_system_timer() - now) / 1000;
        starttime += elapsed;
        limittime += elapsed;
        lastpressedany = millis();
    }

    // Start can be the beginning of a Start+Select combo, wait for its release
    bool start = gamepad & RG_KEY_START;
    BtnStart.set(start_armed && !start);
    start_armed = start;
    BtnA.set(gamepad & RG_KEY_A);
    BtnB.set(gamepad & RG_KEY_B);

    if (pending_game || pending_reset)
        solving = false; // Give up on the current search
}

signed char retro_go_dpad(void)
{
    if (gamepad & RG_KEY_UP) return DUP;
    if (gamepad & RG_KEY_DOWN) return DDOWN;
    if (gamepad & RG_KEY_LEFT) return DLEFT;
    if (gamepad & RG_KEY_RIGHT) return DRIGHT;
    return DNONE;
}

void tone_volume(uint16_t frequency, uint32_t duration)
{
    if (!sound)
        return;

    const int samples = AUDIO_SAMPLE_RATE * duration / 1000;
    const int total = samples + AUDIO_SAMPLE_RATE / 50; // Finish with some silence
    const int fade = min(samples / 4, 200);
    const float step = 2 * (float)M_PI * frequency / AUDIO_SAMPLE_RATE;
    rg_audio_frame_t frames[128];

    flush_display();
    for (int pos = 0; pos < total;)
    {
        int count = min(total - pos, 128);
        for (int i = 0; i < count; i++, pos++)
        {
            int left = samples - pos;
            float volume = left <= 0 ? 0.f : 6000.f;
            if (fade && pos < fade)
                volume *= (float)pos / fade;
            else if (fade && left > 0 && left < fade)
                volume *= (float)left / fade;
            frames[i].left = frames[i].right = volume * sinf(step * pos);
        }
        rg_audio_submit(frames, count);
    }
}

static bool save_state_handler(const char *filename)
{
    size_t size = sizeof(save_t) + cur_step * sizeof(step_type);
    save_t *save = (save_t *)calloc(1, size);
    if (!save)
        return false;
    memcpy(save->magic, SAVE_MAGIC, 4);
    save->cur_step = cur_step;
    save->limit = limit;
    save->sound = sound;
    save->rotate = rotate;
    // The search plays moves on the board, pole0 is the position it started from
    memcpy(save->pole, isstatus ? pole0 : pole, sizeof(pole));
    memcpy(save->steps, steps, cur_step * sizeof(step_type));
    bool success = rg_storage_write_file(filename, save, size, 0);
    free(save);
    return success;
}

static bool is_valid_save(const save_t *save, size_t size)
{
    int white_kings = 0, black_kings = 0;
    if (size < sizeof(save_t) || memcmp(save->magic, SAVE_MAGIC, 4) != 0)
        return false;
    if (save->cur_step < 1 || save->cur_step >= MAXSTEPS || save->limit < 0 || save->limit > 2)
        return false;
    if (size != sizeof(save_t) + save->cur_step * sizeof(step_type))
        return false;
    for (int i = 0; i < 64; i++)
    {
        int piece = save->pole[i / 8][i % 8];
        if (piece < -fk || piece > fk)
            return false;
        white_kings += piece == fk;
        black_kings += piece == -fk;
    }
    return white_kings == 1 && black_kings == 1;
}

static bool load_state_handler(const char *filename)
{
    void *data = NULL;
    size_t size = 0;
    if (!rg_storage_read_file(filename, &data, &size, 0) || !is_valid_save((save_t *)data, size))
    {
        free(data);
        rg_gui_alert("Load failed", "No saved game");
        return false;
    }
    free(pending_game);
    pending_game = (save_t *)data;
    return true;
}

static bool reset_handler(bool hard)
{
    pending_reset = true;
    return true;
}

static bool screenshot_handler(const char *filename, int width, int height)
{
    return rg_surface_save_image_file(M5.Lcd.surface, filename, width, height);
}

static void event_handler(int event, void *arg)
{
    if (event == RG_EVENT_REDRAW)
        rg_display_submit(M5.Lcd.surface, 0);
}

static void close_menu(const char *message)
{
    menu = 0;
    show_menu();
    clearstatus();
    if (message)
    {
        M5.Lcd.setTextColor(CGRAY);
        M5.Lcd.setCursor(242, 166);
        M5.Lcd.print(message);
    }
    M5.Lcd.dirty = true;
}

void retro_go_save(void)
{
    bool success = rg_emu_save_state(app->saveSlot);
    close_menu(success ? "Game saved" : NULL);
}

void retro_go_load(void)
{
    rg_emu_load_state(app->saveSlot);
    close_menu(NULL);
}

bool retro_go_resuming(void)
{
    return pending_game != NULL;
}

static void apply_pending(void)
{
    if (pending_game)
    {
        cur_step = pending_game->cur_step;
        limit = pending_game->limit;
        sound = pending_game->sound;
        rotate = pending_game->rotate;
        memcpy(pole, pending_game->pole, sizeof(pole));
        memcpy(steps, pending_game->steps, cur_step * sizeof(step_type));
    }
    else
    {
        cur_step = 1;
        memcpy(pole, polestart, sizeof(pole));
    }
    free(pending_game);
    pending_game = NULL;
    pending_reset = false;

    steps[0].fig1 = 0;
    steps[cur_step].fig1 = 0;
    lastscore = 0;
    solving = false;
    isstatus = false;
    movesload = false;
    moveshown = false;
    promotion = 0;
    sel_i = -1;
    cursor_i = -1;
    menu = 0;
    kingpositions();
    initboard();
    clearstatus();
    animate_step(cur_step - 1, false);
    lastpressedany = millis();
}

static void chess_main(void *arg)
{
    if (app->bootFlags & RG_BOOT_RESUME)
        rg_emu_load_state(app->saveSlot);

    setup();
    while (true)
    {
        if (pending_game || pending_reset)
            apply_pending();
        loop();
    }
}

#ifdef ESP_PLATFORM
extern "C" void app_main(void)
#else
int app_main(void)
#endif
{
    const rg_handlers_t handlers = {
        .loadState = &load_state_handler,
        .saveState = &save_state_handler,
        .reset = &reset_handler,
        .screenshot = &screenshot_handler,
        .event = &event_handler,
    };

    app = rg_system_init(AUDIO_SAMPLE_RATE, &handlers, NULL);
    rg_system_set_tick_rate(30);
    srand(rg_system_timer());

    M5.Lcd.surface = rg_surface_create(320, 240, RG_PIXEL_565_LE, MEM_SLOW);
    M5.Lcd.fillScreen(BLACK);

#ifdef ESP_PLATFORM
    // The search is recursive and the retro-go menus can be opened on top of it, it needs more than the main task's stack
    if (rg_task_create("chess", &chess_main, NULL, 16 * 1024, RG_TASK_PRIORITY_1, 0))
    {
        while (true)
            rg_task_delay(1000);
    }
    RG_PANIC("Failed to start the game!");
#else
    chess_main(NULL);
#endif
}
