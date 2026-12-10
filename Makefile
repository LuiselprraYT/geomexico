CC = gcc
LIBS = -lraylib -lm

all: main.c calibrar_coordenadas.c compilador_datos.c
	@echo "Compilando todos los programas"
	$(CC) $(LIBS) main.c -o geomexico
	$(CC) $(LIBS) calibrar_coordenadas.c -o cali_coords
	$(CC) $(LIBS) compilador_datos.c -o comp_datos

juego: main.c
	@echo "Compilando ejecutable principal"
	$(CC) $(LIBS) main.c -o geomexico

clean:
	rm geomexico cali_coords comp_datos
