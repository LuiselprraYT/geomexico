#include "raylib.h"
#include <stdbool.h>
#include <stdio.h>

#define MAX_LUGARES 32

// estados del juego
typedef enum
{
	ESTADO_MENU = 0,
	ESTADO_JUEGO,
	ESTADO_RESULTADOS
} EstadoJuego;

// estruct de datos para cada foto
typedef struct
{
	char nombre[64];
	char estado[64];
	char pista[256];
	char rutaImagen[128];
	Rectangle areaMapa;
	Texture2D textura;
} Lugar;

// context yeneral de la partida y recursos x
typedef struct
{
	EstadoJuego estadoActual;
	int puntaje;
	int rondaActual;
	int totalLugares;
	bool salir;
	Texture2D logo;
	Texture2D mapaMexico;
	Lugar lugares[MAX_LUGARES];
} Juego;

// funciones del sistema
void inicializarJuego(Juego *juego);
void cargarDatosDesdeArchivo(Juego *juego, const char *rutaTxt);
void actualizarYDibujarMenu(Juego *juego);
void actualizarYDibujarPartida(Juego *juego);
void actualizarYDibujarResultados(Juego *juego);
void liberarRecursos(Juego *juego);
bool detectarBoton(Rectangle area);

// bucle principal de renderizado
int main(void)
{
	const int anchoPantalla = 1280;
	const int altoPantalla = 720;

	InitWindow(anchoPantalla, altoPantalla, "GeoMexico");
	SetTargetFPS(60);

	Juego juego = {0};
	inicializarJuego(&juego);

	while (!WindowShouldClose() && !juego.salir)
	{
		if (IsKeyPressed(KEY_F11))
		{
			ToggleFullscreen();
		}

		BeginDrawing();
		ClearBackground(RAYWHITE);

		switch (juego.estadoActual)
		{
		case ESTADO_MENU:
			actualizarYDibujarMenu(&juego);
			break;

		case ESTADO_JUEGO:
			actualizarYDibujarPartida(&juego);
			break;

		case ESTADO_RESULTADOS:
			actualizarYDibujarResultados(&juego);
			break;
		}

		EndDrawing();
	}

	liberarRecursos(&juego);
	CloseWindow();

	return 0;
}

// configuracion inicial de variables y carga de texturas gracias ia
void inicializarJuego(Juego *juego)
{
	juego->estadoActual = ESTADO_MENU;
	juego->puntaje = 0;
	juego->rondaActual = 0;
	juego->totalLugares = 0;
	juego->salir = false;

	juego->logo = LoadTexture("assets/logo.png");
}

// lectura del archivo .txt
void cargarDatosDesdeArchivo(Juego *juego, const char *rutaTxt)
{
	(void)juego;
	(void)rutaTxt;
}

// logic e interfaz grafica del menu principal (gracias ia)
void actualizarYDibujarMenu(Juego *juego)
{
	int w = GetScreenWidth();

	float escala = 0.35f;
	float logoW = juego->logo.width * escala;
	float logoH = juego->logo.height * escala;
	Vector2 posLogo = {(w - logoW) / 2.0f, 60.0f};

	DrawTextureEx(juego->logo, posLogo, 0.0f, escala, WHITE);

	const char *titulo = "GEOMEXICO";
	DrawText(titulo, (w - MeasureText(titulo, 50)) / 2, (int)(posLogo.y + logoH + 20), 50, DARKGREEN);

	Rectangle btnJugar = {(w - 240.0f) / 2.0f, posLogo.y + logoH + 110.0f, 240.0f, 55.0f};
	Rectangle btnSalir = {(w - 240.0f) / 2.0f, posLogo.y + logoH + 185.0f, 240.0f, 55.0f};

	DrawRectangleRec(btnJugar, detectarBoton(btnJugar) ? GREEN : DARKGREEN);
	DrawText("JUGAR", (int)(btnJugar.x + 75), (int)(btnJugar.y + 15), 25, WHITE);

	DrawRectangleRec(btnSalir, detectarBoton(btnSalir) ? RED : MAROON);
	DrawText("SALIR", (int)(btnSalir.x + 80), (int)(btnSalir.y + 15), 25, WHITE);

	if (detectarBoton(btnJugar) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
	{
		juego->estadoActual = ESTADO_JUEGO;
	}

	if (detectarBoton(btnSalir) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
	{
		juego->salir = true;
	}
}

// logic e interfaz grafica de la partida con el mapa de Mexico
void actualizarYDibujarPartida(Juego *juego)
{
	DrawText("Pantalla de Juego (Lista para implementar UI y mapa)", 40, 40, 24, DARKGRAY);
	DrawText(TextFormat("Puntaje: %d", juego->puntaje), 40, 80, 20, BLACK);

	if (IsKeyPressed(KEY_ESCAPE))
	{
		juego->estadoActual = ESTADO_MENU;
	}
}

// pantalla final de puntaje y opciones de reinicio
void actualizarYDibujarResultados(Juego *juego)
{
	DrawText(TextFormat("Puntaje final: %d", juego->puntaje), 40, 40, 30, DARKGREEN);
}

// descarga de texturas en memoria grafica antes de cerrar
void liberarRecursos(Juego *juego)
{
	UnloadTexture(juego->logo);

	if (juego->mapaMexico.id > 0)
	{
		UnloadTexture(juego->mapaMexico);
	}

	for (int i = 0; i < juego->totalLugares; i++)
	{
		if (juego->lugares[i].textura.id > 0)
		{
			UnloadTexture(juego->lugares[i].textura);
		}
	}
}

// deteccion de colision entre el cursor y un area rectangular
bool detectarBoton(Rectangle area)
{
	return CheckCollisionPointRec(GetMousePosition(), area);
}