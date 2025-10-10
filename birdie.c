#include <SDL3/SDL.h>


static SDL_Window* window = NULL;
static SDL_Renderer* renderer = NULL;
static SDL_Texture* texture_background = NULL;
static SDL_Texture* texture_block = NULL;
static SDL_Texture* texture_player = NULL;
static SDL_Texture* texture_pause = NULL;

//Window Parameters
#define WINDOW_WIDTH 800
#define WINDOW_HEIGHT 600

#define g_const (9.81f * 700.0f * 2)

//Player's data
#define PLAYER_SIZE 50
#define PLAYER_ACCELERATION (g_const * 1.25f)
#define PLAYER_CLIMB_TIME 1
#define CENTER_PLAYER_X ((WINDOW_WIDTH - PLAYER_SIZE)/2)
#define CENTER_PLAYER_Y ((WINDOW_HEIGHT - PLAYER_SIZE)/2)

//Blocks' data
#define BLOCK_SPEED (80 * 2)
#define BLOCK_WIDTH 100
#define BLOCK_HEIGHT 50
#define HORISONTAL_DISTANCE_BETWEEN_BLOCKS (WINDOW_WIDTH/3)
#define VERTICAL_DISTANCE_BETWEEN_BLOCKS 150
#define NUM_BLOCKS (2*(int)(2 + (int)((WINDOW_WIDTH + HORISONTAL_DISTANCE_BETWEEN_BLOCKS)/(HORISONTAL_DISTANCE_BETWEEN_BLOCKS + BLOCK_WIDTH))))
#define scaled_block_height(random) (BLOCK_HEIGHT + random * (WINDOW_HEIGHT - 2 * BLOCK_HEIGHT - HORISONTAL_DISTANCE_BETWEEN_BLOCKS))

//Clouds' data
#define CLOUD_W 200
#define CLOUD_H 150
#define CLOUD_DIST 100
#define CLOUD_SPEED 20
#define LOWEST_POINT 50
#define NUM_CLOUDS (2*(int)(2 + (int)((WINDOW_WIDTH + CLOUD_DIST)/(CLOUD_DIST + CLOUD_W))))
#define NUM_CLOUD_TEXTURES 3

typedef enum{
    running, lost, start, paused, newstart
} STATUS;

typedef enum {
    falling, climbing
} ACTION;

//Signals
static enum STATUS programm_state = start;
static enum STATUS player_action = falling;

//Timers
static Uint64 last_time = 0;
static Uint64 now = 0;
static float elapsed = 0;
static Uint64 start_climb = 0;


static int screen_color[3] = { 15, 79, 119 };
static SDL_FRect blocks[NUM_BLOCKS];
static SDL_FRect clouds[NUM_CLOUDS];
static SDL_Texture* texture_clouds[NUM_CLOUD_TEXTURES];
static int score = 0;
static float path_done = 0.0f;
static int n = 1;



//Initialising
enum SDL_AppResult initVWR() {
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_Log("Couldn't initialize SDL: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    if (!SDL_CreateWindowAndRenderer("Birdie", WINDOW_WIDTH, WINDOW_HEIGHT, 0, &window, &renderer)) {
        SDL_Log("Couldn't create window/renderer: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }
    return SDL_APP_CONTINUE;
}

enum SDL_AppResult loadT(char* file_name, SDL_Texture** texture) {
    char* bmp_file_full_path = NULL;
    SDL_asprintf(&bmp_file_full_path, "%s%s", SDL_GetBasePath(), file_name);

    SDL_Surface* surface = SDL_LoadBMP(bmp_file_full_path);

    if (!surface) {
        SDL_Log("Couldn't load bitmap: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    SDL_free(bmp_file_full_path);

    *texture = SDL_CreateTextureFromSurface(renderer, surface);
    if (!*texture) {
        SDL_Log("Couldn't create static texture: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    SDL_DestroySurface(surface);

    return SDL_APP_CONTINUE;
}

//Rendering
void render_running(SDL_FRect* player) {
    // Clear screen
    SDL_SetRenderDrawColor(renderer, screen_color[0], screen_color[1], screen_color[2], 255);
    SDL_SetRenderScale(renderer, 1.0f, 1.0f);
    SDL_RenderClear(renderer);
    //SDL_RenderTexture(renderer, texture_background, NULL, NULL); //if texture is given

    //Draw clouds
    for (int i = 0; i < NUM_CLOUDS; i++) {
        SDL_RenderTexture(renderer, texture_clouds[i % NUM_CLOUD_TEXTURES], NULL, &clouds[i]);
    }

    /* If texture_block is given
    //Draw blocks
    for (int i = 0; i < NUM_BLOCKS; i++) {
        SDL_RenderTexture(renderer, texture_block, NULL, &blocks[i]);
    }
    */

    //If no texture_block is given
    SDL_SetRenderDrawColor(renderer, 255, 188, 45, 255);
    SDL_RenderFillRects(renderer, blocks, NUM_BLOCKS);

    // Draw player
    SDL_RenderTexture(renderer, texture_player, NULL, player);

    //Draw Score
    char* score_pointer = NULL;
    SDL_asprintf(&score_pointer, "Score: %d", score);
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, SDL_ALPHA_OPAQUE);
    SDL_SetRenderScale(renderer, 3.0f, 3.0f);
    SDL_RenderDebugText(renderer, 0, 0, score_pointer);
    SDL_free(score_pointer);
}

void render_start(SDL_FRect* player) {
    // Clear screen
    SDL_SetRenderDrawColor(renderer, screen_color[0], screen_color[1], screen_color[2], 255);
    SDL_RenderClear(renderer);
    //SDL_RenderTexture(renderer, texture_background, NULL, NULL); //if texture is given

    //Show game name
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, SDL_ALPHA_OPAQUE);
    SDL_SetRenderScale(renderer, 4.0f, 4.0f);
    SDL_RenderDebugText(renderer, 100, 100, "BIRDIEBEE");

    //Show description
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, SDL_ALPHA_OPAQUE);
    SDL_SetRenderScale(renderer, 3.0f, 3.0f);
    SDL_RenderDebugText(renderer, 150, 150, "weee we we");

    // Draw player
    SDL_SetRenderScale(renderer, 1.0f, 1.0f);
    SDL_RenderTexture(renderer, texture_player, NULL, player);

    //Draw clouds
    for (int i = 0; i < NUM_CLOUDS; i++) {
        SDL_RenderTexture(renderer, texture_clouds[i%NUM_CLOUD_TEXTURES], NULL, &clouds[i]);
    }    

    // Present renderer
    SDL_RenderPresent(renderer);
}

//Ending
void show_lost_game(SDL_FRect* player) {
    //Show "Oops!" text
    SDL_SetRenderScale(renderer, 1.0f, 1.0f);
    render_running(player);

    SDL_SetRenderDrawColor(renderer, 255, 255, 255, SDL_ALPHA_OPAQUE);
    SDL_SetRenderScale(renderer, 4.0f, 4.0f);
    SDL_RenderDebugText(renderer, 70, 65, "Oops!");

    // Present renderer
    SDL_RenderPresent(renderer);

    SDL_Delay(1000);

    SDL_FRect slide_block = { 0, 0, 1, WINDOW_HEIGHT };

    while (slide_block.w < WINDOW_WIDTH + 10) {
        SDL_SetRenderScale(renderer, 1.0f, 1.0f);
        render_running(player);

        SDL_SetRenderDrawColor(renderer, 255, 255, 255, SDL_ALPHA_OPAQUE);
        SDL_SetRenderScale(renderer, 4.0f, 4.0f);
        SDL_RenderDebugText(renderer, 70, 65, "Oops!");

        SDL_SetRenderDrawColor(renderer, screen_color[0], screen_color[1], screen_color[2], 255);
        SDL_SetRenderScale(renderer, 1.0f, 1.0f);
        SDL_RenderFillRect(renderer, &slide_block);

        SDL_RenderPresent(renderer);
        SDL_Delay(16);
        slide_block.w += 10;

    } 
    // Clear screen
    SDL_SetRenderDrawColor(renderer, screen_color[0], screen_color[1], screen_color[2], 255);
    SDL_RenderClear(renderer);
}

void end_the_game() {
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    if (texture_block != NULL) {
        SDL_DestroyTexture(texture_block);
        texture_block = NULL;
    }

        if (texture_player != NULL) {
            SDL_DestroyTexture(texture_player);
            texture_player = NULL;
        }

        if (texture_background != NULL) {
            SDL_DestroyTexture(texture_background);
            texture_background = NULL;
        }

        if (texture_pause != NULL) {
            SDL_DestroyTexture(texture_pause);
            texture_pause = NULL;
        }
        for (int i = 0; i < NUM_CLOUD_TEXTURES; i++) {
            if (texture_clouds[i] != NULL) {
                SDL_DestroyTexture(texture_clouds[i]);
                texture_clouds[i] = NULL;
            }
        }

        SDL_Quit();
    }

//Creating FRect for textures
SDL_FRect createFRect(float x, float y, float w, float h) {
    SDL_FRect frect = {x, y, w, h};
    return frect;
}

//Player Action
void player_climbing(SDL_FRect* rect) {
    if (rect->y - PLAYER_ACCELERATION * elapsed * elapsed / 2 <= 0) rect->y = 0;
    else rect->y -= PLAYER_ACCELERATION * elapsed * elapsed / 2;
}

void pressed_key_case(SDL_Keycode keyPressed, SDL_FRect* rect) {
    switch (keyPressed) {
    case SDLK_SPACE:
        if (programm_state == (enum STATUS)running) {
            player_climbing(rect);
            player_action = (enum ACTION)climbing;
            start_climb = now;
        }
        break;
    case SDLK_E:
        if (programm_state == (enum STATUS)paused) programm_state = (enum STATUS)running;
        else programm_state = (enum STATUS)paused;
        break;
    }
}

void fall(SDL_FRect* rect) {
    if (rect->y + g_const * elapsed * elapsed / 2 >= WINDOW_HEIGHT - PLAYER_SIZE) {
        rect->y = WINDOW_HEIGHT - PLAYER_SIZE;
        programm_state = (enum STATUS)lost;
    }
    else rect->y += g_const * elapsed * elapsed / 2;
}

void check_for_collision(SDL_FRect* player) {
    for (int i = 0; i < NUM_BLOCKS - 1; i = i + 2) {
        if ((player->x >= blocks[i].x - PLAYER_SIZE) && (player->x <= blocks[i].x + BLOCK_WIDTH)) {
            if (player->y <= blocks[i + 1].h || player->y + PLAYER_SIZE >= blocks[i].y) {
                programm_state = (enum STATUS)lost;
                break;
            }
        }
    }
}

//Blocks' creation and action
void create_blocks() {
    int j = 0;
    for (int i = 0; i < NUM_BLOCKS - 1; i = i + 2) {
        float scale = SDL_randf();
        blocks[i] = createFRect(WINDOW_WIDTH + HORISONTAL_DISTANCE_BETWEEN_BLOCKS * j, WINDOW_HEIGHT - scaled_block_height(scale), BLOCK_WIDTH, scaled_block_height(scale));
        blocks[i + 1] = createFRect(WINDOW_WIDTH + HORISONTAL_DISTANCE_BETWEEN_BLOCKS * j, 0, BLOCK_WIDTH, WINDOW_HEIGHT - blocks[i].h - VERTICAL_DISTANCE_BETWEEN_BLOCKS);
        j++;
    }
}

void move_blocks() {
    for (int i = 0; i < NUM_BLOCKS - 1; i = i + 2) {
        if ((blocks[i].x - BLOCK_SPEED * elapsed <= -1 * BLOCK_WIDTH) && (WINDOW_WIDTH - blocks[NUM_BLOCKS - 1].x >= HORISONTAL_DISTANCE_BETWEEN_BLOCKS)) {
            //place them at the end of the queue
            blocks[i].x = blocks[(i + NUM_BLOCKS - 2) % NUM_BLOCKS].x + HORISONTAL_DISTANCE_BETWEEN_BLOCKS;
            blocks[i + 1].x = blocks[(i + NUM_BLOCKS - 2) % NUM_BLOCKS].x + HORISONTAL_DISTANCE_BETWEEN_BLOCKS;
            //rescale their height
            float scale = SDL_randf();
            blocks[i].y = WINDOW_HEIGHT - scaled_block_height(scale);
            blocks[i].h = scaled_block_height(scale);
            blocks[i + 1].h = WINDOW_HEIGHT - blocks[i].h - VERTICAL_DISTANCE_BETWEEN_BLOCKS;
        }
        else {
            blocks[i].x -= BLOCK_SPEED * elapsed;
            blocks[i + 1].x -= BLOCK_SPEED * elapsed;

        }
    }
}

//Clouds' creation and action
void create_clouds() {
    int j = 0;
    for (int i = 0; i < NUM_CLOUDS; i++) {
        float scale = SDL_randf();
        clouds[i] = createFRect(j * (CLOUD_W + CLOUD_DIST), LOWEST_POINT * scale, CLOUD_W, CLOUD_H);
        j++;
    }
}

void move_clouds() {
    for (int i = 0; i < NUM_CLOUDS; i++) {
        if ((clouds[i].x - CLOUD_SPEED * elapsed <= -1 * CLOUD_W) && (WINDOW_WIDTH - clouds[NUM_CLOUDS - 1].x >= CLOUD_DIST)) {
            //place it at the end of the queue
            clouds[i].x = clouds[(i + NUM_CLOUDS - 1) % NUM_CLOUDS].x + CLOUD_DIST;

            //rescale its y
            float scale = SDL_randf();
            clouds[i].y = LOWEST_POINT * scale;
        }
        else {
            clouds[i].x -= CLOUD_SPEED * elapsed;
        }
    }
}

//Score
void score_update() {
    path_done += BLOCK_SPEED * elapsed;
        if (score == 0 && path_done >= CENTER_PLAYER_X + PLAYER_SIZE/2 + BLOCK_WIDTH) {
            score = 1;
        }
        else if (path_done >= CENTER_PLAYER_X + PLAYER_SIZE / 2 + BLOCK_WIDTH + HORISONTAL_DISTANCE_BETWEEN_BLOCKS * n) {
            score += 1;
            n += 1;
        }
}


//Cleaning before starting the game again in the same Run
void clean_start(SDL_FRect* player) {
    if (programm_state == (enum STATUS)newstart) {
        player->x = CENTER_PLAYER_X;
        player->y = CENTER_PLAYER_Y;
        create_blocks();
        create_clouds();
        programm_state = (enum STATUS)start;
        score = 0;
        path_done = 0.0f;
        n = 1;
        last_time = SDL_GetTicks();
    }
}


//Main Function
int main() {

    //Initialising Video, creating Window and Renderer
    initVWR();

    //Loading Files to surface and surface to textures
    //loadT("background.bmp", &texture_background); //loading texture_background
    loadT("bee.bmp", &texture_player); //loading texture_player
    loadT("button_pause.bmp", &texture_pause); //loading texture_pause
    /* If texture_block is given
    loadT("yellow_block.bmp", &texture_block); //loading texture_block
    */
    loadT("cloud1.bmp", &texture_clouds[0]); //loading texture_cloud 1
    loadT("cloud2.bmp", &texture_clouds[1]); //loading texture_cloud 2
    loadT("cloud3.bmp", &texture_clouds[2]); //loading texture_cloud 3


    //Creating rectangulars for textures
    SDL_FRect pause_button = createFRect((WINDOW_WIDTH - BLOCK_WIDTH)/2, (WINDOW_HEIGHT - BLOCK_HEIGHT) / 2, BLOCK_WIDTH, BLOCK_HEIGHT);
    SDL_FRect player = createFRect(CENTER_PLAYER_X, CENTER_PLAYER_Y, PLAYER_SIZE, PLAYER_SIZE);   
    create_blocks();
    create_clouds();

    //Start screen
    SDL_Event event;

    start:
    
    clean_start(&player);

    while (programm_state == (enum STATUS)start) {
        now = SDL_GetTicks();
        elapsed = ((float)(now - last_time)) / 1000.0f;
        while (SDL_PollEvent(&event)) {

            if (event.type == SDL_EVENT_QUIT) {
                goto end;
            }
            else if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_SPACE) {
                programm_state = (enum STATUS)running;
            }
        }
        render_start(&player);
        move_clouds();
        last_time = now;
        SDL_Delay(16);
    }

    //Game running

    while (programm_state == (enum STATUS)running || programm_state == (enum STATUS)paused) {
        // Event handling
        now = SDL_GetTicks();
        elapsed = ((float)(now - last_time)) / 1000.0f;
        while (SDL_PollEvent(&event)) {
            
            if (event.type == SDL_EVENT_QUIT) {
                goto end;
            }
            else if (event.type == SDL_EVENT_KEY_DOWN) {
                pressed_key_case(event.key.key, &player);
                if (programm_state == (enum STATUS)paused) {
                    SDL_RenderTexture(renderer, texture_pause, NULL, &pause_button);
                    SDL_RenderPresent(renderer);
                }
            }
        }        
        if (programm_state == (enum STATUS)running) {
            move_blocks();
            move_clouds();

            if (player_action == (enum ACTION)climbing && ((float)(now - start_climb)) / 1000.0f > 0.3f) {
                player_action = (enum ACTION)falling;
            }

            else if (player_action == (enum ACTION)falling) {
                fall(&player);
            }

            else {
                player_climbing(&player);
            }
            render_running(&player);
            // Present renderer
            SDL_RenderPresent(renderer);
        }

        check_for_collision(&player);
        score_update();
        last_time = now;

        SDL_Delay(16); // ~60 FPS
    }

    //Case: lost
    if (programm_state == (enum STATUS)lost) {
                show_lost_game(&player);
                programm_state = (enum STATUS)newstart;
                goto start;
    }

    end:
    //Case: end
    end_the_game();
    return 0;
}
