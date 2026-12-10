#include "raylib.h"
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAX_LUGARES 70
#define RONDAS_POR_PARTIDA 5
#define MAX_HISTORIAL_PUNTAJES 200
#define TOP_CLASIFICACIONES 5
#define ARCHIVO_PUNTAJES "puntajes.bin"
#define DISTANCIA_TOLERANCIA_PX 25.0f
#define DISTANCIA_MAXIMA_PUNTOS_PX 1200.0f
#define PUNTOS_MAX_RONDA 1000
#define ESPACIADO_FUENTE 0.5f
#define ZOOM_MIN_MAPA 1.0f
#define ZOOM_MAX_MAPA 8.0f
#define KM_POR_PIXEL_MAPA 0.855f

// Paleta de tema oscuro elegante
#define COLOR_FONDO (Color){14, 19, 27, 255}
#define COLOR_BARRA (Color){20, 27, 38, 255}
#define COLOR_TARJETA (Color){24, 32, 45, 255}
#define COLOR_TARJETA_ALT (Color){18, 24, 34, 255}
#define COLOR_BORDE (Color){48, 62, 84, 255}
#define COLOR_TEXTO (Color){241, 245, 249, 255}
#define COLOR_TEXTO_SUAVE (Color){148, 163, 184, 255}
#define COLOR_VERDE (Color){16, 185, 129, 255}
#define COLOR_VERDE_HOVER (Color){52, 211, 153, 255}
#define COLOR_DORADO (Color){251, 191, 36, 255}
#define COLOR_ROJO (Color){185, 56, 56, 255}
#define COLOR_ROJO_HOVER (Color){225, 75, 75, 255}
#define COLOR_AZUL_BTN (Color){37, 99, 235, 255}
#define COLOR_AZUL_HOVER (Color){59, 130, 246, 255}
#define COLOR_PIN_USUARIO (Color){249, 115, 22, 255}
#define COLOR_PIN_REAL (Color){34, 197, 94, 255}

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
	bool mute;
	bool tieneSeleccion;
	bool rondaRespondida;
	bool mapaAmpliado;
	bool fotoAmpliada;
	bool pistaExtraUsada;
	bool mostrarClasificaciones;
	int topPuntajes[TOP_CLASIFICACIONES];
	int totalTopPuntajes;
	float zoomMapa;
	Vector2 centroMapa;
	bool arrastrandoMapa;
	bool seMovioArrastre;
	Vector2 inicioArrastreMouse;
	Vector2 clicMapa;
	float ultimaDistanciaPx;
	int ultimoPuntaje;
	bool salir;
	Texture2D logo;
	Texture2D mapaMexico;
	Texture2D texturaRonda;
	Font fontRegular;
	Font fontBold;
	bool fontRegularPersonalizada;
	bool fontBoldPersonalizada;
	Lugar lugares[MAX_LUGARES];
} Juego;

// funciones del sistema
void inicializarJuego(Juego *juego);
void cargarFuentes(Juego *juego);
void cargarDatosDesdeArchivo(Juego *juego, const char *rutaTxt);
void iniciarNuevaPartida(Juego *juego);
void resetearCamaraMapa(Juego *juego);
void confirmarUbicacionRonda(Juego *juego);
void cargarTexturaRonda(Juego *juego);
void liberarTexturaRonda(Juego *juego);
void avanzarSiguienteRonda(Juego *juego);
void guardarYOrdenarPuntajesBinario(Juego *juego, int nuevoPuntaje);
void cargarTopPuntajesBinario(Juego *juego);
int calcularPuntaje(float distanciaPx);
float calcularDistanciaKm(float distanciaPx);
Rectangle calcularRectanguloMapa(const Juego *juego, Rectangle areaDisponible);
void manejarYRenderizarMapa(Juego *juego, const Lugar *actual, Rectangle areaMapa, bool interactivo, bool esAmpliado, bool *hoverInteractivo, bool *hoverBotonMapa);
void dibujarTexto(Font font, const char *texto, float x, float y, float fontSize, Color color);
float medirAnchoTexto(Font font, const char *texto, float fontSize);
void dibujarTextoCentrado(Font font, const char *texto, Rectangle area, float fontSize, Color color);
float dibujarTextoEnvuelto(Font font, const char *texto, Rectangle area, float fontSize, float espaciadoLinea, Color color);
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
	size_t len = strlen(token);
	if (len >= tamano)
	{
		len = tamano - 1;
	}
	memcpy(destino, token, len);
	destino[len] = '\0';
	return true;
}

// construye lista de codepoints ASCII + acentos y caracteres del espanol
static Font cargarFuenteEspanol(const char *ruta, int baseSize, bool *cargada)
{
	int codepoints[128];
	int count = 0;

	for (int cp = 32; cp <= 126; cp++)
	{
		codepoints[count++] = cp;
	}

	const int extras[] = {
		161, 191,						   // ¡ ¿
		193, 201, 205, 209, 211, 218, 220, // Á É Í Ñ Ó Ú Ü
		225, 233, 237, 241, 243, 250, 252, // á é í ñ ó ú ü
		176, 8226						   // ° •
	};
	int numExtras = (int)(sizeof(extras) / sizeof(extras[0]));
	for (int i = 0; i < numExtras; i++)
	{
		codepoints[count++] = extras[i];
	}

	Font f = LoadFontEx(ruta, baseSize, codepoints, count);
	if (f.texture.id > 0)
	{
		SetTextureFilter(f.texture, TEXTURE_FILTER_BILINEAR);
		*cargada = true;
		return f;
	}

	*cargada = false;
	return GetFontDefault();
}

// bucle principal de renderizado con resolucion virtual fija 1280x720
int main(void)
{
	srand((unsigned int)time(NULL));
	const int anchoVirtual = 1280;
	const int altoVirtual = 720;
	EstadoJuego estadoAnterior = ESTADO_MENU;

	SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_WINDOW_RESIZABLE);
	InitWindow(anchoVirtual, altoVirtual, "GeoMexico");
	SetWindowMinSize(960, 540);
	SetExitKey(KEY_NULL);
	SetTargetFPS(60);

	// Lienzo virtual 1280x720 para mantener proporciones exactas al maximizar
	RenderTexture2D lienzo = LoadRenderTexture(anchoVirtual, altoVirtual);
	SetTextureFilter(lienzo.texture, TEXTURE_FILTER_BILINEAR);

	InitAudioDevice();
	SetMasterVolume(1.0f);
	Music mus = LoadMusicStream("assets/musica/menu.mp3");
	PlayMusicStream(mus);

	Juego juego = {0};
	inicializarJuego(&juego);

	while (!WindowShouldClose() && !juego.salir)
	{
		// Calcular escala y margenes para mapear el mouse de pantalla real a 1280x720
		float winW = (float)GetScreenWidth();
		float winH = (float)GetScreenHeight();
		float escalaX = winW / (float)anchoVirtual;
		float escalaY = winH / (float)altoVirtual;
		float escala = (escalaX < escalaY) ? escalaX : escalaY;
		if (escala <= 0.0f)
			escala = 1.0f;

		float offsetX = (winW - (float)anchoVirtual * escala) * 0.5f;
		float offsetY = (winH - (float)altoVirtual * escala) * 0.5f;

		SetMouseOffset((int)(-offsetX), (int)(-offsetY));
		SetMouseScale(1.0f / escala, 1.0f / escala);

		if (!juego.mute)
		{
			UpdateMusicStream(mus);
		}

		if (juego.estadoActual != estadoAnterior)
		{
			StopMusicStream(mus);
			UnloadMusicStream(mus);
			char nombre[64];
			switch (juego.estadoActual)
			{
			case ESTADO_MENU:
				mus = LoadMusicStream("assets/musica/menu.mp3");
				break;

			case ESTADO_JUEGO:
				snprintf(nombre, sizeof(nombre), "assets/musica/puzzle-%d.mp3", 1 + rand() % 3);
				mus = LoadMusicStream(nombre);
				break;

			case ESTADO_RESULTADOS:
				snprintf(nombre, sizeof(nombre), "assets/musica/resultados-%d.mp3", 1 + rand() % 2);
				mus = LoadMusicStream(nombre);
				break;
			}
			if (!juego.mute)
			{
				PlayMusicStream(mus);
			}
		}
		estadoAnterior = juego.estadoActual;

		Rectangle areaBtnSonido = {(float)anchoVirtual - 255.0f, 11.0f, 128.0f, 32.0f};
		bool clicBtnSonido = (juego.estadoActual == ESTADO_JUEGO && !juego.mapaAmpliado && !juego.fotoAmpliada &&
							  CheckCollisionPointRec(GetMousePosition(), areaBtnSonido) &&
							  IsMouseButtonPressed(MOUSE_BUTTON_LEFT));

		if (IsKeyPressed(KEY_S) || clicBtnSonido)
		{
			juego.mute = !juego.mute;
			if (juego.mute)
				PauseMusicStream(mus);
			else
				ResumeMusicStream(mus);
		}

		if (IsKeyPressed(KEY_F11) || IsKeyPressed(KEY_F))
		{
			ToggleBorderlessWindowed();
		}

		// 1. Dibujar todo el juego sobre el lienzo fijo 1280x720
		BeginTextureMode(lienzo);
		ClearBackground(COLOR_FONDO);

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
		EndTextureMode();

		// 2. Proyectar el lienzo escalado a la ventana actual
		BeginDrawing();
		ClearBackground((Color){8, 11, 16, 255});
		Rectangle src = {0.0f, 0.0f, (float)lienzo.texture.width, -(float)lienzo.texture.height};
		Rectangle dst = {offsetX, offsetY, (float)anchoVirtual * escala, (float)altoVirtual * escala};
		DrawTexturePro(lienzo.texture, src, dst, (Vector2){0.0f, 0.0f}, 0.0f, WHITE);
		EndDrawing();
	}

	SetMouseOffset(0, 0);
	SetMouseScale(1.0f, 1.0f);
	UnloadRenderTexture(lienzo);
	StopMusicStream(mus);
	UnloadMusicStream(mus);
	liberarRecursos(&juego);
	CloseAudioDevice();
	CloseWindow();

	return 0;
}

// configuracion inicial de variables, fuentes, datos y texturas base
void inicializarJuego(Juego *juego)
{
	juego->estadoActual = ESTADO_MENU;
	juego->puntaje = 0;
	juego->rondaActual = 0;
	juego->totalRondas = 0;
	juego->totalLugares = 0;
	juego->mute = false;
	juego->tieneSeleccion = false;
	juego->rondaRespondida = false;
	juego->mapaAmpliado = false;
	juego->fotoAmpliada = false;
	juego->pistaExtraUsada = false;
	juego->mostrarClasificaciones = false;
	juego->totalTopPuntajes = 0;
	juego->zoomMapa = ZOOM_MIN_MAPA;
	juego->centroMapa = (Vector2){0.0f, 0.0f};
	juego->arrastrandoMapa = false;
	juego->seMovioArrastre = false;
	juego->inicioArrastreMouse = (Vector2){0.0f, 0.0f};
	juego->clicMapa = (Vector2){0.0f, 0.0f};
	juego->ultimaDistanciaPx = 0.0f;
	juego->ultimoPuntaje = 0;
	juego->salir = false;
	juego->texturaRonda = (Texture2D){0};

	cargarFuentes(juego);

	juego->logo = LoadTexture("assets/logo.png");
	if (juego->logo.id > 0)
	{
		SetTextureFilter(juego->logo, TEXTURE_FILTER_BILINEAR);
	}

	Image icono = LoadImage("assets/logo.png");
	if (icono.data != NULL)
	{
		SetWindowIcon(icono);
		UnloadImage(icono);
	}

	juego->mapaMexico = LoadTexture("assets/mapa_mexico.png");

	juego->mapaMexico = LoadTexture("assets/mapa_mexico.png");
	if (juego->mapaMexico.id > 0)
	{
		SetTextureFilter(juego->mapaMexico, TEXTURE_FILTER_BILINEAR);
	}

	cargarDatosDesdeArchivo(juego, "lugares.txt");
	cargarTopPuntajesBinario(juego);
}

// carga tipografias personalizadas desde assets/fonts
void cargarFuentes(Juego *juego)
{
	juego->fontRegular = cargarFuenteEspanol("assets/fonts/Poppins-Regular.ttf", 40, &juego->fontRegularPersonalizada);
	juego->fontBold = cargarFuenteEspanol("assets/fonts/Poppins-SemiBold.ttf", 44, &juego->fontBoldPersonalizada);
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

		if (item.x <= 0 && item.y <= 0)
		{
			continue;
		}

		juego->lugares[juego->totalLugares] = item;
		juego->totalLugares++;
	}

	fclose(f);
}

// lee el historial binario, ordena descendente con metodo burbuja y extrae Top 5
void cargarTopPuntajesBinario(Juego *juego)
{
	juego->totalTopPuntajes = 0;
	FILE *f = fopen(ARCHIVO_PUNTAJES, "rb");
	if (!f)
	{
		return;
	}

	int historial[MAX_HISTORIAL_PUNTAJES];
	int totalLeidos = (int)fread(historial, sizeof(int), MAX_HISTORIAL_PUNTAJES, f);
	fclose(f);

	// Ordenacion de burbuja (Bubble Sort) en orden descendente
	for (int i = 0; i < totalLeidos - 1; i++)
	{
		for (int j = 0; j < totalLeidos - i - 1; j++)
		{
			if (historial[j] < historial[j + 1])
			{
				int temp = historial[j];
				historial[j] = historial[j + 1];
				historial[j + 1] = temp;
			}
		}
	}

	int limite = (totalLeidos < TOP_CLASIFICACIONES) ? totalLeidos : TOP_CLASIFICACIONES;
	for (int i = 0; i < limite; i++)
	{
		juego->topPuntajes[i] = historial[i];
	}
	juego->totalTopPuntajes = limite;
}

// guarda el puntaje final en puntajes.bin y actualiza la tabla Top 5
void guardarYOrdenarPuntajesBinario(Juego *juego, int nuevoPuntaje)
{
	int historial[MAX_HISTORIAL_PUNTAJES];
	int total = 0;

	FILE *fLectura = fopen(ARCHIVO_PUNTAJES, "rb");
	if (fLectura)
	{
		total = (int)fread(historial, sizeof(int), MAX_HISTORIAL_PUNTAJES - 1, fLectura);
		fclose(fLectura);
	}

	historial[total++] = nuevoPuntaje;

	// Ordenacion de burbuja (Bubble Sort) de mayor a menor
	for (int i = 0; i < total - 1; i++)
	{
		for (int j = 0; j < total - i - 1; j++)
		{
			if (historial[j] < historial[j + 1])
			{
				int temp = historial[j];
				historial[j] = historial[j + 1];
				historial[j + 1] = temp;
			}
		}
	}

	FILE *fEscritura = fopen(ARCHIVO_PUNTAJES, "wb");
	if (fEscritura)
	{
		fwrite(historial, sizeof(int), (size_t)total, fEscritura);
		fclose(fEscritura);
	}

	int limite = (total < TOP_CLASIFICACIONES) ? total : TOP_CLASIFICACIONES;
	for (int i = 0; i < limite; i++)
	{
		juego->topPuntajes[i] = historial[i];
	}
	juego->totalTopPuntajes = limite;
}

// centra y restablece el zoom del mapa al tamano completo
void resetearCamaraMapa(Juego *juego)
{
	juego->zoomMapa = ZOOM_MIN_MAPA;
	juego->arrastrandoMapa = false;
	juego->seMovioArrastre = false;
	if (juego->mapaMexico.id > 0)
	{
		juego->centroMapa = (Vector2){(float)juego->mapaMexico.width * 0.5f, (float)juego->mapaMexico.height * 0.5f};
	}
	else
	{
		juego->centroMapa = (Vector2){0.0f, 0.0f};
	}
}

// fija la ubicacion seleccionada, calcula distancia euclidiana y suma puntaje
void confirmarUbicacionRonda(Juego *juego)
{
	if (juego->rondaRespondida || !juego->tieneSeleccion)
	{
		return;
	}
	if (juego->rondaActual < 0 || juego->rondaActual >= juego->totalRondas)
	{
		return;
	}

	const Lugar *actual = &juego->lugares[juego->indicesRonda[juego->rondaActual]];
	float dx = juego->clicMapa.x - (float)actual->x;
	float dy = juego->clicMapa.y - (float)actual->y;
	float distancia = sqrtf(dx * dx + dy * dy);
	int puntosRonda = calcularPuntaje(distancia);
	if (juego->pistaExtraUsada)
	{
		puntosRonda -= 250;
		if (puntosRonda < 0)
		{
			puntosRonda = 0;
		}
	}

	juego->ultimaDistanciaPx = distancia;
	juego->ultimoPuntaje = puntosRonda;
	juego->puntaje += puntosRonda;
	juego->rondaRespondida = true;
}

// selecciona rondas aleatorias sin repetir y carga la textura inicial
void iniciarNuevaPartida(Juego *juego)
{
	liberarTexturaRonda(juego);

	juego->puntaje = 0;
	juego->rondaActual = 0;
	juego->tieneSeleccion = false;
	juego->rondaRespondida = false;
	juego->mapaAmpliado = false;
	juego->fotoAmpliada = false;
	juego->mostrarClasificaciones = false;
	juego->clicMapa = (Vector2){0.0f, 0.0f};
	juego->ultimaDistanciaPx = 0.0f;
	juego->ultimoPuntaje = 0;
	juego->pistaExtraUsada = false;
	resetearCamaraMapa(juego);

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

// avanza a la siguiente ronda o muestra la pantalla de resultados y guarda puntaje
void avanzarSiguienteRonda(Juego *juego)
{
	liberarTexturaRonda(juego);

	juego->rondaActual++;
	juego->tieneSeleccion = false;
	juego->rondaRespondida = false;
	juego->mapaAmpliado = false;
	juego->fotoAmpliada = false;
	juego->pistaExtraUsada = false;
	juego->clicMapa = (Vector2){0.0f, 0.0f};
	juego->ultimaDistanciaPx = 0.0f;
	juego->ultimoPuntaje = 0;
	resetearCamaraMapa(juego);

	if (juego->rondaActual >= juego->totalRondas)
	{
		guardarYOrdenarPuntajesBinario(juego, juego->puntaje);
		juego->mostrarClasificaciones = true;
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

// convierte pixeles del mapa original a kilometros aproximados
float calcularDistanciaKm(float distanciaPx)
{
	return distanciaPx * KM_POR_PIXEL_MAPA;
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

// limita el centro del mapa para que no salga de los bordes al hacer zoom
static void limitarCamaraMapa(Juego *juego, Rectangle areaMapa)
{
	if (juego->mapaMexico.width <= 0 || juego->mapaMexico.height <= 0)
	{
		return;
	}
	if (juego->zoomMapa <= ZOOM_MIN_MAPA + 0.001f)
	{
		resetearCamaraMapa(juego);
		return;
	}

	float escX = areaMapa.width / (float)juego->mapaMexico.width;
	float escY = areaMapa.height / (float)juego->mapaMexico.height;
	float baseScale = (escX < escY) ? escX : escY;
	float camZoom = baseScale * juego->zoomMapa;

	float visW = areaMapa.width / camZoom;
	float visH = areaMapa.height / camZoom;
	float mapW = (float)juego->mapaMexico.width;
	float mapH = (float)juego->mapaMexico.height;

	if (visW >= mapW)
	{
		juego->centroMapa.x = mapW * 0.5f;
	}
	else
	{
		float minX = visW * 0.5f;
		float maxX = mapW - visW * 0.5f;
		if (juego->centroMapa.x < minX)
			juego->centroMapa.x = minX;
		if (juego->centroMapa.x > maxX)
			juego->centroMapa.x = maxX;
	}

	if (visH >= mapH)
	{
		juego->centroMapa.y = mapH * 0.5f;
	}
	else
	{
		float minY = visH * 0.5f;
		float maxY = mapH - visH * 0.5f;
		if (juego->centroMapa.y < minY)
			juego->centroMapa.y = minY;
		if (juego->centroMapa.y > maxY)
			juego->centroMapa.y = maxY;
	}
}

// dibuja mapa con zoom/arrastre, preseleccion multiple y pines de respuesta
void manejarYRenderizarMapa(Juego *juego, const Lugar *actual, Rectangle areaMapa, bool interactivo, bool esAmpliado, bool *hoverInteractivo, bool *hoverBotonMapa)
{
	DrawRectangleRounded(areaMapa, 0.03f, 8, COLOR_TARJETA_ALT);

	if (juego->mapaMexico.id <= 0)
	{
		dibujarTextoCentrado(juego->fontRegular, "Mapa no disponible", areaMapa, 18.0f, COLOR_TEXTO_SUAVE);
		return;
	}

	float escX = areaMapa.width / (float)juego->mapaMexico.width;
	float escY = areaMapa.height / (float)juego->mapaMexico.height;
	float baseScale = (escX < escY) ? escX : escY;

	if (juego->centroMapa.x <= 0.0f && juego->centroMapa.y <= 0.0f)
	{
		resetearCamaraMapa(juego);
	}

	Rectangle btnZoomMas = {areaMapa.x + areaMapa.width - 44.0f, areaMapa.y + areaMapa.height - 124.0f, 34.0f, 34.0f};
	Rectangle btnZoomMenos = {areaMapa.x + areaMapa.width - 44.0f, areaMapa.y + areaMapa.height - 84.0f, 34.0f, 34.0f};
	Rectangle btnZoomReset = {areaMapa.x + areaMapa.width - 44.0f, areaMapa.y + areaMapa.height - 44.0f, 34.0f, 34.0f};
	bool sobreCtrlZoom = false;

	if (interactivo && esAmpliado)
	{
		if (detectarBoton(btnZoomMas) || detectarBoton(btnZoomMenos) || detectarBoton(btnZoomReset))
		{
			sobreCtrlZoom = true;
			if (hoverBotonMapa)
			{
				*hoverBotonMapa = true;
			}
		}

		if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
		{
			if (detectarBoton(btnZoomMas))
			{
				juego->zoomMapa *= 1.35f;
				if (juego->zoomMapa > ZOOM_MAX_MAPA)
					juego->zoomMapa = ZOOM_MAX_MAPA;
			}
			else if (detectarBoton(btnZoomMenos))
			{
				juego->zoomMapa /= 1.35f;
				if (juego->zoomMapa < ZOOM_MIN_MAPA)
					juego->zoomMapa = ZOOM_MIN_MAPA;
			}
			else if (detectarBoton(btnZoomReset))
			{
				resetearCamaraMapa(juego);
			}
		}
	}

	limitarCamaraMapa(juego, areaMapa);

	Camera2D cam = {0};
	cam.zoom = baseScale * juego->zoomMapa;
	cam.target = juego->centroMapa;
	cam.offset = (Vector2){areaMapa.x + areaMapa.width * 0.5f, areaMapa.y + areaMapa.height * 0.5f};

	if (interactivo)
	{
		Vector2 mouse = GetMousePosition();
		bool enArea = CheckCollisionPointRec(mouse, areaMapa);

		if (enArea && !sobreCtrlZoom)
		{
			if (hoverInteractivo)
			{
				*hoverInteractivo = true;
			}

			// Zoom con rueda del mouse hacia el cursor
			float wheel = GetMouseWheelMove();
			if (wheel != 0.0f)
			{
				Vector2 mundoAntes = GetScreenToWorld2D(mouse, cam);
				float factor = (wheel > 0.0f) ? 1.18f : (1.0f / 1.18f);
				juego->zoomMapa *= factor;
				if (juego->zoomMapa < ZOOM_MIN_MAPA)
					juego->zoomMapa = ZOOM_MIN_MAPA;
				if (juego->zoomMapa > ZOOM_MAX_MAPA)
					juego->zoomMapa = ZOOM_MAX_MAPA;

				cam.zoom = baseScale * juego->zoomMapa;
				Vector2 mundoDespues = GetScreenToWorld2D(mouse, cam);
				juego->centroMapa.x += (mundoAntes.x - mundoDespues.x);
				juego->centroMapa.y += (mundoAntes.y - mundoDespues.y);
				limitarCamaraMapa(juego, areaMapa);
				cam.target = juego->centroMapa;
			}

			// Paneo con clic derecho
			if (IsMouseButtonDown(MOUSE_BUTTON_RIGHT) && juego->zoomMapa > ZOOM_MIN_MAPA)
			{
				Vector2 delta = GetMouseDelta();
				juego->centroMapa.x -= delta.x / cam.zoom;
				juego->centroMapa.y -= delta.y / cam.zoom;
				limitarCamaraMapa(juego, areaMapa);
				cam.target = juego->centroMapa;
			}

			// Clic izquierdo en 1.0x coloca pin al instante; con zoom > 1.0x prepara clic o arrastre
			if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
			{
				if (juego->zoomMapa <= ZOOM_MIN_MAPA + 0.05f)
				{
					juego->arrastrandoMapa = false;
					juego->seMovioArrastre = false;
					if (!juego->rondaRespondida)
					{
						Vector2 mundo = GetScreenToWorld2D(mouse, cam);
						if (mundo.x >= 0.0f && mundo.x <= (float)juego->mapaMexico.width &&
							mundo.y >= 0.0f && mundo.y <= (float)juego->mapaMexico.height)
						{
							juego->clicMapa = mundo;
							juego->tieneSeleccion = true;
						}
					}
				}
				else
				{
					juego->arrastrandoMapa = true;
					juego->inicioArrastreMouse = mouse;
					juego->seMovioArrastre = false;
				}
			}
		}

		// Continuar arrastre izquierdo cuando hay zoom > 1.0x
		if (juego->arrastrandoMapa && IsMouseButtonDown(MOUSE_BUTTON_LEFT))
		{
			if (juego->zoomMapa > ZOOM_MIN_MAPA + 0.05f)
			{
				float dx = mouse.x - juego->inicioArrastreMouse.x;
				float dy = mouse.y - juego->inicioArrastreMouse.y;
				if (sqrtf(dx * dx + dy * dy) > 8.0f)
				{
					juego->seMovioArrastre = true;
				}
				if (juego->seMovioArrastre)
				{
					Vector2 delta = GetMouseDelta();
					juego->centroMapa.x -= delta.x / cam.zoom;
					juego->centroMapa.y -= delta.y / cam.zoom;
					limitarCamaraMapa(juego, areaMapa);
					cam.target = juego->centroMapa;
				}
			}
		}

		// Soltar boton izquierdo sin arrastrar: colocar o mover pin tentativo
		if (juego->arrastrandoMapa && IsMouseButtonReleased(MOUSE_BUTTON_LEFT))
		{
			juego->arrastrandoMapa = false;
			if (!juego->seMovioArrastre && !juego->rondaRespondida && enArea && !sobreCtrlZoom)
			{
				Vector2 mundo = GetScreenToWorld2D(mouse, cam);
				if (mundo.x >= 0.0f && mundo.x <= (float)juego->mapaMexico.width &&
					mundo.y >= 0.0f && mundo.y <= (float)juego->mapaMexico.height)
				{
					juego->clicMapa = mundo;
					juego->tieneSeleccion = true;
				}
			}
		}
	}

	// Renderizado recortado al area del mapa
	BeginScissorMode((int)areaMapa.x, (int)areaMapa.y, (int)areaMapa.width, (int)areaMapa.height);
	BeginMode2D(cam);

	DrawTexture(juego->mapaMexico, 0, 0, WHITE);

	if (juego->rondaRespondida)
	{
		Vector2 posReal = {(float)actual->x, (float)actual->y};
		float grosor = (esAmpliado ? 3.5f : 2.2f) / cam.zoom;
		float rClic = (esAmpliado ? 8.0f : 5.5f) / cam.zoom;
		float rReal = (esAmpliado ? 9.0f : 6.0f) / cam.zoom;
		float borde = 2.0f / cam.zoom;

		DrawLineEx(juego->clicMapa, posReal, grosor, COLOR_DORADO);
		DrawCircleV(juego->clicMapa, rClic + borde, WHITE);
		DrawCircleV(juego->clicMapa, rClic, COLOR_PIN_USUARIO);
		DrawCircleV(posReal, rReal + borde, WHITE);
		DrawCircleV(posReal, rReal, COLOR_PIN_REAL);
	}
	else if (juego->tieneSeleccion)
	{
		float rSel = (esAmpliado ? 8.0f : 5.5f) / cam.zoom;
		float borde = 2.0f / cam.zoom;
		DrawCircleV(juego->clicMapa, rSel + borde * 2.0f, (Color){249, 115, 22, 95});
		DrawCircleV(juego->clicMapa, rSel + borde, WHITE);
		DrawCircleV(juego->clicMapa, rSel, COLOR_PIN_USUARIO);
	}

	EndMode2D();

	// Etiqueta flotante del lugar real en modo ampliado
	if (esAmpliado && juego->rondaRespondida)
	{
		Vector2 screenReal = GetWorldToScreen2D((Vector2){(float)actual->x, (float)actual->y}, cam);
		const char *etq = actual->nombre;
		float anchoEtq = medirAnchoTexto(juego->fontBold, etq, 15.0f) + 14.0f;
		float ex = screenReal.x + 14.0f;
		float ey = screenReal.y - 14.0f;
		if (ex + anchoEtq > areaMapa.x + areaMapa.width - 54.0f)
		{
			ex = screenReal.x - anchoEtq - 14.0f;
		}
		if (ex < areaMapa.x + 6.0f)
		{
			ex = areaMapa.x + 6.0f;
		}
		if (ey < areaMapa.y + 6.0f)
		{
			ey = areaMapa.y + 6.0f;
		}
		if (ey + 26.0f > areaMapa.y + areaMapa.height - 6.0f)
		{
			ey = areaMapa.y + areaMapa.height - 32.0f;
		}
		Rectangle pill = {ex, ey, anchoEtq, 24.0f};
		DrawRectangleRounded(pill, 0.35f, 6, (Color){14, 19, 27, 230});
		DrawRectangleRoundedLinesEx(pill, 0.35f, 6, 1.0f, COLOR_PIN_REAL);
		dibujarTextoCentrado(juego->fontBold, etq, pill, 15.0f, COLOR_TEXTO);
	}

	EndScissorMode();

	// Controles e indicador de zoom en pantalla
	if (esAmpliado)
	{
		Rectangle pillZoom = {areaMapa.x + 12.0f, areaMapa.y + areaMapa.height - 38.0f, 150.0f, 28.0f};
		DrawRectangleRounded(pillZoom, 0.3f, 8, (Color){14, 19, 27, 215});
		DrawRectangleRoundedLinesEx(pillZoom, 0.3f, 8, 1.0f, COLOR_BORDE);
		dibujarTextoCentrado(juego->fontRegular, TextFormat("Zoom: %.1fx  [R] Reset", juego->zoomMapa), pillZoom, 14.0f, COLOR_TEXTO_SUAVE);

		bool hMas = detectarBoton(btnZoomMas);
		bool hMenos = detectarBoton(btnZoomMenos);
		bool hReset = detectarBoton(btnZoomReset);

		DrawRectangleRounded(btnZoomMas, 0.25f, 6, hMas ? COLOR_AZUL_HOVER : (Color){24, 32, 45, 235});
		DrawRectangleRoundedLinesEx(btnZoomMas, 0.25f, 6, 1.0f, COLOR_BORDE);
		dibujarTextoCentrado(juego->fontBold, "+", btnZoomMas, 20.0f, COLOR_TEXTO);

		DrawRectangleRounded(btnZoomMenos, 0.25f, 6, hMenos ? COLOR_AZUL_HOVER : (Color){24, 32, 45, 235});
		DrawRectangleRoundedLinesEx(btnZoomMenos, 0.25f, 6, 1.0f, COLOR_BORDE);
		dibujarTextoCentrado(juego->fontBold, "-", btnZoomMenos, 22.0f, COLOR_TEXTO);

		DrawRectangleRounded(btnZoomReset, 0.25f, 6, hReset ? COLOR_AZUL_HOVER : (Color){24, 32, 45, 235});
		DrawRectangleRoundedLinesEx(btnZoomReset, 0.25f, 6, 1.0f, COLOR_BORDE);
		dibujarTextoCentrado(juego->fontBold, "1:1", btnZoomReset, 13.0f, COLOR_TEXTO);
	}
	else if (juego->zoomMapa > ZOOM_MIN_MAPA + 0.05f)
	{
		Rectangle pillMiniZoom = {areaMapa.x + 8.0f, areaMapa.y + areaMapa.height - 28.0f, 54.0f, 22.0f};
		DrawRectangleRounded(pillMiniZoom, 0.3f, 6, (Color){14, 19, 27, 215});
		dibujarTextoCentrado(juego->fontBold, TextFormat("%.1fx", juego->zoomMapa), pillMiniZoom, 13.0f, COLOR_DORADO);
	}
}

void dibujarTexto(Font font, const char *texto, float x, float y, float fontSize, Color color)
{
	DrawTextEx(font, texto, (Vector2){x, y}, fontSize, ESPACIADO_FUENTE, color);
}

float medirAnchoTexto(Font font, const char *texto, float fontSize)
{
	return MeasureTextEx(font, texto, fontSize, ESPACIADO_FUENTE).x;
}

void dibujarTextoCentrado(Font font, const char *texto, Rectangle area, float fontSize, Color color)
{
	Vector2 tam = MeasureTextEx(font, texto, fontSize, ESPACIADO_FUENTE);
	float x = area.x + (area.width - tam.x) * 0.5f;
	float y = area.y + (area.height - tam.y) * 0.5f;
	DrawTextEx(font, texto, (Vector2){x, y}, fontSize, ESPACIADO_FUENTE, color);
}

// dibuja texto con ajuste automatico de linea y retorna la coordenada Y final
float dibujarTextoEnvuelto(Font font, const char *texto, Rectangle area, float fontSize, float espaciadoLinea, Color color)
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

		if (medirAnchoTexto(font, candidata, fontSize) > area.width && lineaActual[0] != '\0')
		{
			if (y + fontSize > area.y + area.height)
			{
				return y;
			}
			dibujarTexto(font, lineaActual, area.x, y, fontSize, color);
			y += fontSize + espaciadoLinea;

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

	if (lineaActual[0] != '\0' && y + fontSize <= area.y + area.height)
	{
		dibujarTexto(font, lineaActual, area.x, y, fontSize, color);
		y += fontSize + espaciadoLinea;
	}

	return y;
}

// logica e interfaz grafica del menu principal
void actualizarYDibujarMenu(Juego *juego)
{
	int w = 1280;
	int h = 720;
	bool sobreBoton = false;

	float cardW = 540.0f;
	float cardH = 490.0f;
	Rectangle card = {((float)w - cardW) * 0.5f, ((float)h - cardH) * 0.5f, cardW, cardH};
	DrawRectangleRounded(card, 0.05f, 12, COLOR_TARJETA);
	DrawRectangleRoundedLinesEx(card, 0.05f, 12, 1.5f, COLOR_BORDE);

	float logoObjAlto = 165.0f;
	float logoH = (juego->logo.id > 0 && juego->logo.height > 0) ? logoObjAlto : 0.0f;
	float escala = (juego->logo.id > 0 && juego->logo.height > 0) ? (logoObjAlto / (float)juego->logo.height) : 0.0f;
	float logoW = (float)juego->logo.width * escala;
	Vector2 posLogo = {((float)w - logoW) * 0.5f, card.y + 28.0f};

	if (juego->logo.id > 0)
	{
		DrawTextureEx(juego->logo, posLogo, 0.0f, escala, WHITE);
	}

	float tituloY = posLogo.y + logoH + 14.0f;
	const char *titulo = "GEOMEXICO";
	float anchoTitulo = medirAnchoTexto(juego->fontBold, titulo, 48.0f);
	dibujarTexto(juego->fontBold, titulo, ((float)w - anchoTitulo) * 0.5f, tituloY, 48.0f, COLOR_VERDE);

	float subY = tituloY + 54.0f;

	Rectangle btnJugar = {((float)w - 270.0f) * 0.5f, subY + 42.0f, 270.0f, 54.0f};
	Rectangle btnSalir = {((float)w - 270.0f) * 0.5f, btnJugar.y + 68.0f, 270.0f, 54.0f};

	bool puedeJugar = (juego->totalLugares > 0 && juego->mapaMexico.id > 0);
	bool hoverJugar = detectarBoton(btnJugar);
	bool hoverSalir = detectarBoton(btnSalir);
	if ((puedeJugar && hoverJugar) || hoverSalir)
	{
		sobreBoton = true;
	}

	Color colorJugar = !puedeJugar ? COLOR_BORDE : (hoverJugar ? COLOR_VERDE_HOVER : COLOR_VERDE);
	DrawRectangleRounded(btnJugar, 0.22f, 10, colorJugar);
	dibujarTextoCentrado(juego->fontBold, "JUGAR", btnJugar, 24.0f, COLOR_FONDO);

	DrawRectangleRounded(btnSalir, 0.22f, 10, hoverSalir ? COLOR_ROJO_HOVER : COLOR_ROJO);
	dibujarTextoCentrado(juego->fontBold, "SALIR", btnSalir, 22.0f, COLOR_TEXTO);

	if (!puedeJugar)
	{
		const char *aviso = "Error: verifica lugares.txt y assets/mapa_mexico.png";
		float anchoAviso = medirAnchoTexto(juego->fontRegular, aviso, 16.0f);
		dibujarTexto(juego->fontRegular, aviso, ((float)w - anchoAviso) * 0.5f, card.y + cardH + 14.0f, 16.0f, COLOR_ROJO_HOVER);
	}

	SetMouseCursor(sobreBoton ? MOUSE_CURSOR_POINTING_HAND : MOUSE_CURSOR_DEFAULT);

	if (puedeJugar && hoverJugar && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
	{
		iniciarNuevaPartida(juego);
		juego->estadoActual = ESTADO_JUEGO;
	}

	if (hoverSalir && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
	{
		juego->salir = true;
	}
}

// logica e interfaz grafica de la partida: foto grande a la izq, pista arriba-der, mapa abajo-der
void actualizarYDibujarPartida(Juego *juego)
{
	if (IsKeyPressed(KEY_M) && !juego->fotoAmpliada)
	{
		juego->mapaAmpliado = !juego->mapaAmpliado;
		juego->arrastrandoMapa = false;
		juego->seMovioArrastre = false;
	}

	if (IsKeyPressed(KEY_R) && !juego->fotoAmpliada)
	{
		resetearCamaraMapa(juego);
	}

	if (IsKeyPressed(KEY_ESCAPE))
	{
		if (juego->fotoAmpliada)
		{
			juego->fotoAmpliada = false;
			return;
		}
		if (juego->mapaAmpliado)
		{
			juego->mapaAmpliado = false;
			return;
		}
		liberarTexturaRonda(juego);
		juego->estadoActual = ESTADO_MENU;
		return;
	}

	if (juego->totalRondas <= 0 || juego->rondaActual >= juego->totalRondas)
	{
		juego->estadoActual = ESTADO_RESULTADOS;
		return;
	}

	int w = 1280;
	int h = 720;
	const Lugar *actual = &juego->lugares[juego->indicesRonda[juego->rondaActual]];
	bool interactivoFondo = !juego->mapaAmpliado && !juego->fotoAmpliada;
	bool hoverMapa = false;
	bool hoverBoton = false;
	bool confirmoEnFrame = false;
	bool abrioModalEnFrame = false;

	// barra superior
	DrawRectangle(0, 0, w, 54, COLOR_BARRA);
	DrawLine(0, 54, w, 54, COLOR_BORDE);
	dibujarTexto(juego->fontBold, TextFormat("Ronda %d / %d", juego->rondaActual + 1, juego->totalRondas), 20.0f, 14.0f, 24.0f, COLOR_TEXTO);

	const char *txtPuntaje = TextFormat("Puntaje: %d", juego->puntaje);
	float anchoPuntaje = medirAnchoTexto(juego->fontBold, txtPuntaje, 24.0f);
	dibujarTexto(juego->fontBold, txtPuntaje, (float)w - anchoPuntaje - 275.0f, 14.0f, 24.0f, COLOR_DORADO);

	// Boton indicador de sonido ([S] o clic)
	Rectangle btnSonido = {(float)w - 255.0f, 11.0f, 128.0f, 32.0f};
	bool hoverSonido = interactivoFondo && detectarBoton(btnSonido);
	if (hoverSonido)
	{
		hoverBoton = true;
	}
	Color bgSonido = juego->mute
						 ? (hoverSonido ? COLOR_ROJO_HOVER : COLOR_ROJO)
						 : (hoverSonido ? COLOR_TARJETA : COLOR_TARJETA_ALT);
	DrawRectangleRounded(btnSonido, 0.25f, 8, bgSonido);
	DrawRectangleRoundedLinesEx(btnSonido, 0.25f, 8, 1.0f, juego->mute ? COLOR_ROJO_HOVER : COLOR_BORDE);
	dibujarTextoCentrado(juego->fontBold, juego->mute ? "SONIDO: OFF [S]" : "SONIDO: ON [S]", btnSonido, 14.0f,
						 juego->mute ? COLOR_TEXTO : COLOR_TEXTO_SUAVE);

	Rectangle btnMenu = {(float)w - 115.0f, 11.0f, 95.0f, 32.0f};
	bool hoverMenu = interactivoFondo && detectarBoton(btnMenu);
	if (hoverMenu)
	{
		hoverBoton = true;
	}
	DrawRectangleRounded(btnMenu, 0.25f, 8, hoverMenu ? COLOR_ROJO_HOVER : COLOR_ROJO);
	dibujarTextoCentrado(juego->fontBold, "MENU", btnMenu, 17.0f, COLOR_TEXTO);
	if (hoverMenu && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
	{
		liberarTexturaRonda(juego);
		juego->estadoActual = ESTADO_MENU;
		return;
	}

	// geometria de columnas
	float margen = 16.0f;
	float topY = 70.0f;
	float alturaDisp = (float)h - topY - margen;
	float anchoDer = 406.0f;
	float anchoIzq = (float)w - anchoDer - margen * 3.0f;

	// PANEL IZQUIERDO GRANDE: FOTOGRAFIA DEL LUGAR (AMPLIABLE AL HACER CLIC)
	float fotoMaxW = anchoIzq - 24.0f;
	float fotoMaxH = alturaDisp - 84.0f;
	float ratioFoto = (juego->texturaRonda.id > 0 && juego->texturaRonda.width > 0)
						  ? ((float)juego->texturaRonda.height / (float)juego->texturaRonda.width)
						  : (9.0f / 16.0f);
	float fotoW = fotoMaxW;
	float fotoH = fotoW * ratioFoto;
	if (fotoH > fotoMaxH)
	{
		fotoH = fotoMaxH;
		fotoW = fotoH / ratioFoto;
	}

	float altoPanelFoto = 42.0f + fotoH + 34.0f;
	float yPanelFoto = topY + (alturaDisp - altoPanelFoto) * 0.5f;
	Rectangle panelFoto = {margen, yPanelFoto, anchoIzq, altoPanelFoto};
	DrawRectangleRounded(panelFoto, 0.025f, 10, COLOR_TARJETA);
	DrawRectangleRoundedLinesEx(panelFoto, 0.025f, 10, 1.5f, COLOR_BORDE);

	const char *tituloFoto = juego->rondaRespondida ? actual->nombre : "LUGAR POR IDENTIFICAR";
	dibujarTexto(juego->fontBold, tituloFoto, panelFoto.x + 14.0f, panelFoto.y + 10.0f, 19.0f,
				 juego->rondaRespondida ? COLOR_VERDE : COLOR_TEXTO_SUAVE);

	Rectangle btnAmpliarFoto = {panelFoto.x + panelFoto.width - 116.0f, panelFoto.y + 8.0f, 102.0f, 26.0f};
	bool hoverBtnFoto = interactivoFondo && juego->texturaRonda.id > 0 && detectarBoton(btnAmpliarFoto);
	if (hoverBtnFoto)
	{
		hoverBoton = true;
	}
	DrawRectangleRounded(btnAmpliarFoto, 0.3f, 8, hoverBtnFoto ? COLOR_AZUL_HOVER : COLOR_AZUL_BTN);
	dibujarTextoCentrado(juego->fontBold, "AMPLIAR", btnAmpliarFoto, 14.0f, COLOR_TEXTO);

	Rectangle marcoFoto = {
		panelFoto.x + (panelFoto.width - fotoW) * 0.5f,
		panelFoto.y + 42.0f,
		fotoW,
		fotoH};

	bool hoverFoto = interactivoFondo && juego->texturaRonda.id > 0 && detectarBoton(marcoFoto);
	if (hoverFoto)
	{
		hoverBoton = true;
	}

	if (juego->texturaRonda.id > 0)
	{
		Rectangle src = {0.0f, 0.0f, (float)juego->texturaRonda.width, (float)juego->texturaRonda.height};
		DrawTexturePro(juego->texturaRonda, src, marcoFoto, (Vector2){0.0f, 0.0f}, 0.0f, WHITE);
		DrawRectangleLinesEx(marcoFoto, hoverFoto ? 2.0f : 1.0f, hoverFoto ? COLOR_AZUL_HOVER : COLOR_BORDE);

		if ((hoverFoto || hoverBtnFoto) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
		{
			juego->fotoAmpliada = true;
			abrioModalEnFrame = true;
		}
	}
	else
	{
		DrawRectangleRounded(marcoFoto, 0.02f, 8, COLOR_TARJETA_ALT);
		dibujarTextoCentrado(juego->fontRegular, "Imagen no disponible", marcoFoto, 20.0f, COLOR_TEXTO_SUAVE);
	}

	dibujarTexto(juego->fontRegular, "Haz clic en la fotografía para verla en grande.",
				 panelFoto.x + 14.0f, panelFoto.y + panelFoto.height - 26.0f, 14.0f, COLOR_TEXTO_SUAVE);

	// COLUMNA DERECHA: ARRIBA PISTA/FICHA, ABAJO MINIMAPA DESPLEGABLE
	float xDer = panelFoto.x + panelFoto.width + margen;
	float gapDer = 14.0f;
	float altoInfo = 352.0f;
	float altoMiniMapa = alturaDisp - altoInfo - gapDer;

	// PANEL ARRIBA A LA DERECHA: PISTA O FICHA
	Rectangle panelInfo = {xDer, topY, anchoDer, altoInfo};
	DrawRectangleRounded(panelInfo, 0.03f, 10, COLOR_TARJETA);
	DrawRectangleRoundedLinesEx(panelInfo, 0.03f, 10, 1.5f, COLOR_BORDE);

	float padX = panelInfo.x + 16.0f;
	float infoW = panelInfo.width - 32.0f;

	if (!juego->rondaRespondida)
	{
		Rectangle badgePista = {padX, panelInfo.y + 14.0f, 84.0f, 26.0f};
		DrawRectangleRounded(badgePista, 0.35f, 8, (Color){251, 191, 36, 35});
		DrawRectangleRoundedLinesEx(badgePista, 0.35f, 8, 1.0f, COLOR_DORADO);
		dibujarTextoCentrado(juego->fontBold, "PISTA", badgePista, 15.0f, COLOR_DORADO);

		Rectangle cajaPista = {padX, panelInfo.y + 48.0f, infoW, 145.0f};
		dibujarTextoEnvuelto(juego->fontRegular, actual->pista, cajaPista, 18.0f, 5.0f, COLOR_TEXTO);

		Rectangle cajaEpoca = {padX, panelInfo.y + panelInfo.height - 134.0f, infoW, 32.0f};
		dibujarTextoEnvuelto(juego->fontRegular, TextFormat("Época: %s", actual->epoca), cajaEpoca, 15.0f, 3.0f, COLOR_TEXTO_SUAVE);

		// Boton rojo de pista extra (-250 pts) o recuadro con el estado revelado
		Rectangle cajaExtra = {padX, panelInfo.y + panelInfo.height - 96.0f, infoW, 36.0f};
		if (!juego->pistaExtraUsada)
		{
			bool hoverExtra = interactivoFondo && detectarBoton(cajaExtra);
			if (hoverExtra)
			{
				hoverBoton = true;
			}
			DrawRectangleRounded(cajaExtra, 0.22f, 8, hoverExtra ? COLOR_ROJO_HOVER : COLOR_ROJO);
			dibujarTextoCentrado(juego->fontBold, "REVELAR ESTADO (-250 PTS)", cajaExtra, 14.0f, COLOR_TEXTO);

			if (hoverExtra && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
			{
				juego->pistaExtraUsada = true;
			}
		}
		else
		{
			DrawRectangleRounded(cajaExtra, 0.22f, 8, (Color){249, 115, 22, 35});
			DrawRectangleRoundedLinesEx(cajaExtra, 0.22f, 8, 1.0f, COLOR_PIN_USUARIO);
			dibujarTextoCentrado(juego->fontBold, TextFormat("Estado: %s (-250 pts)", actual->estado), cajaExtra, 15.0f, COLOR_DORADO);
		}

		Rectangle btnConfirmar = {padX, panelInfo.y + panelInfo.height - 50.0f, infoW, 38.0f};
		bool hoverConf = interactivoFondo && juego->tieneSeleccion && detectarBoton(btnConfirmar);
		if (hoverConf)
		{
			hoverBoton = true;
		}
		Color colConf = !juego->tieneSeleccion ? COLOR_BORDE : (hoverConf ? COLOR_VERDE_HOVER : COLOR_VERDE);
		const char *txtConf = juego->tieneSeleccion ? "CONFIRMAR UBICACIÓN [Espacio]" : "HAZ CLIC EN EL MAPA PARA UBICAR";
		DrawRectangleRounded(btnConfirmar, 0.22f, 8, colConf);
		dibujarTextoCentrado(juego->fontBold, txtConf, btnConfirmar, 15.0f, juego->tieneSeleccion ? COLOR_FONDO : COLOR_TEXTO_SUAVE);

		if (hoverConf && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
		{
			confirmarUbicacionRonda(juego);
			confirmoEnFrame = true;
		}
	}
	else
	{
		float yCursor = dibujarTextoEnvuelto(juego->fontBold, actual->nombre, (Rectangle){padX, panelInfo.y + 12.0f, infoW, 48.0f}, 19.0f, 2.0f, COLOR_VERDE);
		yCursor = dibujarTextoEnvuelto(juego->fontRegular, TextFormat("%s  •  %s", actual->estado, actual->epoca), (Rectangle){padX, yCursor + 2.0f, infoW, 38.0f}, 15.0f, 2.0f, COLOR_TEXTO_SUAVE);

		float distKm = calcularDistanciaKm(juego->ultimaDistanciaPx);
		const char *txtDist = (distKm < 1.0f)
								  ? TextFormat("+%d pts  •  ¡Exacto! (< 1 km)", juego->ultimoPuntaje)
								  : TextFormat("+%d pts  •  A ~%.0f km (%.0f px)", juego->ultimoPuntaje, distKm, juego->ultimaDistanciaPx);

		Rectangle badgePts = {padX, yCursor + 6.0f, infoW, 32.0f};
		DrawRectangleRounded(badgePts, 0.25f, 8, (Color){16, 185, 129, 32});
		DrawRectangleRoundedLinesEx(badgePts, 0.25f, 8, 1.0f, COLOR_VERDE);
		dibujarTexto(juego->fontBold, txtDist, badgePts.x + 10.0f, badgePts.y + 7.0f, 16.0f, COLOR_VERDE_HOVER);

		float fichaY = badgePts.y + badgePts.height + 8.0f;
		float fichaH = (panelInfo.y + panelInfo.height - 58.0f) - fichaY;
		if (fichaH > 18.0f)
		{
			dibujarTextoEnvuelto(juego->fontRegular, actual->ficha, (Rectangle){padX, fichaY, infoW, fichaH}, 15.0f, 3.0f, COLOR_TEXTO);
		}

		const char *textoBtn = (juego->rondaActual + 1 >= juego->totalRondas) ? "VER RESULTADOS" : "SIGUIENTE RONDA";
		Rectangle btnSiguiente = {padX, panelInfo.y + panelInfo.height - 50.0f, infoW, 38.0f};
		bool hoverSig = interactivoFondo && detectarBoton(btnSiguiente);
		if (hoverSig)
		{
			hoverBoton = true;
		}
		DrawRectangleRounded(btnSiguiente, 0.22f, 8, hoverSig ? COLOR_VERDE_HOVER : COLOR_VERDE);
		dibujarTextoCentrado(juego->fontBold, textoBtn, btnSiguiente, 18.0f, COLOR_FONDO);

		if (hoverSig && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
		{
			avanzarSiguienteRonda(juego);
			return;
		}
	}

	// PANEL ABAJO A LA DERECHA: MINIMAPA (CLIC PARA ABRIR EN GRANDE)
	Rectangle panelMini = {xDer, panelInfo.y + panelInfo.height + gapDer, anchoDer, altoMiniMapa};
	bool hoverMini = interactivoFondo && detectarBoton(panelMini);
	if (hoverMini)
	{
		hoverBoton = true;
	}

	DrawRectangleRounded(panelMini, 0.03f, 10, COLOR_TARJETA);
	DrawRectangleRoundedLinesEx(panelMini, 0.03f, 10, hoverMini ? 2.0f : 1.5f, hoverMini ? COLOR_AZUL_HOVER : COLOR_BORDE);

	dibujarTexto(juego->fontBold, "MAPA DE MEXICO", panelMini.x + 14.0f, panelMini.y + 10.0f, 16.0f, COLOR_TEXTO_SUAVE);

	Rectangle btnAmpliar = {panelMini.x + panelMini.width - 108.0f, panelMini.y + 7.0f, 96.0f, 26.0f};
	DrawRectangleRounded(btnAmpliar, 0.3f, 8, hoverMini ? COLOR_AZUL_HOVER : COLOR_AZUL_BTN);
	dibujarTextoCentrado(juego->fontBold, "AMPLIAR", btnAmpliar, 14.0f, COLOR_TEXTO);

	Rectangle areaMiniMapa = {panelMini.x + 10.0f, panelMini.y + 38.0f, panelMini.width - 20.0f, panelMini.height - 48.0f};
	manejarYRenderizarMapa(juego, actual, areaMiniMapa, false, false, &hoverMapa, &hoverBoton);

	if (hoverMini && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
	{
		juego->mapaAmpliado = true;
		juego->arrastrandoMapa = false;
		juego->seMovioArrastre = false;
		abrioModalEnFrame = true;
	}

	// VENTANA DESPLEGABLE FLOTANTE DEL MAPA (~88% DE LA PANTALLA)
	if (juego->mapaAmpliado)
	{
		DrawRectangle(0, 0, w, h, (Color){6, 9, 14, 215});

		float modW = (float)w * 0.88f;
		float modH = (float)h * 0.88f;
		Rectangle modal = {((float)w - modW) * 0.5f, ((float)h - modH) * 0.5f, modW, modH};
		DrawRectangleRounded(modal, 0.02f, 12, COLOR_TARJETA);
		DrawRectangleRoundedLinesEx(modal, 0.02f, 12, 2.0f, COLOR_BORDE);

		if (!juego->rondaRespondida)
		{
			const char *tituloModal = juego->tieneSeleccion ? "AJUSTA TU PIN O CONFIRMA TU UBICACIÓN" : "SELECCIONA LA UBICACIÓN EN EL MAPA";
			dibujarTexto(juego->fontBold, tituloModal, modal.x + 18.0f, modal.y + 15.0f, 20.0f, COLOR_TEXTO);

			Rectangle btnConfModal = {modal.x + modal.width - 372.0f, modal.y + 10.0f, 214.0f, 34.0f};
			Rectangle btnCerrar = {modal.x + modal.width - 146.0f, modal.y + 10.0f, 130.0f, 34.0f};

			bool hoverConfMod = !abrioModalEnFrame && juego->tieneSeleccion && detectarBoton(btnConfModal);
			bool hoverCerrar = !abrioModalEnFrame && detectarBoton(btnCerrar);
			if (hoverConfMod || hoverCerrar)
			{
				hoverBoton = true;
			}

			Color colConfMod = !juego->tieneSeleccion ? COLOR_BORDE : (hoverConfMod ? COLOR_VERDE_HOVER : COLOR_VERDE);
			DrawRectangleRounded(btnConfModal, 0.25f, 8, colConfMod);
			dibujarTextoCentrado(juego->fontBold, "CONFIRMAR [Espacio]", btnConfModal, 15.0f, juego->tieneSeleccion ? COLOR_FONDO : COLOR_TEXTO_SUAVE);

			DrawRectangleRounded(btnCerrar, 0.25f, 8, hoverCerrar ? COLOR_AZUL_HOVER : COLOR_AZUL_BTN);
			dibujarTextoCentrado(juego->fontBold, "CERRAR", btnCerrar, 15.0f, COLOR_TEXTO);

			if (hoverConfMod && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
			{
				confirmarUbicacionRonda(juego);
				confirmoEnFrame = true;
			}
			if (hoverCerrar && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
			{
				juego->mapaAmpliado = false;
			}
		}
		else
		{
			float distKm = calcularDistanciaKm(juego->ultimaDistanciaPx);
			const char *resModal = (distKm < 1.0f)
									   ? TextFormat("+%d pts  (< 1 km)  •  %s", juego->ultimoPuntaje, actual->nombre)
									   : TextFormat("+%d pts  (~%.0f km)  •  %s", juego->ultimoPuntaje, distKm, actual->nombre);
			dibujarTexto(juego->fontBold, resModal, modal.x + 18.0f, modal.y + 15.0f, 19.0f, COLOR_VERDE_HOVER);

			Rectangle btnVerFicha = {modal.x + modal.width - 332.0f, modal.y + 10.0f, 142.0f, 34.0f};
			Rectangle btnSigModal = {modal.x + modal.width - 178.0f, modal.y + 10.0f, 162.0f, 34.0f};
			bool hoverFicha = detectarBoton(btnVerFicha);
			bool hoverSigModal = detectarBoton(btnSigModal);
			if (hoverFicha || hoverSigModal)
			{
				hoverBoton = true;
			}

			DrawRectangleRounded(btnVerFicha, 0.25f, 8, hoverFicha ? COLOR_AZUL_HOVER : COLOR_AZUL_BTN);
			dibujarTextoCentrado(juego->fontBold, "VER FICHA", btnVerFicha, 16.0f, COLOR_TEXTO);

			const char *txtSig = (juego->rondaActual + 1 >= juego->totalRondas) ? "RESULTADOS" : "SIGUIENTE";
			DrawRectangleRounded(btnSigModal, 0.25f, 8, hoverSigModal ? COLOR_VERDE_HOVER : COLOR_VERDE);
			dibujarTextoCentrado(juego->fontBold, txtSig, btnSigModal, 16.0f, COLOR_FONDO);

			if (hoverFicha && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
			{
				juego->mapaAmpliado = false;
			}
			if (hoverSigModal && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
			{
				avanzarSiguienteRonda(juego);
				return;
			}
		}

		Rectangle areaModalMapa = {modal.x + 14.0f, modal.y + 52.0f, modal.width - 28.0f, modal.height - 66.0f};
		manejarYRenderizarMapa(juego, actual, areaModalMapa, !abrioModalEnFrame, true, &hoverMapa, &hoverBoton);
	}

	// VENTANA DESPLEGABLE FLOTANTE DE LA FOTOGRAFIA (~90% DE LA PANTALLA)
	if (juego->fotoAmpliada)
	{
		DrawRectangle(0, 0, w, h, (Color){6, 9, 14, 225});

		float modW = (float)w * 0.90f;
		float modH = (float)h * 0.90f;
		Rectangle modalFoto = {((float)w - modW) * 0.5f, ((float)h - modH) * 0.5f, modW, modH};
		DrawRectangleRounded(modalFoto, 0.02f, 12, COLOR_TARJETA);
		DrawRectangleRoundedLinesEx(modalFoto, 0.02f, 12, 2.0f, COLOR_BORDE);

		const char *titFoto = juego->rondaRespondida ? actual->nombre : "FOTOGRAFÍA DEL LUGAR";
		dibujarTexto(juego->fontBold, titFoto, modalFoto.x + 18.0f, modalFoto.y + 14.0f, 20.0f,
					 juego->rondaRespondida ? COLOR_VERDE_HOVER : COLOR_TEXTO);

		Rectangle btnCerrarFoto = {modalFoto.x + modalFoto.width - 148.0f, modalFoto.y + 10.0f, 132.0f, 34.0f};
		bool hoverCerrarFoto = detectarBoton(btnCerrarFoto);
		if (hoverCerrarFoto)
		{
			hoverBoton = true;
		}
		DrawRectangleRounded(btnCerrarFoto, 0.25f, 8, hoverCerrarFoto ? COLOR_AZUL_HOVER : COLOR_AZUL_BTN);
		dibujarTextoCentrado(juego->fontBold, "CERRAR [ESC]", btnCerrarFoto, 15.0f, COLOR_TEXTO);

		Rectangle areaFotoGrande = {modalFoto.x + 16.0f, modalFoto.y + 52.0f, modalFoto.width - 32.0f, modalFoto.height - 68.0f};
		if (juego->texturaRonda.id > 0)
		{
			float escX = areaFotoGrande.width / (float)juego->texturaRonda.width;
			float escY = areaFotoGrande.height / (float)juego->texturaRonda.height;
			float esc = (escX < escY) ? escX : escY;
			float fw = (float)juego->texturaRonda.width * esc;
			float fh = (float)juego->texturaRonda.height * esc;
			Rectangle src = {0.0f, 0.0f, (float)juego->texturaRonda.width, (float)juego->texturaRonda.height};
			Rectangle dst = {
				areaFotoGrande.x + (areaFotoGrande.width - fw) * 0.5f,
				areaFotoGrande.y + (areaFotoGrande.height - fh) * 0.5f,
				fw,
				fh};
			DrawTexturePro(juego->texturaRonda, src, dst, (Vector2){0.0f, 0.0f}, 0.0f, WHITE);
			DrawRectangleLinesEx(dst, 1.0f, COLOR_BORDE);
		}

		if (!abrioModalEnFrame && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && (hoverCerrarFoto || !detectarBoton(modalFoto)))
		{
			juego->fotoAmpliada = false;
		}
	}

	// Atajos de teclado unificados para evitar confirmar y avanzar en el mismo frame
	if (!juego->fotoAmpliada && !juego->rondaRespondida && !confirmoEnFrame)
	{
		if (juego->tieneSeleccion && IsKeyPressed(KEY_SPACE))
		{
			confirmarUbicacionRonda(juego);
		}
	}
	else if (!juego->fotoAmpliada && juego->rondaRespondida && !confirmoEnFrame)
	{
		if (IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_ENTER))
		{
			avanzarSiguienteRonda(juego);
			return;
		}
	}

	if (hoverBoton)
	{
		SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
	}
	else if (hoverMapa)
	{
		SetMouseCursor(MOUSE_CURSOR_CROSSHAIR);
	}
	else
	{
		SetMouseCursor(MOUSE_CURSOR_DEFAULT);
	}
}

// pantalla final de puntaje, tabla Top 5 en binario y opciones de reinicio
void actualizarYDibujarResultados(Juego *juego)
{
	int w = 1280;
	int h = 720;
	int maxPosible = juego->totalRondas * PUNTOS_MAX_RONDA;

	float cardW = 620.0f;
	float cardH = 580.0f;
	Rectangle card = {((float)w - cardW) * 0.5f, ((float)h - cardH) * 0.5f, cardW, cardH};
	DrawRectangleRounded(card, 0.04f, 12, COLOR_TARJETA);
	DrawRectangleRoundedLinesEx(card, 0.04f, 12, 1.5f, COLOR_BORDE);

	const char *titulo = "PARTIDA FINALIZADA";
	float anchoTit = medirAnchoTexto(juego->fontBold, titulo, 36.0f);
	dibujarTexto(juego->fontBold, titulo, ((float)w - anchoTit) * 0.5f, card.y + 26.0f, 36.0f, COLOR_VERDE);

	const char *resumen = TextFormat("Puntaje final: %d / %d", juego->puntaje, maxPosible);
	float anchoRes = medirAnchoTexto(juego->fontBold, resumen, 26.0f);
	dibujarTexto(juego->fontBold, resumen, ((float)w - anchoRes) * 0.5f, card.y + 74.0f, 26.0f, COLOR_DORADO);

	// Tabla Top 5 de clasificaciones almacenada en puntajes.bin
	Rectangle panelTabla = {card.x + 40.0f, card.y + 120.0f, cardW - 80.0f, 285.0f};
	DrawRectangleRounded(panelTabla, 0.04f, 10, COLOR_TARJETA_ALT);
	DrawRectangleRoundedLinesEx(panelTabla, 0.04f, 10, 1.0f, COLOR_BORDE);

	const char *subTabla = "TOP 5 MEJORES PUNTAJES";
	float anchoSub = medirAnchoTexto(juego->fontBold, subTabla, 19.0f);
	dibujarTexto(juego->fontBold, subTabla, panelTabla.x + (panelTabla.width - anchoSub) * 0.5f, panelTabla.y + 14.0f, 19.0f, COLOR_TEXTO);
	DrawLine((int)(panelTabla.x + 20.0f), (int)(panelTabla.y + 44.0f), (int)(panelTabla.x + panelTabla.width - 20.0f), (int)(panelTabla.y + 44.0f), COLOR_BORDE);

	if (juego->totalTopPuntajes <= 0)
	{
		dibujarTextoCentrado(juego->fontRegular, "Sin registros guardados", panelTabla, 18.0f, COLOR_TEXTO_SUAVE);
	}
	else
	{
		bool yaMarcadoActual = false;
		for (int i = 0; i < TOP_CLASIFICACIONES; i++)
		{
			float filaY = panelTabla.y + 54.0f + (float)i * 42.0f;
			Rectangle fila = {panelTabla.x + 20.0f, filaY, panelTabla.width - 40.0f, 34.0f};

			bool tieneDato = (i < juego->totalTopPuntajes);
			bool esPuntajeActual = (tieneDato && !yaMarcadoActual && juego->topPuntajes[i] == juego->puntaje);
			if (esPuntajeActual)
			{
				yaMarcadoActual = true;
			}

			Color bgFila = esPuntajeActual ? (Color){16, 185, 129, 38} : (Color){24, 32, 45, 180};
			DrawRectangleRounded(fila, 0.22f, 8, bgFila);
			if (esPuntajeActual)
			{
				DrawRectangleRoundedLinesEx(fila, 0.22f, 8, 1.0f, COLOR_VERDE);
			}

			Color colPos = (i == 0) ? COLOR_DORADO : (esPuntajeActual ? COLOR_VERDE_HOVER : COLOR_TEXTO_SUAVE);
			dibujarTexto(juego->fontBold, TextFormat("#%d", i + 1), fila.x + 14.0f, fila.y + 7.0f, 18.0f, colPos);

			if (tieneDato)
			{
				const char *etqPts = esPuntajeActual
										 ? TextFormat("%d pts  (Esta partida)", juego->topPuntajes[i])
										 : TextFormat("%d pts", juego->topPuntajes[i]);
				float anchoPts = medirAnchoTexto(juego->fontBold, etqPts, 18.0f);
				dibujarTexto(juego->fontBold, etqPts, fila.x + fila.width - anchoPts - 14.0f, fila.y + 7.0f, 18.0f,
							 esPuntajeActual ? COLOR_VERDE_HOVER : COLOR_TEXTO);
			}
			else
			{
				const char *vacio = "---";
				float anchoVacio = medirAnchoTexto(juego->fontRegular, vacio, 18.0f);
				dibujarTexto(juego->fontRegular, vacio, fila.x + fila.width - anchoVacio - 14.0f, fila.y + 7.0f, 18.0f, COLOR_TEXTO_SUAVE);
			}
		}
	}

	Rectangle btnReiniciar = {card.x + 40.0f, card.y + 430.0f, cardW - 80.0f, 50.0f};
	Rectangle btnMenu = {card.x + 40.0f, card.y + 494.0f, cardW - 80.0f, 50.0f};

	bool hoverReiniciar = detectarBoton(btnReiniciar);
	bool hoverMenu = detectarBoton(btnMenu);
	SetMouseCursor((hoverReiniciar || hoverMenu) ? MOUSE_CURSOR_POINTING_HAND : MOUSE_CURSOR_DEFAULT);

	DrawRectangleRounded(btnReiniciar, 0.22f, 10, hoverReiniciar ? COLOR_VERDE_HOVER : COLOR_VERDE);
	dibujarTextoCentrado(juego->fontBold, "JUGAR DE NUEVO", btnReiniciar, 21.0f, COLOR_FONDO);

	DrawRectangleRounded(btnMenu, 0.22f, 10, hoverMenu ? COLOR_AZUL_HOVER : COLOR_AZUL_BTN);
	dibujarTextoCentrado(juego->fontBold, "MENU PRINCIPAL", btnMenu, 21.0f, COLOR_TEXTO);

	if (hoverReiniciar && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
	{
		iniciarNuevaPartida(juego);
		juego->estadoActual = ESTADO_JUEGO;
	}

	if (hoverMenu && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
	{
		juego->estadoActual = ESTADO_MENU;
	}
}

// descarga de texturas y fuentes antes de cerrar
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

	if (juego->fontRegularPersonalizada)
	{
		UnloadFont(juego->fontRegular);
	}

	if (juego->fontBoldPersonalizada)
	{
		UnloadFont(juego->fontBold);
	}
}

// deteccion de colision entre el cursor y un area rectangular
bool detectarBoton(Rectangle area)
{
	return CheckCollisionPointRec(GetMousePosition(), area);
}