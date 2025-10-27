#include <stdio.h>
#include <stdlib.h>

#include "raylib.h"
#include "board.h"
#include "history.h"

#define WIN_WIDTH 900
#define WIN_HEIGTH 600
#define PIECE_TILE_SCALE 0.8
#define LIGHT_COLOR (Color) { 241, 217, 182, 255 }
#define DARK_COLOR  (Color) { 181, 137,  99, 255 }
#define BACKGROUND_COLOR (Color) { 40, 40, 40, 255 }

/// Globals
int screen_width = WIN_WIDTH;
int screen_height = WIN_HEIGTH;

int *shorter_screen_dimension;
int tile_length;
int piece_length;

Texture2D piece_textures[12];

// Function prototypes
void draw_tiles ( void );
void draw_tile ( int i, int j );
void draw_pieces ( Board board );
void draw_piece ( const char ch, int i, int j );
void draw_lifted_piece ( const char ch, int x, int y );
void init_piece_textures ( void );
void make_move ( void );
void undo_move ( void );


char num_to_char ( int num );
int char_to_num ( char ch );

/// MAIN
int main ( void )
{
    /// Globals Setup
    shorter_screen_dimension =
        screen_width < screen_height ? &screen_width : &screen_height ;
    tile_length = ( *shorter_screen_dimension / 8 / 2 )  *  2;
    *shorter_screen_dimension = tile_length * 8;

    piece_length = PIECE_TILE_SCALE * tile_length;


    /// Board
    Board board = board_create( NULL );
    History history = history_create( );
    board_print( board );

    // Initialization
    //--------------------------------------------------------------------------
    InitWindow(screen_width, screen_height, "Chesse");
    init_piece_textures();

    SetTargetFPS(60);             // Set our game to run at 60 frames-per-second
    //--------------------------------------------------------------------------

    // Main game loop
    Vector2 delta;
    char lifted_piece = '\0';
    int lifted_i, lifted_j;
    Vector2 *lifted_coords = malloc( sizeof(Vector2) );

    /// Mouse position
    while (!WindowShouldClose())  // Detect window close button or ESC key
    {
        /// Update
        ///---------------------------------------------------------------------
        if ( IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && lifted_piece == '\0' ) {
            lifted_coords->x = GetMouseX();
            lifted_coords->y = GetMouseY();
            lifted_i = lifted_coords->y / tile_length;
            lifted_j = lifted_coords->x / tile_length;
            lifted_piece = board_get_piece_at(
                    board,
                    lifted_coords->y / tile_length,
                    lifted_coords->x / tile_length
            );
            printf("pressed at: (%3d, %3d)\n", lifted_i, lifted_j );
        }

        if ( IsMouseButtonDown(MOUSE_BUTTON_LEFT) && lifted_piece != '\0' )
        {
            delta = GetMouseDelta();
            lifted_coords->x += delta.x;
            lifted_coords->y += delta.y;
        }

        if ( IsMouseButtonReleased(MOUSE_BUTTON_LEFT) && lifted_piece != '\0' ) {
            lifted_piece = '\0';
            int dest_i = GetMouseY() / tile_length;
            int dest_j = GetMouseX() / tile_length;
            printf("released at: (%3d, %3d)\n", dest_i, dest_j );
            if ( dest_i != lifted_i || dest_j != lifted_j ) {
                history_make_move( history, board, lifted_i, lifted_j, dest_i, dest_j );
            }
        }


        /// Draw
        ///---------------------------------------------------------------------
        BeginDrawing();
            // draw_background();
            ClearBackground(BACKGROUND_COLOR);
            draw_tiles();
            draw_pieces( board );
            if ( lifted_piece != '\0' ) {
                draw_tile( lifted_i, lifted_j );
            }
            draw_lifted_piece( lifted_piece, lifted_coords->x, lifted_coords->y );

        EndDrawing();
    }

    CloseWindow();        // Close window and OpenGL context

    return 0;
}

void draw_tiles ( void )
{
    int i,j;
    for ( i = 0; i < 8; ++i ) {
        for ( j = 0; j < 8; ++j ) {
            draw_tile(i, j);
        }
    }
}

void draw_tile ( int i, int j )
{
    if ( (i+j) % 2 )
        DrawRectangle( j * tile_length, i * tile_length,
                       tile_length, tile_length, DARK_COLOR );
    else
        DrawRectangle( j * tile_length, i * tile_length,
                       tile_length, tile_length, LIGHT_COLOR );
}

void draw_pieces ( Board board )
{
    /// DrawTexture(texture, x,y, COLOR);
    char table[65];
    board_get_table(board, table);

    for ( int i = 0; i < 8; ++i ) {
        for ( int j = 0; j < 8; ++j ) {
            char ch = board_get_piece_at( board, i, j );
            draw_piece( ch, i, j );
        }
    }
}

void draw_piece ( const char ch, int i, int j )
{
    int num = char_to_num( ch );
    if ( num == -1 )
        return;

    DrawTexture(
        piece_textures[num],
        j * tile_length + ( tile_length - piece_length ) / 2,
        i * tile_length + ( tile_length - piece_length ) / 2,
        WHITE
    );
}
void draw_lifted_piece ( const char ch, int x, int y )
{
    if ( ch == '\0' )
        return;

    DrawTexture(
        piece_textures[ char_to_num(ch) ],
        x - tile_length / 2,
        y - tile_length / 2,
        WHITE
    );
}

void init_piece_textures ( void )
{ // asuming the files are at 'assets/%c.png' (len: 12)
    char file[12+1];
    Image img;

    for ( int piece = 0; piece < 12; ++piece ) {
        sprintf(file, "assets/%c.png", num_to_char(piece) );

        img = LoadImage( file );
        ImageResize( &img,
                     piece_length,
                     piece_length );
        piece_textures[piece] = LoadTextureFromImage( img );
    }
}

/// Helper functions
char num_to_char ( int num )
{
    const char pieces[] = "rnbqkpRNBQKP";
    return pieces[num];
}

int char_to_num ( char ch )
{
    for ( int i = 0; i < 12; ++i ) {
        if ( num_to_char(i) == ch )
            return i;
    }
    return -1;
}
