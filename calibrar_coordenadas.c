#include "raylib.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_LUGARES 70

typedef struct
{
    int id;
    char nombre[64];
    char estado[64];
    char epoca[64];
    char pista[256];
    char ficha[512];
    char ruta[128];
    int x;
    int y;
} Lugar;

int main(void)
{
    Lugar lugares[MAX_LUGARES];
    int total = 0;

    FILE *f = fopen("lugares.txt", "r");
    if (!f)
    {
        printf("No se pudo abrir lugares.txt\n");
        return 1;
    }

    char linea[1200];
    while (fgets(linea, sizeof(linea), f) && total < MAX_LUGARES)
    {
        linea[strcspn(linea, "\r\n")] = 0;
        if (strlen(linea) < 5)
            continue;

        char *tok = strtok(linea, "|");
        if (!tok)
            continue;
        lugares[total].id = atoi(tok);

        strcpy(lugares[total].nombre, strtok(NULL, "|"));
        strcpy(lugares[total].estado, strtok(NULL, "|"));
        strcpy(lugares[total].epoca, strtok(NULL, "|"));
        strcpy(lugares[total].pista, strtok(NULL, "|"));
        strcpy(lugares[total].ficha, strtok(NULL, "|"));
        strcpy(lugares[total].ruta, strtok(NULL, "|"));
        lugares[total].x = atoi(strtok(NULL, "|"));
        lugares[total].y = atoi(strtok(NULL, "|"));
        total++;
    }
    fclose(f);

    InitWindow(1280, 820, "Calibrador de Coordenadas - GeoMexico");
    SetTargetFPS(60);

    Texture2D mapa = LoadTexture("assets/mapa_mexico.png");
    SetTextureFilter(mapa, TEXTURE_FILTER_BILINEAR);

    Camera2D cam = {0};
    cam.zoom = 1280.0f / (float)mapa.width;
    cam.target = (Vector2){mapa.width / 2.0f, mapa.height / 2.0f};
    cam.offset = (Vector2){1280.0f / 2.0f, 820.0f / 2.0f};

    int actual = 0;
    bool guardado = false;

    while (!WindowShouldClose())
    {
        // Zoom con rueda del mouse
        float wheel = GetMouseWheelMove();
        if (wheel != 0)
        {
            Vector2 mouseWorldPos = GetScreenToWorld2D(GetMousePosition(), cam);
            cam.offset = GetMousePosition();
            cam.target = mouseWorldPos;
            cam.zoom += wheel * 0.15f * cam.zoom;
            if (cam.zoom < 0.2f)
                cam.zoom = 0.2f;
            if (cam.zoom > 6.0f)
                cam.zoom = 6.0f;
        }

        // Mover mapa arrastrando con clic derecho
        if (IsMouseButtonDown(MOUSE_BUTTON_RIGHT))
        {
            Vector2 delta = GetMouseDelta();
            cam.target.x -= delta.x / cam.zoom;
            cam.target.y -= delta.y / cam.zoom;
        }

        // Navegar entre lugares con flechas izquierda/derecha
        if (IsKeyPressed(KEY_RIGHT) && actual < total - 1)
            actual++;
        if (IsKeyPressed(KEY_LEFT) && actual > 0)
            actual--;

        // Marcar coordenada con clic izquierdo
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && GetMouseY() > 75)
        {
            Vector2 mundo = GetScreenToWorld2D(GetMousePosition(), cam);
            if (mundo.x >= 0 && mundo.x <= mapa.width && mundo.y >= 0 && mundo.y <= mapa.height)
            {
                lugares[actual].x = (int)mundo.x;
                lugares[actual].y = (int)mundo.y;
                guardado = false;
                if (actual < total - 1)
                    actual++;
            }
        }

        // Guardar en lugares.txt con ENTER o S
        if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_S))
        {
            FILE *out = fopen("lugares.txt", "w");
            for (int i = 0; i < total; i++)
            {
                fprintf(out, "%d|%s|%s|%s|%s|%s|%s|%d|%d\n",
                        lugares[i].id, lugares[i].nombre, lugares[i].estado,
                        lugares[i].epoca, lugares[i].pista, lugares[i].ficha,
                        lugares[i].ruta, lugares[i].x, lugares[i].y);
            }
            fclose(out);
            guardado = true;
        }

        BeginDrawing();
        ClearBackground((Color){20, 28, 38, 255});

        BeginMode2D(cam);
        DrawTexture(mapa, 0, 0, WHITE);

        // Dibujar puntos ya marcados
        for (int i = 0; i < total; i++)
        {
            if (lugares[i].x > 0 || lugares[i].y > 0)
            {
                Color c = (i == actual) ? YELLOW : RED;
                DrawCircle(lugares[i].x, lugares[i].y, 14.0f / cam.zoom, c);
            }
        }
        EndMode2D();

        // Barra superior con instrucciones
        DrawRectangle(0, 0, 1280, 75, (Color){15, 20, 28, 240});
        DrawText(TextFormat("[%02d / %02d] %s  (%s)", actual + 1, total, lugares[actual].nombre, lugares[actual].estado), 20, 12, 24, YELLOW);
        DrawText("Clic Izq: Marcar y avanzar | Clic Der + Arrastrar: Mover | Rueda: Zoom | Flechas: Cambiar | ENTER: Guardar TXT", 20, 46, 17, LIGHTGRAY);

        if (guardado)
        {
            DrawText("GUARDADO EN lugares.txt!", 980, 15, 20, GREEN);
        }

        EndDrawing();
    }

    UnloadTexture(mapa);
    CloseWindow();
    return 0;
}