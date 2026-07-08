// dołączone biblioteki
#include <ncurses.h>
#include <stdbool.h>
#include <time.h>
#include <stdio.h>
#include <unistd.h> 
#include <string.h>
#include <stdlib.h>
#include <math.h>

// stałe gry
#define STATUS_HEIGHT 3
#define PLAYER_INVINCIBILITY_TIME 1 // po otrzymaniu obrazen gracz jest nietykalny przez 1s
#define SECOND 25
#define GAME_SPEED 40000

// stars
#define MAX_STARS 50
#define STAR_CHAR '*'
#define MAX_STAR_SPEED 15
#define MIN_STAR_SPEED 5

// hunter
#define MAX_HUNTERS 20
#define HUNTER_BASE_DELAY 5
#define HUNTER_BOUNCES 2
#define MAX_HUNTER_TEMPLATES 10

// dash
#define DASH_TIME_BEFORE_PAUSE 4 // sekundy do pauzy
#define DASH_PAUSE_DURATION 1 // sekundy pauzy
#define DASH_SPEED_DURATION 3 // sekundy trwania dasha

// taxi
#define TAXI_SYMBOL "[=TAXI=]"
#define TAXI_WIDTH 8

// cinematic taxi
#define CINEMATIC_NONE 0        // gra działa normalnie
#define CINEMATIC_TAXI_OUT 1    // taxi zbiera gracza i odjeżdża w prawo
#define CINEMATIC_BOARD_RESET 2 // reset planszy
#define CINEMATIC_TAXI_IN 3     // taxi wraca i wysadza gracza w centrum
#define CINEMATIC_FINISH 4      // taxi odjeżdża

// mgła
#define FOG_START_TIME 60
#define FOG_SHRINK_CELLS 20 // szerokosc mgły w procentach (osobno od lewej i prawej)
#define FOG_CHARACTER '#' // Symbol mgły
#define SHRINK_TIME 1 // Kurczenie planszy co sekunde

// wyniki
#define MAX_RANK_ENTRIES 500 // limit sprawdzanych zapisanych wynikow
#define TOP_N 5 // Liczba wyświetlanych najlepszych wyników

// id dla kolorów
#define SWALLOW_COLOR 1
#define STAR_COLOR 2
#define HUNTER_COLOR 3
#define TAXI_COLOR 5
#define STAR_COLOR_2 6
#define FOG_COLOR 7
#define SCORE_COLOR 8
#define GAME_OVER_COLOR 9
#define CONTROLS_COLOR 10
#define TITLE_COLOR 11
#define EXIT_COLOR 12

// potrzebne do funkcji set_value_from_cfg
#define SET(text, setting) \
        else if (strcmp(name, text) == 0) cfg->setting = atoi(value) // ustawia zmienną w config (jako liczbe) tylko gdy znajdzie pasującą nazwe




// =================================================
//                 STRUKTURY
// =================================================

// strukura szablonu łowcy
typedef struct {
    int width;
    int height;
} HunterTemplate;

// struktura do konfiguracji gry
typedef struct {
    int sky_height;
    int game_width;
    int game_time;
    int stars_needed;
    int max_hunters_start;
    int life_force;
    char player_name[50];
    int time_between_escalations;
    int min_speed;
    int max_speed;
    int star_spawn_chance;
    int hunter_damage;
    int taxi_cooldown;
    int fog_start_time;

    HunterTemplate templates[MAX_HUNTER_TEMPLATES];
    int hunter_template_counter;
} GameConfig;

// struktura gracza
typedef struct {
    int x, y;
    int dx, dy;     // kierunek dryfowania
    char symbol[4]; // Symbol gracza "-o-"
    int speed;

    // animacja
    int prev_x, prev_y; // poprzednia pozycja
} Swallow;

// struktura gwiazdy
typedef struct {
    int x, y;
    bool is_active;
    int speed_delay; // co ile klatek ruch
    int move_timer; // licznik do ruchu
    int color_state; // stan koloru (animacja)
} Star;

// struktura łowcy
typedef struct {
    int x, y; // pozycja wyświetlana
    float real_x, real_y; // precyzyjna pozycja (do obliczeń)
    int width, height;  // wymiary łowcy
    char symbol; // znak budujący łowce
    bool is_active;
    int bounces_left; // liczba pozostałych odbić
    float dx, dy; // wektor 
    int move_delay; // wielkość opoznienia
    int move_timer; // licznik do ruchu

    //dashowanie
    int dash_timer; // licznik pauzy/dasha
    int dash_state; // stan huntera: 0=przed dashem, 1=pauza, 2=dash, 3=normalny
    int time_before_pause; // czas ruchu przed pauzą
    int pause_duration_frames; // długość pauzy
} Hunter;

// główna struktura przechowująca stan gry
typedef struct {
    GameConfig cfg;
    WINDOW *sky_win;
    WINDOW *status_win;
    time_t start_time; // zmienna czasu używane do obliczeń timera
    int time_left;
    int stars_collected;
    int stars_needed;
    int life_force;
    Swallow player;
    Star stars[MAX_STARS];
    Hunter hunters[MAX_HUNTERS];
    int danger_level;
    int active_hunters;
    bool player_is_invincible;
    int player_invincible_timer;

    // taxi
    int taxi_cooldown; // cooldown dla klawisza 't'
    int cinematic_state; // aktualna scena (0, 1, 2, 3, 4)
    int cinematic_start_time; // dokładny czas rozpoczęcia cinematica
    int taxi_x;
    int taxi_y;
    int taxi_timer;
    bool is_player_in_taxi;
    int taxi_pickup_x; // ostatnia pozycja x gracza przed kliknięciem 't'

    // mgła
    bool is_fog_active;
    int playable_left; // aktualna granica x lewa
    int playable_right; // aktualna granica x prawa
    int fog_current_shrink; // szerokość mgło od jednej krawędzi
    int fog_timer; // szybkosc poruszania sie mgły
    int fog_start_time;

} GameState;



// =================================================
//             INICJALIZACJE FUNKCJI
// =================================================


void setup_ncurses();
void setup_windows(GameState *state); 
void run_game_loop(GameState *state);
void update_game_state(GameState *state, int input);
void draw_interface(GameState *state);
void cleanup_ncurses(GameState *state);
void init_player(GameState *state);
void update_player(GameState *state, int input);
void draw_actors(GameState *state);
void init_stars(GameState *state);
void spawn_star(GameState *state);
void update_stars(GameState *state);
void init_hunters(GameState *state);
void spawn_hunter(GameState *state);
void update_hunters(GameState *state);
bool check_collision(int x1, int y1, int w1, int h1, int x2, int y2, int w2, int h2);
void set_hunter_properties(Hunter *hunter, int initial_bounces, GameState *state);
void calculate_hunter_spawn(Hunter *hunter, GameState *state);
void calculate_vector(Hunter *hunter, int target_x, int target_y);
bool handle_hunter_bounce(Hunter *hunter, GameState *state);
void escalation(GameState *state, int elapsed_seconds);
void swallow_collisions(GameState *state);
void hunter_dashing(Hunter *hunter, GameState *state);
void reset_hunters(GameState *state);
void reset_stars(GameState *state);
void taxi_cinematic(GameState *state);
void draw_taxi(GameState *state);
void animate_swallow(Swallow *swallow);
void handle_fog_shrink(GameState *state);
int display_main_menu(GameState *state);
void display_game_over(GameState *state);
void save_final_score(GameState *state);
long calculate_final_score(GameState *state);
void display_top_scores(GameState *state);
void draw_stars(GameState *state);
void draw_hunters(GameState *state);
void draw_swallow(GameState *state);
void draw_fog(GameState *state);
void swallow_movement(GameState *state);
void load_config(GameConfig *cfg);
void load_base_values(GameConfig *cfg);
void set_value_from_cfg(GameConfig *cfg, char *name, char *value);



// =================================================
//             GŁOWNE FUNKCJE
// =================================================

// główna funkcja programu
int main() {
    srand(time(NULL));
    GameState state;

    load_config(&state.cfg); // ładuje konfiguracje z pliku

    setup_ncurses(); // ustawia ncurses

    if (display_main_menu(&state)) { //pokazuje menu głowne
        cleanup_ncurses(&state); // wychodzi z gry gdy uzytkownik kliknął q
    }

    // inicjalizacja pól stanu gry
    state.time_left = state.cfg.game_time;
    state.stars_collected = 0;
    state.stars_needed = state.cfg.stars_needed;
    state.life_force = state.cfg.life_force;
    state.player_is_invincible = false;
    state.player_invincible_timer = 0;
    state.danger_level = 0; 
    state.active_hunters = state.cfg.max_hunters_start;
    state.taxi_cooldown = 0;
    state.cinematic_state = 0;
    state.taxi_x = 0;
    state.taxi_timer = 0;
    state.is_player_in_taxi = false;
    state.is_fog_active = false;
    state.playable_left = 1;
    state.playable_right = state.cfg.game_width - 1;
    state.fog_current_shrink = 0;
    state.fog_timer = 0;
    state.fog_start_time = state.cfg.fog_start_time;

    state.start_time = time(NULL); // zapisuje czas startu gry
    timeout(0); // ustawia getch() tak by nie czekał na input

    setup_windows(&state); // ustawia okna gry
    init_player(&state); // ustawia gracza na pozycji startowej
    init_stars(&state); // ustawia gwiazdy na nieaktywne
    init_hunters(&state); // ustawia łowcow na nieaktywnych
    run_game_loop(&state); // uruchamia główną pętlę gry
    cleanup_ncurses(&state); // usuwa interfejs i kończy program
    
    return 0;
}

// konfiguruje terminal do trybu ncurses
void setup_ncurses() {
    initscr(); // inicjalizuje ekran
    noecho(); // nie pokazuje wpisywanych znakow
    curs_set(0); // usuwa kursor

    // ustawia kolory dla id
    start_color();
    init_pair(SWALLOW_COLOR, COLOR_CYAN, COLOR_BLACK);
    init_pair(STAR_COLOR,COLOR_YELLOW, COLOR_BLACK);
    init_pair(HUNTER_COLOR, COLOR_BLACK, COLOR_RED);
    init_pair(TAXI_COLOR, COLOR_BLACK, COLOR_YELLOW);
    init_pair(STAR_COLOR_2, COLOR_GREEN, COLOR_BLACK);
    init_pair(FOG_COLOR, COLOR_BLACK, COLOR_WHITE);
    init_pair(SCORE_COLOR, COLOR_YELLOW, COLOR_BLACK);
    init_pair(GAME_OVER_COLOR, COLOR_RED, COLOR_BLACK);
    init_pair(CONTROLS_COLOR, COLOR_CYAN, COLOR_BLACK);
    init_pair(TITLE_COLOR, COLOR_MAGENTA, COLOR_BLACK);
    init_pair(EXIT_COLOR, COLOR_GREEN, COLOR_BLACK);
}

// tworzy okna gry
void setup_windows(GameState *state) {
    state->sky_win = newwin(state->cfg.sky_height, state->cfg.game_width, 0, 0);
    state->status_win = newwin(STATUS_HEIGHT, state->cfg.game_width, state->cfg.sky_height, 0);
    refresh(); 
}

// główna pętla gry
void run_game_loop(GameState *state) {
    bool is_running = true;

    while (is_running) {
        int character = getch(); // sprawdza wciśnięty klawisz
        
        if (character == 'q') {
            is_running = false; // warunek wyjścia
        }

        // aktualizacja gry tylko gdy nie ma cinematica
        if (state->cinematic_state != CINEMATIC_NONE) {
            taxi_cinematic(state);
        } else {
            update_game_state(state, character);
        }

        // warunki zakończenia gry
        if (state->time_left <= 0 || state->life_force <= 0 || state->stars_collected >= state->stars_needed) {
            display_game_over(state);
            is_running = false;
        }

        draw_interface(state); // rysuje klatkę

        usleep(GAME_SPEED); // pauza dla kontroli prędkości
    }
}

// aktualizuje logikę gry
void update_game_state(GameState *state, int input) {

    time_t current_time = time(NULL);
    int elapsed_seconds = (int)difftime(current_time, state->start_time); // ilość sekund, ktore upłynęły od startu gry

    state->time_left = state->cfg.game_time - elapsed_seconds; // korekta pozostałego czasu

    // koryguje czas by nie byl ujemny
    if (state->time_left < 0) {
        state->time_left = 0;
    }

    // odliczanie nietykalności
    if (state->player_is_invincible) {
        state->player_invincible_timer--;
        if (state->player_invincible_timer <= 0) {
            state->player_is_invincible = false;
        }
    }

    escalation(state, elapsed_seconds); // aktualizuje eskalacje

    handle_fog_shrink(state); // obsłoga mgły

    spawn_star(state); // sprawdza spawn gwiazdy
    spawn_hunter(state); // sprawdza spawn łowcy

    update_stars(state); // aktualizuje gwiazdy
    update_hunters(state); // aktualizuje łowcow
    
    update_player(state, input); // aktualizuje gracza

    animate_swallow(&state->player); // znimacja latania
}

// sprzątanie po ncurses
void cleanup_ncurses(GameState *state) {
    delwin(state->sky_win); // usuwa okno
    delwin(state->status_win);
    endwin(); // przywraca normalny terminal
}

// =================================================
//             KONFIGURACJA GRY
// =================================================

// zczytuje konfiguracje z pliku
void load_config(GameConfig *cfg) {
    // ustawia wartości domyślne (gdyby plik był błędny)
    load_base_values(cfg);

    FILE *file = fopen("config.txt", "r");
    if (!file) return;

    cfg->hunter_template_counter = 0;
    char line[256];
    char name[128];
    char value[128];  

    // pętla bierze po linijce i sprawdza zawartość 
    while (fgets(line, sizeof(line), file)) {
        // pomija puste linie
        if ( line[0] == '\n') continue;

        // zmianna name przechowuje wszystkie znaki przed "=", a value znaki po "="
        if (sscanf(line, "%[^=]=%s", name, value) == 2) { // przechodzi dalej tylko gdy znajdzie obie wartości
            set_value_from_cfg(cfg, name, value);
        }
    }
    fclose(file);
}

// ustawia podstawowe wartości gry
void load_base_values(GameConfig *cfg) {
    cfg->sky_height = 20;
    cfg->game_width = 80;
    cfg->game_time = 120;
    cfg->stars_needed = 50;
    cfg->max_hunters_start = 3;
    cfg->life_force = 100;
    strcpy(cfg->player_name, "Player1");
    cfg->time_between_escalations = 30;
    cfg->min_speed = 1;
    cfg->max_speed = 5;
    cfg->star_spawn_chance = 5;
    cfg->hunter_damage = 10;
    cfg->taxi_cooldown = 20;
    cfg->fog_start_time = 60;
}

// kopiuje odpowiednią wartość do danej zmiennej w konfigu
void set_value_from_cfg(GameConfig *cfg, char *name, char *value) {

    if (strcmp(name, "PLAYER_NAME") == 0) { // kopiowanie napisu
        strncpy(cfg->player_name, value, 49);
    }
    SET("SKY_HEIGHT", sky_height);
    SET("GAME_WIDTH", game_width);
    SET("GAME_TIME", game_time);
    SET("STARS_NEEDED", stars_needed);
    SET("MAX_HUNTERS_START", max_hunters_start);
    SET("LIFE_FORCE", life_force);
    SET("TIME_BETWEEN_ESCALATIONS", time_between_escalations);
    SET("MIN_SPEED", min_speed);
    SET("MAX_SPEED", max_speed);
    SET("STAR_SPAWN_CHANCE", star_spawn_chance);
    SET("HUNTER_DAMAGE", hunter_damage);
    SET("TAXI_COOLDOWN", taxi_cooldown);
    SET("FOG_START_TIME", fog_start_time);
    
    // dodawanie szablonow łowcow
    else if (strcmp(name, "HUNTER_TEMPLATE") == 0) {
        int w, h;
        if (sscanf(value, "%dx%d", &w, &h) == 2) {
            if (cfg->hunter_template_counter < MAX_HUNTER_TEMPLATES) { // sprawdza czy jest miejsce na szablon
                int idx = cfg->hunter_template_counter;
                cfg->templates[idx].width = w;
                cfg->templates[idx].height = h;
                cfg->hunter_template_counter++;
            }
        }
    }
}


// =================================================
//             LOGIKA GRACZA
// =================================================

// inicjalizuje gracza
void init_player(GameState *state) {
    // ustawienie pozycji startowej na środek
    state->player.x = state->cfg.game_width / 2;
    state->player.y = state->cfg.sky_height / 2;
    
    // ustawienie wektora startowego
    state->player.dx = 1;
    state->player.dy = 0;
    
    // ustawienie symbolu swallow
    strcpy(state->player.symbol, "-o-");

    // ustawia najnizszą szybkosc
    state->player.speed = state->cfg.min_speed;

}

// aktualizacja logiki gracza
void update_player(GameState *state, int input) {
    // zapisuje pozycje przed zmianą (potrzebane do animacji)
    state->player.prev_x = state->player.x;
    state->player.prev_y = state->player.y;

    switch (input) {
        case 'w': state->player.dy = -1; state->player.dx = 0; break;
        case 's': state->player.dy = 1; state->player.dx = 0; break;
        case 'a': state->player.dy = 0; state->player.dx = -1; break;
        case 'd': state->player.dy = 0; state->player.dx = 1; break;
        case 'p': if (state->player.speed < state->cfg.max_speed) state->player.speed++; break;
        case 'o': if (state->player.speed > state->cfg.min_speed) state->player.speed--; break;
        case 't':
            // uruchomienie cinematica
            if (state->taxi_cooldown == 0 && state->cinematic_state == CINEMATIC_NONE) {
                
                state->cinematic_state = CINEMATIC_TAXI_OUT;
                state->taxi_cooldown = state->cfg.taxi_cooldown * SECOND;
                state->taxi_x = -TAXI_WIDTH; // start taxi poza ekranem

                // zapisanie miejsca gdzie taxi zbiera gracza
                state->taxi_pickup_x = state->player.x;

                // taxi przyjmuje wysokość gracza
                state->taxi_y = state->player.y;

                // zatrzymanie ruchu gracza
                state->player.dx = 0;
                state->player.dy = 0;
                
                // zapisanie czasu rozpoczęcia cinematica
                state->cinematic_start_time = time(NULL);
            }
            break;
    }
    // ruch jaskołki
    swallow_movement(state);
}

// przesowa jaskołke uwzględniając granice i kolizje z obiektami
void swallow_movement(GameState *state) {
    int player_width = strlen(state->player.symbol);

    // gracz wykonuje 'speed' kroków o 1 pole
    for (int i = 0; i < state->player.speed; i++) {

        state->player.x += state->player.dx;
        state->player.y += state->player.dy;

        // kolizja z gorną ścianą
        if (state->player.y < 1) {
            state->player.y = 1;
            state->player.dy *= -1;
        }
        // kolizja z dolną ścianą
        if (state->player.y >= state->cfg.sky_height - 1) {
            state->player.y = state->cfg.sky_height - 2;
            state->player.dy *= -1;
        }
        // kolizja z lewą ścianą
        if (state->player.x < state->playable_left) {
            state->player.x = state->playable_left;
            state->player.dx *= -1;
        }
        // kolizja z prawą ścianą (względem długości symbolu swallow)
        if (state->player.x + player_width > state->playable_right) {
            state->player.x = state->playable_right - player_width;
            state->player.dx *= -1;
        }
        
        //sprawdzanie kolizji z innymi obiektami
        swallow_collisions(state);
    }
}

// sprawdza kolizje z innymi obiektami
void swallow_collisions(GameState *state) {
    int player_width = strlen(state->player.symbol);

    // sprawdzenie kolizji z gwiazdami
    for (int j = 0; j < MAX_STARS; j++) {
        if (state->stars[j].is_active == true) {
            if (check_collision(state->player.x, state->player.y, player_width, 1,
                                state->stars[j].x, state->stars[j].y, 1, 1)) {
                // dodanie punktu i usunięcie gwiazdy
                state->stars[j].is_active = false;
                state->stars_collected++;
            }
        }
    }
    // sprawdzenie kolizii z łowcami
    for (int j = 0; j < MAX_HUNTERS; j++) {
        if (state->hunters[j].is_active == true) {
            if (check_collision(state->player.x, state->player.y, player_width, 1, state->hunters[j].x, state->hunters[j].y, state->hunters[j].width, state->hunters[j].height)) {
                
                // otrzymanie obrazeń gdy gracz nie jest nietykalny
                if (state->player_is_invincible == false) {
                    state->life_force -= state->cfg.hunter_damage;
                    
                    // uruchamienie nietykaloności
                    state->player_is_invincible = true;
                    state->player_invincible_timer = PLAYER_INVINCIBILITY_TIME * SECOND;
                }

                // anulowanie dasha huntera
                if (state->hunters[j].dash_state == 0) {
                state->hunters[j].dash_state = 3; // zmienia stan na 3
                state->hunters[j].dash_timer = 0;
                }
            }
        }
    }
}

// animacja jaskołki
void animate_swallow(Swallow *swallow) {
    // jezeli jaskołka nie zmieniła pozycji to symbol zostaje ten sam
    if (swallow->x == swallow->prev_x && swallow->y == swallow->prev_y) {
        strcpy(swallow->symbol, "-o-");
        return;
    }

    // gdy aktualnym symbolem jest -o- to ustawia symbol ^o^ (i na odwrot)
    if (strcmp(swallow->symbol, "-o-") == 0) {
        strcpy(swallow->symbol, "^o^");
    } else {
        strcpy(swallow->symbol, "-o-");
    }
}


// =================================================
//             LOGIKA ŁOWCOW
// =================================================

// inicjalizuje tablice łowcow ustawiając ich na nieaktywnych
void init_hunters(GameState *state) {
    for (int i = 0; i < MAX_HUNTERS; i++) {
        state->hunters[i].is_active = false;
    }
}

// spawnowanie jednego łowcy
void spawn_hunter(GameState *state) {
    
    // oblicz aktualną liczbę aktywnych łowców
    int current_hunters = 0;
    for (int i = 0; i < MAX_HUNTERS; i++) {
        if (state->hunters[i].is_active) {
            current_hunters++;
        }
    }

    // sprawdza czy liczba łowcow nie doszła do limitu
    if (current_hunters < state->active_hunters) { 
        
        // znajduje wolne miejsce
        for (int i = 0; i < MAX_HUNTERS; i++) {
            if (state->hunters[i].is_active == false) {
                
                Hunter *hunter = &state->hunters[i]; 
                
                // aktywuje łowce
                hunter->is_active = true;
                hunter->move_timer = 0;

                // ustawia licznik z uwzględnieniem eskalacji
                int initial_bounces = HUNTER_BOUNCES + state->danger_level;
                
                // ustawia wartości łowcy
                set_hunter_properties(hunter, initial_bounces, state);

                // ustawia pozycje startową oraz wektor do gracza
                calculate_hunter_spawn(hunter, state);
                
                break; 
            }
        }
    }
}

// oblicza pozycję startową i  wektor
void calculate_hunter_spawn(Hunter *hunter, GameState *state) {
    int edge = rand() % 4; 
    
    switch (edge) {
        case 0: // góra
            hunter->x = (rand() % (state->cfg.game_width - 1 - hunter->width)) + 1;
            hunter->y = 1;
            break;
        case 1: // dół
            hunter->x = (rand() % (state->cfg.game_width - 1 - hunter->width)) + 1;
            hunter->y = state->cfg.sky_height - 1 - hunter->height;
            break;
        case 2: // lewo
            hunter->x = 1;
            hunter->y = (rand() % (state->cfg.sky_height - 1 - hunter->height)) + 1;
            break;
        case 3: // prawo
            hunter->x = state->cfg.game_width - 1 - hunter->width;
            hunter->y = (rand() % (state->cfg.sky_height - 1 - hunter->height)) + 1;
            break;
    }
    
    // ustawia prawdziwą pozycje startową
    hunter->real_x = (float)hunter->x;
    hunter->real_y = (float)hunter->y;

    // oblicza wektor startowy
    calculate_vector(hunter, state->player.x, state->player.y);
}

// obliczanie wektora
void calculate_vector(Hunter *hunter, int target_x, int target_y) {
    
    float diff_x = (float)target_x - hunter->real_x;
    float diff_y = (float)target_y - hunter->real_y;

    float length = sqrtf(diff_x * diff_x + diff_y * diff_y);

    if (length > 0) {
        hunter->dx = diff_x / length;
        hunter->dy = diff_y / length;
    } else {
        hunter->dx = 0;
        hunter->dy = 1;
    }
}

// ustawia właściwości łowcy
void set_hunter_properties(Hunter *hunter, int initial_bounces, GameState *state) {
    // ilość odbić
    hunter->bounces_left = initial_bounces;
    // symbol 
    hunter->symbol = '0' + hunter->bounces_left;
    // timer
    hunter->move_timer = 0;

    // inicjalizacja systemu dashowania
    hunter->dash_state = 0;
    hunter->dash_timer = 0;
    hunter->move_delay = HUNTER_BASE_DELAY;
    hunter->time_before_pause = DASH_TIME_BEFORE_PAUSE * SECOND;
    hunter->pause_duration_frames = DASH_PAUSE_DURATION * SECOND;
    
    // losowanie szablonu łowcy
    if (state->cfg.hunter_template_counter > 0) {
        int template = rand() % state->cfg.hunter_template_counter;
        
        hunter->width = state->cfg.templates[template].width;
        hunter->height = state->cfg.templates[template].height;
    } else {
        // jezeli nie zdefiniowano szablonow łowcy są 1x1
        hunter->width = 1;
        hunter->height = 1;
    }
}


// aktualizuje ruch oraz kolizje łowcow
void update_hunters(GameState *state) {
    int player_width = strlen(state->player.symbol);

    for (int i = 0; i < MAX_HUNTERS; i++) {
        if (state->hunters[i].is_active == false) continue;

        Hunter *hunter = &state->hunters[i];

        // logika dashowania 
        hunter_dashing(hunter, state);

        hunter->move_timer++;

        // jezeli nie jest to czas na ruch, to przechodzi do kolejnego łowcy
        if (hunter->move_timer < hunter->move_delay) {
            continue; 
        }
        // resetuje timer, gdy jest czas na ruch
        hunter->move_timer = 0;

        // zmiana prawdziwej pozycji o wektor
        hunter->real_x += hunter->dx;
        hunter->real_y += hunter->dy;

        // konwertujemy wspołrzędne na miejsce na planszy 
        hunter->x = (int)hunter->real_x;
        hunter->y = (int)hunter->real_y;

        // jeśli łowaca zniknął to przechodzi do kolejnego łowcy
        if (handle_hunter_bounce(hunter, state)) {
            continue; 
        }

        // sprawdza kolizje z graczem
        if (check_collision(hunter->x, hunter->y, hunter->width, hunter->height,state->player.x, state->player.y, player_width, 1)) {
            // zadanie obrazeń tylko gdy gracz nie jest nietykalny
            if (state->player_is_invincible == false) {
                state->life_force -= 10; 
                
                // uruchamia nietykalność gracza
                state->player_is_invincible = true;
                state->player_invincible_timer = PLAYER_INVINCIBILITY_TIME;
            }

            // anulowanie dasha (jezeli jeszcze sie nie zaczął)
            if (hunter->dash_state == 0) {
                // ustawiam stan po dashu (3)
                hunter->dash_state = 3;
                hunter->dash_timer = 0;
            }
        }
    }
}

// logika odbić łowcy
bool handle_hunter_bounce(Hunter *hunter, GameState *state) {
    bool bounced = false;
    // sprawdzanie gory i dołu     
    if (hunter->y < 1 && hunter->dy < 0) {
        hunter->y = 1; 
        hunter->real_y = 1.0f;
        hunter->dy = -hunter->dy;
        bounced = true;
    } else if (hunter->y + hunter->height > state->cfg.sky_height - 1 && hunter->dy > 0) { 
        hunter->y = state->cfg.sky_height - 1 - hunter->height;
        hunter->real_y = (float)(state->cfg.sky_height - 1 - hunter->height);
        hunter->dy = -hunter->dy;
        bounced = true;
    }
    // sprawdzanie prawej i lewej
    if (hunter->x < 1 && hunter->dx < 0) { 
        hunter->x = 1;
        hunter->real_x = 1.0f;
        hunter->dx = -hunter->dx;
        bounced = true;
    } else if (hunter->x + hunter->width > state->cfg.game_width - 1 && hunter->dx > 0) { 
        hunter->x = state->cfg.game_width - 1 - hunter->width;
        hunter->real_x = (float)(state->cfg.game_width - 1 - hunter->width);
        hunter->dx = -hunter->dx;
        bounced = true;
    }
    
    // w przypadku odbicia zmniejsza licznik i zmienia wygląd
    if (bounced) {
        hunter->bounces_left--;
        if (hunter->bounces_left <= 0) {
            hunter->is_active = false;
            return true;
        } else {
            hunter->symbol = '0' + hunter->bounces_left;
        }
    }
    return false;
}

// logika dashowania (stany: 0=normalny, 1=pauza, 2=dash, 3=normalny)
void hunter_dashing(Hunter *hunter, GameState *state) {

    // czas przed pauzą (0)
    if (hunter->dash_state == 0) {
        hunter->dash_timer++;
        if (hunter->dash_timer >= hunter->time_before_pause) {
            // zmiana statystyk do pauzy
            hunter->dash_state = 1;
            hunter->move_timer = 0;
            hunter->dash_timer = 0; 
        }
    } 
    // czas pauzy (1)
    else if (hunter->dash_state == 1) {
        // zatrzymuje ruch resetując licznik
        hunter->move_timer = 0;

        hunter->dash_timer++;
        // gdy skonczy sie pauza to zmienia statystyki do dasha i ustawia nowy wektor
        if (hunter->dash_timer >= hunter->pause_duration_frames) {
            calculate_vector(hunter, state->player.x, state->player.y);

            hunter->move_delay = 2; 
            hunter->dash_state = 2;
            hunter->dash_timer = 0;
        }
    }
    // czas dasha (2)
    else if (hunter->dash_state == 2) {
        // dash działa dopki nie upłynie wyznaczony czas
        if (hunter->dash_timer <= DASH_SPEED_DURATION * SECOND)
            hunter->dash_timer++; 
        else {
            // doniec dasha - przywraca podstawowe opoźnienie i zmienia stan na 3
            hunter->dash_state = 3;
            hunter->move_delay = HUNTER_BASE_DELAY;
        }
    }
    // stan normalny (3)
    else if (hunter->dash_state == 3)
        return;
}

void reset_hunters(GameState *state) {
    for (int i = 0; i < MAX_HUNTERS; i++) {
        state->hunters[i].is_active = false;
    }
}


// =================================================
//             LOGIKA GWIAZD
// =================================================

// ustawia wszystkie gwiazdy jako nieaktywne
void init_stars(GameState *state) {
    for (int i = 0; i < MAX_STARS; i++) {
        state->stars[i].is_active = false;
        state->stars[i].move_timer = 0;
        state->stars[i].color_state = 0;
    }
}

// spawnuje jedną gwiazde
void spawn_star(GameState *state) {
    if (rand() % 100 < state->cfg.star_spawn_chance) {
        // znajduje pierwszą nieaktywną gwiazde
        for (int i = 0; i < MAX_STARS; i++) {
            if (state->stars[i].is_active == false) {
                // aktywuje gwiazde 
                state->stars[i].is_active = true;
                
                // ustawia losową pozycje gwiazdy pod gorną granicą
                state->stars[i].y = 1;
                state->stars[i].x = (rand() % (state->cfg.game_width - 2)) + 1; 
                
                // ustawia prędkość gwiazdy
                state->stars[i].speed_delay = (rand() % (MAX_STAR_SPEED - MIN_STAR_SPEED)) + MIN_STAR_SPEED;

                state->stars[i].move_timer = 0;
                
                break;
            }
        }
    }
}

// aktualizuje logike gwiazd
void update_stars(GameState *state) {
    for (int i = 0; i < MAX_STARS; i++) {
        if (state->stars[i].is_active == true) {
            
            // przesowa gwiazde, gdy timer wyniesie wartość opoźnienia)
            state->stars[i].move_timer++;
            if (state->stars[i].move_timer >= state->stars[i].speed_delay) {
                state->stars[i].move_timer = 0;
                state->stars[i].y += 1; 

                // zmiana koloru (animacja)
                state->stars[i].color_state = 1 - state->stars[i].color_state;
            }
            // kolizja z graczem
            int player_width = strlen(state->player.symbol);
            if (check_collision(state->stars[i].x, state->stars[i].y, 1, 1,
                                state->player.x, state->player.y, player_width, 1)) {
                // dodaje punkt i usuwa gwiazde
                state->stars[i].is_active = false;
                state->stars_collected++;
                continue; 
            }

            // sprawdza kolizję ze ścianą
            if (state->stars[i].y >= state->cfg.sky_height - 1) {
                state->stars[i].is_active = false;
            }
        }
    }
}

void reset_stars(GameState *state) {
    for (int i = 0; i < MAX_STARS; i++) {
        state->stars[i].is_active = false;
    }
}


// =================================================
//             MECHANIKI MAPY
// =================================================

// sprawdza kolizje dwoch obiektow
bool check_collision(int x1, int y1, int w1, int h1, int x2, int y2, int w2, int h2) {
    return (x1 < x2 + w2 &&
            x1 + w1 > x2 &&
            y1 < y2 + h2 &&
            y1 + h1 > y2);
}

// logika eskalacji
void escalation(GameState *state, int elapsed_seconds) {
    // określa poziom zagrozenia
    int new_danger = (elapsed_seconds / state->cfg.time_between_escalations);
    if (new_danger > state->danger_level) {
        state->danger_level = new_danger;
        
        // zwiększa ilość łowcw
        if (state->active_hunters < MAX_HUNTERS) {
            state->active_hunters++;
        }
    }
}

// logika narastania mgły
void handle_fog_shrink(GameState *state) {

    // jeęli aktualny czas jest wyzszy niz ustalony do mgły, to nic sie nie dzieje
    if (state->time_left > state->fog_start_time) {
        return;
    }
    
    state->fog_timer++;
    // gdy timer osiągnie prog to mgła sie zmienia 
    if (state->fog_timer >= SHRINK_TIME * SECOND) {
        state->fog_timer = 0;

        // przesowa sie o 1 pole wgłąb mapy (o ile nie jest na limicie)
        if (state->fog_current_shrink < FOG_SHRINK_CELLS) {
            state->fog_current_shrink++;
        }

        // uaktualnia granice dla gracza
        state->playable_left  = 1 + state->fog_current_shrink;
        state->playable_right = (state->cfg.game_width - 1) - state->fog_current_shrink;
        
        // koryguje pozycje gracza
        if (state->player.x < state->playable_left) {
            state->player.x = state->playable_left;
        } else if (state->player.x > state->playable_right - strlen(state->player.symbol)) {
            state->player.x = state->playable_right - strlen(state->player.symbol);
        }
    }
}

// obsługuje cinematic taxi
void taxi_cinematic(GameState *state) {
    int center_x = state->cfg.game_width / 2;
    int center_y = state->cfg.sky_height / 2;
    int taxi_speed = 1;

    switch (state->cinematic_state) {
        
        // taxi zabiera gracza i odjezdza
        case 1:
            state->taxi_x += taxi_speed; 
            
            // gracz jest widoczny, dopóki nie zostanie zabrany
            if (state->taxi_x >= state->taxi_pickup_x) { 
                state->is_player_in_taxi = true; 
            }
            // gdy taxi wyjedzie poza ekran zmienia sie faza cinematicu
            if (state->taxi_x >= state->cfg.game_width) {
                state->cinematic_state = CINEMATIC_BOARD_RESET;
            }
            break;
            
        // reset planszy
        case 2:
            reset_hunters(state);
            reset_stars(state);
            
            // ustawienie pozycji taxi
            state->taxi_x = -TAXI_WIDTH; 
            state->taxi_y = center_y;

            //zmana na kolejną faze
            state->cinematic_state = CINEMATIC_TAXI_IN;
            break;
            
        // taxi jedzie do środka planszy
        case 3:
            state->taxi_x += taxi_speed;
            if (state->taxi_x >= center_x - (TAXI_WIDTH / 2)) { 
                state->cinematic_state = CINEMATIC_FINISH;
            }
            break;

        // pojawienie sie gracza i odjazd taxi
        case 4:
            state->taxi_x += 3; // szybki odjazd taxi
        
            // ustawieni pozycji i statystyk gracza
            state->player.x = center_x;
            state->player.y = center_y;
            state->player.dx = 1; 
            state->player.dy = 0;
            state->is_player_in_taxi = false; 

            // gdy taxi wyjedzie poza ekran kończy sie cinematic
            if (state->taxi_x > state->cfg.game_width) {
                state->cinematic_state = 0;

            // dodanie czasu by zneutralizować utracony czas podczas cinematica
            time_t now = time(NULL);
            int duration = (int)difftime(now, state->cinematic_start_time); // ile sekund upłuneło od startu cinematica
            state->start_time += duration;
            }
            break;
    }
}


// =================================================
//             RYSOWANIE OBIEKTOW
// =================================================

// rysuje klatkę gry
void draw_interface(GameState *state) {
    // czyści okna przed narysowaniem nowej klatki
    wclear(state->sky_win);
    wclear(state->status_win);

    // rysuje ramki
    box(state->sky_win, 0, 0);
    box(state->status_win, 0, 0);

    // rysuje pasek statusu
    mvwprintw(state->status_win, 1, 1, 
        " Player: %s | Level: %d | Life: %d | Stars: %d/%d | Time: %d | Speed: %d",
         state->cfg.player_name, 
         state->danger_level + 1, 
         state->life_force, 
         state->stars_collected,
         state->stars_needed,
         state->time_left,
         state->player.speed);

    draw_actors(state); // rysuje ruchome obiekty

    // odświeża oba okna, zeby pokazać zmiany
    wrefresh(state->sky_win);
    wrefresh(state->status_win);
}

// rysuje wszystkie obiekty
void draw_actors(GameState *state) {

    // rysuje gwiazdy
    draw_stars(state);
    
    // rysuje łowcow
    draw_hunters(state);
    

    // rysuje jaskołke o ile nie jest w taxi
    if (state->is_player_in_taxi == false) {
        draw_swallow(state);
    }

    // rysuje mgłe gdy zaczęła sie pojawiac
    if (state->fog_current_shrink > 0) {
        draw_fog(state);
    }

    // rysuje taxi
    draw_taxi(state);
}

// rysuje łowcow
void draw_hunters(GameState *state) {
    wattron(state->sky_win, COLOR_PAIR(HUNTER_COLOR));
    for (int i = 0; i < MAX_HUNTERS; i++) {
        if (state->hunters[i].is_active == true) {
            for (int h = 0; h < state->hunters[i].height; h++) {
                for (int w = 0; w < state->hunters[i].width; w++) {
                    mvwprintw(state->sky_win, state->hunters[i].y + h,  state->hunters[i].x + w, "%c", state->hunters[i].symbol);
                }
            }
        }
    }
    wattroff(state->sky_win, COLOR_PAIR(HUNTER_COLOR));
}

// rysuje gracza
void draw_swallow(GameState *state) {
    wattron(state->sky_win, COLOR_PAIR(SWALLOW_COLOR));
        mvwprintw(state->sky_win, 
                  state->player.y, 
                  state->player.x, 
                  "%s",
                  state->player.symbol);

        wattroff(state->sky_win, COLOR_PAIR(SWALLOW_COLOR));
}

// rysuje mgłe
void draw_fog(GameState *state) {
    wattron(state->sky_win, COLOR_PAIR(FOG_COLOR));
        for (int row = 1; row < state->cfg.sky_height - 1; row++) {
            int i;
            
            // rysuje lewą sekcję mgłyx
            for (i = 1; i < state->playable_left; i++) {
                mvwaddch(state->sky_win, row, i, FOG_CHARACTER); 
            }
            
            // rysuje prawą sekcję mgły
            for (i = state->playable_right; i < state->cfg.game_width - 1; i++) {
                mvwaddch(state->sky_win, row, i, FOG_CHARACTER);
            }
        }
        wattroff(state->sky_win, COLOR_PAIR(FOG_COLOR));
}

// rysuje gwiazdy
void draw_stars(GameState *state) {
    for (int i = 0; i < MAX_STARS; i++) {
        if (state->stars[i].is_active == true) {
            // ustala kolor
            int current_color_id = (state->stars[i].color_state == 0) ? STAR_COLOR : STAR_COLOR_2;

            //rysuje gwiazde w ustalonym kolorze
            wattron(state->sky_win, COLOR_PAIR(current_color_id));
            mvwprintw(state->sky_win, state->stars[i].y, state->stars[i].x, "%c", STAR_CHAR);
            wattroff(state->sky_win, COLOR_PAIR(current_color_id));
        }
    }
}

// rysuje taxi
void draw_taxi(GameState *state) {
    if (state->cinematic_state != 0) { 
        int center_y = state->cfg.sky_height / 2;
        int taxi_len = TAXI_WIDTH;
        
        wattron(state->sky_win, COLOR_PAIR(TAXI_COLOR));
        for (int i = 0; i < taxi_len; i++) {
            int char_x = state->taxi_x + i; // oblicza pozycję każdego znaku

            // rysuje po kolei znaki taxi (tylko gdy są na planszy)
            if (char_x >= 1 && char_x < state->cfg.game_width - 1) {
                mvwaddch(state->sky_win, state->taxi_y, char_x, (chtype)TAXI_SYMBOL[i]);
            }
        }
        wattroff(state->sky_win, COLOR_PAIR(TAXI_COLOR));
    }
}


// =================================================
//             INTERFEJS I WYNIKI
// =================================================

// pokazuje menu przed rozpoczęciem gry
int display_main_menu(GameState *state) {
    wclear(stdscr);
    char choice_char;
    int center_col = state->cfg.game_width / 2;
    int start_row = 5;
    int choice;

    // tytuł
    attron(COLOR_PAIR(TITLE_COLOR) | A_BOLD);
    mvprintw(4, center_col - 30, "+-----------------------+");
    mvprintw(5, center_col - 30, "| >>> SWALLOW STARS <<< |");
    mvprintw(6, center_col - 30, "+-----------------------+");
    attroff(COLOR_PAIR(TITLE_COLOR) | A_BOLD);
    
    // ustawienia klawiszy
    attron(COLOR_PAIR(CONTROLS_COLOR));
    mvprintw(10, center_col - 30, "------- CONTROLS ------------------------");
    mvprintw(11, center_col - 30, "Movement: [W/A/S/D]");
    mvprintw(12, center_col - 30, "Speed: [P] FASTER / [O] SLOWER    (1-5)");
    mvprintw(13, center_col - 30, "Taxi (Safe Zone): [T]     (Cooldown: 20s)");
    mvprintw(14, center_col - 30, "-----------------------------------------");
    attroff(COLOR_PAIR(CONTROLS_COLOR));

    attron(COLOR_PAIR(EXIT_COLOR));
    mvprintw(17, center_col - 30, "Exit: [Q]");
    attroff(COLOR_PAIR(EXIT_COLOR));

    attron(A_BLINK);
    mvprintw(19, center_col - 30, "Press any key to play...");
    attroff(A_BLINK);

    refresh();

    choice_char = getch();
    if (choice_char == 'q'){
        return 1;
    }
    return 0;
}

// ekran końca gry
void display_game_over(GameState *state) {
    wclear(stdscr);
    
    // obliczanie ostatecznego wyniku
    long time_taken = (long)difftime(time(NULL), state->start_time);
    long final_score = calculate_final_score(state);

    // zapisanie wyniku do pliku
    save_final_score(state);
    
    attron(COLOR_PAIR(GAME_OVER_COLOR) | A_BOLD);
    mvprintw(8, (state->cfg.game_width / 2) - 10, "GAME OVER!");
    attroff(COLOR_PAIR(GAME_OVER_COLOR) | A_BOLD);

    mvprintw(10, (state->cfg.game_width / 2) - 15, "FINAL SCORE: %ld", final_score);

    mvprintw(12, (state->cfg.game_width / 2) - 15, "Stars Collected: %d/%d", state->stars_collected, state->stars_needed);
    mvprintw(13, (state->cfg.game_width / 2) - 15, "Life Remaining: %d", state->life_force);
    mvprintw(14, (state->cfg.game_width / 2) - 15, "Time Remaining: %d", state->time_left);
    mvprintw(15, (state->cfg.game_width / 2) - 15, "Level: %d", state->danger_level);
    mvprintw(16, (state->cfg.game_width / 2) - 15, "Active hunters: %d", state->active_hunters);

    attron(A_BLINK);
    mvprintw(18, (state->cfg.game_width / 2) - 18, "Press any key...");
    attroff(A_BLINK);

    refresh();
    sleep(1);
    flushinp(); // czysci bufor , usuwając klawisze wcisnięte podczas ostatniej klatki gry
    timeout(-1); // ustawia zeby getch() czekał na znak
    getch();
    display_top_scores(state);
}

// oblicza wynik końcowy
long calculate_final_score(GameState *state) {
    time_t end_time = time(NULL);
    long time_taken = (long)difftime(end_time, state->start_time);
    long base_score = 0;
    
    // modyfikacja wyniku
    base_score += (long)state->stars_collected * 250;
    base_score += (long)state->life_force * 10;
    base_score -= (time_taken) * 10;  

    long difficulty_bonus = (long)state->danger_level * 500;
    long final_score = base_score + difficulty_bonus;

    return (long)final_score;
}

// zapisuje wynik do pliku
void save_final_score(GameState *state) {
    long final_score;

    //obliczenie wyniku
    final_score = calculate_final_score(state);

    // zapis do pliku
    FILE *file = fopen("RANKING.txt", "a");
    if (file == NULL) {
        return; 
    }
    
    fprintf(file, "SCORE: %ld\n", final_score);
    fflush(file);
    fclose(file);
}

// wyświetla n najlepszych wynikow końcowych
void display_top_scores(GameState *state) {
    wclear(stdscr);
    int center_col = state->cfg.game_width / 2;
    int start_row = 5;
    
    long scores[MAX_RANK_ENTRIES]; // tablica do przechowywania wyników
    int count = 0; // licznik wczytanych wynikow
    
    FILE *file = fopen("RANKING.txt", "r");
    
    attron(A_BOLD);
    mvprintw(start_row, center_col - 15, "--- BEST SCORES (TOP %d) ---", TOP_N);
    attroff(A_BOLD);

    // sprawdza, czy plik został poprawnie otwarty
    if (file != NULL) {
        
        // działa dopóki jest miejsce w tablicy
        while (count < MAX_RANK_ENTRIES) {
            long record;

            // zapisuje ilość poprawnie wczytanych wartości z pliku
            int items_read = fscanf(file, "SCORE: %ld", &record);
    
            // sprawdza czy poprawnie wczytało
            if (items_read != 1) {
                break; // jezeli nie udało się wczytać elementu - przerywa (koniec pliku)
            }

            scores[count] = record; // wpisuje wartość do tabeli

            // przechodzenie do kolejnej linii w pliku
            int c;
            while (1) {
                // pobiera znak z pliku
                c = fgetc(file);

                // sprawdza, czy to koniec linii lub pliku
                if (c == '\n' || c == EOF) {
                    break; // jezeli tak to przerywa pętle ()
                }
            }
            count++; // zwiększa licznik poprawnie wczytanych wyników
        }

        fclose(file);
    } 
    // sortowanie od największego do najmniejszego
    for (int i = 0; i < count - 1; i++) {
        for (int j = 0; j < count - i - 1; j++) {
            if (scores[j] < scores[j + 1]) {
                long temp = scores[j];
                scores[j] = scores[j + 1];
                scores[j + 1] = temp;
            }
        }
    }

    if (count == 0) {
        mvprintw(start_row + 2, center_col - 15, "No rank entries.");
    } else {
        int limit = (count < TOP_N) ? count : TOP_N; // wyświetla max n lub mniej
        
        for (int i = 0; i < limit; i++) {
            mvprintw(start_row + 2 + i, center_col - 10, "%d. %ld pts", i + 1, scores[i]);
        }
    }
    attron(A_BLINK);
    mvprintw(22, center_col - 20, "Press any key to quit...");
    attroff(A_BLINK);

    refresh();
    getch();
}