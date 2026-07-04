/*******************************************************************************************
*
*   raylib gamejam template
*
*   Code licensed under an unmodified zlib/libpng license, which is an OSI-certified,
*   BSD-like license that allows static linking with closed source software
*
*   Copyright (c) 2022-2026 Ramon Santamaria (@raysan5)
*
********************************************************************************************/

#include "box3d/collision.h"
#include "raylib.h"
#include "box3d/box3d.h"

#if defined(PLATFORM_WEB)
    #include <emscripten/emscripten.h>      // Emscripten library
#endif

#include <stdio.h>                          // Required for: printf()
#include <stdlib.h>                         // Required for: 
#include <string.h>                         // Required for:

//----------------------------------------------------------------------------------
// Defines and Macros
//----------------------------------------------------------------------------------
// Simple log system to avoid printf() calls if required
// NOTE: Avoiding those calls, also avoids const strings memory usage
#define SUPPORT_LOG_INFO
#if defined(SUPPORT_LOG_INFO)
    #define LOG(...) printf(__VA_ARGS__)
#else
    #define LOG(...)
#endif

//----------------------------------------------------------------------------------
// Types and Structures Definition
//----------------------------------------------------------------------------------
typedef enum { 
    SCREEN_LOGO = 0, 
    SCREEN_TITLE, 
    SCREEN_GAMEPLAY, 
    SCREEN_ENDING
} GameScreen;

typedef struct {
    float length;
    float width;
    float height;
} Box;

// TODO: Define your custom data types here

//----------------------------------------------------------------------------------
// Global Variables Definition (local to this module)
//----------------------------------------------------------------------------------
static const int screenWidth = 720;
static const int screenHeight = 720;

static RenderTexture2D target = { 0 };  // Render texture to render our game

// TODO: Define global variables here, recommended to make them static
b3WorldId worldId;
b3BodyId bodyId;

Camera3D camera;
Vector3 cubePosition;
Vector3 groundPosition = { 0.0f, -10.0f, 0.0f };
Box fallingBox = { 2.0f, 2.0f, 2.0f };
Box groundBox = {
    .length = 100.0f,
    .width = 100.0f,
    .height = 20.0f
};

//----------------------------------------------------------------------------------
// Module Functions Declaration
//----------------------------------------------------------------------------------
static void UpdateDrawFrame(void);      // Update and Draw one frame

static void InitializePhysicsWorld(void);

//------------------------------------------------------------------------------------
// Program main entry point
//------------------------------------------------------------------------------------
int main(void)
{
#if !defined(_DEBUG)
    SetTraceLogLevel(LOG_NONE);         // Disable raylib trace log messages
#endif

    // Initialization
    //--------------------------------------------------------------------------------------
    InitWindow(screenWidth, screenHeight, "raylib gamejam template");

    // TODO: Load resources / Initialize variables at this point

    InitializePhysicsWorld();

    // Define the camera to look into our 3d world
    camera = (Camera3D){ 0 };
    camera.position = (Vector3){ 30.0f, 30.0f, 10.0f }; // Camera position
    camera.target = (Vector3){ 0.0f, 0.0f, 0.0f };      // Camera looking at point
    camera.up = (Vector3){ 0.0f, 1.0f, 0.0f };          // Camera up vector (rotation towards target)
    camera.fovy = 45.0f;                                // Camera field-of-view Y
    camera.projection = CAMERA_PERSPECTIVE;             // Camera projection type

    b3Pos position = b3Body_GetPosition( bodyId );
    cubePosition = (Vector3){ position.x, position.y, position.z };

    // DisableCursor();                    // Limit cursor to relative movement inside the window

    // Render texture to draw, enables screen scaling
    // NOTE: If screen is scaled, mouse input should be scaled proportionally
    target = LoadRenderTexture(screenWidth, screenHeight);
    SetTextureFilter(target.texture, TEXTURE_FILTER_BILINEAR);

#if defined(PLATFORM_WEB)
    emscripten_set_main_loop(UpdateDrawFrame, 60, 1);
#else
    SetTargetFPS(60);     // Set our game frames-per-second
    //--------------------------------------------------------------------------------------

    // Main game loop
    while (!WindowShouldClose())    // Detect window close button
    {
        UpdateDrawFrame();
    }
#endif

    // De-Initialization
    //--------------------------------------------------------------------------------------
    UnloadRenderTexture(target);

    // TODO: Unload all loaded resources at this point

    // When the world destructor is called, all bodies and joints are freed. This can
    // create orphaned ids, so be careful about your world management.
    b3DestroyWorld( worldId );

    CloseWindow();        // Close window and OpenGL context
    //--------------------------------------------------------------------------------------

    return 0;
}

//--------------------------------------------------------------------------------------------
// Module Functions Definition
//--------------------------------------------------------------------------------------------
// Update and draw frame
void UpdateDrawFrame(void)
{
    float dt = GetFrameTime();
    // Update
    //----------------------------------------------------------------------------------
    // TODO: Update variables / Implement example logic at this point
    UpdateCamera(&camera, CAMERA_FREE);

    if (IsKeyPressed(KEY_Z)) camera.target = (Vector3){ 0.0f, 0.0f, 0.0f };

    int subStepCount = 4;
    // Instruct the world to perform a single step of simulation.
    // It is generally best to keep the time step and iterations fixed.
    b3World_Step( worldId, dt, subStepCount );

    // Now print the position and angle of the body.
    b3Pos position = b3Body_GetPosition( bodyId );
    b3Quat rotation = b3Body_GetRotation( bodyId );
    cubePosition = (Vector3){ position.x, position.y, position.z };

    // printf("body position: %4.2f %4.2f rotation: %4.2f\n", position.x, position.y, b3Rot_GetAngle(rotation));

    //----------------------------------------------------------------------------------

    // Draw
    //----------------------------------------------------------------------------------
    // Render game screen to a texture, 
    // it could be useful for scaling or further shader postprocessing
    BeginTextureMode(target);
        ClearBackground(RAYWHITE);

        // TODO: Draw your game screen here

        BeginMode3D(camera);
           DrawCube(groundPosition, groundBox.width, groundBox.height, groundBox.length, BLUE);

           DrawCube(cubePosition, fallingBox.width, fallingBox.height, fallingBox.length, RED);
           DrawCubeWires(cubePosition, fallingBox.width, fallingBox.height, fallingBox.length, MAROON);

           DrawGrid(groundBox.width, 1.0f);
        EndMode3D();

        DrawText(TextFormat("body position: x:%4.2f, y:%4.2f \n", position.x, position.y), 60, 500, 30, BLACK);

    EndTextureMode();

    // Render to screen (main framebuffer)
    BeginDrawing();
        ClearBackground(RAYWHITE);

        // Draw render texture to screen, scaled if required
        DrawTexturePro(target.texture, (Rectangle){ 0, 0, (float)target.texture.width, -(float)target.texture.height }, 
            (Rectangle){ 0, 0, (float)target.texture.width, (float)target.texture.height }, (Vector2){ 0, 0 }, 0.0f, WHITE);

        // TODO: Draw everything that requires to be drawn at this point, maybe UI?

    EndDrawing();
    //----------------------------------------------------------------------------------  
}

void InitializePhysicsWorld()
{
    // Construct a world object, which will hold and simulate the rigid bodies.
    b3WorldDef worldDef = b3DefaultWorldDef();
    worldDef.gravity = (b3Vec3){ 0.0f, -10.0f, 0.0f };

    worldId = b3CreateWorld( &worldDef );
    // ENSURE( b3World_IsValid( worldId ) );

    // Define the ground body.
    b3BodyDef groundBodyDef = b3DefaultBodyDef();
    groundBodyDef.position = (b3Pos){ groundPosition.x, groundPosition.y, groundPosition.z };

    // Call the body factory which allocates memory for the ground body
    // from a pool and creates the ground box shape (also from a pool).
    // The body is also added to the world.
    b3BodyId groundId = b3CreateBody( worldId, &groundBodyDef );
    // ENSURE( b3Body_IsValid( groundId ) );

    // Define the ground box shape. The extents are the half-widths of the box.
    b3BoxHull groundBoxHull = b3MakeBoxHull( groundBox.length/2 , groundBox.height/2, groundBox.width/2 );

    // Add the box shape to the ground body.
    b3ShapeDef groundShapeDef = b3DefaultShapeDef();
    b3CreateHullShape( groundId, &groundShapeDef, &groundBoxHull.base );

    // Define the dynamic body. We set its position and call the body factory.
    b3BodyDef bodyDef = b3DefaultBodyDef();
    bodyDef.type = b3_dynamicBody;
    bodyDef.position = (b3Pos){ 0.0f, 40.0f, 0.0f };

    bodyId = b3CreateBody( worldId, &bodyDef );

    // Define another box shape for our dynamic body.
    b3BoxHull dynamicBox = b3MakeBoxHull( fallingBox.length/2, fallingBox.height/2, fallingBox.width/2 );

    // Define the dynamic body shape
    b3ShapeDef shapeDef = b3DefaultShapeDef();

    // Set the box density to be non-zero, so it will be dynamic.
    shapeDef.density = 1.0f;

    // Override the default friction.
    shapeDef.baseMaterial.friction = 0.3f;

    // Add the shape to the body.
    b3CreateHullShape( bodyId, &shapeDef, &dynamicBox.base );
}
