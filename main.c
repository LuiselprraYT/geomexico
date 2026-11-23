#include "raylib.h"

void menuPrincipal(void);

int main()
{
	int sWidth = 640;
	int sHeight = 480;
	bool menuActivo = 1;

	InitWindow(sWidth, sHeight, "GeoMexico");
	ToggleFullscreen();
	SetTargetFPS(60);

	while(!WindowShouldClose())
	{
		BeginDrawing();

		ClearBackground(WHITE);

		EndDrawing();
	}
	CloseWindow();

	return 0;
}
