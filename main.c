#include <curses.h>
#include <stdlib.h>
#include <time.h>
#include <stdbool.h>
#include <unistd.h>

#define RESOLUTION_WIDTH 35
#define RESOLUTION_HEIGHT 29

#define MAZE_WIDTH 35
#define MAZE_HEIGHT 29

typedef chtype MazeElement;

enum GameObjectType
{
    GOT_PLAYER,
    GOT_GHOST
};

enum Direction
{
    D_NONE = 0b0000,
    D_UP = 0b0001,
    D_DOWN = 0b0010,
    D_LEFT = 0b0100,
    D_RIGHT = 0b1000
};

struct GameObject
{
    int x;
    int y;
    MazeElement sprite;
    enum GameObjectType type;
    int color;
    enum Direction current_direction;
    int r_factor; // 0 to 10 how often a random move is made
    int player_target_adjustment; // How far ahead/behind the player to pathfind to
    int ticks_til_spawn;
    MazeElement is_on_pellet; // kind of pellet we are on
};

enum GameState
{
    GS_NEW_GAME,
    GS_PLAY,
    GS_PAUSE,
    GS_GAMEOVER,
    GS_GAME_WON
};

const int n_mazes = 3;
int current_maze_index = 0;
const char *mazes[] = {
    ".---------------. .---------------."
    "|               | |               |"
    "| .---. .-----. | | .-----. .---. |"
    "| |   | |     | | | |     | |   | |"
    "| '---' '-----' '-' '-----' '---' |"
    "|                                 |"
    "| .---. .-. .---------. .-. .---. |"
    "| '---' | | '---. .---' | | '---' |"
    "|       | |     | |     | |       |"
    "|-----. | '---. | | .---' | .-----|"
    "|     | | .---' '-' '---. | |     |"
    "|     | | |             | | |     |"
    "'-----' '-' .---...---. '-' '-----'"
    "            |         |            "
    ".-----. .-. '---------' .-. .-----."
    "|     | | |            o| | |     |"
    "|     | | | .---------. | | |     |"
    "|-----' '-' '---. .---' '-' '-----|"
    "|               | |               |"
    "| .---. .-----. | | .-----. .---. |"
    "| '-. | '-----' '-' '-----' | .-' |"
    "|   | |                     | |   |"
    "|-. | | .-. .---------. .-. | | .-|"
    "|-' '-' | | '---. .---' | | '-' '-|"
    "|       | |     | |     | |       |"
    "| .-----' '---. | | .---' '-----. |"
    "| '-----------' '-' '-----------' |"
    "|                                 |"
    "'---------------------------------'",
    // Maze 2
    ".-----.       .-----.       .-----."
    "|o o 0|       |o o o|       |0 o o|"
    "|o.-.o'-------'o.-.o'-------'o.-.o|"
    "|o| |o o o o o o| |o o o o o o| |o|"
    "|o| '---------.o| |o.---------' |o|"
    "|o'-----------'o'-'o'-----------'o|"
    "|o o o o o o o o o o o o o o o o o|"
    "|o.---.o.-.o.---.o.---.o.-.o.---.o|"
    "|o'---'o| |o|   |o|   |o| |o'---'o|"
    "|o o o o| |o|   |o|   |o| |o o o o|"
    "|o.---.o| |o'---'o'---'o| |o.---.o|"
    "|o|   |o| |o o o   o o o| |o|   |o|"
    "|o'---'o'-'o.---...---.o'-'o'---'o|"
    "|o o o o o o|         |o o o o o o|"
    "|---.o.---.o'---------'o.---.o.---|"
    "|   |o|   |o o o   o o o|   |o|   |"
    "|   |o|   '-----.o.-----'   |o|   |"
    "'---'o'---------'o'---------'o'---'"
    "     o o o o o o o o o o o o o     "
    ".---.o.-----.o.-----.o.-----.o.---."
    "|   |o| .---'o'-----'o'---. |o|   |"
    "|   |o| |o o o o o o o o o| |o|   |"
    "|   |o| |o.-------------.o| |o|   |"
    "|---'o'-'o'-----. .-----'o'-'o'---|"
    "|o o o o o o o o| |o o o o o o o o|"
    "|o.-----------.o| |o.-----------.o|"
    "|o'-----------'o'-'o'-----------'o|"
    "|0 o o o o o o o o o o o o o o o 0|"
    "'---------------------------------'",
    // Maze 1
    ".---------------. .---------------."
    "|o o o o o o o o| |o o o o o o o o|"
    "|o.---.o.-----.o| |o.-----.o.---.o|"
    "|0|   |o|     |o| |o|     |o|   |0|"
    "|o'---'o'-----'o'-'o'-----'o'---'o|"
    "|o o o o o o o o o o o o o o o o o|"
    "|o.---.o.-.o.---------.o.-.o.---.o|"
    "|o'---'o| |o'---. .---'o| |o'---'o|"
    "|o o o o| |o o o| |o o o| |o o o o|"
    "|-----.o| '---.o| |o.---' |o.-----|"
    "|     |o| .---'o'-'o'---. |o|     |"
    "|     |o| |o o o   o o o| |o|     |"
    "'-----'o'-'o.---...---.o'-'o'-----'"
    "       o o o|         |o o o       "
    ".-----.o.-.o'---------'o.-.o.-----."
    "|     |o| |o o o   o o o| |o|     |"
    "|     |o| |o.---------.o| |o|     |"
    "|-----'o'-'o'---. .---'o'-'o'-----|"
    "|o o o o o o o o| |o o o o o o o o|"
    "|o.---.o.-----.o| |o.-----.o.---.o|"
    "|o'-. |o'-----'o'-'o'-----'o| .-'o|"
    "|o 0| |o o o o o o o o o o o| |0 o|"
    "|-.o| |o.-.o.---------.o.-.o| |o.-|"
    "|-'o'-'o| |o'---. .---'o| |o'-'o'-|"
    "|o o o o| |o o o| |o o o| |o o o o|"
    "|o.-----' '---.o| |o.---' '-----.o|"
    "|o'-----------'o'-'o'-----------'o|"
    "|o o o o o o o o o o o o o o o o o|"
    "'---------------------------------'"
};

void reset_game_state(MazeElement *maze_buffer);
void load_new_maze(MazeElement *maze_buffer);
WINDOW *set_up_window(void);
unsigned int init_maze_buffer(MazeElement *maze_buffer, int maze_index);
void render_buffer(WINDOW *window, MazeElement *buffer);
void process_game_object(struct GameObject *game_object, MazeElement *maze, int obj_index);
void set_element_at(MazeElement *maze, MazeElement val, int x, int y);
MazeElement get_element_at(MazeElement *maze, int x, int y);
bool is_wall_element(MazeElement element);
bool is_wall_element_pos(MazeElement *maze, int x, int y);
unsigned get_available_directions(struct GameObject *game_object, MazeElement *maze);
enum Direction get_opposite_direction(enum Direction);
void kill_ghost(struct GameObject *ghost);
void start_powerup(void);
void end_powerup(void);
enum Direction ghost_choose_from_available_dirs(struct GameObject *ghost, char available_dirs);
struct GameObject*  is_player_on_ghost(void);
char get_turnable_directions(struct GameObject *game_object, MazeElement *maze);
int get_input(WINDOW *window);
void clear_input_buffer(void);
enum Direction get_input_direction(void);

// characters reserved for drawing maze, used for collision detection
const int n_maze_wall_elements = 4;
// Reassigned in set_up_window to add colors
MazeElement maze_wall_elements[] = { '.', '\'', '|', '-' };
MazeElement maze_empty_element = ' ';
MazeElement maze_pellet_element = 'o';
MazeElement maze_powerup_element = '0';
const int tick_time = 210000;

#define NUM_GAME_OBJECTS 5
// Set up in reset_game_state
#define DEF_COLOR_PAIR COLOR_PAIR(NUM_GAME_OBJECTS + 2)
#define EDIBLE_GHOST_COLOR_PAIR COLOR_PAIR(NUM_GAME_OBJECTS + 3)

const int BGR_COLOR = COLOR_BLACK;
const int DEF_COLOR = COLOR_WHITE;
const int GHOST_INIT_X = 17;
const int GHOST_INIT_Y = 11;
// Has colors added in reset_game_state
struct GameObject game_objects_init[NUM_GAME_OBJECTS] = {
    // X            Y             Sprite  Obj Type    Color           Cur Dir   r factor  target adj  spawn t on pellet
    { 17,           15,           'C',    GOT_PLAYER, COLOR_YELLOW,   D_NONE,     0,      0,          0,      FALSE },
    { GHOST_INIT_X, GHOST_INIT_Y, '8',    GOT_GHOST,  COLOR_RED,      D_NONE,     100000, 6,          0,      FALSE },
    { GHOST_INIT_X, GHOST_INIT_Y, '8',    GOT_GHOST,  COLOR_CYAN,     D_NONE,     2,      3,          40,     FALSE },
    { GHOST_INIT_X, GHOST_INIT_Y, '8',    GOT_GHOST,  COLOR_MAGENTA,  D_NONE,     2,     -4,          80,     FALSE },
    { GHOST_INIT_X, GHOST_INIT_Y, '8',    GOT_GHOST,  COLOR_GREEN,    D_NONE,     0,      0,          120,    FALSE }
};

struct GameObject game_objects[NUM_GAME_OBJECTS];

struct GameObject *player = game_objects;
struct GameObject *ghosts = game_objects + 1;

// Game state
bool colors_enabled = FALSE;
int game_state = GS_NEW_GAME;
int current_input = 0;
unsigned score;
// used to time game start or gameover
int newgame_countdown;
int gameover_countdown;
int gamewin_countdown;
int lives;
unsigned n_pellets;
int powerup_timer = 0;

void reset_game_state(MazeElement *maze_buffer)
{
    game_state = GS_NEW_GAME;
    score = 0;
    newgame_countdown = 3;
    gameover_countdown = 10;
    lives = 30;
    if (colors_enabled)
    {
        // Init color pairs
        for (int i = 0; i < NUM_GAME_OBJECTS; i++)
        {
            init_pair(i + 1, game_objects_init[i].color, COLOR_BLACK);
            game_objects_init[i].sprite |= COLOR_PAIR(i + 1);
        }
        init_pair(NUM_GAME_OBJECTS + 2, DEF_COLOR, BGR_COLOR);
        init_pair(NUM_GAME_OBJECTS + 3, COLOR_BLUE, BGR_COLOR);
        for (int i = 0; i < n_maze_wall_elements; i++)
        {
            maze_wall_elements[i] |= DEF_COLOR_PAIR;
        }
        maze_empty_element |= DEF_COLOR_PAIR;
        maze_pellet_element |= DEF_COLOR_PAIR;
        maze_powerup_element |= DEF_COLOR_PAIR;
    }
    for (int i = 0; i < NUM_GAME_OBJECTS; i++)
    {
        game_objects[i] = game_objects_init[i];
    }
    n_pellets = init_maze_buffer(maze_buffer, 0);
}

void load_new_maze(MazeElement *maze_buffer)
{
    current_maze_index += 1;
    if (current_maze_index == n_mazes) current_maze_index = 0;
    n_pellets = init_maze_buffer(maze_buffer, current_maze_index);
    for (int i = 0; i < NUM_GAME_OBJECTS; i++)
    {
        game_objects[i] = game_objects_init[i];
    }
}

int main(int argc, char **argv)
{
    srand((unsigned)time(NULL));

    WINDOW *game_window = set_up_window();
    // Mutable copy of maze. Init with color stuff
    MazeElement *maze_buffer = malloc(sizeof(MazeElement) * MAZE_HEIGHT * MAZE_WIDTH);
    reset_game_state(maze_buffer);

    // Core game loop
    while (1)
    {
        current_input = get_input(game_window);
        if ((current_input | 0x20) == 'q')
        {
            break;
        }
        switch (game_state)
        {
            case GS_GAME_WON:
                gamewin_countdown--;
                if (gamewin_countdown == 0)
                {
                    load_new_maze(maze_buffer);
                    game_state = GS_NEW_GAME;
                    break;
                }
                clear();
                if (gamewin_countdown % 2 == 1)
                {
                    render_buffer(game_window, maze_buffer);
                }
	            mvwprintw(stdscr, (MAZE_HEIGHT / 2) - 1, (MAZE_WIDTH / 2) - 4, "ALL CLEAR");
                mvwprintw(stdscr, MAZE_HEIGHT, 0, "Score: %d   | Lives: %d", score, lives);
                refresh();
                usleep(tick_time);
                break;
            case GS_PLAY:
                if ((current_input | 0x20) == 'p' || current_input == ' ')
                {
                    game_state = GS_PAUSE;
                    clear_input_buffer();
                    break;
                }
                for (int i = 0; i < NUM_GAME_OBJECTS; i++)
                {
                    process_game_object(game_objects + i, maze_buffer, i);
                    struct GameObject *g = is_player_on_ghost();
                    if (powerup_timer > 0) // check if player eat ghost
                    {
                        if (i == 0) // player
                        {
                            powerup_timer--;
                            if (powerup_timer == 0) end_powerup();
                        }
                        if (g != NULL) kill_ghost(g);
                    }
                    else if (g != NULL && player->ticks_til_spawn == 0) // player dies
                    {
                        lives--;
                        if (lives == 0)
                        {
                            game_state = GS_GAMEOVER;
                            break;
                        }
                        player->x = game_objects_init[0].x;
                        player->y = game_objects_init[0].y;
                        player->ticks_til_spawn = 10;
                        break;
                    }
                }
                if (n_pellets == 0)
                {
                    gamewin_countdown = 10;
                    game_state = GS_GAME_WON;
                }
                clear();
                render_buffer(game_window, maze_buffer);
                printw("Score: %d   | Lives: %d | Pellets Remaining: %d", score, lives, n_pellets);
                refresh();
                usleep(tick_time);
                break;
            case GS_PAUSE:
                if ((current_input | 0x20) == 'p' || current_input == ' ')
                {
                    game_state = GS_PLAY;
                    clear_input_buffer();
                }
	            mvwprintw(stdscr, (MAZE_HEIGHT / 2) - 1, (MAZE_WIDTH / 2) - 2, "PAUSE");
                usleep(tick_time);
                break;
            case GS_GAMEOVER:
                clear();
                if (gameover_countdown-- % 2 == 1)
                {
                    render_buffer(game_window, maze_buffer);
                }
                else if (gameover_countdown <= 0)
                {
                    reset_game_state(maze_buffer);
                }
	            mvwprintw(stdscr, (MAZE_HEIGHT / 2) - 1, (MAZE_WIDTH / 2) - 4, "GAME OVER");
                refresh();
                usleep(tick_time);
                break;
            case GS_NEW_GAME:
                if (newgame_countdown == 0)
                {
                    newgame_countdown = 3;
                    game_state = GS_PLAY;
                }
                clear();
                render_buffer(game_window, maze_buffer);
	            mvwprintw(stdscr, (MAZE_HEIGHT / 2) - 1, (MAZE_WIDTH / 2), "%d", newgame_countdown--);
                usleep(tick_time * 4);
                refresh();
                break;
        }
    }

    free(maze_buffer);
    endwin();

    return 0;
}

WINDOW *set_up_window(void)
{
    initscr();             // init ncurses window
    noecho();              // stop inputs from appearing in the terminal
    cbreak();              // disable line buffering, so getch can read inputs without \n being pressed
    nodelay(stdscr, TRUE); // program does not pause for input at getch calls.
    curs_set(0);           // make cursor invisible.
    colors_enabled = has_colors();
    if (colors_enabled)
    {
        start_color();
        init_color(COLOR_BLACK, 0, 0, 0);
    }
    return stdscr;
}

void render_buffer(WINDOW *window, MazeElement *buffer)
{
    for (int y = 0; y < MAZE_HEIGHT; y++)
    {
        for (int x = 0; x < MAZE_WIDTH; x++)
        {
            MazeElement e = get_element_at(buffer, x, y);
            waddch(window, e);
        }
        addch('\n');
    }
}

unsigned int init_maze_buffer(MazeElement *maze_buffer, int maze_index)
{
    n_pellets = 0;
    const char *maze = mazes[maze_index];
    for (int i = 0; i < MAZE_WIDTH * MAZE_HEIGHT; i++)
    {
        MazeElement m = maze[i];
        if (m == (maze_empty_element & A_CHARTEXT))
        {
            maze_buffer[i] = maze_empty_element;
        }
        else if (m == (maze_pellet_element & A_CHARTEXT))
        {
            maze_buffer[i] = maze_pellet_element;
            n_pellets++;
        }
        else if (m == (maze_powerup_element & A_CHARTEXT))
        {
            maze_buffer[i] = maze_powerup_element;
            n_pellets++;
        }
        else 
        {
            for (int j = 0; j < n_maze_wall_elements; j++)
            {
                if ((maze_wall_elements[j] & A_CHARTEXT) == m)
                {
                    maze_buffer[i] = maze_wall_elements[j];
                    break;
                }
            }
        }
    }
    return n_pellets;
}

void process_game_object(struct GameObject *game_object, MazeElement *maze, int obj_index)
{
    // handle not yet spawned
    if (game_object->ticks_til_spawn > 0)
    {
        game_object->ticks_til_spawn--;
        if (obj_index == 0) game_object->current_direction = get_input_direction();
        if (game_object->ticks_til_spawn <= 15)
        {
            MazeElement sprt = game_object->ticks_til_spawn % 2 == 1 ? game_object->sprite : maze_empty_element;
            int y = game_object->type == GOT_PLAYER ? (MAZE_HEIGHT / 2) + 1 : (MAZE_HEIGHT / 2) - 1;
            set_element_at(maze, sprt, (MAZE_WIDTH / 2), y);
            return;
        }
        return;
    }

    // handle turning if turns are available
    char turnable_dirs = get_turnable_directions(game_object, maze);
    if (turnable_dirs)
    {
        enum Direction dir;
        switch (game_object->type)
        {
            case GOT_PLAYER:
                dir = get_input_direction();
                if (dir & turnable_dirs) {
                    game_object->current_direction = dir;
                }
                break;
            case GOT_GHOST:
                dir = ghost_choose_from_available_dirs(game_object, turnable_dirs);
                game_object->current_direction = dir;
                break;
        }
    }

    if (game_object->is_on_pellet)
    {
        set_element_at(maze, game_object->is_on_pellet, game_object->x, game_object->y);
        game_object->is_on_pellet = 0;
        // Need to propogate this to higher objects in case of overlap
        for (int i = obj_index + 1; i < NUM_GAME_OBJECTS; i++)
        {
            struct GameObject *go = game_objects + i;
            if (go->x == game_object->x && go->y == game_object->y)
            {
                go->is_on_pellet = get_element_at(maze, game_object->x, game_object->y);
            }
        }
    }
    else
    {
        set_element_at(maze, maze_empty_element, game_object->x, game_object->y);
    }
    switch (game_object->current_direction)
    {
        case D_UP:
            if (is_wall_element_pos(maze, game_object->x, game_object->y - 1))
                break;
            game_object->y -= 1;
            break;
        case D_DOWN:
            if (is_wall_element_pos(maze, game_object->x, game_object->y + 1))
                break;
            game_object->y += 1;
            break;
        case D_LEFT:
            if (is_wall_element_pos(maze, game_object->x - 1, game_object->y))
                break;
            game_object->x -= 1;
            break;
        case D_RIGHT:
            if (is_wall_element_pos(maze, game_object->x + 1, game_object->y))
                break;
            game_object->x += 1;
            break;
        default:
            break;
    }
    // Check for teleporters
    if (game_object->x <= 0)
    {
        game_object->x = MAZE_WIDTH - 1;
    }
    else if (game_object->x >= MAZE_WIDTH - 1)
    {
        game_object->x = 0;
    }
    // do score/pellets under ghosts
    MazeElement el = get_element_at(maze, game_object->x, game_object->y);
    if (el == maze_pellet_element || el == maze_powerup_element)
    {
        switch (game_object->type)
        {
            case GOT_PLAYER:
                if (el == maze_powerup_element)
                {
                    start_powerup();
                }
                score++;
                n_pellets--;
                break;
            default:
                game_object->is_on_pellet = el;
        }
    }
    set_element_at(maze, game_object->sprite, game_object->x, game_object->y);
}

void start_powerup(void)
{
    powerup_timer += 40;
    // reverse ghosts
    for (int i = 1; i < NUM_GAME_OBJECTS; i++)
    {
        struct GameObject *go = game_objects + i;
        if (go->type == GOT_GHOST)
        {
            go->current_direction = get_opposite_direction(go->current_direction);
            go->sprite = (go->sprite & A_CHARTEXT) | EDIBLE_GHOST_COLOR_PAIR;
        }
    }
}

void end_powerup(void)
{
    for (int i = 1; i < NUM_GAME_OBJECTS; i++)
    {
        struct GameObject *go = game_objects + i;
        if (go->type == GOT_GHOST)
        {
            go->sprite = (go->sprite & A_CHARTEXT) | COLOR_PAIR(i + 1);
        }
    }

}

void kill_ghost(struct GameObject *ghost)
{
    ghost->x = GHOST_INIT_X;
    ghost->y = GHOST_INIT_Y;
    ghost->ticks_til_spawn = 30;
    ghost->current_direction = D_NONE;
}

// Choose a good direction for ghosts based on available dirs
enum Direction ghost_choose_from_available_dirs(struct GameObject *ghost, char available_dirs)
{
    // find available directions so we can skip searching if only 1
    enum Direction directions[4] = { 0, 0, 0, 0 };
    int n_avail_dirs = 0;
    for (int i = 1; i <= 0b1000; i <<= 1)
    {
        if (available_dirs & i)
        {
            directions[n_avail_dirs] = i;
            n_avail_dirs++;
        }
    }
    if (n_avail_dirs == 1) return directions[0];

    // check if we should just make a random choice
    if (rand() % ghost->r_factor == 0 || player->ticks_til_spawn > 0 || powerup_timer > 0)
    {
        return directions[rand() % n_avail_dirs];
    }

    // find target x/y
    int target_x = player->x;
    int target_y = player->y;
    if (ghost->player_target_adjustment != 0)
    {
        switch (player->current_direction)
        {
            case D_UP:
                target_y -= ghost->player_target_adjustment;
                break;
            case D_DOWN:
                target_y += ghost->player_target_adjustment;
                break;
            case D_LEFT:
                target_x -= ghost->player_target_adjustment;
                break;
            case D_RIGHT:
                target_x += ghost->player_target_adjustment;
                break;
            default: break;
        }
    }

    // basic pathfinding, basically go whichever dir is closest to target, else random
    int dif_x = target_x - ghost->x;
    int dif_y = target_y - ghost->y;
    char r_dirs = available_dirs;
    // don't consider options in the opposite direction from the target
    if (dif_x < 0) r_dirs &= ~D_RIGHT;
    if (dif_x > 0) r_dirs &= ~D_LEFT;
    if (dif_y > 0) r_dirs &= ~D_UP;
    if (dif_y < 0) r_dirs &= ~D_DOWN;
    if (abs(dif_x) > abs(dif_y))
    {
        if (dif_x > 0 && (r_dirs & D_RIGHT)) return D_RIGHT;
        if (dif_x < 0 && (r_dirs & D_LEFT)) return D_LEFT;
    }
    if (dif_y > 0 && (r_dirs & D_DOWN)) return D_DOWN;
    if (dif_y < 0 && (r_dirs & D_UP)) return D_UP;
    return directions[rand() % n_avail_dirs];
}

struct GameObject* is_player_on_ghost(void)
{
    for (int i = 1; i < NUM_GAME_OBJECTS; i++)
    {
        if (player->x == game_objects[i].x
            && player->y == game_objects[i].y
            && game_objects[i].ticks_til_spawn == 0)
        {
            return game_objects + i;
        }
    }
    return NULL;
}

char get_turnable_directions(struct GameObject *game_object, MazeElement *maze)
{
    unsigned dirs = get_available_directions(game_object, maze);

    // no available dirs
    if (dirs == 0)
        return dirs;

    const enum Direction curdir = game_object->current_direction;
    const enum Direction opdir = get_opposite_direction(curdir);

    // on a straight line or can only go straight
    if (dirs == (curdir | opdir) || dirs == curdir)
    {
        return 0;
    }

    return (dirs & ~opdir);
}

// Return bitmap of available directions to turn at node.
unsigned get_available_directions(struct GameObject *game_object, MazeElement *maze)
{
    unsigned available_directions = 0;
    bool above = is_wall_element_pos(maze, game_object->x, game_object->y - 1);
    bool below = is_wall_element_pos(maze, game_object->x, game_object->y + 1);
    bool left = is_wall_element_pos(maze, game_object->x - 1, game_object->y);
    bool right = is_wall_element_pos(maze, game_object->x + 1, game_object->y);

    if (!above)
        available_directions |= D_UP;
    if (!below)
        available_directions |= D_DOWN;
    if (!left)
        available_directions |= D_LEFT;
    if (!right)
        available_directions |= D_RIGHT;
    return available_directions;
}

enum Direction get_opposite_direction(enum Direction d)
{
    if (d == D_DOWN)
        return D_UP;
    if (d == D_UP)
        return D_DOWN;
    if (d == D_LEFT)
        return D_RIGHT;
    if (d == D_RIGHT)
        return D_LEFT;
    return D_NONE;
}

bool is_wall_element_pos(MazeElement *maze, int x, int y)
{
    return is_wall_element(get_element_at(maze, x, y));
}

bool is_wall_element(MazeElement element)
{
    for (int i = 0; i < n_maze_wall_elements; i++)
    {
        if ((element & A_CHARTEXT) == (maze_wall_elements[i] & A_CHARTEXT))
        {
            return true;
        }
    }
    return false;
}

void set_element_at(MazeElement *maze, MazeElement val, int x, int y)
{
    maze[y * MAZE_WIDTH + x] = val;
}

MazeElement get_element_at(MazeElement *maze, int x, int y
{
    return maze[y * MAZE_WIDTH + x];
}

enum Direction get_input_direction(void)
{
    // to upper
    switch (current_input | 0x20)
    {
    case 'w':
        return D_UP;
    case 'a':
        return D_LEFT;
    case 's':
        return D_DOWN;
    case 'd':
        return D_RIGHT;
    default:
        return D_NONE;
    }
}

// returns 0 if no input
int current_input_buffer_ct = 0;
int get_input(WINDOW *window)
{
    int c = ERR;
    int realCur = 0;
    while ((c = wgetch(window)) != ERR)
    {
        realCur = c;
    }
    // hold inputs for a bit due to os pausing after 1 keypress
    if (realCur == 0)
    {
        current_input_buffer_ct++;
        if (current_input_buffer_ct > 8) {
            current_input = 0;
            current_input_buffer_ct = 0;
        }
    }
    if (realCur) return realCur;
    return current_input;
}

void clear_input_buffer(void)
{
    current_input = 0;
    current_input_buffer_ct = 0;
}
