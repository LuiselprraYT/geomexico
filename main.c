#include "raylib.h"
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAX_LUGARES 70
#define RONDAS_POR_PARTIDA 5
#define DISTANCIA_TOLERANCIA_PX 25.0f
#define DISTANCIA_MAXIMA_PUNTOS_PX 1200.0f
#define PUNTOS_MAX_RONDA 1000

// estados del juego
typedef enum
{
	ESTADO_MENU = 0,
	ESTADO_JUEGO,
	ESTADO_RESULTADOS
} EstadoJuego;

// estructura unificada de datos para cada lugar (9 campos de lugares.txt)
typedef struct
{
	int id;
	char nombre[64];
	char estado[64];
	char epoca[64];
	char pista[256];
	char ficha[512];
	char rutaImagen[128];
	int x;
	int y;
} Lugar;

// contexto general de la partida y recursos
typedef struct
{
	EstadoJuego estadoActual;
	int puntaje;
	int rondaActual;
	int totalRondas;
	int totalLugares;
	int indicesRonda[RONDAS_POR_PARTIDA];
	bool rondaRespondida;
	Vector2 clicMapa;
	float ultimaDistanciaPx;
	int ultimoPuntaje;
	bool salir;
	Texture2D logo;
	Texture2D mapaMexico;
	Texture2D texturaRonda;
	Lugar lugares[MAX_LUGARES];
} Juego;

// funciones del sistema
void inicializarJuego(Juego *juego);
void cargarDatosDesdeArchivo(Juego *juego, const char *rutaTxt);
void iniciarNuevaPartida(Juego *juego);
void cargarTexturaRonda(Juego *juego);
void liberarTexturaRonda(Juego *juego);
void avanzarSiguienteRonda(Juego *juego);
int calcularPuntaje(float distanciaPx);
Rectangle calcularRectanguloMapa(const Juego *juego, Rectangle areaDisponible);
float dibujarTextoEnvuelto(const char *texto, Rectangle area, int fontSize, int espaciadoLinea, Color color);
void actualizarYDibujarMenu(Juego *juego);
void actualizarYDibujarPartida(Juego *juego);
void actualizarYDibujarResultados(Juego *juego);
void liberarRecursos(Juego *juego);
bool detectarBoton(Rectangle area);

// copia segura de un token separado por '|'
static bool copiarCampoTexto(char *destino, size_t tamano, char *token)
{
	if (!token)
	{
		return false;
	}
	strncpy(destino, token, tamano - 1);
	destino[tamano - 1] = '\0';
	return true;
}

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
		ClearBackground((Color){242, 245, 248, 255});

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

// configuracion inicial de variables, datos y texturas base
void inicializarJuego(Juego *juego)
{
	srand((unsigned int)time(NULL));

	juego->estadoActual = ESTADO_MENU;
	juego->puntaje = 0;
	juego->rondaActual = 0;
	juego->totalRondas = 0;
	juego->totalLugares = 0;
	juego->rondaRespondida = false;
	juego->clicMapa = (Vector2){0.0f, 0.0f};
	juego->ultimaDistanciaPx = 0.0f;
	juego->ultimoPuntaje = 0;
	juego->salir = false;
	juego->texturaRonda = (Texture2D){0};

	juego->logo = LoadTexture("assets/logo.png");
	if (juego->logo.id > 0)
	{
		SetTextureFilter(juego->logo, TEXTURE_FILTER_BILINEAR);
	}

	juego->mapaMexico = LoadTexture("assets/mapa_mexico.png");
	if (juego->mapaMexico.id > 0)
	{
		SetTextureFilter(juego->mapaMexico, TEXTURE_FILTER_BILINEAR);
	}

	cargarDatosDesdeArchivo(juego, "lugares.txt");
}

// lectura del archivo lugares.txt (9 campos separados por '|')
void cargarDatosDesdeArchivo(Juego *juego, const char *rutaTxt)
{
	FILE *f = fopen(rutaTxt, "r");
	if (!f)
	{
		TraceLog(LOG_WARNING, "No se pudo abrir %s", rutaTxt);
		return;
	}

	char linea[1200];
	while (fgets(linea, sizeof(linea), f) && juego->totalLugares < MAX_LUGARES)
	{
		linea[strcspn(linea, "\r\n")] = '\0';
		if (strlen(linea) < 5)
		{
			continue;
		}

		Lugar item = {0};
		char *tokId = strtok(linea, "|");
		if (!tokId)
		{
			continue;
		}
		item.id = atoi(tokId);

		if (!copiarCampoTexto(item.nombre, sizeof(item.nombre), strtok(NULL, "|")))
			continue;
		if (!copiarCampoTexto(item.estado, sizeof(item.estado), strtok(NULL, "|")))
			continue;
		if (!copiarCampoTexto(item.epoca, sizeof(item.epoca), strtok(NULL, "|")))
			continue;
		if (!copiarCampoTexto(item.pista, sizeof(item.pista), strtok(NULL, "|")))
			continue;
		if (!copiarCampoTexto(item.ficha, sizeof(item.ficha), strtok(NULL, "|")))
			continue;
		if (!copiarCampoTexto(item.rutaImagen, sizeof(item.rutaImagen), strtok(NULL, "|")))
			continue;

		char *tokX = strtok(NULL, "|");
		char *tokY = strtok(NULL, "|");
		if (!tokX || !tokY)
		{
			continue;
		}
		item.x = atoi(tokX);
		item.y = atoi(tokY);

		// Ignorar registros sin calibrar en (0, 0)
		if (item.x <= 0 && item.y <= 0)
		{
			continue;
		}

		juego->lugares[juego->totalLugares] = item;
		juego->totalLugares++;
	}

	fclose(f);
}

// selecciona rondas aleatorias sin repetir y carga la textura inicial
void iniciarNuevaPartida(Juego *juego)
{
	liberarTexturaRonda(juego);

	juego->puntaje = 0;
	juego->rondaActual = 0;
	juego->rondaRespondida = false;
	juego->clicMapa = (Vector2){0.0f, 0.0f};
	juego->ultimaDistanciaPx = 0.0f;
	juego->ultimoPuntaje = 0;

	if (juego->totalLugares <= 0)
	{
		juego->totalRondas = 0;
		return;
	}

	int pool[MAX_LUGARES];
	for (int i = 0; i < juego->totalLugares; i++)
	{
		pool[i] = i;
	}

	for (int i = juego->totalLugares - 1; i > 0; i--)
	{
		int j = rand() % (i + 1);
		int temp = pool[i];
		pool[i] = pool[j];
		pool[j] = temp;
	}

	juego->totalRondas = (juego->totalLugares < RONDAS_POR_PARTIDA) ? juego->totalLugares : RONDAS_POR_PARTIDA;
	for (int i = 0; i < juego->totalRondas; i++)
	{
		juego->indicesRonda[i] = pool[i];
	}

	cargarTexturaRonda(juego);
}

// carga unicamente la Texture2D del lugar de la ronda actual
void cargarTexturaRonda(Juego *juego)
{
	liberarTexturaRonda(juego);

	if (juego->rondaActual < 0 || juego->rondaActual >= juego->totalRondas)
	{
		return;
	}

	int idxLugar = juego->indicesRonda[juego->rondaActual];
	juego->texturaRonda = LoadTexture(juego->lugares[idxLugar].rutaImagen);
	if (juego->texturaRonda.id > 0)
	{
		SetTextureFilter(juego->texturaRonda, TEXTURE_FILTER_BILINEAR);
	}
}

// libera la textura de la ronda actual antes de pasar a la siguiente o salir
void liberarTexturaRonda(Juego *juego)
{
	if (juego->texturaRonda.id > 0)
	{
		UnloadTexture(juego->texturaRonda);
		juego->texturaRonda = (Texture2D){0};
	}
}

// avanza a la siguiente ronda o muestra la pantalla de resultados
void avanzarSiguienteRonda(Juego *juego)
{
	liberarTexturaRonda(juego);

	juego->rondaActual++;
	juego->rondaRespondida = false;
	juego->clicMapa = (Vector2){0.0f, 0.0f};
	juego->ultimaDistanciaPx = 0.0f;
	juego->ultimoPuntaje = 0;

	if (juego->rondaActual >= juego->totalRondas)
	{
		juego->estadoActual = ESTADO_RESULTADOS;
	}
	else
	{
		cargarTexturaRonda(juego);
	}
}

// puntaje proporcional a la cercania en pixeles sobre el mapa original
int calcularPuntaje(float distanciaPx)
{
	if (distanciaPx <= DISTANCIA_TOLERANCIA_PX)
	{
		return PUNTOS_MAX_RONDA;
	}
	if (distanciaPx >= DISTANCIA_MAXIMA_PUNTOS_PX)
	{
		return 0;
	}

	float factor = 1.0f - (distanciaPx - DISTANCIA_TOLERANCIA_PX) /
							  (DISTANCIA_MAXIMA_PUNTOS_PX - DISTANCIA_TOLERANCIA_PX);
	return (int)roundf((float)PUNTOS_MAX_RONDA * factor);
}

// calcula el rectangulo escalado manteniendo proporcion del mapa original
Rectangle calcularRectanguloMapa(const Juego *juego, Rectangle areaDisponible)
{
	if (juego->mapaMexico.width <= 0 || juego->mapaMexico.height <= 0)
	{
		return areaDisponible;
	}

	float escalaX = areaDisponible.width / (float)juego->mapaMexico.width;
	float escalaY = areaDisponible.height / (float)juego->mapaMexico.height;
	float escala = (escalaX < escalaY) ? escalaX : escalaY;

	float ancho = (float)juego->mapaMexico.width * escala;
	float alto = (float)juego->mapaMexico.height * escala;

	return (Rectangle){
		areaDisponible.x + (areaDisponible.width - ancho) * 0.5f,
		areaDisponible.y + (areaDisponible.height - alto) * 0.5f,
		ancho,
		alto};
}

// dibuja texto con ajuste automatico de linea y retorna la coordenada Y final
float dibujarTextoEnvuelto(const char *texto, Rectangle area, int fontSize, int espaciadoLinea, Color color)
{
	if (!texto || texto[0] == '\0')
	{
		return area.y;
	}

	char buffer[512];
	size_t textoLen = strlen(texto);
	if (textoLen >= sizeof(buffer))
	{
		textoLen = sizeof(buffer) - 1;
	}
	memcpy(buffer, texto, textoLen);
	buffer[textoLen] = '\0';

	char lineaActual[512] = "";
	float y = area.y;

	char *palabra = strtok(buffer, " ");
	while (palabra)
	{
		char candidata[1025];
		if (lineaActual[0] == '\0')
		{
			snprintf(candidata, sizeof(candidata), "%s", palabra);
		}
		else
		{
			snprintf(candidata, sizeof(candidata), "%s %s", lineaActual, palabra);
		}

		if (MeasureText(candidata, fontSize) > (int)area.width && lineaActual[0] != '\0')
		{
			if (y + (float)fontSize > area.y + area.height)
			{
				return y;
			}
			DrawText(lineaActual, (int)area.x, (int)y, fontSize, color);
			y += (float)(fontSize + espaciadoLinea);

			size_t palLen = strlen(palabra);
			if (palLen >= sizeof(lineaActual))
			{
				palLen = sizeof(lineaActual) - 1;
			}
			memcpy(lineaActual, palabra, palLen);
			lineaActual[palLen] = '\0';
		}
		else
		{
			size_t candLen = strlen(candidata);
			if (candLen >= sizeof(lineaActual))
			{
				candLen = sizeof(lineaActual) - 1;
			}
			memcpy(lineaActual, candidata, candLen);
			lineaActual[candLen] = '\0';
		}

		palabra = strtok(NULL, " ");
	}

	if (lineaActual[0] != '\0' && y + (float)fontSize <= area.y + area.height)
	{
		DrawText(lineaActual, (int)area.x, (int)y, fontSize, color);
		y += (float)(fontSize + espaciadoLinea);
	}

	return y;
}

// logica e interfaz grafica del menu principal
void actualizarYDibujarMenu(Juego *juego)
{
	int w = GetScreenWidth();

	float escala = 0.35f;
	float logoW = (float)juego->logo.width * escala;
	float logoH = (float)juego->logo.height * escala;
	Vector2 posLogo = {(w - logoW) / 2.0f, 50.0f};

	if (juego->logo.id > 0)
	{
		DrawTextureEx(juego->logo, posLogo, 0.0f, escala, WHITE);
	}

	const char *titulo = "GEOMEXICO";
	DrawText(titulo, (w - MeasureText(titulo, 50)) / 2, (int)(posLogo.y + logoH + 20), 50, DARKGREEN);

	const char *subtitulo = TextFormat("Lugares cargados: %d  |  Rondas por partida: %d", juego->totalLugares, RONDAS_POR_PARTIDA);
	DrawText(subtitulo, (w - MeasureText(subtitulo, 18)) / 2, (int)(posLogo.y + logoH + 78), 18, GRAY);

	Rectangle btnJugar = {(w - 240.0f) / 2.0f, posLogo.y + logoH + 120.0f, 240.0f, 55.0f};
	Rectangle btnSalir = {(w - 240.0f) / 2.0f, posLogo.y + logoH + 195.0f, 240.0f, 55.0f};

	bool puedeJugar = (juego->totalLugares > 0 && juego->mapaMexico.id > 0);
	Color colorJugar = !puedeJugar ? GRAY : (detectarBoton(btnJugar) ? GREEN : DARKGREEN);
	DrawRectangleRec(btnJugar, colorJugar);
	DrawText("JUGAR", (int)(btnJugar.x + (btnJugar.width - MeasureText("JUGAR", 25)) / 2), (int)(btnJugar.y + 15), 25, WHITE);

	DrawRectangleRec(btnSalir, detectarBoton(btnSalir) ? RED : MAROON);
	DrawText("SALIR", (int)(btnSalir.x + (btnSalir.width - MeasureText("SALIR", 25)) / 2), (int)(btnSalir.y + 15), 25, WHITE);

	if (!puedeJugar)
	{
		const char *aviso = "Error: verifica lugares.txt y assets/mapa_mexico.png";
		DrawText(aviso, (w - MeasureText(aviso, 18)) / 2, (int)(btnSalir.y + 75), 18, RED);
	}

	if (puedeJugar && detectarBoton(btnJugar) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
	{
		iniciarNuevaPartida(juego);
		juego->estadoActual = ESTADO_JUEGO;
	}

	if (detectarBoton(btnSalir) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
	{
		juego->salir = true;
	}
}

// logica e interfaz grafica de la partida con foto, pista y mapa de Mexico
void actualizarYDibujarPartida(Juego *juego)
{
	if (IsKeyPressed(KEY_ESCAPE))
	{
		liberarTexturaRonda(juego);
		juego->estadoActual = ESTADO_MENU;
		return;
	}

	if (juego->totalRondas <= 0 || juego->rondaActual >= juego->totalRondas)
	{
		juego->estadoActual = ESTADO_RESULTADOS;
		return;
	}

	int w = GetScreenWidth();
	int h = GetScreenHeight();
	const Lugar *actual = &juego->lugares[juego->indicesRonda[juego->rondaActual]];

	// barra superior
	DrawRectangle(0, 0, w, 52, (Color){22, 48, 43, 255});
	DrawText(TextFormat("Ronda %d / %d", juego->rondaActual + 1, juego->totalRondas), 20, 14, 24, WHITE);

	const char *txtPuntaje = TextFormat("Puntaje total: %d", juego->puntaje);
	DrawText(txtPuntaje, w - MeasureText(txtPuntaje, 24) - 140, 14, 24, GOLD);

	Rectangle btnMenu = {(float)(w - 115), 10.0f, 95.0f, 32.0f};
	DrawRectangleRec(btnMenu, detectarBoton(btnMenu) ? (Color){180, 60, 60, 255} : (Color){130, 45, 45, 255});
	DrawText("MENU", (int)(btnMenu.x + 21), (int)(btnMenu.y + 7), 18, WHITE);
	if (detectarBoton(btnMenu) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
	{
		liberarTexturaRonda(juego);
		juego->estadoActual = ESTADO_MENU;
		return;
	}

	// layout: panel izquierdo (foto + pista/ficha) y mapa fijo escalado a la derecha
	float margen = 16.0f;
	float topY = 66.0f;
	float panelW = 410.0f;
	float panelH = (float)h - topY - margen;
	Rectangle panelIzq = {margen, topY, panelW, panelH};

	DrawRectangleRec(panelIzq, WHITE);
	DrawRectangleLinesEx(panelIzq, 1.5f, (Color){205, 214, 222, 255});

	// foto del lugar actual (16:9)
	Rectangle cajaFoto = {panelIzq.x + 12.0f, panelIzq.y + 12.0f, panelIzq.width - 24.0f, 218.0f};
	DrawRectangleRec(cajaFoto, (Color){24, 28, 34, 255});
	if (juego->texturaRonda.id > 0)
	{
		float escX = cajaFoto.width / (float)juego->texturaRonda.width;
		float escY = cajaFoto.height / (float)juego->texturaRonda.height;
		float esc = (escX < escY) ? escX : escY;
		float fw = (float)juego->texturaRonda.width * esc;
		float fh = (float)juego->texturaRonda.height * esc;
		Rectangle src = {0.0f, 0.0f, (float)juego->texturaRonda.width, (float)juego->texturaRonda.height};
		Rectangle dst = {cajaFoto.x + (cajaFoto.width - fw) * 0.5f, cajaFoto.y + (cajaFoto.height - fh) * 0.5f, fw, fh};
		DrawTexturePro(juego->texturaRonda, src, dst, (Vector2){0.0f, 0.0f}, 0.0f, WHITE);
	}
	else
	{
		DrawText("Imagen no disponible", (int)cajaFoto.x + 85, (int)cajaFoto.y + 98, 20, LIGHTGRAY);
	}

	// area de mapa a la derecha
	Rectangle areaMapa = {
		panelIzq.x + panelIzq.width + margen,
		topY,
		(float)w - (panelIzq.x + panelIzq.width + margen * 2.0f),
		panelH};
	DrawRectangleRec(areaMapa, (Color){20, 32, 46, 255});
	DrawRectangleLinesEx(areaMapa, 1.5f, (Color){160, 175, 190, 255});

	Rectangle destMapa = calcularRectanguloMapa(juego, areaMapa);
	if (juego->mapaMexico.id > 0)
	{
		Rectangle srcMapa = {0.0f, 0.0f, (float)juego->mapaMexico.width, (float)juego->mapaMexico.height};
		DrawTexturePro(juego->mapaMexico, srcMapa, destMapa, (Vector2){0.0f, 0.0f}, 0.0f, WHITE);
	}

	// procesar clic sobre el mapa escalado
	if (!juego->rondaRespondida && juego->mapaMexico.id > 0)
	{
		Vector2 mouse = GetMousePosition();
		if (CheckCollisionPointRec(mouse, destMapa) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
		{
			float origX = (mouse.x - destMapa.x) * ((float)juego->mapaMexico.width / destMapa.width);
			float origY = (mouse.y - destMapa.y) * ((float)juego->mapaMexico.height / destMapa.height);

			float dx = origX - (float)actual->x;
			float dy = origY - (float)actual->y;
			float distancia = sqrtf(dx * dx + dy * dy);
			int puntosRonda = calcularPuntaje(distancia);

			juego->clicMapa = (Vector2){origX, origY};
			juego->ultimaDistanciaPx = distancia;
			juego->ultimoPuntaje = puntosRonda;
			juego->puntaje += puntosRonda;
			juego->rondaRespondida = true;
		}
	}

	// contenido del panel izquierdo y marcadores del mapa segun estado de la ronda
	float infoY = cajaFoto.y + cajaFoto.height + 14.0f;
	float infoW = panelIzq.width - 24.0f;

	if (!juego->rondaRespondida)
	{
		DrawText("PISTA", (int)(panelIzq.x + 12), (int)infoY, 20, DARKGREEN);
		Rectangle cajaPista = {panelIzq.x + 12.0f, infoY + 28.0f, infoW, 230.0f};
		dibujarTextoEnvuelto(actual->pista, cajaPista, 18, 5, (Color){40, 48, 56, 255});

		Rectangle cajaEpoca = {panelIzq.x + 12.0f, panelIzq.y + panelIzq.height - 82.0f, infoW, 44.0f};
		dibujarTextoEnvuelto(TextFormat("Epoca: %s", actual->epoca), cajaEpoca, 15, 3, GRAY);
		DrawText("Haz clic en el mapa para ubicar este lugar.", (int)(panelIzq.x + 12), (int)(panelIzq.y + panelIzq.height - 32), 16, (Color){28, 95, 168, 255});
	}
	else
	{
		// traducir ambas coordenadas originales a pantalla para dibujar pines y linea
		float escalaX = destMapa.width / (float)juego->mapaMexico.width;
		float escalaY = destMapa.height / (float)juego->mapaMexico.height;

		Vector2 screenClic = {
			destMapa.x + juego->clicMapa.x * escalaX,
			destMapa.y + juego->clicMapa.y * escalaY};
		Vector2 screenReal = {
			destMapa.x + (float)actual->x * escalaX,
			destMapa.y + (float)actual->y * escalaY};

		DrawLineEx(screenClic, screenReal, 3.0f, YELLOW);
		DrawCircleV(screenClic, 8.0f, WHITE);
		DrawCircleV(screenClic, 6.0f, ORANGE);
		DrawCircleV(screenReal, 9.0f, WHITE);
		DrawCircleV(screenReal, 7.0f, GREEN);

		// ficha y resultado en panel izquierdo
		float yCursor = dibujarTextoEnvuelto(actual->nombre, (Rectangle){panelIzq.x + 12.0f, infoY, infoW, 52.0f}, 19, 3, DARKGREEN);
		yCursor = dibujarTextoEnvuelto(TextFormat("%s  |  %s", actual->estado, actual->epoca), (Rectangle){panelIzq.x + 12.0f, yCursor + 2.0f, infoW, 40.0f}, 15, 2, GRAY);

		Rectangle badge = {panelIzq.x + 12.0f, yCursor + 6.0f, infoW, 34.0f};
		DrawRectangleRec(badge, (Color){232, 245, 236, 255});
		DrawRectangleLinesEx(badge, 1.0f, (Color){140, 200, 155, 255});
		DrawText(TextFormat("+%d pts   (Error: %.0f px)", juego->ultimoPuntaje, juego->ultimaDistanciaPx),
				 (int)(badge.x + 10), (int)(badge.y + 8), 18, DARKGREEN);

		float fichaY = badge.y + badge.height + 10.0f;
		float fichaH = (panelIzq.y + panelIzq.height - 62.0f) - fichaY;
		if (fichaH > 20.0f)
		{
			dibujarTextoEnvuelto(actual->ficha, (Rectangle){panelIzq.x + 12.0f, fichaY, infoW, fichaH}, 15, 4, (Color){40, 48, 56, 255});
		}

		const char *textoBtn = (juego->rondaActual + 1 >= juego->totalRondas) ? "VER RESULTADOS" : "SIGUIENTE RONDA";
		Rectangle btnSiguiente = {panelIzq.x + 12.0f, panelIzq.y + panelIzq.height - 52.0f, infoW, 40.0f};
		DrawRectangleRec(btnSiguiente, detectarBoton(btnSiguiente) ? GREEN : DARKGREEN);
		DrawText(textoBtn, (int)(btnSiguiente.x + (btnSiguiente.width - MeasureText(textoBtn, 20)) / 2), (int)(btnSiguiente.y + 10), 20, WHITE);

		if ((detectarBoton(btnSiguiente) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) || IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_ENTER))
		{
			avanzarSiguienteRonda(juego);
		}
	}
}

// pantalla final de puntaje y opciones de reinicio
void actualizarYDibujarResultados(Juego *juego)
{
	int w = GetScreenWidth();
	int h = GetScreenHeight();
	int maxPosible = juego->totalRondas * PUNTOS_MAX_RONDA;

	const char *titulo = "PARTIDA FINALIZADA";
	DrawText(titulo, (w - MeasureText(titulo, 44)) / 2, h / 2 - 140, 44, DARKGREEN);

	const char *resumen = TextFormat("Puntaje final: %d / %d", juego->puntaje, maxPosible);
	DrawText(resumen, (w - MeasureText(resumen, 32)) / 2, h / 2 - 65, 32, DARKGRAY);

	Rectangle btnReiniciar = {(w - 260.0f) / 2.0f, (float)(h / 2 + 20), 260.0f, 52.0f};
	Rectangle btnMenu = {(w - 260.0f) / 2.0f, (float)(h / 2 + 90), 260.0f, 52.0f};

	DrawRectangleRec(btnReiniciar, detectarBoton(btnReiniciar) ? GREEN : DARKGREEN);
	DrawText("JUGAR DE NUEVO", (int)(btnReiniciar.x + (btnReiniciar.width - MeasureText("JUGAR DE NUEVO", 22)) / 2), (int)(btnReiniciar.y + 15), 22, WHITE);

	DrawRectangleRec(btnMenu, detectarBoton(btnMenu) ? DARKGRAY : GRAY);
	DrawText("MENU PRINCIPAL", (int)(btnMenu.x + (btnMenu.width - MeasureText("MENU PRINCIPAL", 22)) / 2), (int)(btnMenu.y + 15), 22, WHITE);

	if (detectarBoton(btnReiniciar) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
	{
		iniciarNuevaPartida(juego);
		juego->estadoActual = ESTADO_JUEGO;
	}

	if (detectarBoton(btnMenu) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
	{
		juego->estadoActual = ESTADO_MENU;
	}
}

// descarga de texturas en memoria grafica antes de cerrar
void liberarRecursos(Juego *juego)
{
	liberarTexturaRonda(juego);

	if (juego->logo.id > 0)
	{
		UnloadTexture(juego->logo);
	}

	if (juego->mapaMexico.id > 0)
	{
		UnloadTexture(juego->mapaMexico);
	}
}

// deteccion de colision entre el cursor y un area rectangular
bool detectarBoton(Rectangle area)
{
	return CheckCollisionPointRec(GetMousePosition(), area);
}
