#include "raylib.h"

const int Block_cells[7][8] = {
    {0, 0, 1, 0, 2, 0, 3, 0},
    {0, 0, 0, 1, 1, 1, 2, 1},
    {2, 0, 0, 1, 1, 1, 2, 1},
    {0, 0, 1, 0, 0, 1, 1, 1},
    {1, 0, 2, 0, 0, 1, 1, 1},
    {1, 0, 0, 1, 1, 1, 2, 1},
    {0, 0, 1, 0, 1, 1, 2, 1}
};

const int Block_cell_counts[7] = {4, 4, 4, 4, 4, 4, 4};
const int Block_widths[7] = {4, 3, 3, 2, 3, 3, 3};
const int Block_heights[7] = {1, 2, 2, 2, 2, 2, 2};

int Collision_block_x = 0;
int Collision_block_y = 0;
int Collision_block_width = 0;
int Collision_block_height = 0;

typedef struct Clear_rows_result {
    int Rows_cleared;
    int Character_active;
} Clear_rows_result;

// func declarations
int Can_place_block(int [20][10], int [5][2], int, int, int); 
void Place_block(int [20][10], int [5][2], int, int, int, int);
Clear_rows_result Clear_full_rows(int [20][10], Rectangle Hitbox, int Grid_x, int Grid_y, int Cell_size, int Character_active);
Texture2D LoadSprite(const char relativePath[]);
void DrawBlockTexture(Texture2D Texture, Rectangle Destination);
int Check_grid_collision(Rectangle, int [20][10], int, int, int);

int main() {
    const int Window_width = 800;
    const int Window_height = 900;

    InitWindow(Window_width, Window_height, "Modified Tetris");
    SetTargetFPS(60);
    InitAudioDevice();

    Music Background_music = {0};
    int Background_music_valid = 0;
    int Background_music_started = 0;
    if (IsAudioDeviceReady()) {
        Background_music = LoadMusicStream(TextFormat(
            "%s%s",
            GetApplicationDirectory(),
            "music/Morunas - Autumn Days (Official Video).mp3"
        ));
        Background_music_valid = IsMusicValid(Background_music);
        if (Background_music_valid) {
            Background_music.looping = true;
        }
        else {
            TraceLog(LOG_ERROR, "Unable to load gameplay music.");
        }
    }
    else {
        TraceLog(LOG_ERROR, "Unable to initialize audio device.");
    }

    //Sprite implementation
    Texture2D Character = LoadSprite("sprites/cs11_cv2.3f.png");
    Texture2D Dash_Character = LoadSprite("sprites/cs11_fcdv3.png");
    Texture2D Back_Ground = LoadSprite("sprites/cs11_bgv3.png");
    Texture2D Block_textures[3] = {
        LoadSprite("sprites/cs11_blckt2.png"),
        LoadSprite("sprites/cs11_blckt3.png"),
        LoadSprite("sprites/cs11_blckt4.png")
    };
    // background animation setup
    int totalFrames = 3;
    float frameWidth = Back_Ground.width / totalFrames;
    int currentFrame = 0;
    float frameTimer = 0.0f;
    float frameSpeed = 0.2f;

    // animation setup
    const int Frame_size = 50;
    const int Character_frame_count = 16;
    float Animation_time = 0.0f;
    int Character_frame = 0;
    int Facing_right = 1;
    
    //dash animation setup
    const int Dash_frame_count = 9;
    const float Dash_frame_speed = 0.040f; // 45 ms per frame
    const float Dash_duration = Dash_frame_count * Dash_frame_speed; // 0.45s total

    int Is_dashing = 0;
    float Dash_timer = 0.0f;
    float Dash_start_x = 0.0f;
    float Dash_target_x = 0.0f;
    int Dash_frame = 0;

    //Grid implementation
    const int Rows = 20;
    const int Columns = 10;
    const int Cell_size = 40;
    const float Cell_scale = Cell_size / 40.0f;
    const float Character_draw_scale = 1.7f;
    const float Character_draw_height = Cell_size * Character_draw_scale;


    // Full-cell draw scaling (should prevent dash clipping)
    const float Sprite_scale = Character_draw_height / 26.0f;
    const float Scaled_frame_size = Frame_size * Sprite_scale;
    const float Character_bottom_padding = 4.0f * Sprite_scale;
    const float Dash_bottom_padding = 5.0f * Sprite_scale;

    const int Grid_x = (Window_width - Columns * Cell_size) / 2;
    const int Grid_y = (Window_height - Rows * Cell_size) / 2;

    int Grid[20][10] = {0};

    int Falling_piece = GetRandomValue(0, 6);
    int Next_piece = GetRandomValue(0, 6);
    int Falling_texture = GetRandomValue(0, 2);
    int Next_texture = GetRandomValue(0, 2);
    
    int Rotation_size = (Falling_piece == 0) ? 4 : 3;

    int Falling_x = (Columns - Rotation_size) / 2;
    int Falling_y = 0;
    
    // Coordinates of the currently falling block. (change when it rotates)
    int Active_cells[5][2] = {0};
    int Rotation_phase = 0;

    int Offset_x = (Falling_piece == 3) ? 1 : 0;
    int Offset_y = (Falling_piece == 0) ? 1 : 0;

    for (int Cell = 0; Cell < Block_cell_counts[Falling_piece]; Cell++) {
        Active_cells[Cell][0] = Block_cells[Falling_piece][Cell * 2] + Offset_x;
        Active_cells[Cell][1] = Block_cells[Falling_piece][Cell * 2 + 1] + Offset_y;
    }
    
    float Block_fall_timer = 0.0f;
    const float Block_fall_interval = 0.5f;
    int Game_started = 0;
    int Game_over = 0;
    int Game_over_selection = 0;
    int Character_active = 1;
    int Score = 0;
    int Total_rows_cleared = 0;
    int High_score = 0;

    //Hitbox
    Rectangle Hitbox = {
        Grid_x + (Columns / 2) * Cell_size,
        Grid_y + Rows * Cell_size - Cell_size,
        Cell_size,
        Cell_size
    };

    float Velocity_y = 0;
    float Gravity = 2000.0f * Cell_scale;
    float Jump_force = -450.0f * Cell_scale;

    int On_ground = 1;

    // Main game loop
    while (!WindowShouldClose()) {

        float Delta_time = GetFrameTime();
        
        if (!Game_started)
        {
            Rectangle Start_button = {
                (Window_width - 280) / 2.0f,
                (Window_height - 80) / 2.0f + 80,
                280,
                80
            };

            Vector2 Mouse_position = GetMousePosition();
            int Button_hovered = CheckCollisionPointRec(Mouse_position, Start_button);

            if ((Button_hovered && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) ||
                IsKeyPressed(KEY_ENTER) ||
                IsKeyPressed(KEY_SPACE))
            {
                Game_started = 1;
            }

            BeginDrawing();
            ClearBackground(BLACK);
            
            const char Title[] = "TETWIST";
            int Title_width = MeasureText(Title, 48);
            DrawText(
                Title,
                (Window_width - Title_width) / 2,
                Window_height / 2 - 180,
                48,
                RAYWHITE
            );

            DrawRectangleRec(Start_button, Button_hovered ? SKYBLUE : BLUE);
            DrawRectangleLinesEx(Start_button, 4, RAYWHITE);

            const char Start_label[] = "START GAME";
            int Start_label_width = MeasureText(Start_label, 30);
            DrawText(
                Start_label,
                (int)(Start_button.x + (Start_button.width - Start_label_width) / 2),
                (int)(Start_button.y + (Start_button.height - 30) / 2),
                30,
                RAYWHITE
            );

            const char Music_credit[] = "Music: Morunas - Autumn Days";
            int Music_credit_width = MeasureText(Music_credit, 16);
            DrawText(
                Music_credit,
                Window_width - Music_credit_width - 12,
                Window_height - 28,
                16,
                LIGHTGRAY
            );

            EndDrawing();
            continue;
        }

        if (Background_music_valid) {
            if (!Background_music_started) {
                PlayMusicStream(Background_music);
                Background_music_started = 1;
            }
            UpdateMusicStream(Background_music);
        }

        frameTimer += Delta_time;
        while (frameTimer >= frameSpeed) {
            frameTimer -= frameSpeed;
            currentFrame = (currentFrame + 1) % totalFrames;
        }
        
        if (!Game_over)
        {
            // Left Arrow
            if (IsKeyPressed(KEY_LEFT)) {
                if (Can_place_block(Grid, Active_cells,
                    Block_cell_counts[Falling_piece], Falling_x - 1, Falling_y)) {
                    Falling_x--;
                }
            }
            
            //Right Arrow
            if (IsKeyPressed(KEY_RIGHT)) {
                if (Can_place_block(Grid, Active_cells,
                    Block_cell_counts[Falling_piece], Falling_x + 1, Falling_y)) {
                    Falling_x++;
                }
            }
            
            //Up Arrow
            if (IsKeyPressed(KEY_UP) && Falling_piece != 3) {
                int Rotated_cells[5][2] = {0};
                int Next_phase = (Rotation_phase + 1) % 4;

                if (Falling_piece == 0) {
                    const int I_rotations[4][4][2] = {
                        {{0, 1}, {1, 1}, {2, 1}, {3, 1}},
                        {{2, 0}, {2, 1}, {2, 2}, {2, 3}},
                        {{1, 1}, {2, 1}, {3, 1}, {4, 1}},
                        {{2, 0}, {2, 1}, {2, 2}, {2, 3}}
                    };

                    for (int Cell = 0; Cell < 4; Cell++) {
                        Rotated_cells[Cell][0] = I_rotations[Next_phase][Cell][0];
                        Rotated_cells[Cell][1] = I_rotations[Next_phase][Cell][1];
                    }
                }
                else {
                    for (int Cell = 0; Cell < Block_cell_counts[Falling_piece]; Cell++) {
                        int Old_x = Active_cells[Cell][0];
                        int Old_y = Active_cells[Cell][1];

                        Rotated_cells[Cell][0] = 2 - Old_y;
                        Rotated_cells[Cell][1] = Old_x;
                    }
                }

                if (Can_place_block(Grid, Rotated_cells,
                    Block_cell_counts[Falling_piece], Falling_x, Falling_y)) {

                    for (int Cell = 0; Cell < Block_cell_counts[Falling_piece]; Cell++) {
                        Active_cells[Cell][0] = Rotated_cells[Cell][0];
                        Active_cells[Cell][1] = Rotated_cells[Cell][1];
                    }

                    Rotation_phase = Next_phase;
                }
            }
            
            //Down Arrow
            float Current_fall_interval = IsKeyDown(KEY_DOWN) ? 0.05f : Block_fall_interval;
            
            Block_fall_timer += Delta_time;

            while (Block_fall_timer >= Block_fall_interval && !Game_over) {

                Block_fall_timer -= Current_fall_interval;

                if (Can_place_block(Grid, Active_cells, Block_cell_counts[Falling_piece], Falling_x, Falling_y + 1)) {
                    Falling_y++;

                    int Updated_solid[20][10];

                    for(int r = 0; r < 20; r++){
                        for (int c = 0; c < 10; c++) {
                            Updated_solid[r][c] = Grid[r][c];
                        }
                    }
                    for (int i = 0; i < Block_cell_counts[Falling_piece]; i++) {
                        int Column_x = Falling_x + Active_cells[i][0];
                        int Column_y = Falling_y + Active_cells[i][1];
                        if (Column_x >= 0 && Column_x < 10 && Column_y >= 0 && Column_y < 20) {
                            Updated_solid[Column_y][Column_x] = 1;
                        }
                    }
                    if (Check_grid_collision(Hitbox, Updated_solid, Grid_x, Grid_y, Cell_size)) {
                           float Previous_y = Hitbox.y;

                           Hitbox.y = Collision_block_y + Cell_size;

                           // Check if there is enough space below
                           if (Hitbox.y + Hitbox.height > Grid_y + Rows * Cell_size || Check_grid_collision(Hitbox, Updated_solid, Grid_x, Grid_y, Cell_size)) {
                               // Character is trapped 
                               Hitbox.y = Previous_y;
                               Game_over = 1;
                           }
                           Velocity_y = 0;
                    }      
                }
                else {
                    Place_block(Grid, Active_cells, Block_cell_counts[Falling_piece], Falling_x, Falling_y, Falling_texture + 1);
                   Clear_rows_result Clear_result = Clear_full_rows(
                       Grid,
                       Hitbox,
                       Grid_x,
                       Grid_y,
                       Cell_size,
                       Character_active
                   );
                   int Rows_cleared = Clear_result.Rows_cleared;
                   Character_active = Clear_result.Character_active;

                   Total_rows_cleared += Rows_cleared;

                   if (Rows_cleared == 1) Score += 100;
                   if (Rows_cleared == 2) Score += 300;
                   if (Rows_cleared == 3) Score += 500;
                   if (Rows_cleared >= 4) Score += 800;

                   if (Score > High_score){
                       High_score = Score;
                   }


                    // Check if newly locked block buried the character
                    if (Check_grid_collision(Hitbox, Grid, Grid_x, Grid_y, Cell_size)){
                        Game_over = 1;
                    }

                    Falling_piece = Next_piece;
                    Next_piece = GetRandomValue(0, 6);
                    Falling_texture = Next_texture;
                    Next_texture = GetRandomValue(0, 2);
                    
                    // Respawn the character
                    if (!Character_active) {
                    
                        Character_active = 1;
                    
                        Hitbox.x = Grid_x + (Columns / 2) * Cell_size;
                        Hitbox.y = Grid_y - Cell_size;
                    
                        Velocity_y = 0;
                        On_ground = 0;
                    
                        Is_dashing = 0;
                        Dash_timer = 0.0f;
                    }
                    
                    Rotation_size = (Falling_piece == 0) ? 4 :3;

                    int Offset_x = (Falling_piece == 3) ? 1 : 0;
                    int Offset_y = (Falling_piece == 0) ? 1 : 0;

                    for (int Cell = 0; Cell < Block_cell_counts[Falling_piece]; Cell++) {
                        Active_cells[Cell][0] = Block_cells[Falling_piece][Cell * 2] + Offset_x;
                        Active_cells[Cell][1] = Block_cells[Falling_piece][Cell * 2 + 1] + Offset_y;
                    }

                    Falling_x = (Columns - Rotation_size) / 2;
                    Falling_y = 0;
                    if (!Can_place_block(Grid, Active_cells, Block_cell_counts[Falling_piece], Falling_x, Falling_y)) {
                        Game_over = 1;
                    }
                    
                    Block_fall_timer = 0.0f;
                    break;
                }
            }
        }
        
        // Character movement and physics
        if (Character_active && !Game_over) {
            // Grid boundaries
            float Min_x = Grid_x;
            float Max_x = Grid_x + (Columns * Cell_size) - Hitbox.width;

            if (Hitbox.x < Min_x) Hitbox.x = Min_x;
            if (Hitbox.x > Max_x) Hitbox.x = Max_x;

            // Dash movement
            if (IsKeyPressed(KEY_A) && !Is_dashing) {
                Facing_right = 0;
                Dash_start_x = Hitbox.x;
                Dash_target_x = Hitbox.x - Cell_size;

                if (Dash_target_x < Min_x) Dash_target_x = Min_x;

                Is_dashing = 1;
                Dash_timer = 0.0f;
                Dash_frame = 0;

                if (Velocity_y > 0.0f) Velocity_y *= 0.80f;
            }

            if (IsKeyPressed(KEY_D) && !Is_dashing) {
                Facing_right = 1;
                Dash_start_x = Hitbox.x;
                Dash_target_x = Hitbox.x + Cell_size;

                if (Dash_target_x > Max_x) Dash_target_x = Max_x;

                Is_dashing = 1;
                Dash_timer = 0.0f;
                Dash_frame = 0;

                if (Velocity_y > 0.0f) Velocity_y *= 0.80f;
            }

            //Grid + falling piece collision detection
            int Solid[20][10];
            for (int r = 0; r < 20; r++) {
                for (int c = 0; c < 10; c++) {
                    Solid[r][c] = Grid[r][c];
                }
            }
            for (int i = 0; i < Block_cell_counts[Falling_piece]; i++) {
                int Column_x = Falling_x + Active_cells[i][0];
                int Column_y = Falling_y + Active_cells[i][1];
                if (Column_x >= 0 && Column_x < 10 && Column_y >= 0 && Column_y < 20) {
                    Solid[Column_y][Column_x] = 1;
                }
            }
        
            // Jump
            if (IsKeyPressed(KEY_W) && On_ground) {
                Velocity_y = Jump_force;
                On_ground = 0;
            }

            // Gravity
            float Current_gravity = Is_dashing ? (Gravity * 0.8f) : Gravity;
            Velocity_y += Current_gravity * Delta_time;
            float Previous_y = Hitbox.y;
            Hitbox.y += Velocity_y * Delta_time;
            On_ground = 0;

            if (Velocity_y > 0){
                Rectangle Foot_probe = {
                    Hitbox.x + 2.0f, Hitbox.y + Hitbox.height, Hitbox.width - 4.0f, 2.0f
                };

            if (Check_grid_collision(Foot_probe, Solid, Grid_x, Grid_y, Cell_size)) {

                float Block_top = Collision_block_y;

                // Only land if the feet crossed the block's top
                if (Previous_y + Hitbox.height <= Block_top) {
                    Hitbox.y = Block_top - Hitbox.height;
                    Velocity_y = 0;
                    On_ground = 1;
                }
                else {
                    Hitbox.y = Previous_y;
                    Velocity_y = 0;
                }
            }
        }
        else if (Velocity_y < 0) {
            Rectangle Head_probe = {
                Hitbox.x + 2.0f, Hitbox.y, Hitbox.width - 4.0f, 2.0f
            };

            if (Check_grid_collision(Head_probe, Solid, Grid_x, Grid_y, Cell_size)) {
                float Block_bottom = Collision_block_y + Collision_block_height;

                // Only stop the jump if the head crossed the block's bottom
                if (Previous_y >= Block_bottom - 2.0f) {
                    Hitbox.y = Block_bottom;
                    Velocity_y = 0;
                } else {
                    Hitbox.y = Previous_y;
                    Velocity_y = 0;
                }
            }
        }


            // Ground collision
            float Ground_y = Grid_y + (Rows * Cell_size) - Hitbox.height;

            if (Hitbox.y >= Ground_y) {
                Hitbox.y = Ground_y;

                if (Velocity_y > 0) {
                    Velocity_y = 0;
                    On_ground = 1;
                }
            }

            // Sensor when standing on a block
            Rectangle Foot_sensor = {
                Hitbox.x + 2.0f,
                Hitbox.y + Hitbox.height,
                Hitbox.width - 4.0f,
                2.0f
            };

            Rectangle Ground_block;

            if (Velocity_y > 0 &&
                Check_grid_collision(Foot_sensor, Solid, Grid_x, Grid_y, Cell_size)) {

                Ground_block = (Rectangle){
                    Collision_block_x,
                    Collision_block_y,
                    Collision_block_width,
                    Collision_block_height
                };

                if (Hitbox.y + Hitbox.height <= Ground_block.y + 2.0f) {
                    Hitbox.y = Ground_block.y - Hitbox.height;
                    Velocity_y = 0;
                    On_ground = 1;
                }
            }

            // Dash animation and movement
            if (Is_dashing) {
                Dash_timer += Delta_time;

                float progress = Dash_timer / Dash_duration;
                if (progress >= 1.0f) progress = 1.0f;

                float Next_x = Dash_start_x +
                    (Dash_target_x - Dash_start_x) * progress;

                Rectangle Next_hitbox = Hitbox;
                Next_hitbox.x = Next_x;

                Rectangle Collided_block;

                if (Check_grid_collision(Next_hitbox, Grid, Grid_x, Grid_y, Cell_size)) {

                    Collided_block = (Rectangle){
                        Collision_block_x,
                        Collision_block_y,
                        Collision_block_width,
                        Collision_block_height
                    };

                    if (Dash_target_x > Dash_start_x) {
                        Hitbox.x = Collided_block.x - Hitbox.width;
                    }
                    else {
                        Hitbox.x = Collided_block.x + Collided_block.width;
                    }

                    Is_dashing = 0;
                }
                else {
                    Hitbox.x = Next_x;

                    Dash_frame = (int)(Dash_timer / Dash_frame_speed);

                    if (Dash_frame >= Dash_frame_count) {
                        Dash_frame = Dash_frame_count - 1;
                    }

                    // Snap to exact target cell
                    if (Is_dashing && Dash_timer >= Dash_duration) {
                        Hitbox.x = Dash_target_x;
                        Is_dashing = 0;
                    }
                }
            }
            else {
                // Normal idle animation
                Animation_time += Delta_time;

                if (Animation_time >= 0.1f) {
                    Animation_time -= 0.1f;
                    Character_frame = (Character_frame + 1) % Character_frame_count;
                }
            }
        }

        BeginDrawing();

        ClearBackground(BLACK);

        DrawText(
            TextFormat("SCORE: %d", Score),
            20, 20, 25, WHITE
        );
        DrawText(
            TextFormat("ROWS: %d", Total_rows_cleared),
             20, 50, 20, LIGHTGRAY
        );

        DrawText(
            TextFormat("HIGH SCORE: %d", High_score),
                20, 80, 20, YELLOW
        );

        Rectangle Background_source = {
            currentFrame * frameWidth,
            0,
            frameWidth,
            Back_Ground.height
        };
        Rectangle Background_destination = {
            Grid_x,
            Grid_y,
            Columns * Cell_size,
            Rows * Cell_size + 24
        };
        if (IsTextureValid(Back_Ground)) {
            DrawTexturePro(
                Back_Ground,
                Background_source,
                Background_destination,
                (Vector2){0, 0},
                0,
                WHITE
            );
        }

        // Draw grid
        for (int Row = 0; Row < Rows; Row++) {
            for (int Column = 0; Column < Columns; Column++) {
                DrawRectangle(
                    Grid_x + (Column * Cell_size),
                    Grid_y + (Row * Cell_size),
                    Cell_size,
                    Cell_size,
                    Fade(BLACK, 0.0f)
                );

                DrawRectangleLines(
                    Grid_x + (Column * Cell_size),
                    Grid_y + (Row * Cell_size),
                    Cell_size,
                    Cell_size,
                    Fade(GRAY, 0.0f)
                );

                if (Grid[Row][Column] != 0) {
                    DrawBlockTexture(
                        Block_textures[Grid[Row][Column] - 1],
                        (Rectangle){
                            Grid_x + (Column * Cell_size) + 1,
                            Grid_y + (Row * Cell_size) + 1,
                            Cell_size - 2,
                            Cell_size - 2
                        }
                    );
                }
            }
        }

        if (!Game_over) {
            for (int Cell = 0; Cell < Block_cell_counts[Falling_piece]; Cell++) {
                int Column = Falling_x + Active_cells[Cell][0];
                int Row = Falling_y + Active_cells[Cell][1];
                DrawBlockTexture(
                    Block_textures[Falling_texture],
                    (Rectangle){
                        Grid_x + (Column * Cell_size) + 1,
                        Grid_y + (Row * Cell_size) + 1,
                        Cell_size - 2,
                        Cell_size - 2
                    }
                );
            }
        }

        int Preview_panel_x = Grid_x + Columns * Cell_size + 20;
        int Preview_panel_y = Grid_y;
        int Preview_cell_size = 20;
        int Preview_panel_width = 160;
        int Preview_panel_height = 180;
        int Preview_x = Preview_panel_x +
            (Preview_panel_width - Block_widths[Next_piece] * Preview_cell_size) / 2;
        int Preview_y = Preview_panel_y + 50 +
            (100 - Block_heights[Next_piece] * Preview_cell_size) / 2;

        DrawRectangle(
            Preview_panel_x,
            Preview_panel_y,
            Preview_panel_width,
            Preview_panel_height,
            DARKGRAY
        );
        DrawRectangleLines(
            Preview_panel_x,
            Preview_panel_y,
            Preview_panel_width,
            Preview_panel_height,
            GRAY
        );
        DrawText("NEXT", Preview_panel_x + 10, Preview_panel_y + 12, 20, WHITE);

        for (int Cell = 0; Cell < Block_cell_counts[Next_piece]; Cell++) {
            int Column = Block_cells[Next_piece][Cell * 2];
            int Row = Block_cells[Next_piece][Cell * 2 + 1];
            DrawBlockTexture(
                Block_textures[Next_texture],
                (Rectangle){
                    Preview_x + Column * Preview_cell_size,
                    Preview_y + Row * Preview_cell_size,
                    Preview_cell_size - 2,
                    Preview_cell_size - 2
                }
            );
        }

        // Draw the character only when it is active.
        if (Character_active) {
            Texture2D Active_texture = Is_dashing ? Dash_Character : Character;
            int Active_frame = Is_dashing ? Dash_frame : Character_frame;
                
            if (IsTextureValid(Active_texture)){
                Rectangle Source = {
                    Active_frame * Frame_size,
                    0,
                    Facing_right ? Frame_size : -Frame_size,
                    Frame_size
                };
            
                Rectangle Destination = {
                    Hitbox.x + (Hitbox.width - Scaled_frame_size) / 2.0f,
                    Hitbox.y + Hitbox.height - Scaled_frame_size +
                        (Is_dashing ? Dash_bottom_padding : Character_bottom_padding),
                    Scaled_frame_size,
                    Scaled_frame_size
                };
            
                DrawTexturePro(
                    Active_texture,
                    Source,
                    Destination,
                    (Vector2){0, 0},
                    0,
                    WHITE
                );
            }
                
            else {
                DrawRectangleRec(Hitbox, SKYBLUE);
            }
        }

        Texture2D Active_texture = Is_dashing ? Dash_Character : Character;
        int Active_frame = Is_dashing ? Dash_frame : Character_frame;

        if (IsTextureValid(Active_texture))
        {
            Rectangle Source = {
                Active_frame * Frame_size,
                0,
                Facing_right ? Frame_size : -Frame_size,
                Frame_size
            };

            
            Rectangle Destination = {
                Hitbox.x + (Hitbox.width - Scaled_frame_size) / 2.0f,
                Hitbox.y + Hitbox.height - Scaled_frame_size +
                    (Is_dashing ? Dash_bottom_padding : Character_bottom_padding),
                Scaled_frame_size,
                Scaled_frame_size
            };

            DrawTexturePro(
                Active_texture,
                Source,
                Destination,
                (Vector2){0, 0},
                0,
                WHITE
            );
        }
        else {
            DrawRectangleRec(Hitbox, SKYBLUE);
        }

        if (Game_over) {
            Rectangle Game_over_overlay = {
                (float)Grid_x,
                (float)Grid_y,
                (float)(Columns * Cell_size),
                (float)(Rows * Cell_size)
            };
            DrawRectangleRec(Game_over_overlay, Fade(GRAY, 0.65f));

            const char Game_over_text[] = "GAME OVER";
            int Game_over_width = MeasureText(Game_over_text, 48);
            int Game_over_x = Grid_x + (Columns * Cell_size - Game_over_width) / 2;
            int Game_over_y = Grid_y + 220;
            DrawText(Game_over_text, Game_over_x, Game_over_y, 48, RAYWHITE);

            Rectangle Restart_button = {
                Grid_x + (Columns * Cell_size - 280) / 2.0f,
                Grid_y + 300,
                280,
                70
            };
            Rectangle Home_button = {
                Grid_x + (Columns * Cell_size - 280) / 2.0f,
                Grid_y + 390,
                280,
                70
            };

            Vector2 Mouse_position = GetMousePosition();
            int Restart_hovered = CheckCollisionPointRec(Mouse_position, Restart_button);
            int Home_hovered = CheckCollisionPointRec(Mouse_position, Home_button);

            if (IsKeyPressed(KEY_UP)) {
                Game_over_selection = 0;
            }
            else if (IsKeyPressed(KEY_DOWN)) {
                Game_over_selection = 1;
            }

            int Restart_selected = Game_over_selection == 0;
            int Home_selected = Game_over_selection == 1;

            DrawRectangleRec(Restart_button, (Restart_hovered || Restart_selected) ? SKYBLUE : BLUE);
            DrawRectangleLinesEx(Restart_button, 4, RAYWHITE);
            DrawRectangleRec(Home_button, (Home_hovered || Home_selected) ? SKYBLUE : BLUE);
            DrawRectangleLinesEx(Home_button, 4, RAYWHITE);

            const char Restart_label[] = "RESTART";
            const char Home_label[] = "BACK TO HOME";
            int Restart_label_width = MeasureText(Restart_label, 28);
            int Home_label_width = MeasureText(Home_label, 28);
            DrawText(
                Restart_label,
                (int)(Restart_button.x + (Restart_button.width - Restart_label_width) / 2),
                (int)(Restart_button.y + 21),
                28,
                RAYWHITE
            );
            DrawText(
                Home_label,
                (int)(Home_button.x + (Home_button.width - Home_label_width) / 2),
                (int)(Home_button.y + 21),
                28,
                RAYWHITE
            );

            if ((Restart_hovered && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) ||
                (IsKeyPressed(KEY_ENTER) && Restart_selected)) {
                for (int Row = 0; Row < Rows; Row++) {
                    for (int Column = 0; Column < Columns; Column++) {
                        Grid[Row][Column] = 0;
                    }
                }

                Falling_piece = GetRandomValue(0, 6);
                Next_piece = GetRandomValue(0, 6);
                Falling_texture = GetRandomValue(0, 2);
                Next_texture = GetRandomValue(0, 2);
                Rotation_size = (Falling_piece == 0) ? 4 : 3;
                Rotation_phase = 0;
                Falling_x = (Columns - Rotation_size) / 2;
                Falling_y = 0;

                Offset_x = (Falling_piece == 3) ? 1 : 0;
                Offset_y = (Falling_piece == 0) ? 1 : 0;
                for (int Cell = 0; Cell < Block_cell_counts[Falling_piece]; Cell++) {
                    Active_cells[Cell][0] = Block_cells[Falling_piece][Cell * 2] + Offset_x;
                    Active_cells[Cell][1] = Block_cells[Falling_piece][Cell * 2 + 1] + Offset_y;
                }

                Hitbox.x = Grid_x + (Columns / 2) * Cell_size;
                Hitbox.y = Grid_y + Rows * Cell_size - Cell_size;
                Velocity_y = 0;
                On_ground = 1;
                Is_dashing = 0;
                Dash_timer = 0.0f;
                Dash_frame = 0;
                Character_frame = 0;
                Animation_time = 0.0f;
                Block_fall_timer = 0.0f;
                Score = 0;
                Total_rows_cleared = 0;
                Game_over = 0;
            }
            else if ((Home_hovered && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) ||
                     (IsKeyPressed(KEY_ENTER) && Home_selected)) {
                for (int Row = 0; Row < Rows; Row++) {
                    for (int Column = 0; Column < Columns; Column++) {
                        Grid[Row][Column] = 0;
                    }
                }

                Falling_piece = GetRandomValue(0, 6);
                Next_piece = GetRandomValue(0, 6);
                Falling_texture = GetRandomValue(0, 2);
                Next_texture = GetRandomValue(0, 2);
                Rotation_size = (Falling_piece == 0) ? 4 : 3;
                Rotation_phase = 0;
                Falling_x = (Columns - Rotation_size) / 2;
                Falling_y = 0;

                Offset_x = (Falling_piece == 3) ? 1 : 0;
                Offset_y = (Falling_piece == 0) ? 1 : 0;
                for (int Cell = 0; Cell < Block_cell_counts[Falling_piece]; Cell++) {
                    Active_cells[Cell][0] = Block_cells[Falling_piece][Cell * 2] + Offset_x;
                    Active_cells[Cell][1] = Block_cells[Falling_piece][Cell * 2 + 1] + Offset_y;
                }

                Hitbox.x = Grid_x + (Columns / 2) * Cell_size;
                Hitbox.y = Grid_y + Rows * Cell_size - Cell_size;
                Velocity_y = 0;
                On_ground = 1;
                Is_dashing = 0;
                Dash_timer = 0.0f;
                Dash_frame = 0;
                Character_frame = 0;
                Animation_time = 0.0f;
                Block_fall_timer = 0.0f;
                Score = 0;
                Total_rows_cleared = 0;
                if (Background_music_started) {
                    StopMusicStream(Background_music);
                    Background_music_started = 0;
                }
                Game_started = 0;
                Game_over = 0;
            }
        }

        EndDrawing();
    }

    UnloadTexture(Character);
    UnloadTexture(Dash_Character);
    UnloadTexture(Back_Ground);
    for (int Texture_index = 0; Texture_index < 3; Texture_index++) {
        UnloadTexture(Block_textures[Texture_index]);
    }
    if (Background_music_valid) {
        StopMusicStream(Background_music);
        UnloadMusicStream(Background_music);
    }
    if (IsAudioDeviceReady()) {
        CloseAudioDevice();
    }

    CloseWindow();

    return 0;
}

int Can_place_block(int Grid[20][10], int Cells[5][2], int Cell_count, int Piece_x, int Piece_y) {
    for (int Cell = 0; Cell < Cell_count; Cell++) {
        int X = Piece_x + Cells[Cell][0];
        int Y = Piece_y + Cells[Cell][1];
        if (X < 0 || X >= 10 || Y < 0 || Y >= 20 || Grid[Y][X] != 0) {
            return 0;
        }
    }

    return 1;
}

void Place_block(int Grid[20][10], int Cells[5][2], int Cell_count, int Piece_x, int Piece_y, int Piece_color) {
    for (int Cell = 0; Cell < Cell_count; Cell++) {
        int X = Piece_x + Cells[Cell][0];
        int Y = Piece_y + Cells[Cell][1];
        Grid[Y][X] = Piece_color;
    }
}

Clear_rows_result Clear_full_rows(int Grid[20][10], Rectangle Hitbox, int Grid_x, int Grid_y, int Cell_size, int Character_active) {
    int Rows_cleared = 0;

    int Character_row = (Hitbox.y + Hitbox.height / 2 - Grid_y) / Cell_size;
    int Character_column = (Hitbox.x + Hitbox.width / 2 - Grid_x) / Cell_size;

    for (int Row = 19; Row >= 0; Row--) {

        int Empty_cells = 0;
        int Empty_column = -1;

        for (int Column = 0; Column < 10; Column++) {
            if (Grid[Row][Column] == 0) {
                Empty_cells++;
                Empty_column = Column;
            }
        }
        int Is_full = (Empty_cells == 0);
        
        int Character_in_row =
            (Character_active &&
             Empty_cells == 1 &&
             Row == Character_row &&
             Empty_column == Character_column);

        if (Is_full || Character_in_row) {

            if (Character_in_row) {
                Character_active = 0;
            }

            for (int Move_row = Row; Move_row > 0; Move_row--) {
                for (int Column = 0; Column < 10; Column++) {
                    Grid[Move_row][Column] = Grid[Move_row - 1][Column];
                }
            }

            for (int Column = 0; Column < 10; Column++) {
                Grid[0][Column] = 0;
            }

            if (Character_active && Row > Character_row) {
                Character_row++;
            }

            Rows_cleared++;
            Row++;
        }
    }

    Clear_rows_result Result = {Rows_cleared, Character_active};
    return Result;
}

Texture2D LoadSprite(const char relativePath[]) // sprite loading function
{
    Texture2D tex = LoadTexture(
        TextFormat("%s%s", GetApplicationDirectory(), relativePath)
    );

    if (!IsTextureValid(tex))
    {
        tex = LoadTexture(relativePath);
    }

    if (!IsTextureValid(tex))
    {
        TraceLog(LOG_ERROR, "Sprite not found. Tried: %s%s", GetApplicationDirectory(), relativePath);
    }
    return tex;
}

void DrawBlockTexture(Texture2D Texture, Rectangle Destination)
{
    if (IsTextureValid(Texture)) {
        Rectangle Source = {
            0,
            0,
            Texture.width,
            Texture.height
        };
        DrawTexturePro(
            Texture,
            Source,
            Destination,
            (Vector2){0, 0},
            0,
            WHITE
        );
    }
}

int Check_grid_collision(Rectangle Hitbox, int Grid[20][10], int Grid_x, int Grid_y, int Cell_size)
{
    const float inset = 2.0f;
    int left_col = (Hitbox.x + inset - Grid_x) / Cell_size;
    int right_col = (Hitbox.x + Hitbox.width - inset - Grid_x) / Cell_size;
    int top_row = (Hitbox.y + inset - Grid_y) / Cell_size;
    int bottom_row = (Hitbox.y + Hitbox.height - inset - Grid_y) / Cell_size;

    for(int r = top_row; r <= bottom_row; r++){
        for(int c = left_col; c <= right_col; c++){
            if(r >= 0 && r < 20 && c >= 0 && c < 10){
                if(Grid[r][c] !=0){
                    Collision_block_x = Grid_x + c * Cell_size;
                    Collision_block_y = Grid_y + r * Cell_size;
                    Collision_block_width = Cell_size;
                    Collision_block_height = Cell_size;
                    return 1;
                }
            }
        }
    }
    return 0;
}
