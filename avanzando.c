#include <allegro5/allegro.h>
#include <allegro5/allegro_image.h>
#include <allegro5/allegro_font.h>
#include <allegro5/allegro_ttf.h>
#include <allegro5/allegro_primitives.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <math.h>
#include <time.h>

#define ANCHO_TILES 12
#define ALTO_TILES 12
#define TAM_TILE 60  // 12x12 de 60x60 = 720x720 (perfecto para 1280x720 con margen)

#define MAX_BOMBAS 10
#define MAX_EXPLOSIONES 50
#define MAX_ENEMIGOS 10

#define MAX_POWERUPS 30

#define TAM_TILE_EDITOR 30

#define MAX_REGISTROS 10

#define RANGO_P 10


// Estructura de Bomba
typedef struct  
{
    int x;
    int y;
    int activa;
    double tiempo_colocada;

} Bomba;

// Estructura de Explosion
typedef struct  
{
    int x;
    int y;
    int activa;
    double tiempo_inicio;

} Explosion;

// Estructura del Jugador
typedef struct  
{
    int x;
    int y;
    int vidas;
    int puntaje;
    int direccion; // 0 arriba, 1 abajo, 2 izquierda, 3 derecha
    double tiempo_muerte; // para evitar q la explosion golpee muchas veces de una sola vez
    double tiempo_invulnerable; // tiempo hasta que puede recibir danho otra vez
    ALLEGRO_BITMAP *sprites[4][2]; // 2 frames por direccion
    ALLEGRO_BITMAP *quieto[4];  // sprites de jugador quieto (uno por direccion)
    ALLEGRO_BITMAP *sprite_dolor;
    Bomba bombas[MAX_BOMBAS];
    Explosion explosiones[MAX_EXPLOSIONES];
    int max_bombas;
    int rango_explosion;
    int esta_moviendose; // 0 = quieto, 1 = moviendose
    int frame;
    double tiempo_animacion;
    int animando;
    int x_anterior;
    int y_anterior;
    double tiempo_total;
    double tiempo_inicio_mapa;
    int tiene_llave;
    int rango_bomba;
    double tiempo_ultimo_danio;

} Jugador;


typedef struct
{
    int x;
    int y;
    int direccion; 
    int vidas;
    int tipo;                     // 0 = basico, 1 = rapido, 3 = jefe

    double tiempo_muerte;
    double tiempo_proximo_mov;
    double tiempo_animacion;

    int destino_x;
    int destino_y;
    int esta_moviendose;         // 0 = esperando, 1 = avanzando
    int frame;
    int animando;

    ALLEGRO_BITMAP *sprite;
    ALLEGRO_BITMAP *sprites[2];
    ALLEGRO_BITMAP *sprite_dolor;
} Enemigo;


//Estructura para usuarios
typedef struct
{
    char nombre[50];
    int puntaje;
} usuario;

//Estructura ranking
typedef struct
{
    char nombre[50];
    int puntaje;
    float tiempo;
} RegistroRanking;


//Estructura powerups
typedef struct
{
    int x;
    int y;
    int tipo; // 0 = bombas, 1 = rango, 2 = vida, 3 = llave
    int visible;
} Powerup;



// Variables de Allegro
ALLEGRO_DISPLAY *pantalla;
ALLEGRO_EVENT_QUEUE *cola_eventos;
ALLEGRO_TIMER *timer;
ALLEGRO_FONT *fuente;

// Bitmaps comunes
ALLEGRO_BITMAP *piso;
ALLEGRO_BITMAP *muro;
ALLEGRO_BITMAP *roca;
ALLEGRO_BITMAP *puerta;
ALLEGRO_BITMAP *instrucciones;
ALLEGRO_BITMAP *tick;
ALLEGRO_BITMAP *menu_inicio;
ALLEGRO_BITMAP *menu_map;
ALLEGRO_BITMAP *win_map;
ALLEGRO_BITMAP *fondo_pausa;
ALLEGRO_BITMAP *enemigo_img;
ALLEGRO_BITMAP *enemigojefe_img;
ALLEGRO_BITMAP *jugador_arriba;
ALLEGRO_BITMAP *jugador_abajo;
ALLEGRO_BITMAP *jugador_izquierda;
ALLEGRO_BITMAP *jugador_derecha;
ALLEGRO_BITMAP *bomba1_img;
ALLEGRO_BITMAP *bomba2_img;
ALLEGRO_BITMAP *bomba3_img;
ALLEGRO_BITMAP *explosion_img;
ALLEGRO_BITMAP *enemigo_muerto_img;
ALLEGRO_BITMAP *enemigojefe_muerto_img;
ALLEGRO_BITMAP *jugador_muerto_img;
ALLEGRO_BITMAP *powerup_masbombas_img;
ALLEGRO_BITMAP *powerup_rango_img;
ALLEGRO_BITMAP *powerup_vida_img;
ALLEGRO_BITMAP *mascara_vision;
ALLEGRO_BITMAP *jugador_arriba1;
ALLEGRO_BITMAP *jugador_arriba2;
ALLEGRO_BITMAP *jugador_abajo1;
ALLEGRO_BITMAP *jugador_abajo2;
ALLEGRO_BITMAP *jugador_izquierda1;
ALLEGRO_BITMAP *jugador_izquierda2;
ALLEGRO_BITMAP *jugador_derecha1;
ALLEGRO_BITMAP *jugador_derecha2;
ALLEGRO_BITMAP *jugador_dolor;
ALLEGRO_BITMAP *llave_img;
ALLEGRO_BITMAP *enemigo_1, *enemigo_2, *enemigo_dolor;
ALLEGRO_BITMAP *enemigojefe_1, *enemigojefe_2, *enemigojefe_dolor;
ALLEGRO_BITMAP *enemigo2_img;
ALLEGRO_BITMAP *enemigo2_1, *enemigo2_2;



//Variables globales enemigos
Enemigo enemigos[MAX_ENEMIGOS];

//Variables globales powerups
Powerup powerups[MAX_POWERUPS];

// Mapa 12x12
char mapa[ALTO_TILES][ANCHO_TILES + 1]; //cambiar nombre de mapa y mapas, para distinguir progreso de los usuarios.

// === PROTOTIPOS DE FUNCIONES ===


// === Usuario y progreso ===
void ingresar_usuario(usuario *u);
void cargar_progreso(int mapas[], usuario u);
void guardar_progreso(int mapas[], usuario u);
void leer_ranking(char *nombre_archivo, RegistroRanking ranking[], int *total);
void guardar_ranking(char *nombre_archivo, RegistroRanking ranking[], int total);
void insertar_y_ordenar(RegistroRanking ranking[], int *total, RegistroRanking nuevo);
void ordenar_ranking(RegistroRanking ranking[], int total);
void reiniciar_ranking_si_nuevo_juego(char *nombre_usuario);

// === Mapas y logica del juego ===
void cargar_mapa_txt(char archivo[], Powerup powerups[], int *num_powerups, 
                     int *num_enemigos, int *jefe_activo, 
                     Jugador *jugador1, Jugador *jugador2);
void dibujar_mapa(Jugador *jugador1, Jugador *jugador2, double tiempo_actual, 
                  Powerup powerups[], int num_powerups, int puerta_activada);
void mover_enemigos(double tiempo_actual, Jugador *jugador1, Jugador *jugador2, 
                    int num_enemigos, int jefe_activo);
int hay_bomba_en(Jugador *j, int x, int y);
int en_rango_de_vision(int x, int y, Jugador *jugador1);
void dibujar_enemigos(Jugador *jugador1, Jugador *jugador2, int num_enemigos, double tiempo_actual);
void dibujar_explosiones(Jugador *jugador1, Jugador *jugador2, 
                         Powerup powerups[], int num_powerups, double tiempo_actual, 
                         usuario *datos_usuario);
void dibujar_mascara_vision(Jugador *jugador);
void dibujar_HUD(Jugador *jugador1, Jugador *jugador2, usuario *datos_usuario, double tiempo_total);
void actualizar_bombas(Jugador *jugador1, Jugador *jugador2, double tiempo_actual);
void generar_explosiones_cruz(Jugador *jugador, int bx, int by, double tiempo_actual);
void activar_llave_si_ganaste(Powerup powerups[], int num_powerups, int *puerta_activada);
void asignar_sprites_enemigos(int num_enemigos);

// === Menus ===
int menu_principal();
int menu_mapa(int mapas[]);
int menu_pausa();
void mostrar_menu_ranking();
int menu_lobby_principal();
int menu_pvp_opciones();
int menu_ingresar_usuarios_pvp(usuario *usuario1, usuario *usuario2);
void editor_mapas_1vs1();

// === Verificar colisiones ===
void verificar_colision_enemigos(Jugador *jugador1, Jugador *jugador2, double tiempo_actual, int num_enemigos);
void verificar_colision_powerups(Jugador *jugador1, Jugador *jugador2, Powerup powerups[], 
                                 int *num_powerups, int *puerta_activada);

// === Funciones auxiliares ===
void inicializar_sistema();
void iniciar_sesion_usuario(usuario *datos, int mapas[]);
void cargar_bitmaps(Jugador *jugador);
void iniciar_partida_con_archivo(char *nombre_archivo, Jugador *jugador1, Jugador *jugador2, 
                                 Powerup powerups[], int *num_powerups, int *num_enemigos, 
                                 int *jefe_activo, int *puerta_activada);
void resetear_estado_jugador(Jugador *jugador);
void preparar_powerups(Powerup powerups[], int num_powerups);
void reiniciar_tiempos(Jugador *jugador, double *tiempo_ingame, double *tiempo_inicio_sesion, 
                       double *tiempo_acumulado);
void procesar_evento_teclado(ALLEGRO_EVENT ev, Jugador *jugador1, Jugador *jugador2,
                             int *jugando, int *op, int *opcion, int mapa_seleccionado,
                             int mapas_desbloqueados[], Powerup powerups[], int num_powerups,
                             int *puerta_activada, usuario *datos_usuario);
int contar_enemigos_vivos(int num_enemigos);
int jefe_sigue_vivo(int num_enemigos);
void manejar_derrota(Jugador *jugador, int *jugando, double tiempo_actual);
void manejar_victoria(Jugador *jugador, int *jugando, int mapa_seleccionado, 
                      int mapas_desbloqueados[], usuario *datos_usuario, 
                      Powerup powerups[], int num_powerups);
ALLEGRO_BITMAP *cargar_bitmap(char *ruta);


// === Variables globales ===
int modo_loco_activado = 0;

int main()
{
    // === Variables principales ===
    usuario datos_usuario;
    usuario usuario1;
    usuario usuario2;
    Jugador jugador1;
    Jugador jugador2;
    Powerup powerups[MAX_POWERUPS];
    char nombre_archivo[64];
    int mapas_desbloqueados[10];
    int mapas_1v1[10];
    int opcion, op;
    int mapa_seleccionado;
    int num_enemigos;
    int enemigos_vivos;
    int jefe_activo;
    int num_powerups;
    int puerta_activada;
    int jugando;
    double tiempo_actual;
    double tiempo_ingame;
    double tiempo_inicio_sesion;
    double tiempo_acumulado;
    double tiempo_total;
    int modo_lobby;
    int opcion_pvp;
    int salir_pvp;
    int hay_mapas;
    int i;
    int salir_selector;
    int salir_menu;
    ALLEGRO_EVENT ev;
    FILE *archivo;

    // === Inicializacion de Allegro ===
    inicializar_sistema();

    // === Lobby principal ===
    modo_lobby = menu_lobby_principal();

    if (modo_lobby == 0) // MODO HISTORIA
    {
        iniciar_sesion_usuario(&datos_usuario, mapas_desbloqueados);
        cargar_bitmaps(&jugador1);

        opcion = menu_principal();

        while (opcion != 3) // 3 = SALIR
        {
            if (opcion == 0) // JUGAR
            {
                mapa_seleccionado = menu_mapa(mapas_desbloqueados);

                if (mapa_seleccionado != -1)
                {
                    num_enemigos = 0;
                    jefe_activo = 0;
                    num_powerups = 0;
                    puerta_activada = 0;
                    tiempo_ingame = 0;
                    tiempo_inicio_sesion = 0;
                    tiempo_acumulado = 0;

                    sprintf(nombre_archivo, "mapas/mapa%d.txt", mapa_seleccionado + 1);
                    al_draw_scaled_bitmap(instrucciones, 0, 0, al_get_bitmap_width(instrucciones), al_get_bitmap_height(instrucciones), 0, 0, 1280, 720, 0);
                    al_flip_display();
                    al_rest(5.0); // Esperar 5 segundos para mostrar instrucciones


                    iniciar_partida_con_archivo(nombre_archivo, &jugador1, NULL,
                                                powerups, &num_powerups, &num_enemigos,
                                                &jefe_activo, &puerta_activada);

                    resetear_estado_jugador(&jugador1);
                    preparar_powerups(powerups, num_powerups);
                    reiniciar_tiempos(&jugador1, &tiempo_ingame, &tiempo_inicio_sesion, &tiempo_acumulado);

                    al_start_timer(timer);
                    jugando = 1;

                    while (jugando)
                    {
                        al_wait_for_event(cola_eventos, &ev);
                        tiempo_actual = al_get_time();

                        if (ev.type == ALLEGRO_EVENT_DISPLAY_CLOSE)
                        {
                            jugando = 0;
                            opcion = 3;
                        }
                        else if (ev.type == ALLEGRO_EVENT_KEY_DOWN)
                        {
                            procesar_evento_teclado(ev, &jugador1, NULL, &jugando, &op, &opcion,
                                                    mapa_seleccionado, mapas_desbloqueados,
                                                    powerups, num_powerups, &puerta_activada, &datos_usuario);
                        }

                        mover_enemigos(tiempo_actual, &jugador1, NULL, num_enemigos, jefe_activo);
                        enemigos_vivos = contar_enemigos_vivos(num_enemigos);

                        if (jefe_activo && jefe_sigue_vivo(num_enemigos))
                            enemigos_vivos = 1;

                        if (!enemigos_vivos)
                            activar_llave_si_ganaste(powerups, num_powerups, &puerta_activada);

                        al_clear_to_color(al_map_rgb(0, 0, 0));
                        dibujar_mapa(&jugador1, NULL, tiempo_actual, powerups, num_powerups, puerta_activada);
                        dibujar_enemigos(&jugador1, NULL, num_enemigos, tiempo_actual);
                        actualizar_bombas(&jugador1, NULL, tiempo_actual);
                        dibujar_explosiones(&jugador1, NULL, powerups, num_powerups, tiempo_actual, &datos_usuario);
                        verificar_colision_powerups(&jugador1, NULL, powerups, &num_powerups, &puerta_activada);
                        verificar_colision_enemigos(&jugador1, NULL, tiempo_actual, num_enemigos);

                        if (modo_loco_activado)
                            dibujar_mascara_vision(&jugador1);

                        tiempo_total = jugador1.tiempo_total + (tiempo_actual - jugador1.tiempo_inicio_mapa);
                        dibujar_HUD(&jugador1, NULL, &datos_usuario, tiempo_total);
                        al_flip_display();
                        manejar_derrota(&jugador1, &jugando, tiempo_actual);
                    }

                    opcion = menu_principal();
                }
                else
                {
                    opcion = menu_principal();
                }
            }
            else if (opcion == 1) // NUEVO JUEGO
            {
                for (i = 0; i < 10; i++)
                    mapas_desbloqueados[i] = 0;
                mapas_desbloqueados[0] = 1;
                datos_usuario.puntaje = 0;
                reiniciar_ranking_si_nuevo_juego(datos_usuario.nombre);
                guardar_progreso(mapas_desbloqueados, datos_usuario);
                opcion = 0;
            }
            else if (opcion == 2) // GUARDAR
            {
                guardar_progreso(mapas_desbloqueados, datos_usuario);
                opcion = menu_principal();
            }
            else if (opcion == 5) // VER RANKING
            {
                mostrar_menu_ranking();
                opcion = menu_principal();
            }
        }
    }
    else // MODO PLAYER VS PLAYER
    {
        menu_ingresar_usuarios_pvp(&usuario1, &usuario2);
        cargar_bitmaps(&jugador1);
        cargar_bitmaps(&jugador2);

        salir_pvp = 0;
        while (!salir_pvp)
        {
            opcion_pvp = menu_pvp_opciones();

            if (opcion_pvp == 0) // MAPAS ACTUALES
            {
                for (i = 0; i < 10; i++)
                    mapas_1v1[i] = 1;

                mapa_seleccionado = menu_mapa(mapas_1v1);

                if (mapa_seleccionado != -1)
                {
                    num_enemigos = 0; // No se usan enemigos en modo 1vs1
                    jefe_activo = 0;
                    num_powerups = 0;
                    puerta_activada = 0;
                    tiempo_ingame = 0;
                    tiempo_inicio_sesion = 0;
                    tiempo_acumulado = 0;

                    sprintf(nombre_archivo, "mapas_1vs1/mapa%d.txt", mapa_seleccionado + 1);
                    iniciar_partida_con_archivo(nombre_archivo, &jugador1, &jugador2,
                                                powerups, &num_powerups, &num_enemigos,
                                                &jefe_activo, &puerta_activada);

                    resetear_estado_jugador(&jugador1);
                    resetear_estado_jugador(&jugador2);
                    preparar_powerups(powerups, num_powerups);
                    reiniciar_tiempos(&jugador1, &tiempo_ingame, &tiempo_inicio_sesion, &tiempo_acumulado);
                    reiniciar_tiempos(&jugador2, &tiempo_ingame, &tiempo_inicio_sesion, &tiempo_acumulado);

                    al_start_timer(timer);
                    jugando = 1;

                    while (jugando)
                    {
                        al_wait_for_event(cola_eventos, &ev);
                        tiempo_actual = al_get_time();

                        if (ev.type == ALLEGRO_EVENT_DISPLAY_CLOSE)
                        {
                            jugando = 0;
                            salir_pvp = 1;
                            break;
                        }
                        else if (ev.type == ALLEGRO_EVENT_KEY_DOWN)
                        {
                            procesar_evento_teclado(ev, &jugador1, &jugador2, &jugando, &op, &opcion,
                                                    mapa_seleccionado, mapas_1v1,
                                                    powerups, num_powerups, &puerta_activada, NULL);
                        }

                        // No se mueven enemigos en modo 1vs1
                        al_clear_to_color(al_map_rgb(0, 0, 0));
                        dibujar_mapa(&jugador1, &jugador2, tiempo_actual, powerups, num_powerups, puerta_activada);
                        actualizar_bombas(&jugador1, &jugador2, tiempo_actual);
                        dibujar_explosiones(&jugador1, &jugador2, powerups, num_powerups, tiempo_actual, NULL);
                        verificar_colision_powerups(&jugador1, &jugador2, powerups, &num_powerups, &puerta_activada);

                        if (modo_loco_activado)
                        {
                            dibujar_mascara_vision(&jugador1);
                            dibujar_mascara_vision(&jugador2);
                        }

                        tiempo_total = jugador1.tiempo_total + (tiempo_actual - jugador1.tiempo_inicio_mapa);
                        dibujar_HUD(&jugador1, &jugador2, &datos_usuario, tiempo_total);

                        al_flip_display();
                        manejar_derrota(&jugador1, &jugando, tiempo_actual);
                        manejar_derrota(&jugador2, &jugando, tiempo_actual);
                    }
                }
            }
            else if (opcion_pvp == 1) // MAPAS ONLINE
            {
                // Desbloquear todos los mapas y asegurarse que existan como piso
                for (i = 0; i < 10; i++)
                {
                    mapas_1v1[i] = 1;
                    sprintf(nombre_archivo, "mapas_1vs1_edit/mapa%d.txt", i + 1);
                    archivo = fopen(nombre_archivo, "r");
                    if (archivo == NULL)
                    {
                        archivo = fopen(nombre_archivo, "w");
                        if (archivo != NULL)
                        {
                            for (int y = 0; y < 12; y++)
                            {
                                for (int x = 0; x < 12; x++)
                                    fputc('0', archivo); // Piso
                                fputc('\n', archivo);
                            }
                            fclose(archivo);
                        }
                    }
                    else
                    {
                        fclose(archivo);
                    }
                }

                // Menu para elegir mapa
                mapa_seleccionado = menu_mapa(mapas_1v1);

                if (mapa_seleccionado != -1)
                {
                    int salir_menu = 0;
                    while (!salir_menu)
                    {
                        // Mostrar mensaje de opciones
                        al_clear_to_color(al_map_rgb(0, 0, 0));
                        al_draw_text(fuente, al_map_rgb(200, 255, 200), 640, 50, ALLEGRO_ALIGN_CENTER,
                                    "Usa ENTER para jugar o E para editar el mapa seleccionado.");
                        al_flip_display();

                        al_wait_for_event(cola_eventos, &ev);

                        if (ev.type == ALLEGRO_EVENT_KEY_DOWN)
                        {
                            if (ev.keyboard.keycode == ALLEGRO_KEY_ENTER)
                            {
                                // Jugar el mapa
                                num_enemigos = 0;
                                jefe_activo = 0;
                                num_powerups = 0;
                                puerta_activada = 0;
                                tiempo_ingame = 0;
                                tiempo_inicio_sesion = 0;
                                tiempo_acumulado = 0;

                                sprintf(nombre_archivo, "mapas_1vs1_edit/mapa%d.txt", mapa_seleccionado + 1);
                                iniciar_partida_con_archivo(nombre_archivo, &jugador1, &jugador2,
                                                            powerups, &num_powerups, &num_enemigos,
                                                            &jefe_activo, &puerta_activada);

                                resetear_estado_jugador(&jugador1);
                                resetear_estado_jugador(&jugador2);
                                preparar_powerups(powerups, num_powerups);
                                reiniciar_tiempos(&jugador1, &tiempo_ingame, &tiempo_inicio_sesion, &tiempo_acumulado);
                                reiniciar_tiempos(&jugador2, &tiempo_ingame, &tiempo_inicio_sesion, &tiempo_acumulado);

                                al_start_timer(timer);
                                jugando = 1;

                                while (jugando)
                                {
                                    al_wait_for_event(cola_eventos, &ev);
                                    tiempo_actual = al_get_time();

                                    if (ev.type == ALLEGRO_EVENT_DISPLAY_CLOSE)
                                    {
                                        jugando = 0;
                                        salir_pvp = 1;
                                        break;
                                    }
                                    else if (ev.type == ALLEGRO_EVENT_KEY_DOWN)
                                    {
                                        procesar_evento_teclado(ev, &jugador1, &jugador2, &jugando, &op, &opcion,
                                                                mapa_seleccionado, mapas_1v1,
                                                                powerups, num_powerups, &puerta_activada, NULL);
                                    }

                                    al_clear_to_color(al_map_rgb(0, 0, 0));
                                    dibujar_mapa(&jugador1, &jugador2, tiempo_actual, powerups, num_powerups, puerta_activada);
                                    actualizar_bombas(&jugador1, &jugador2, tiempo_actual);
                                    dibujar_explosiones(&jugador1, &jugador2, powerups, num_powerups, tiempo_actual, NULL);
                                    verificar_colision_powerups(&jugador1, &jugador2, powerups, &num_powerups, &puerta_activada);

                                    tiempo_total = jugador1.tiempo_total + (tiempo_actual - jugador1.tiempo_inicio_mapa);
                                    dibujar_HUD(&jugador1, &jugador2, &datos_usuario, tiempo_total);
                                    al_flip_display();

                                    manejar_derrota(&jugador1, &jugando, tiempo_actual);
                                    manejar_derrota(&jugador2, &jugando, tiempo_actual);
                                }

                                salir_menu = 1;
                            }
                            else if (ev.keyboard.keycode == ALLEGRO_KEY_E)
                            {
                                // Editar el mapa seleccionado
                                editor_mapas_1vs1(mapa_seleccionado + 1);
                                salir_menu = 1;
                            }
                            else if (ev.keyboard.keycode == ALLEGRO_KEY_ESCAPE)
                            {
                                salir_menu = 1;
                            }
                        }
                    }
                }
            }



            else
            {
                salir_pvp = 1;
            }
        }
    }

    _exit(0);
    return 0;
}





void cargar_bitmaps(Jugador *jugador)
{
    jugador_arriba     = cargar_bitmap("Sprites/jugador_arriba.png");
    jugador_arriba1    = cargar_bitmap("Sprites/jugador_arriba1.png");
    jugador_arriba2    = cargar_bitmap("Sprites/jugador_arriba2.png");

    jugador_abajo      = cargar_bitmap("Sprites/jugador_abajo.png");
    jugador_abajo1     = cargar_bitmap("Sprites/jugador_abajo1.png");
    jugador_abajo2     = cargar_bitmap("Sprites/jugador_abajo2.png");

    jugador_izquierda  = cargar_bitmap("Sprites/jugador_izquierda.png");
    jugador_izquierda1 = cargar_bitmap("Sprites/jugador_izquierda1.png");
    jugador_izquierda2 = cargar_bitmap("Sprites/jugador_izquierda2.png");

    jugador_derecha    = cargar_bitmap("Sprites/jugador_derecha.png");
    jugador_derecha1   = cargar_bitmap("Sprites/jugador_derecha1.png");
    jugador_derecha2   = cargar_bitmap("Sprites/jugador_derecha2.png");

    jugador_dolor      = cargar_bitmap("Sprites/jugador_dolor.png");

    bomba1_img         = cargar_bitmap("bomba1.png");
    bomba2_img         = cargar_bitmap("bomba2.png");
    bomba3_img         = cargar_bitmap("bomba3.png");

    piso               = cargar_bitmap("piso.png");
    muro               = cargar_bitmap("muro.png");
    roca               = cargar_bitmap("roca.png");
    puerta             = cargar_bitmap("puerta.png");

    tick               = cargar_bitmap("tick.png");
    instrucciones       = cargar_bitmap("instrucciones.png");

    menu_inicio        = cargar_bitmap("menu_in.png");
    menu_map           = cargar_bitmap("menu_map.png");
    win_map            = cargar_bitmap("win_map.png");
    fondo_pausa        = cargar_bitmap("fondo_pausa.png");

    enemigo_img        = cargar_bitmap("enemigo.png");
    enemigo_1          = cargar_bitmap("Sprites/enemigo_1.png");
    enemigo_2          = cargar_bitmap("Sprites/enemigo_2.png");

    enemigojefe_img    = cargar_bitmap("enemigojefe.png");
    enemigojefe_1      = cargar_bitmap("Sprites/enemigojefe_1.png");
    enemigojefe_2      = cargar_bitmap("Sprites/enemigojefe_2.png");

    explosion_img          = cargar_bitmap("explosion.png");
    enemigo_muerto_img     = cargar_bitmap("Sprites/enemigomuerto.png");
    enemigojefe_muerto_img = cargar_bitmap("Sprites/enemigojefemuerto.png");
    jugador_muerto_img     = cargar_bitmap("Sprites/jugadormuerto.png");
    llave_img              = cargar_bitmap("Sprites/key.png");

    enemigo2_img = cargar_bitmap("Sprites/enemigo2.png");
    enemigo2_1   = cargar_bitmap("Sprites/enemigo2_1.png");
    enemigo2_2   = cargar_bitmap("Sprites/enemigo2_2.png");

    powerup_masbombas_img = cargar_bitmap("powerup_masbombas.png");
    powerup_rango_img     = cargar_bitmap("powerup_rangoexplosion.png");
    powerup_vida_img      = cargar_bitmap("powerup_vida.png");
}



void cargar_mapa_txt(char archivo[], Powerup powerups[], int *num_powerups, int *num_enemigos, int *jefe_activo, Jugador *jugador1, Jugador *jugador2)
{
    FILE *f;
    int i, j, c;
    int x, y;
    int n = 0;

    *num_powerups = 0;
    *num_enemigos = 0;
    *jefe_activo = 0;

    f = fopen(archivo, "r");
    if (f == NULL)
    {
        perror("No se pudo abrir el archivo del mapa");
        exit(1);
    }

    for (i = 0; i < ALTO_TILES; i++)
    {
        for (j = 0; j < ANCHO_TILES; j++)
        {
            mapa[i][j] = '0';
        }

        mapa[i][ANCHO_TILES] = '\0';
    }

    i = 0;
    j = 0;

    while ((c = fgetc(f)) != EOF && i < ALTO_TILES)
    {
        if (c == '\n')
        {
            if (j > 0)
            {
                i++;
                j = 0;
            }
        }
        else
        {
            if (j < ANCHO_TILES)
            {
                if (c == 'E' || c == 'I' || c == 'D' || c == 'J')
                {
                    enemigos[n].x = j;
                    enemigos[n].y = i;
                    enemigos[n].direccion = 0;

                    enemigos[n].tiempo_muerte = 0;
                    enemigos[n].tiempo_proximo_mov = 0;
                    enemigos[n].tiempo_animacion = 0;

                    enemigos[n].destino_x = j;
                    enemigos[n].destino_y = i;
                    enemigos[n].esta_moviendose = 0;

                    enemigos[n].frame = 0;
                    enemigos[n].animando = 0;

                    enemigos[n].sprite = NULL;
                    enemigos[n].sprites[0] = NULL;
                    enemigos[n].sprites[1] = NULL;
                    enemigos[n].sprite_dolor = NULL;

                    // Asignar tipo segun caracter
                    if (c == 'E')
                    {
                        enemigos[n].tipo = 0;
                        enemigos[n].vidas = 1;
                    }
                    else if (c == 'I')
                    {
                        enemigos[n].tipo = 1;
                        enemigos[n].vidas = 1;
                    }
                    else if (c == 'D')
                    {
                        enemigos[n].tipo = 2;
                        enemigos[n].vidas = 1;
                    }
                    else if (c == 'J')
                    {
                        enemigos[n].tipo = 3;
                        enemigos[n].vidas = 3;
                        *jefe_activo = 1;
                    }

                    n++;
                }

                else if (c == 'K')
                {
                    if (*num_powerups < MAX_POWERUPS)
                    {
                        powerups[*num_powerups].x = j;
                        powerups[*num_powerups].y = i;
                        powerups[*num_powerups].tipo = 3;
                        powerups[*num_powerups].visible = 0;
                        (*num_powerups)++;
                    }

                    mapa[i][j] = '0';
                }

                else if (c == 'B' || c == 'V' || c == 'X')
                {
                    if (*num_powerups < MAX_POWERUPS)
                    {
                        powerups[*num_powerups].x = j;
                        powerups[*num_powerups].y = i;

                        if (c == 'B')
                        {
                            powerups[*num_powerups].tipo = 0;
                        }
                        else if (c == 'X')
                        {
                            powerups[*num_powerups].tipo = 1;
                        }
                        else if (c == 'V')
                        {
                            powerups[*num_powerups].tipo = 2;
                        }

                        powerups[*num_powerups].visible = 1;
                        (*num_powerups)++;
                    }

                    mapa[i][j] = 'R';
                }

                else if (c == 'P')
                {
                    jugador1->x = j;
                    jugador1->y = i;
                    mapa[i][j] = '0'; // suelo
                }

                else if (c == 'Q')
                {
                    jugador2->x = j;
                    jugador2->y = i;
                    mapa[i][j] = '0'; // suelo
                }


                else
                {
                    mapa[i][j] = (char)c;
                }

                j++;
            }
        }
    }

    *num_enemigos = n;

    fclose(f);

    // ASIGNAR SPRITES para evitar que sean NULL al dibujar
    asignar_sprites_enemigos(*num_enemigos);
}




int menu_principal()
{
    int opcion = 0; // 0 jugar, 1 nuevo juego, 2 guardar, 3 salir, 4 modo loco, 5 ranking
    int seleccion = 0;
    char texto_modo[40];

    while (1)
    {
        al_clear_to_color(al_map_rgb(0, 0, 0));
        al_draw_bitmap(menu_inicio, 0, 0, 0);

        if (seleccion == 0)
        {
            al_draw_text(fuente, al_map_rgb(255, 0, 0), 640, 450, ALLEGRO_ALIGN_CENTER, "JUGAR");
            al_draw_text(fuente, al_map_rgb(255, 255, 255), 640, 500, ALLEGRO_ALIGN_CENTER, "NUEVO JUEGO");
            al_draw_text(fuente, al_map_rgb(255, 255, 255), 640, 550, ALLEGRO_ALIGN_CENTER, "GUARDAR");
            al_draw_text(fuente, al_map_rgb(255, 255, 255), 640, 600, ALLEGRO_ALIGN_CENTER, "SALIR");
            strcpy(texto_modo, "5. RANKING");
            al_draw_text(fuente, al_map_rgb(255, 255, 255), 100, 420, 0, texto_modo);
            if (modo_loco_activado)
            {
                strcpy(texto_modo, "4. Modo loco: Activado");
            }
            else
            {
                strcpy(texto_modo, "4. Modo loco: Desactivado");
            }
            al_draw_text(fuente, al_map_rgb(255, 255, 255), 100, 320, 0, texto_modo);
        }
        else if (seleccion == 1)
        {
            al_draw_text(fuente, al_map_rgb(255, 255, 255), 640, 450, ALLEGRO_ALIGN_CENTER, "JUGAR");
            al_draw_text(fuente, al_map_rgb(255, 0, 0), 640, 500, ALLEGRO_ALIGN_CENTER, "NUEVO JUEGO");
            al_draw_text(fuente, al_map_rgb(255, 255, 255), 640, 550, ALLEGRO_ALIGN_CENTER, "GUARDAR");
            al_draw_text(fuente, al_map_rgb(255, 255, 255), 640, 600, ALLEGRO_ALIGN_CENTER, "SALIR");
            strcpy(texto_modo, "5. RANKING");
            al_draw_text(fuente, al_map_rgb(255, 255, 255), 100, 420, 0, texto_modo);
            if (modo_loco_activado)
            {
                strcpy(texto_modo, "4. Modo loco: Activado");
            }
            else
            {
                strcpy(texto_modo, "4. Modo loco: Desactivado");
            }
            al_draw_text(fuente, al_map_rgb(255, 255, 255), 100, 320, 0, texto_modo);
        }
        else if (seleccion == 2)
        {
            al_draw_text(fuente, al_map_rgb(255, 255, 255), 640, 450, ALLEGRO_ALIGN_CENTER, "JUGAR");
            al_draw_text(fuente, al_map_rgb(255, 255, 255), 640, 500, ALLEGRO_ALIGN_CENTER, "NUEVO JUEGO");
            al_draw_text(fuente, al_map_rgb(255, 0, 0), 640, 550, ALLEGRO_ALIGN_CENTER, "GUARDAR");
            al_draw_text(fuente, al_map_rgb(255, 255, 255), 640, 600, ALLEGRO_ALIGN_CENTER, "SALIR");
            strcpy(texto_modo, "5. RANKING");
            al_draw_text(fuente, al_map_rgb(255, 255, 255), 100, 420, 0, texto_modo);
            if (modo_loco_activado)
            {
                strcpy(texto_modo, "4. Modo loco: Activado");
            }
            else
            {
                strcpy(texto_modo, "4. Modo loco: Desactivado");
            }
            al_draw_text(fuente, al_map_rgb(255, 255, 255), 100, 320, 0, texto_modo);
        }
        else if (seleccion == 3)
        {
            al_draw_text(fuente, al_map_rgb(255, 255, 255), 640, 450, ALLEGRO_ALIGN_CENTER, "JUGAR");
            al_draw_text(fuente, al_map_rgb(255, 255, 255), 640, 500, ALLEGRO_ALIGN_CENTER, "NUEVO JUEGO");
            al_draw_text(fuente, al_map_rgb(255, 255, 255), 640, 550, ALLEGRO_ALIGN_CENTER, "GUARDAR");
            al_draw_text(fuente, al_map_rgb(255, 0, 0), 640, 600, ALLEGRO_ALIGN_CENTER, "SALIR");
            strcpy(texto_modo, "5. RANKING");
            al_draw_text(fuente, al_map_rgb(255, 255, 255), 100, 420, 0, texto_modo);
            if (modo_loco_activado)
            {
                strcpy(texto_modo, "4. Modo loco: Activado");
            }
            else
            {
                strcpy(texto_modo, "4. Modo loco: Desactivado");
            }
            al_draw_text(fuente, al_map_rgb(255, 255, 255), 100, 320, 0, texto_modo);
        }
        else if (seleccion == 4)
        {
            al_draw_text(fuente, al_map_rgb(255, 255, 255), 640, 450, ALLEGRO_ALIGN_CENTER, "JUGAR");
            al_draw_text(fuente, al_map_rgb(255, 255, 255), 640, 500, ALLEGRO_ALIGN_CENTER, "NUEVO JUEGO");
            al_draw_text(fuente, al_map_rgb(255, 255, 255), 640, 550, ALLEGRO_ALIGN_CENTER, "GUARDAR");
            al_draw_text(fuente, al_map_rgb(255, 255, 255), 640, 600, ALLEGRO_ALIGN_CENTER, "SALIR");
            strcpy(texto_modo, "5. RANKING");
            al_draw_text(fuente, al_map_rgb(255, 255, 255), 100, 420, 0, texto_modo);
            if (modo_loco_activado)
            {
                strcpy(texto_modo, "4. Modo loco: Activado");
            }
            else
            {
                strcpy(texto_modo, "4. Modo loco: Desactivado");
            }
            al_draw_text(fuente, al_map_rgb(255, 255, 255), 100, 320, 0, texto_modo);
        }

        al_flip_display();

        ALLEGRO_EVENT ev;
        al_wait_for_event(cola_eventos, &ev);

        if (ev.type == ALLEGRO_EVENT_KEY_DOWN)
        {
            if (ev.keyboard.keycode == ALLEGRO_KEY_UP)
            {
                if (seleccion > 0)
                {
                    seleccion--;
                }
            }

            if (ev.keyboard.keycode == ALLEGRO_KEY_DOWN)
            {
                if (seleccion < 3)
                {
                    seleccion++;
                }
            }

            if (ev.keyboard.keycode == ALLEGRO_KEY_4)
            {
                modo_loco_activado = !modo_loco_activado;
            }

            if (ev.keyboard.keycode == ALLEGRO_KEY_5)
            {
                return 5;
            }


            if (ev.keyboard.keycode == ALLEGRO_KEY_ENTER)
            {
                return seleccion; // 0 jugar, 1 nuevo juego, 2 guardar, 3 salir
            }
        }
    }
}


int menu_mapa(int *mapas_desbloqueados)
{
    int seleccion = 0;
    int y_texto, i;
    char texto[30];
    
    while (1)
    {
        al_clear_to_color(al_map_rgb(0, 0, 0));

        al_draw_bitmap(menu_map, 0, 0, 0);

        for (i = 0; i < 10; i++)
        {
            sprintf(texto, "MAPA %d", i+1);

            ALLEGRO_COLOR color;

            if (mapas_desbloqueados[i])
            {
                color = al_map_rgb(255, 255, 255);
            }
            else
            {
                color = al_map_rgb(100, 100, 100);
            }

            y_texto = 200 + i * 40;

            al_draw_text(fuente, color, 640, y_texto, ALLEGRO_ALIGN_CENTER, texto);

            if (mapas_desbloqueados[i] && i == seleccion)
            {
                al_draw_bitmap(tick, 500, y_texto, 0);
            }
        }

        al_flip_display();

        ALLEGRO_EVENT ev;
        al_wait_for_event(cola_eventos, &ev);

        if (ev.type == ALLEGRO_EVENT_KEY_DOWN)
        {
            if (ev.keyboard.keycode == ALLEGRO_KEY_UP)
            {
                if (seleccion > 0)
                {
                    seleccion = seleccion - 1;
                }
            }

            if (ev.keyboard.keycode == ALLEGRO_KEY_DOWN)
            {
                if (seleccion < 9)
                {
                    seleccion = seleccion + 1;
                }
            }

            if (ev.keyboard.keycode == ALLEGRO_KEY_ENTER)
            {
                if (mapas_desbloqueados[seleccion])
                {
                    return seleccion; // Devuelve el indice del mapa seleccionado
                }
            }

            if (ev.keyboard.keycode == ALLEGRO_KEY_ESCAPE)
            {
                return -1; // Volver al menu principal
            }
        }
    }
}

int menu_pausa()
{
    int seleccion = 0;

    while (1)
    {
        al_draw_bitmap(fondo_pausa, 0, 0, 0);

        if (seleccion == 0)
        {
            al_draw_text(fuente, al_map_rgb(255, 0, 0), 640, 300, ALLEGRO_ALIGN_CENTER, "CONTINUAR");
            al_draw_text(fuente, al_map_rgb(255, 255, 255), 640, 350, ALLEGRO_ALIGN_CENTER, "SALIR AL MENU");
        }
        else
        {
            al_draw_text(fuente, al_map_rgb(255, 255, 255), 640, 300, ALLEGRO_ALIGN_CENTER, "CONTINUAR");
            al_draw_text(fuente, al_map_rgb(255, 0, 0), 640, 350, ALLEGRO_ALIGN_CENTER, "SALIR AL MENU");
        }

        al_flip_display();

        ALLEGRO_EVENT ev;
        al_wait_for_event(cola_eventos, &ev);

        if (ev.type == ALLEGRO_EVENT_KEY_DOWN)
        {
            if (ev.keyboard.keycode == ALLEGRO_KEY_UP)
            {
                seleccion = 0;
            }

            if (ev.keyboard.keycode == ALLEGRO_KEY_DOWN)
            {
                seleccion = 1;
            }

            if (ev.keyboard.keycode == ALLEGRO_KEY_ENTER)
            {
                return seleccion; // 0 continuar, 1 salir
            }
        }
    }
}

void dibujar_mapa(Jugador *jugador1, Jugador *jugador2, double tiempo_actual,
                  Powerup powerups[], int num_powerups, int puerta_activada)
{
    float distancia, dx, dy;
    int i, x, y, px, py;
    int puerta_x = -1;
    int puerta_y = -1;

    // ===== Dibujar mapa base =====
    for (y = 0; y < ALTO_TILES; y++)
    {
        for (x = 0; x < ANCHO_TILES; x++)
        {
            dx = x * TAM_TILE;
            dy = y * TAM_TILE;

            if (mapa[y][x] == 'M')
            {
                al_draw_bitmap(muro, dx, dy, 0);
            }
            else if (mapa[y][x] == 'R')
            {
                al_draw_bitmap(roca, dx, dy, 0);
            }
            else if (mapa[y][x] == 'H')
            {
                if (puerta_x == -1 && puerta_y == -1)
                {
                    puerta_x = x;
                    puerta_y = y;
                }
                if (puerta_activada == 1)
                {
                    al_draw_bitmap(puerta, dx, dy, 0);
                }
                else
                {
                    al_draw_bitmap(piso, dx, dy, 0);
                }
            }
            else
            {
                al_draw_bitmap(piso, dx, dy, 0);
            }
        }
    }

    // ===== Funcion interna para dibujar jugadores =====
    if (jugador1 != NULL)
    {
        if (jugador1->vidas > 0 || (tiempo_actual - jugador1->tiempo_muerte) < 1.0)
        {
            if (jugador1->vidas > 0)
            {
                if (jugador1->animando)
                {
                    if (tiempo_actual - jugador1->tiempo_animacion > 0.12 && jugador1->frame == 0)
                    {
                        jugador1->frame = 1;
                    }
                    else if (tiempo_actual - jugador1->tiempo_animacion > 0.24 && jugador1->frame == 1)
                    {
                        jugador1->frame = 0;
                        jugador1->animando = 0;
                    }
                    al_draw_bitmap(jugador1->sprites[jugador1->direccion][jugador1->frame],
                                   jugador1->x * TAM_TILE, jugador1->y * TAM_TILE, 0);
                }
                else
                {
                    al_draw_bitmap(jugador1->quieto[jugador1->direccion],
                                   jugador1->x * TAM_TILE, jugador1->y * TAM_TILE, 0);
                }
                jugador1->x_anterior = jugador1->x;
                jugador1->y_anterior = jugador1->y;
            }
            else
            {
                al_draw_bitmap(jugador_muerto_img,
                               jugador1->x * TAM_TILE, jugador1->y * TAM_TILE, 0);
            }
        }
    }

    if (jugador2 != NULL)
    {
        if (jugador2->vidas > 0 || (tiempo_actual - jugador2->tiempo_muerte) < 1.0)
        {
            if (jugador2->vidas > 0)
            {
                if (jugador2->animando)
                {
                    if (tiempo_actual - jugador2->tiempo_animacion > 0.12 && jugador2->frame == 0)
                    {
                        jugador2->frame = 1;
                    }
                    else if (tiempo_actual - jugador2->tiempo_animacion > 0.24 && jugador2->frame == 1)
                    {
                        jugador2->frame = 0;
                        jugador2->animando = 0;
                    }
                    al_draw_bitmap(jugador2->sprites[jugador2->direccion][jugador2->frame],
                                   jugador2->x * TAM_TILE, jugador2->y * TAM_TILE, 0);
                }
                else
                {
                    al_draw_bitmap(jugador2->quieto[jugador2->direccion],
                                   jugador2->x * TAM_TILE, jugador2->y * TAM_TILE, 0);
                }
                jugador2->x_anterior = jugador2->x;
                jugador2->y_anterior = jugador2->y;
            }
            else
            {
                al_draw_bitmap(jugador_muerto_img,
                               jugador2->x * TAM_TILE, jugador2->y * TAM_TILE, 0);
            }
        }
    }

    // ===== Dibujar powerups =====
    for (i = 0; i < num_powerups; i++)
    {
        if (powerups[i].visible && mapa[powerups[i].y][powerups[i].x] != 'R')
        {
            dx = (powerups[i].x * TAM_TILE + TAM_TILE / 2) - (jugador1->x * TAM_TILE + TAM_TILE / 2);
            dy = (powerups[i].y * TAM_TILE + TAM_TILE / 2) - (jugador1->y * TAM_TILE + TAM_TILE / 2);
            distancia = sqrt(dx * dx + dy * dy);

            if (!modo_loco_activado || en_rango_de_vision(powerups[i].x, powerups[i].y, jugador1) || powerups[i].tipo == 3)
            {
                px = powerups[i].x * TAM_TILE;
                py = powerups[i].y * TAM_TILE;

                if (powerups[i].tipo == 0)
                {
                    al_draw_bitmap(powerup_masbombas_img, px, py, 0);
                }
                else if (powerups[i].tipo == 1)
                {
                    al_draw_bitmap(powerup_rango_img, px, py, 0);
                }
                else if (powerups[i].tipo == 2)
                {
                    al_draw_bitmap(powerup_vida_img, px, py, 0);
                }
                else if (powerups[i].tipo == 3)
                {
                    al_draw_bitmap(llave_img, px, py, 0);
                }
            }
        }
    }

    // ===== Dibujar enemigos =====
    for (i = 0; i < MAX_ENEMIGOS; i++)
    {
        if (enemigos[i].vidas > 0 || (tiempo_actual - enemigos[i].tiempo_muerte) < 1.0)
        {
            if (!modo_loco_activado || en_rango_de_vision(enemigos[i].x, enemigos[i].y, jugador1))
            {
                if (enemigos[i].vidas > 0)
                {
                    if (tiempo_actual - enemigos[i].tiempo_animacion > 0.2)
                    {
                        enemigos[i].frame = (enemigos[i].frame + 1) % 2;
                        enemigos[i].tiempo_animacion = tiempo_actual;
                    }
                    if (enemigos[i].sprites[enemigos[i].frame] != NULL)
                    {
                        al_draw_bitmap(enemigos[i].sprites[enemigos[i].frame],
                                       enemigos[i].x * TAM_TILE, enemigos[i].y * TAM_TILE, 0);
                    }
                }
                else
                {
                    if (enemigos[i].tipo == 3 && enemigojefe_muerto_img != NULL)
                    {
                        al_draw_bitmap(enemigojefe_muerto_img,
                                       enemigos[i].x * TAM_TILE, enemigos[i].y * TAM_TILE, 0);
                    }
                    else if (enemigo_muerto_img != NULL)
                    {
                        al_draw_bitmap(enemigo_muerto_img,
                                       enemigos[i].x * TAM_TILE, enemigos[i].y * TAM_TILE, 0);
                    }
                }
            }
        }
    }
}



void cargar_progreso(int mapas[], usuario u)
{
    FILE *f;
    char archivo[150];
    int i;

    sprintf(archivo, "Progresos_jugadores/progreso_%s.txt", u.nombre);
    f = fopen(archivo, "r");

    if (f == NULL)
    {
        f = fopen(archivo, "w");
        for (i = 0; i < 10; i++)
        {
            if (i == 0)
            {
                fprintf(f, "1 ");
                mapas[i] = 1;
            }
            else
            {
                fprintf(f, "0 ");
                mapas[i] = 0;
            }
        }
        fclose(f);
    }
    else
    {
        for (i = 0; i < 10; i++)
        {
            fscanf(f, "%d", &mapas[i]);
        }
        fclose(f);
    }
}

void guardar_progreso(int mapas[], usuario u)
{
    FILE *f;
    char archivo[150];
    int i;

    sprintf(archivo, "Progresos_jugadores/progreso_%s.txt", u.nombre);
    f = fopen(archivo, "w");

    for (i = 0; i < 10; i++)
    {
        fprintf(f, "%d ", mapas[i]);
    }

    fclose(f);
}

void ingresar_usuario(usuario *u) //ayudado con IA
{
    char nombre[50] = "";
    char contra[50] = "";
    char contra_guardada[50];
    char mensaje[100] = "";
    char nombre_mostrar[50];
    char texto_mostrar[50];
    u->puntaje = 0;
    int len = 0;
    int etapa = 0;
    int i, encontrado = 0;
    int intentos = 3;
    int fin = 0;
    int ver_contra = 0;
    int code;
    int tiene_num;

    ALLEGRO_EVENT ev;

    while (!fin)
    {
        al_clear_to_color(al_map_rgb(0, 0, 0));

        if (etapa == 0)
        {
            al_draw_text(fuente, al_map_rgb(255, 255, 255), 640, 100, ALLEGRO_ALIGN_CENTER, "INGRESE USUARIO:");
            al_draw_filled_rectangle(440, 190, 840, 240, al_map_rgb(80, 0, 0));
            al_draw_filled_rectangle(440, 190, 840, 240, al_map_rgb(80, 0, 0)); // limpia caja
            al_draw_text(fuente, al_map_rgb(0, 255, 0), 640, 200, ALLEGRO_ALIGN_CENTER, nombre);
        }
        else
        {
            al_draw_text(fuente, al_map_rgb(255, 255, 255), 640, 100, ALLEGRO_ALIGN_CENTER, "INGRESE CONTRASENA:");
            al_draw_filled_rectangle(440, 190, 840, 240, al_map_rgb(80, 0, 0));


            if (ver_contra == 1)
            {
                strcpy(texto_mostrar, contra);
            }
            else
            {
                for (i = 0; i < len; i++)
                {
                    texto_mostrar[i] = 'X';
                }
                texto_mostrar[len] = '\0';
            }

            al_draw_text(fuente, al_map_rgb(0, 255, 0), 640, 200, ALLEGRO_ALIGN_CENTER, texto_mostrar);
            al_draw_text(fuente, al_map_rgb(180, 180, 180), 640, 250, ALLEGRO_ALIGN_CENTER, "Presione ESC para ver su contrasena");
            al_draw_textf(fuente, al_map_rgb(255,255,255), 640, 350, ALLEGRO_ALIGN_CENTER,
              "Presione BACKSPACE para cambiar el nombre de usuario");

        }

        al_draw_text(fuente, al_map_rgb(255, 100, 100), 640, 50, ALLEGRO_ALIGN_CENTER, mensaje);

        al_flip_display();
        al_wait_for_event(cola_eventos, &ev);

        if (ev.type == ALLEGRO_EVENT_KEY_CHAR)
        {
            code = ev.keyboard.unichar;

            if (ev.keyboard.keycode == ALLEGRO_KEY_ESCAPE)
            {
                ver_contra = !ver_contra;
            }
            else if (code == 8)
            {
                if (len > 0)
                {
                    len--;
                    if (etapa == 0) nombre[len] = '\0';
                    else contra[len] = '\0';
                }
                else if (etapa == 1)
                {
                    etapa = 0;
                    len = strlen(nombre); // seguir editando el nombre
                    strcpy(mensaje, "Volviendo a nombre de usuario.");
                }
            }
            else if (code == 13)
            {
                if (etapa == 0 && strlen(nombre) > 0)
                {
                    FILE *f = fopen("usuarios.txt", "r");
                    encontrado = 0;

                    if (f != NULL)
                    {
                        while (fscanf(f, "%s %s", u->nombre, contra_guardada) != EOF) //ojo con el scanf que puede dar error al tener un espacio
                        {
                            if (strcmp(nombre, u->nombre) == 0)
                            {
                                encontrado = 1;
                                break;
                            }
                        }
                        fclose(f);
                    }

                    strcpy(u->nombre, nombre);
                    etapa = 1;
                    len = 0;
                    contra[0] = '\0';

                    if (encontrado)
                    {
                        strcpy(mensaje, "Usuario encontrado");
                    }
                    else
                    {
                        strcpy(mensaje, "Nuevo usuario. Ingrese una contrasena para registrarse.");
                    }
                }
                else if (etapa == 1 && strlen(contra) > 0)
                {
                    if (encontrado)
                    {
                        if (strcmp(contra, contra_guardada) == 0)
                        {
                            strcpy(mensaje, "Acceso concedido.");
                            fin = 1;
                        }
                        else
                        {
                            intentos--;
                            len = 0;
                            contra[0] = '\0';

                            if (intentos == 0)
                            {
                                strcpy(mensaje, "Demasiados intentos fallidos.");
                                al_flip_display();
                                al_rest(2.0);
                                exit(1);
                            }
                            else
                            {
                                sprintf(mensaje, "Contrasena incorrecta. Intentos restantes: %d", intentos);
                            }
                        }
                    }
                    else
                    {
                        tiene_num = 0;

                        if (strlen(contra) >= 6)
                        {
                            for (i = 0; contra[i] != '\0'; i++)
                            {
                                if (contra[i] >= '0' && contra[i] <= '9')
                                {
                                    tiene_num = 1;
                                }
                            }
                        }

                        if (tiene_num)
                        {
                            FILE *f = fopen("usuarios.txt", "a");
                            if (f != NULL)
                            {
                                fprintf(f, "%s %s\n", nombre, contra);
                                fclose(f);
                            }
                            strcpy(mensaje, "Usuario registrado. Acceso concedido.");
                            fin = 1;
                        }
                        else
                        {
                            strcpy(mensaje, "Contrasena invalida. Minimo 6 y un numero.");
                            len = 0;
                            contra[0] = '\0';
                        }
                    }
                }
            }
            else if (code >= 32 && code <= 126 && len < 49)
            {
                if (etapa == 0)
                {
                    nombre[len] = code;
                    len++;
                    nombre[len] = '\0';
                }
                else
                {
                    contra[len] = code;
                    len++;
                    contra[len] = '\0';
                }
            }
        }
    }
}

void mover_enemigos(double tiempo_actual, Jugador *jugador1, Jugador *jugador2, int num_enemigos, int jefe_activo)
{
    int i;
    int nx;
    int ny;
    int dx;
    int dy;
    int distancia_x;
    int distancia_y;
    int distancia_total;

    for (i = 0; i < num_enemigos; i++)
    {
        if (enemigos[i].vidas > 0)
        {
            if (tiempo_actual >= enemigos[i].tiempo_proximo_mov)
            {
                nx = enemigos[i].x;
                ny = enemigos[i].y;

                if (enemigos[i].tipo == 0) /* enemigo normal (aleatorio) */
                {
                    enemigos[i].direccion = rand() % 4;

                    if (enemigos[i].direccion == 0) ny--;
                    else if (enemigos[i].direccion == 1) ny++;
                    else if (enemigos[i].direccion == 2) nx++;
                    else if (enemigos[i].direccion == 3) nx--;

                    if (nx >= 0 && nx < ANCHO_TILES &&
                        ny >= 0 && ny < ALTO_TILES &&
                        (mapa[ny][nx] == '0' || mapa[ny][nx] == 'H') &&
                        !hay_bomba_en(jugador1, nx, ny) &&
                        (jugador2 == NULL || !hay_bomba_en(jugador2, nx, ny)))
                    {
                        enemigos[i].x = nx;
                        enemigos[i].y = ny;
                        enemigos[i].tiempo_proximo_mov = tiempo_actual + 2.0;
                        enemigos[i].animando = 1;
                        enemigos[i].tiempo_animacion = al_get_time();
                    }
                    else
                    {
                        enemigos[i].tiempo_proximo_mov = tiempo_actual + 2.0;
                    }
                }
                else if (enemigos[i].tipo == 1) /* enemigo inteligente */
                {
                    dx = jugador1->x - enemigos[i].x;
                    dy = jugador1->y - enemigos[i].y;

                    distancia_x = dx;
                    if (distancia_x < 0) distancia_x = -distancia_x;

                    distancia_y = dy;
                    if (distancia_y < 0) distancia_y = -distancia_y;

                    distancia_total = distancia_x + distancia_y;

                    if (distancia_total <= RANGO_P)
                    {
                        if (distancia_x > distancia_y)
                        {
                            if (dx > 0) nx = enemigos[i].x + 1;
                            else nx = enemigos[i].x - 1;
                        }
                        else
                        {
                            if (dy > 0) ny = enemigos[i].y + 1;
                            else ny = enemigos[i].y - 1;
                        }
                    }
                    else
                    {
                        enemigos[i].direccion = rand() % 4;
                        if (enemigos[i].direccion == 0) ny--;
                        else if (enemigos[i].direccion == 1) ny++;
                        else if (enemigos[i].direccion == 2) nx++;
                        else if (enemigos[i].direccion == 3) nx--;
                    }

                    if (nx >= 0 && nx < ANCHO_TILES &&
                        ny >= 0 && ny < ALTO_TILES &&
                        (mapa[ny][nx] == '0' || mapa[ny][nx] == 'H') &&
                        !hay_bomba_en(jugador1, nx, ny) &&
                        (jugador2 == NULL || !hay_bomba_en(jugador2, nx, ny)))
                    {
                        enemigos[i].x = nx;
                        enemigos[i].y = ny;
                        enemigos[i].tiempo_proximo_mov = tiempo_actual + 1.5;
                        enemigos[i].animando = 1;
                        enemigos[i].tiempo_animacion = al_get_time();
                    }
                    else
                    {
                        enemigos[i].tiempo_proximo_mov = tiempo_actual + 1.5;
                    }
                }
                
                else if (enemigos[i].tipo == 3) /* jefe */
                {
                    enemigos[i].direccion = rand() % 4;

                    if (enemigos[i].direccion == 0) ny--;
                    else if (enemigos[i].direccion == 1) ny++;
                    else if (enemigos[i].direccion == 2) nx++;
                    else if (enemigos[i].direccion == 3) nx--;

                    if (nx >= 0 && nx < ANCHO_TILES &&
                        ny >= 0 && ny < ALTO_TILES &&
                        (mapa[ny][nx] == '0' || mapa[ny][nx] == 'H') &&
                        !hay_bomba_en(jugador1, nx, ny) &&
                        (jugador2 == NULL || !hay_bomba_en(jugador2, nx, ny)))
                    {
                        enemigos[i].x = nx;
                        enemigos[i].y = ny;
                        enemigos[i].tiempo_proximo_mov = tiempo_actual + 1.0;
                        enemigos[i].animando = 1;
                        enemigos[i].tiempo_animacion = al_get_time();
                    }
                    else
                    {
                        enemigos[i].tiempo_proximo_mov = tiempo_actual + 1.0;
                    }
                }
            }
        }
    }
}



int hay_bomba_en(Jugador *jugador, int x, int y)
{
    if (jugador == NULL)  // Proteccion para modo historia
        return 0;

    for (int i = 0; i < MAX_BOMBAS; i++)
    {
        if (jugador->bombas[i].activa &&
            jugador->bombas[i].x == x &&
            jugador->bombas[i].y == y)
        {
            return 1;
        }
    }
    return 0;
}


int en_rango_de_vision(int x, int y, Jugador *jugador)
{
    int dx;
    int dy;
    int radio_tiles;
    int i;

    // ---- Rango normal del jugador ----
    radio_tiles = 2;

    dx = jugador->x - x;
    dy = jugador->y - y;

    if ((dx * dx + dy * dy) <= (radio_tiles * radio_tiles))
    {
        return 1;
    }

    // ---- Rango de visión de las explosiones ----
    for (i = 0; i < MAX_EXPLOSIONES; i++)
    {
        if (jugador->explosiones[i].activa)
        {
            dx = jugador->explosiones[i].x - x;
            dy = jugador->explosiones[i].y - y;

            if ((dx * dx + dy * dy) <= (radio_tiles * radio_tiles))
            {
                return 1;
            }
        }
    }

    return 0;
}




void leer_ranking(char *nombre_archivo, RegistroRanking ranking[], int *total)
{
    FILE *archivo = fopen(nombre_archivo, "r");
    *total = 0;

    if (archivo != NULL)
    {
        while (fscanf(archivo, "%s %d %f", ranking[*total].nombre, &ranking[*total].puntaje, &ranking[*total].tiempo) == 3)
        {
            (*total)++;
            if (*total >= MAX_REGISTROS)
            { 
                break;
            }
        }
        fclose(archivo);
    }
}

void guardar_ranking(char *nombre_archivo, RegistroRanking ranking[], int total)
{
    FILE *archivo = fopen(nombre_archivo, "w");
    int i;

    if (archivo != NULL)
    {
        for (i = 0; i < total; i++)
        {
            fprintf(archivo, "%s %d %.2f\n", ranking[i].nombre, ranking[i].puntaje, ranking[i].tiempo);
        }
        fclose(archivo);
    }
}

void insertar_y_ordenar(RegistroRanking ranking[], int *total, RegistroRanking nuevo) 
{
    int encontrado = 0;
    for (int i = 0; i < *total; i++)
    {
        if (strcmp(ranking[i].nombre, nuevo.nombre) == 0) // en el strcmp se toma valores como 0, 1, -1, el 0 corresponde a igualdad
        {
            encontrado = 1;
            // Si el nuevo puntaje es mayor, o es igual pero el tiempo es menor, reemplaza
            if (nuevo.puntaje > ranking[i].puntaje || (nuevo.puntaje == ranking[i].puntaje && nuevo.tiempo < ranking[i].tiempo))
            {
                ranking[i] = nuevo;
            }
            break;
        }
    }

    if (!encontrado)  
    {
        if (*total < MAX_REGISTROS)
        {
            ranking[*total] = nuevo;
            (*total)++;
        }
        else
        {
            // Si el nuevo es mejor que el peor, lo reemplaza
            if (nuevo.puntaje > ranking[*total - 1].puntaje || (nuevo.puntaje == ranking[*total - 1].puntaje && nuevo.tiempo < ranking[*total - 1].tiempo))
            {
                ranking[*total - 1] = nuevo;
            }
        }
    }

    ordenar_ranking(ranking, *total);
}

void ordenar_ranking(RegistroRanking ranking[], int total)
{
    int i, j;
    RegistroRanking temp;
    for (i = 0; i < total - 1; i++)
    {
        for (j = i + 1; j < total; j++)
        {
            if (ranking[j].puntaje > ranking[i].puntaje || 
               (ranking[j].puntaje == ranking[i].puntaje && ranking[j].tiempo < ranking[i].tiempo))
            {
                temp = ranking[i];
                ranking[i] = ranking[j];
                ranking[j] = temp;
            }
        }
    }
}

void mostrar_menu_ranking()
{
    int seleccion = 0;
    int viendo_ranking = 0;
    int salir = 0;
    RegistroRanking ranking[MAX_REGISTROS];
    int total = 0;
    char archivo_ranking[64];

    while (salir == 0)
    {
        ALLEGRO_EVENT ev;
        al_wait_for_event(cola_eventos, &ev);

        if (ev.type == ALLEGRO_EVENT_KEY_DOWN)
        {
            if (viendo_ranking == 0)
            {
                if (ev.keyboard.keycode == ALLEGRO_KEY_UP)
                {
                    if (seleccion > 0)
                    {
                        seleccion = seleccion - 1;
                    }
                }
                else if (ev.keyboard.keycode == ALLEGRO_KEY_DOWN)
                {
                    if (seleccion < 9)
                    {
                        seleccion = seleccion + 1;
                    }
                }
                else if (ev.keyboard.keycode == ALLEGRO_KEY_ENTER)
                {
                    viendo_ranking = 1;
                    sprintf(archivo_ranking, "ranking/ranking_mapa%d.txt", seleccion + 1);
                    leer_ranking(archivo_ranking, ranking, &total);
                }
                else if (ev.keyboard.keycode == ALLEGRO_KEY_ESCAPE)
                {
                    salir = 1;
                }
            }
            else
            {
                if (ev.keyboard.keycode == ALLEGRO_KEY_ESCAPE)
                {
                    viendo_ranking = 0;
                }
            }
        }

        al_clear_to_color(al_map_rgb(0, 0, 0));

        if (viendo_ranking == 0)
        {
            for (int i = 0; i < 10; i = i + 1)
            {
                ALLEGRO_COLOR color;
                if (i == seleccion)
                {
                    color = al_map_rgb(255, 0, 0);
                }
                else
                {
                    color = al_map_rgb(255, 255, 255);
                }

                al_draw_textf(
                    fuente,
                    color,
                    640,
                    100 + i * 50,
                    ALLEGRO_ALIGN_CENTER,
                    "MAPA %d",
                    i + 1
                );
            }

            al_draw_text(
                fuente,
                al_map_rgb(200, 200, 200),
                640,
                650,
                ALLEGRO_ALIGN_CENTER,
                "ESC para volver al menu"
            );
        }
        else
        {
            al_draw_textf(
                fuente,
                al_map_rgb(255, 255, 255),
                640,
                35,
                ALLEGRO_ALIGN_CENTER,
                "RANKING MAPA %d",
                seleccion + 1
            );

            al_draw_text(fuente, al_map_rgb(255, 255, 255), 300, 120, 0, "USUARIO");
            al_draw_text(fuente, al_map_rgb(255, 255, 255), 600, 120, 0, "PUNTAJE");
            al_draw_text(fuente, al_map_rgb(255, 255, 255), 850, 120, 0, "TIEMPO");

            for (int i = 0; i < total; i = i + 1)
            {
                al_draw_textf(fuente, al_map_rgb(255, 255, 255), 300, 200 + i * 40, 0, "%s", ranking[i].nombre);
                al_draw_textf(fuente, al_map_rgb(255, 255, 255), 600, 200 + i * 40, 0, "%d", ranking[i].puntaje);
                al_draw_textf(fuente, al_map_rgb(255, 255, 255), 850, 200 + i * 40, 0, "%.2f", ranking[i].tiempo);
            }

            al_draw_text(
                fuente,
                al_map_rgb(200, 200, 200),
                640,
                650,
                ALLEGRO_ALIGN_CENTER,
                "ESC para volver"
            );
        }

        al_flip_display();
    }
}


void verificar_colision_enemigos(Jugador *jugador1, Jugador *jugador2, double tiempo_actual, int num_enemigos)
{
    int i;

    // Colisiones para jugador 1 (si existe)
    if (jugador1 != NULL)
    {
        for (i = 0; i < num_enemigos; i++)
        {
            if (enemigos[i].vidas > 0 &&
                jugador1->x == enemigos[i].x &&
                jugador1->y == enemigos[i].y)
            {
                if (tiempo_actual - jugador1->tiempo_ultimo_danio > 0.5)
                {
                    if (enemigos[i].tipo == 3)
                        jugador1->vidas -= 2;
                    else
                        jugador1->vidas -= 1;

                    if (jugador1->vidas < 0)
                        jugador1->vidas = 0;

                    jugador1->tiempo_ultimo_danio = tiempo_actual;
                }
            }
        }
    }

    // Colisiones para jugador 2 (si existe)
    if (jugador2 != NULL)
    {
        for (i = 0; i < num_enemigos; i++)
        {
            if (enemigos[i].vidas > 0 &&
                jugador2->x == enemigos[i].x &&
                jugador2->y == enemigos[i].y)
            {
                if (tiempo_actual - jugador2->tiempo_ultimo_danio > 0.5)
                {
                    if (enemigos[i].tipo == 3)
                        jugador2->vidas -= 2;
                    else
                        jugador2->vidas -= 1;

                    if (jugador2->vidas < 0)
                        jugador2->vidas = 0;

                    jugador2->tiempo_ultimo_danio = tiempo_actual;
                }
            }
        }
    }
}


void verificar_colision_powerups(Jugador *jugador1, Jugador *jugador2, Powerup powerups[], int *num_powerups, int *puerta_activada)
{
    int i;

    // Jugador 1 (si existe)
    if (jugador1 != NULL)
    {
        for (i = 0; i < *num_powerups; i++)
        {
            if (powerups[i].visible == 1 &&
                powerups[i].x == jugador1->x &&
                powerups[i].y == jugador1->y)
            {
                if (powerups[i].tipo == 0) // Mas bombas
                {
                    if (jugador1->max_bombas < 10)
                        jugador1->max_bombas++;
                }
                else if (powerups[i].tipo == 1) // Mas rango
                {
                    if (jugador1->rango_bomba < 10)
                    {
                        jugador1->rango_bomba++;
                        jugador1->rango_explosion++;
                    }
                }
                else if (powerups[i].tipo == 2) // Vida
                {
                    if (jugador1->vidas < 5)
                        jugador1->vidas++;
                }
                else if (powerups[i].tipo == 3) // Llave
                {
                    jugador1->tiene_llave = 1;
                    *puerta_activada = 1;
                }

                powerups[i].visible = 0;
            }
        }
    }

    // Jugador 2 (si existe)
    if (jugador2 != NULL)
    {
        for (i = 0; i < *num_powerups; i++)
        {
            if (powerups[i].visible == 1 &&
                powerups[i].x == jugador2->x &&
                powerups[i].y == jugador2->y)
            {
                if (powerups[i].tipo == 0) // Mas bombas
                {
                    if (jugador2->max_bombas < 10)
                        jugador2->max_bombas++;
                }
                else if (powerups[i].tipo == 1) // Mas rango
                {
                    if (jugador2->rango_bomba < 10)
                    {
                        jugador2->rango_bomba++;
                        jugador2->rango_explosion++;
                    }
                }
                else if (powerups[i].tipo == 2) // Vida
                {
                    if (jugador2->vidas < 5)
                        jugador2->vidas++;
                }
                else if (powerups[i].tipo == 3) // Llave
                {
                    jugador2->tiene_llave = 1;
                    *puerta_activada = 1;
                }

                powerups[i].visible = 0;
            }
        }
    }
}



void inicializar_sistema()
{
    al_init();
    al_install_keyboard();
    al_init_image_addon();
    al_init_font_addon();
    al_init_ttf_addon();
    al_init_primitives_addon();

    pantalla = al_create_display(1280, 720);
    cola_eventos = al_create_event_queue();
    timer = al_create_timer(1.0 / 60);

    mascara_vision = al_create_bitmap(720, 720);
    al_set_target_bitmap(mascara_vision);
    al_clear_to_color(al_map_rgba(0, 0, 0, 0));
    al_set_target_backbuffer(pantalla);

    fuente = al_load_ttf_font("bm.ttf", 32, 0);

    al_register_event_source(cola_eventos, al_get_keyboard_event_source());
    al_register_event_source(cola_eventos, al_get_display_event_source(pantalla));
    al_register_event_source(cola_eventos, al_get_timer_event_source(timer));
}

void iniciar_sesion_usuario(usuario *datos, int mapas[])
{
    ingresar_usuario(datos);
    cargar_progreso(mapas, *datos);
}

void iniciar_partida_con_archivo(char *nombre_archivo,
                                 Jugador *jugador1, Jugador *jugador2,
                                 Powerup powerups[], int *num_powerups,
                                 int *num_enemigos, int *jefe_activo,
                                 int *puerta_activada)
{
    // Posiciones iniciales
    jugador1->x = 1;
    jugador1->y = 1;
    jugador1->direccion = 1;

    if (jugador2 != NULL) {
        jugador2->x = ANCHO_TILES - 2;
        jugador2->y = ALTO_TILES - 2;
        jugador2->direccion = 1;
    }

    // Sprites jugador 1
    jugador1->quieto[0] = jugador_arriba;
    jugador1->quieto[1] = jugador_abajo;
    jugador1->quieto[2] = jugador_izquierda;
    jugador1->quieto[3] = jugador_derecha;

    jugador1->sprites[0][0] = jugador_arriba1;
    jugador1->sprites[0][1] = jugador_arriba2;
    jugador1->sprites[1][0] = jugador_abajo1;
    jugador1->sprites[1][1] = jugador_abajo2;
    jugador1->sprites[2][0] = jugador_izquierda1;
    jugador1->sprites[2][1] = jugador_izquierda2;
    jugador1->sprites[3][0] = jugador_derecha1;
    jugador1->sprites[3][1] = jugador_derecha2;

    // Sprites jugador 2 (usa mismos sprites que jugador1 para evitar punteros vacios)
    if (jugador2 != NULL) {
        for (int d = 0; d < 4; d++) {
            jugador2->quieto[d] = jugador1->quieto[d];
            jugador2->sprites[d][0] = jugador1->sprites[d][0];
            jugador2->sprites[d][1] = jugador1->sprites[d][1];
        }
    }

    // Resetear estados
    resetear_estado_jugador(jugador1);
    if (jugador2 != NULL) {
        resetear_estado_jugador(jugador2);
    }

    // Reset global de partida
    *num_enemigos = 0;
    *jefe_activo = 0;
    *puerta_activada = 0;

    // Cargar mapa y enemigos
    cargar_mapa_txt(nombre_archivo, powerups, num_powerups, num_enemigos, jefe_activo, jugador1, jugador2);

    // Asignar sprites a enemigos
    asignar_sprites_enemigos(*num_enemigos);
}



void resetear_estado_jugador(Jugador *jugador)
{
    if (jugador == NULL) return; // Seguridad para modo historia cuando no hay jugador 2

    // Estado general
    jugador->tiempo_invulnerable = 0;
    jugador->tiempo_ultimo_danio = 0;
    jugador->esta_moviendose = 0;
    jugador->frame = 0;
    jugador->tiempo_animacion = 0;
    jugador->animando = 0;

    // Atributos iniciales
    jugador->max_bombas = 1;
    jugador->rango_explosion = 1;
    jugador->vidas = 1;
    jugador->puntaje = 0;

    // Limpieza de bombas
    for (int i = 0; i < MAX_BOMBAS; i++) {
        jugador->bombas[i].activa = 0;
        jugador->bombas[i].x = 0;
        jugador->bombas[i].y = 0;
        jugador->bombas[i].tiempo_colocada = 0;
    }

    // Limpieza de explosiones
    for (int i = 0; i < MAX_EXPLOSIONES; i++) {
        jugador->explosiones[i].activa = 0;
        jugador->explosiones[i].x = 0;
        jugador->explosiones[i].y = 0;
        jugador->explosiones[i].tiempo_inicio = 0;
    }
}


void preparar_powerups(Powerup powerups[], int num_powerups) //para hacer la llave invisible, se podria agregar los powerups debajo de las rocas aqui mismo
{
    for (int i = 0; i < num_powerups; i++)
    {
        if (powerups[i].tipo == 3) // llave
        {
            powerups[i].visible = 0;
        }
    }
}

void reiniciar_tiempos(Jugador *jugador, double *tiempo_ingame, double *tiempo_inicio_sesion, double *tiempo_acumulado)
{
    *tiempo_ingame = al_get_time();
    *tiempo_inicio_sesion = al_get_time();
    *tiempo_acumulado = 0;

    jugador->tiempo_inicio_mapa = al_get_time();
    jugador->tiempo_total = 0;
}

int contar_enemigos_vivos(int num_enemigos)
{
    for (int i = 0; i < num_enemigos; i++)
    {
        if (enemigos[i].vidas > 0)
        {
            return 1;
        }
    }

    return 0;
}

int jefe_sigue_vivo(int num_enemigos)
{
    for (int i = 0; i < num_enemigos; i++)
    {
        if (enemigos[i].tipo == 3 && enemigos[i].vidas > 0)
        {
            return 1;
        }
    }

    return 0;
}

void activar_llave_si_ganaste(Powerup powerups[], int num_powerups, int *puerta_activada)
{
    if (*puerta_activada == 0)
    {
        for (int i = 0; i < num_powerups; i++)
        {
            if (powerups[i].tipo == 3 && powerups[i].visible == 0)
            {
                powerups[i].visible = 1;
                break;
            }
        }
    }
}

void dibujar_HUD(Jugador *jugador1, Jugador *jugador2, usuario *datos_usuario, double tiempo_total)
{
    int pantalla_ancho = ANCHO_TILES * TAM_TILE;
    int pantalla_alto  = ALTO_TILES  * TAM_TILE;

    int minutos = (int)(tiempo_total / 60);
    double segundos_con_decimales = tiempo_total - (minutos * 60);

    // Timer centrado arriba
    al_draw_textf(fuente, al_map_rgb(255, 255, 0), pantalla_ancho / 2, 10, ALLEGRO_ALIGN_CENTER,
                  "Tiempo: %02d:%05.2f", minutos, segundos_con_decimales);

    if (jugador2 == NULL)  // Modo historia
    {
        // HUD modo historia (jugador 1 arriba a la derecha)
        al_draw_textf(fuente, al_map_rgb(255, 255, 255), pantalla_ancho + 500, 50, ALLEGRO_ALIGN_RIGHT, "HUD");
        al_draw_textf(fuente, al_map_rgb(255, 255, 255), pantalla_ancho + 500, 100, ALLEGRO_ALIGN_RIGHT, "Vidas: %d", jugador1->vidas);
        al_draw_textf(fuente, al_map_rgb(255, 255, 255), pantalla_ancho + 500, 150, ALLEGRO_ALIGN_RIGHT, "Bombas: %d", jugador1->max_bombas);
        al_draw_textf(fuente, al_map_rgb(255, 255, 255), pantalla_ancho + 500, 200, ALLEGRO_ALIGN_RIGHT, "Rango: %d", jugador1->rango_explosion);
        al_draw_textf(fuente, al_map_rgb(255, 255, 255), pantalla_ancho + 500, 250, ALLEGRO_ALIGN_RIGHT, "Puntaje: %d", jugador1->puntaje);
    }
    else
    {
        // HUD Jugador 1 (arriba a la derecha)
        al_draw_textf(fuente, al_map_rgb(200, 255, 200), pantalla_ancho + 500, 50, ALLEGRO_ALIGN_RIGHT, "Jugador 1");
        al_draw_textf(fuente, al_map_rgb(255, 255, 255), pantalla_ancho + 500, 80,  ALLEGRO_ALIGN_RIGHT, "Vidas: %d", jugador1->vidas);
        al_draw_textf(fuente, al_map_rgb(255, 255, 255), pantalla_ancho + 500, 110, ALLEGRO_ALIGN_RIGHT, "Bombas: %d", jugador1->max_bombas);
        al_draw_textf(fuente, al_map_rgb(255, 255, 255), pantalla_ancho + 500, 140, ALLEGRO_ALIGN_RIGHT, "Rango: %d", jugador1->rango_explosion);

        // HUD Jugador 2 (abajo a la derecha)
        al_draw_textf(fuente, al_map_rgb(255, 200, 200), pantalla_ancho + 500, pantalla_alto - 150, ALLEGRO_ALIGN_RIGHT, "Jugador 2");
        al_draw_textf(fuente, al_map_rgb(255, 255, 255), pantalla_ancho + 500, pantalla_alto - 120, ALLEGRO_ALIGN_RIGHT, "Vidas: %d", jugador2->vidas);
        al_draw_textf(fuente, al_map_rgb(255, 255, 255), pantalla_ancho + 500, pantalla_alto - 90,  ALLEGRO_ALIGN_RIGHT, "Bombas: %d", jugador2->max_bombas);
        al_draw_textf(fuente, al_map_rgb(255, 255, 255), pantalla_ancho + 500, pantalla_alto - 60,  ALLEGRO_ALIGN_RIGHT, "Rango: %d", jugador2->rango_explosion);
    }
}

void dibujar_enemigos(Jugador *jugador1, Jugador *jugador2, int num_enemigos, double tiempo_actual)
{
    float dx, dy, distancia;
    int px, py;
    int i;

    for (i = 0; i < num_enemigos; i++)
    {
        if (enemigos[i].vidas > 0 || (tiempo_actual - enemigos[i].tiempo_muerte) < 1.0)
        {
            px = enemigos[i].x * TAM_TILE;
            py = enemigos[i].y * TAM_TILE;

            dx = (px + TAM_TILE / 2) - (jugador1->x * TAM_TILE + TAM_TILE / 2);
            dy = (py + TAM_TILE / 2) - (jugador1->y * TAM_TILE + TAM_TILE / 2);
            distancia = sqrt(dx * dx + dy * dy);

            /* Si no hay jugador2, se pasa NULL a la funcion de vision */
            if (!modo_loco_activado || en_rango_de_vision(enemigos[i].x, enemigos[i].y, jugador1))
            {
                ALLEGRO_BITMAP *sprite_a_dibujar = NULL;

                if (enemigos[i].vidas <= 0)
                {
                    sprite_a_dibujar = enemigos[i].sprite_dolor;
                }
                else if (enemigos[i].sprites[0] && enemigos[i].sprites[1])
                {
                    if (tiempo_actual - enemigos[i].tiempo_animacion > 0.2)
                    {
                        enemigos[i].frame = (enemigos[i].frame + 1) % 2;
                        enemigos[i].tiempo_animacion = tiempo_actual;
                    }
                    sprite_a_dibujar = enemigos[i].sprites[enemigos[i].frame];
                }
                else
                {
                    sprite_a_dibujar = enemigos[i].sprite;
                }

                if (sprite_a_dibujar != NULL)
                {
                    al_draw_bitmap(sprite_a_dibujar, px, py, 0);
                }
            }
        }
    }
}



void dibujar_mascara_vision(Jugador *jugador)
{
    int px, py, ex, ey;

    al_set_target_bitmap(mascara_vision);
    al_clear_to_color(al_map_rgba(0, 0, 0, 150));

    al_set_blender(ALLEGRO_ADD, ALLEGRO_ZERO, ALLEGRO_INVERSE_ALPHA);

    px = jugador->x * TAM_TILE + TAM_TILE / 2;
    py = jugador->y * TAM_TILE + TAM_TILE / 2;

    al_draw_filled_circle(px, py, 100, al_map_rgba(0, 0, 0, 150));

    for (int i = 0; i < MAX_EXPLOSIONES; i++)
    {
        if (jugador->explosiones[i].activa)
        {
            ex = jugador->explosiones[i].x * TAM_TILE + TAM_TILE / 2;
            ey = jugador->explosiones[i].y * TAM_TILE + TAM_TILE / 2;
            al_draw_filled_circle(ex, ey, 100, al_map_rgba(0, 0, 0, 150));
        }
    }

    al_set_target_backbuffer(pantalla);

    al_set_blender(ALLEGRO_ADD, ALLEGRO_ONE, ALLEGRO_INVERSE_ALPHA);
    al_draw_bitmap(mascara_vision, 0, 0, 0);

    al_set_blender(ALLEGRO_ADD, ALLEGRO_ALPHA, ALLEGRO_INVERSE_ALPHA);
}

void manejar_derrota(Jugador *jugador, int *jugando, double tiempo_actual)
{
    if (jugador->vidas <= 0 && (tiempo_actual - jugador->tiempo_muerte) >= 1.0)
    {
        al_rest(1.0);
        *jugando = 0;
    }
}

void manejar_victoria(Jugador *jugador, int *jugando, int mapa_seleccionado, int mapas_desbloqueados[], usuario *datos_usuario, Powerup powerups[], int num_powerups)
{
    char nombre_archivo_ranking[64];
    RegistroRanking ranking[MAX_REGISTROS];
    RegistroRanking nuevo_registro;
    int total_registros;
    float tiempo_total = al_get_time() - jugador->tiempo_inicio_mapa;

    al_draw_bitmap(win_map, 0, 0, 0);
    al_flip_display();
    al_rest(2.0);

    // Desbloquear siguiente mapa si aplica
    if (mapa_seleccionado + 1 < 10 && mapas_desbloqueados[mapa_seleccionado + 1] == 0)
    {
        mapas_desbloqueados[mapa_seleccionado + 1] = 1;
    }

    // Guardar progreso
    guardar_progreso(mapas_desbloqueados, *datos_usuario);

    // Actualizar puntaje del usuario con el real del jugador
    datos_usuario->puntaje = jugador->puntaje;

    // Preparar registro para ranking
    sprintf(nombre_archivo_ranking, "ranking/ranking_mapa%d.txt", mapa_seleccionado + 1);
    strcpy(nuevo_registro.nombre, datos_usuario->nombre);
    nuevo_registro.puntaje = datos_usuario->puntaje;
    nuevo_registro.tiempo = tiempo_total;

    // Leer, insertar y guardar ranking
    leer_ranking(nombre_archivo_ranking, ranking, &total_registros);
    insertar_y_ordenar(ranking, &total_registros, nuevo_registro);
    guardar_ranking(nombre_archivo_ranking, ranking, total_registros);

    *jugando = 0;
}


void procesar_evento_teclado(ALLEGRO_EVENT ev, Jugador *jugador1, Jugador *jugador2,
                              int *jugando, int *op, int *opcion,
                              int mapa_seleccionado, int mapas_desbloqueados[],
                              Powerup powerups[], int num_powerups,
                              int *puerta_activada, usuario *datos_usuario)
{
    int nx, ny;
    int bombas_activas;
    int es_movimiento;
    int i;
    int sin_bombas_otro;

    // ============================
    // Pausa del juego
    // ============================
    if (ev.keyboard.keycode == ALLEGRO_KEY_ESCAPE)
    {
        al_stop_timer(timer);

        *op = menu_pausa();

        al_start_timer(timer);

        if (*op == 1)
        {
            *jugando = 0;
        }
        return;
    }

    // ============================
    // Movimiento y bombas Jugador 1 (flechas + SPACE)
    // ============================
    if (jugador1 && jugador1->vidas > 0)
    {
        nx = jugador1->x;
        ny = jugador1->y;
        es_movimiento = 0;

        if (ev.keyboard.keycode == ALLEGRO_KEY_UP)
        {
            ny--;
            jugador1->direccion = 0;
            es_movimiento = 1;
        }
        else if (ev.keyboard.keycode == ALLEGRO_KEY_DOWN)
        {
            ny++;
            jugador1->direccion = 1;
            es_movimiento = 1;
        }
        else if (ev.keyboard.keycode == ALLEGRO_KEY_LEFT)
        {
            nx--;
            jugador1->direccion = 2;
            es_movimiento = 1;
        }
        else if (ev.keyboard.keycode == ALLEGRO_KEY_RIGHT)
        {
            nx++;
            jugador1->direccion = 3;
            es_movimiento = 1;
        }

        if (es_movimiento)
        {
            jugador1->animando = 1;
            jugador1->tiempo_animacion = al_get_time();
            jugador1->frame = 0;
        }

        if (ev.keyboard.keycode == ALLEGRO_KEY_SPACE)
        {
            bombas_activas = 0;
            for (i = 0; i < MAX_BOMBAS; i++)
            {
                if (jugador1->bombas[i].activa)
                    bombas_activas++;
            }

            if (bombas_activas < jugador1->max_bombas)
            {
                for (i = 0; i < MAX_BOMBAS; i++)
                {
                    if (!jugador1->bombas[i].activa)
                    {
                        jugador1->bombas[i].x = jugador1->x;
                        jugador1->bombas[i].y = jugador1->y;
                        jugador1->bombas[i].activa = 1;
                        jugador1->bombas[i].tiempo_colocada = al_get_time();
                        break;
                    }
                }
            }
        }

        if (nx >= 0 && nx < ANCHO_TILES && ny >= 0 && ny < ALTO_TILES)
        {
            sin_bombas_otro = (jugador2 == NULL) || !hay_bomba_en(jugador2, nx, ny);
            if ((mapa[ny][nx] == '0' || mapa[ny][nx] == 'H') &&
                !hay_bomba_en(jugador1, nx, ny) && sin_bombas_otro)
            {
                jugador1->x = nx;
                jugador1->y = ny;
            }
        }

        if (mapa[jugador1->y][jugador1->x] == 'H' && *puerta_activada == 1)
        {
            manejar_victoria(jugador1, jugando, mapa_seleccionado, mapas_desbloqueados,
                             datos_usuario, powerups, num_powerups);
        }
    }

    // ============================
    // Movimiento y bombas Jugador 2 (WASD + E) - Solo en modo 1vs1
    // ============================
    if (jugador2 && jugador2->vidas > 0)
    {
        nx = jugador2->x;
        ny = jugador2->y;
        es_movimiento = 0;

        if (ev.keyboard.keycode == ALLEGRO_KEY_W)
        {
            ny--;
            jugador2->direccion = 0;
            es_movimiento = 1;
        }
        else if (ev.keyboard.keycode == ALLEGRO_KEY_S)
        {
            ny++;
            jugador2->direccion = 1;
            es_movimiento = 1;
        }
        else if (ev.keyboard.keycode == ALLEGRO_KEY_A)
        {
            nx--;
            jugador2->direccion = 2;
            es_movimiento = 1;
        }
        else if (ev.keyboard.keycode == ALLEGRO_KEY_D)
        {
            nx++;
            jugador2->direccion = 3;
            es_movimiento = 1;
        }

        if (es_movimiento)
        {
            jugador2->animando = 1;
            jugador2->tiempo_animacion = al_get_time();
            jugador2->frame = 0;
        }

        if (ev.keyboard.keycode == ALLEGRO_KEY_E)
        {
            bombas_activas = 0;
            for (i = 0; i < MAX_BOMBAS; i++)
            {
                if (jugador2->bombas[i].activa)
                    bombas_activas++;
            }

            if (bombas_activas < jugador2->max_bombas)
            {
                for (i = 0; i < MAX_BOMBAS; i++)
                {
                    if (!jugador2->bombas[i].activa)
                    {
                        jugador2->bombas[i].x = jugador2->x;
                        jugador2->bombas[i].y = jugador2->y;
                        jugador2->bombas[i].activa = 1;
                        jugador2->bombas[i].tiempo_colocada = al_get_time();
                        break;
                    }
                }
            }
        }

        if (nx >= 0 && nx < ANCHO_TILES && ny >= 0 && ny < ALTO_TILES)
        {
            if ((mapa[ny][nx] == '0' || mapa[ny][nx] == 'H') &&
                !hay_bomba_en(jugador2, nx, ny) &&
                !hay_bomba_en(jugador1, nx, ny))
            {
                jugador2->x = nx;
                jugador2->y = ny;
            }
        }

        if (mapa[jugador2->y][jugador2->x] == 'H' && *puerta_activada == 1)
        {
            manejar_victoria(jugador2, jugando, mapa_seleccionado, mapas_desbloqueados,
                             datos_usuario, powerups, num_powerups);
        }
    }
}



void actualizar_bombas(Jugador *jugador1, Jugador *jugador2, double tiempo_actual)
{
    int px, py;
    double t;
    int i;

    // Bombas jugador 1
    if (jugador1 != NULL)
    {
        for (i = 0; i < MAX_BOMBAS; i++)
        {
            if (jugador1->bombas[i].activa)
            {
                t = tiempo_actual - jugador1->bombas[i].tiempo_colocada;
                px = jugador1->bombas[i].x * TAM_TILE;
                py = jugador1->bombas[i].y * TAM_TILE;

                if (t < 0.8)
                {
                    al_draw_bitmap(bomba1_img, px, py, 0);
                }
                else if (t < 1.6)
                {
                    al_draw_bitmap(bomba2_img, px, py, 0);
                }
                else if (t < 2.0)
                {
                    al_draw_bitmap(bomba3_img, px, py, 0);
                }
                else
                {
                    generar_explosiones_cruz(jugador1, jugador1->bombas[i].x, jugador1->bombas[i].y, tiempo_actual);
                    jugador1->bombas[i].activa = 0;
                }
            }
        }
    }

    // Bombas jugador 2
    if (jugador2 != NULL)
    {
        for (i = 0; i < MAX_BOMBAS; i++)
        {
            if (jugador2->bombas[i].activa)
            {
                t = tiempo_actual - jugador2->bombas[i].tiempo_colocada;
                px = jugador2->bombas[i].x * TAM_TILE;
                py = jugador2->bombas[i].y * TAM_TILE;

                if (t < 0.8)
                {
                    al_draw_bitmap(bomba1_img, px, py, 0);
                }
                else if (t < 1.6)
                {
                    al_draw_bitmap(bomba2_img, px, py, 0);
                }
                else if (t < 2.0)
                {
                    al_draw_bitmap(bomba3_img, px, py, 0);
                }
                else
                {
                    generar_explosiones_cruz(jugador2, jugador2->bombas[i].x, jugador2->bombas[i].y, tiempo_actual);
                    jugador2->bombas[i].activa = 0;
                }
            }
        }
    }
}



void generar_explosiones_cruz(Jugador *jugador, int bx, int by, double tiempo_actual)
{
    int dx;
    int dy;
    int d;
    int i;
    int e;
    int direcciones[4][2];

    direcciones[0][0] = 1;  direcciones[0][1] = 0;   // Derecha
    direcciones[1][0] = -1; direcciones[1][1] = 0;   // Izquierda
    direcciones[2][0] = 0;  direcciones[2][1] = 1;   // Abajo
    direcciones[3][0] = 0;  direcciones[3][1] = -1;  // Arriba

    for (e = 0; e < MAX_EXPLOSIONES; e++)
    {
        if (jugador->explosiones[e].activa == 0)
        {
            jugador->explosiones[e].x = bx;
            jugador->explosiones[e].y = by;
            jugador->explosiones[e].tiempo_inicio = tiempo_actual;
            jugador->explosiones[e].activa = 1;
            break;
        }
    }

    for (d = 0; d < 4; d++)
    {
        for (i = 1; i <= jugador->rango_explosion; i++)
        {
            dx = bx + direcciones[d][0] * i;
            dy = by + direcciones[d][1] * i;

            if (dx < 0 || dx >= ANCHO_TILES || dy < 0 || dy >= ALTO_TILES)
            {
                break;
            }

            if (mapa[dy][dx] == 'M')
            {
                break;
            }

            for (e = 0; e < MAX_EXPLOSIONES; e++)
            {
                if (jugador->explosiones[e].activa == 0)
                {
                    jugador->explosiones[e].x = dx;
                    jugador->explosiones[e].y = dy;
                    jugador->explosiones[e].tiempo_inicio = tiempo_actual + i * 0.2;
                    jugador->explosiones[e].activa = 1;
                    break;
                }
            }

            if (mapa[dy][dx] == 'R')
            {
                break;
            }
        }
    }
}


void romper_roca_y_revelar_powerup(int ex, int ey, Powerup powerups[], int num_powerups, usuario *datos_usuario, Jugador *jugador)
{
    if (mapa[ey][ex] == 'R')
    {
        mapa[ey][ex] = '0';

        for (int p = 0; p < num_powerups; p++)
        {
            if (powerups[p].x == ex && powerups[p].y == ey)
            {
                powerups[p].visible = 1;
                jugador->puntaje += 10;
                break;
            }
        }
    }
}

void dibujar_explosiones(Jugador *jugador1, Jugador *jugador2, Powerup powerups[], int num_powerups, double tiempo_actual, usuario *datos_usuario)
{
    int i, px, py, dx, dy, ex, ey, p, j;
    float t, distancia;

    // ===== Explosiones jugador 1 =====
    if (jugador1 != NULL)
    {
        for (i = 0; i < MAX_EXPLOSIONES; i++)
        {
            if (jugador1->explosiones[i].activa)
            {
                t = tiempo_actual - jugador1->explosiones[i].tiempo_inicio;

                if (t >= 0 && t < 0.4)
                {
                    px = jugador1->explosiones[i].x * TAM_TILE;
                    py = jugador1->explosiones[i].y * TAM_TILE;
                    dx = (px + TAM_TILE / 2) - (jugador1->x * TAM_TILE + TAM_TILE / 2);
                    dy = (py + TAM_TILE / 2) - (jugador1->y * TAM_TILE + TAM_TILE / 2);
                    distancia = sqrt(dx * dx + dy * dy);

                    if (!modo_loco_activado || en_rango_de_vision(jugador1->explosiones[i].x, jugador1->explosiones[i].y, jugador1))
                    {
                        al_draw_bitmap(explosion_img, px, py, 0);
                    }

                    ex = jugador1->explosiones[i].x;
                    ey = jugador1->explosiones[i].y;

                    if (mapa[ey][ex] == 'R')
                    {
                        mapa[ey][ex] = '0';
                        for (p = 0; p < num_powerups; p++)
                        {
                            if (powerups[p].x == ex && powerups[p].y == ey)
                            {
                                powerups[p].visible = 1;
                                jugador1->puntaje += 10;
                                break;
                            }
                        }
                    }

                    // Danho a jugador 1
                    if (jugador1->vidas > 0 &&
                        jugador1->x == ex &&
                        jugador1->y == ey &&
                        tiempo_actual >= jugador1->tiempo_invulnerable)
                    {
                        jugador1->vidas--;
                        jugador1->tiempo_invulnerable = tiempo_actual + 1.0;
                        if (jugador1->vidas <= 0)
                        {
                            jugador1->tiempo_muerte = tiempo_actual;
                        }
                    }

                    // Danho a jugador 2 si existe
                    if (jugador2 != NULL &&
                        jugador2->vidas > 0 &&
                        jugador2->x == ex &&
                        jugador2->y == ey &&
                        tiempo_actual >= jugador2->tiempo_invulnerable)
                    {
                        jugador2->vidas--;
                        jugador2->tiempo_invulnerable = tiempo_actual + 1.0;
                        if (jugador2->vidas <= 0)
                        {
                            jugador2->tiempo_muerte = tiempo_actual;
                        }
                    }

                    // Danho a enemigos
                    for (j = 0; j < MAX_ENEMIGOS; j++)
                    {
                        if (enemigos[j].vidas > 0 &&
                            enemigos[j].x == ex &&
                            enemigos[j].y == ey)
                        {
                            enemigos[j].vidas--;
                            if (enemigos[j].vidas <= 0)
                            {
                                enemigos[j].sprite = enemigo_muerto_img;
                                enemigos[j].tiempo_muerte = tiempo_actual;
                                jugador1->puntaje += 50;
                            }
                        }
                    }

                    // Danho a jefe
                    for (j = 0; j < MAX_ENEMIGOS; j++)
                    {
                        if (enemigos[j].tipo == 3 &&
                            enemigos[j].vidas > 0 &&
                            enemigos[j].x == ex &&
                            enemigos[j].y == ey)
                        {
                            enemigos[j].vidas--;
                            if (enemigos[j].vidas <= 0)
                            {
                                enemigos[j].sprite = enemigojefe_muerto_img;
                                enemigos[j].tiempo_muerte = tiempo_actual;
                                jugador1->puntaje += 100;
                            }
                            break;
                        }
                    }
                }
                else if (t >= 0.4)
                {
                    jugador1->explosiones[i].activa = 0;
                }
            }
        }
    }

    // ===== Explosiones jugador 2 =====
    if (jugador2 != NULL)
    {
        for (i = 0; i < MAX_EXPLOSIONES; i++)
        {
            if (jugador2->explosiones[i].activa)
            {
                t = tiempo_actual - jugador2->explosiones[i].tiempo_inicio;

                if (t >= 0 && t < 0.4)
                {
                    px = jugador2->explosiones[i].x * TAM_TILE;
                    py = jugador2->explosiones[i].y * TAM_TILE;
                    dx = (px + TAM_TILE / 2) - (jugador2->x * TAM_TILE + TAM_TILE / 2);
                    dy = (py + TAM_TILE / 2) - (jugador2->y * TAM_TILE + TAM_TILE / 2);
                    distancia = sqrt(dx * dx + dy * dy);

                    if (!modo_loco_activado || en_rango_de_vision(jugador2->explosiones[i].x, jugador2->explosiones[i].y, jugador1))
                    {
                        al_draw_bitmap(explosion_img, px, py, 0);
                    }

                    ex = jugador2->explosiones[i].x;
                    ey = jugador2->explosiones[i].y;

                    if (mapa[ey][ex] == 'R')
                    {
                        mapa[ey][ex] = '0';
                        for (p = 0; p < num_powerups; p++)
                        {
                            if (powerups[p].x == ex && powerups[p].y == ey)
                            {
                                powerups[p].visible = 1;
                                jugador2->puntaje += 10;
                                break;
                            }
                        }
                    }

                    // Danho a jugador 1 si existe
                    if (jugador1 != NULL &&
                        jugador1->vidas > 0 &&
                        jugador1->x == ex &&
                        jugador1->y == ey &&
                        tiempo_actual >= jugador1->tiempo_invulnerable)
                    {
                        jugador1->vidas--;
                        jugador1->tiempo_invulnerable = tiempo_actual + 1.0;
                        if (jugador1->vidas <= 0)
                        {
                            jugador1->tiempo_muerte = tiempo_actual;
                        }
                    }

                    // Danho a jugador 2
                    if (jugador2->vidas > 0 &&
                        jugador2->x == ex &&
                        jugador2->y == ey &&
                        tiempo_actual >= jugador2->tiempo_invulnerable)
                    {
                        jugador2->vidas--;
                        jugador2->tiempo_invulnerable = tiempo_actual + 1.0;
                        if (jugador2->vidas <= 0)
                        {
                            jugador2->tiempo_muerte = tiempo_actual;
                        }
                    }

                    // Danho a enemigos
                    for (j = 0; j < MAX_ENEMIGOS; j++)
                    {
                        if (enemigos[j].vidas > 0 &&
                            enemigos[j].x == ex &&
                            enemigos[j].y == ey)
                        {
                            enemigos[j].vidas--;
                            if (enemigos[j].vidas <= 0)
                            {
                                enemigos[j].sprite = enemigo_muerto_img;
                                enemigos[j].tiempo_muerte = tiempo_actual;
                                jugador2->puntaje += 50;
                            }
                        }
                    }

                    // Danho a jefe
                    for (j = 0; j < MAX_ENEMIGOS; j++)
                    {
                        if (enemigos[j].tipo == 3 &&
                            enemigos[j].vidas > 0 &&
                            enemigos[j].x == ex &&
                            enemigos[j].y == ey)
                        {
                            enemigos[j].vidas--;
                            if (enemigos[j].vidas <= 0)
                            {
                                enemigos[j].sprite = enemigojefe_muerto_img;
                                enemigos[j].tiempo_muerte = tiempo_actual;
                                jugador2->puntaje += 100;
                            }
                            break;
                        }
                    }
                }
                else if (t >= 0.4)
                {
                    jugador2->explosiones[i].activa = 0;
                }
            }
        }
    }
}



void reiniciar_ranking_si_nuevo_juego(char nombre_usuario[])
{
    RegistroRanking ranking[MAX_REGISTROS];
    int total_registros;
    char nombre_archivo_ranking[64];

    for (int m = 1; m <= 10; m++)
    {
        sprintf(nombre_archivo_ranking, "ranking/ranking_mapa%d.txt", m);
        leer_ranking(nombre_archivo_ranking, ranking, &total_registros);

        for (int i = 0; i < total_registros; i++)
        {
            if (strcmp(ranking[i].nombre, nombre_usuario) == 0)
            {
                for (int j = i; j < total_registros - 1; j++)
                {
                    ranking[j] = ranking[j + 1];
                }

                total_registros--;
                break;
            }
        }

        guardar_ranking(nombre_archivo_ranking, ranking, total_registros);
    }
}

void asignar_sprites_enemigos(int num_enemigos)
{
    for (int i = 0; i < MAX_ENEMIGOS; i++)
    {
        if (enemigos[i].tipo == 0)
        {
            enemigos[i].sprites[0] = enemigo_1;
            enemigos[i].sprites[1] = enemigo_2;
            enemigos[i].sprite = enemigos[i].sprites[0];
            enemigos[i].sprite_dolor = enemigo_muerto_img;
        }
        else if (enemigos[i].tipo == 1)
        {
            enemigos[i].sprites[0] = enemigo2_1;
            enemigos[i].sprites[1] = enemigo2_2;
            enemigos[i].sprite = enemigos[i].sprites[0];
            enemigos[i].sprite_dolor = enemigo_muerto_img;
        }
        else if (enemigos[i].tipo == 3) // jefe
        {
            enemigos[i].sprites[0] = enemigojefe_1;
            enemigos[i].sprites[1] = enemigojefe_2;
            enemigos[i].sprite = enemigos[i].sprites[0];
            enemigos[i].sprite_dolor = enemigo_muerto_img;
        }
    }
}

ALLEGRO_BITMAP *cargar_bitmap(char *ruta)
{
    ALLEGRO_BITMAP *bmp = al_load_bitmap(ruta);
    if (bmp == NULL)
    {
        printf("Error cargando %s\n", ruta);
        exit(1);
    }
    return bmp;
}

int menu_lobby_principal()
{
    int seleccion = 0;
    while (1)
    {
        al_clear_to_color(al_map_rgb(0, 0, 0));
        al_draw_text(fuente, al_map_rgb(255, 255, 255), 640, 300, ALLEGRO_ALIGN_CENTER, "MODO HISTORIA");
        al_draw_text(fuente, al_map_rgb(255, 255, 255), 640, 400, ALLEGRO_ALIGN_CENTER, "MODO PLAYER VS PLAYER");

        // Resalta la opcion seleccionada
        if (seleccion == 0)
            al_draw_rectangle(540, 290, 740, 340, al_map_rgb(255, 0, 0), 4);
        else
            al_draw_rectangle(540, 390, 740, 440, al_map_rgb(255, 0, 0), 4);

        al_flip_display();

        ALLEGRO_EVENT ev;
        al_wait_for_event(cola_eventos, &ev);

        if (ev.type == ALLEGRO_EVENT_KEY_DOWN)
        {
            if (ev.keyboard.keycode == ALLEGRO_KEY_UP && seleccion > 0)
                seleccion--;
            if (ev.keyboard.keycode == ALLEGRO_KEY_DOWN && seleccion < 1)
                seleccion++;
            if (ev.keyboard.keycode == ALLEGRO_KEY_ENTER)
                return seleccion; // 0 = historia, 1 = pvp
        }
    }
}

// Menu para ingresar usuarios en modo PvP
int menu_ingresar_usuarios_pvp(usuario *usuario1, usuario *usuario2)
{
    int etapa = 0;

    while (etapa < 2)
    {
        al_clear_to_color(al_map_rgb(0, 0, 0));

        if (etapa == 0)
        {
            al_draw_text(fuente, al_map_rgb(255, 255, 255),
                         640, 200, ALLEGRO_ALIGN_CENTER,
                         "Jugador 1: Ingrese usuario y contrasenha");
        }
        else
        {
            al_draw_text(fuente, al_map_rgb(255, 255, 255),
                         640, 200, ALLEGRO_ALIGN_CENTER,
                         "Jugador 2: Ingrese usuario y contrasenha");
        }

        al_flip_display();

        // Reutilizamos la funcion existente para pedir datos
        if (etapa == 0)
        {
            ingresar_usuario(usuario1);
        }
        else
        {
            ingresar_usuario(usuario2);
        }

        etapa++;
    }

    return 1; // ambos jugadores ingresados correctamente
}


// Menu PvP despues de ingresar usuarios
int menu_pvp_opciones()
{
    int seleccion = 0;
    while (1)
    {
        al_clear_to_color(al_map_rgb(0, 0, 0));
        al_draw_text(fuente, al_map_rgb(255, 255, 255), 640, 300, ALLEGRO_ALIGN_CENTER, "JUGAR MAPAS ACTUALES");
        al_draw_text(fuente, al_map_rgb(255, 255, 255), 640, 400, ALLEGRO_ALIGN_CENTER, "JUGAR MAPAS ONLINE");

        if (seleccion == 0)
            al_draw_rectangle(540, 290, 740, 340, al_map_rgb(255, 0, 0), 4);
        else
            al_draw_rectangle(540, 390, 740, 440, al_map_rgb(255, 0, 0), 4);

        al_flip_display();

        ALLEGRO_EVENT ev;
        al_wait_for_event(cola_eventos, &ev);

        if (ev.type == ALLEGRO_EVENT_KEY_DOWN)
        {
            if (ev.keyboard.keycode == ALLEGRO_KEY_UP && seleccion > 0)
                seleccion--;
            if (ev.keyboard.keycode == ALLEGRO_KEY_DOWN && seleccion < 1)
                seleccion++;
            if (ev.keyboard.keycode == ALLEGRO_KEY_ENTER)
                return seleccion; // 0 = mapas actuales, 1 = mapas online
        }
    }
}

void editor_mapas_1vs1(int numero_mapa) //ayudado con IA
{
    int fila, columna, salir, i, j, opcion;
    int mapa[12][12];
    char caracteres[] = { '0', 'M', 'R', 'V', 'B', 'X', 'P', 'Q' };
    int opciones_permitidas[] = {0, 1, 2, 3, 4, 5}; // Solo piso, muro, roca, powerups
    int num_opciones_permitidas = 6;
    ALLEGRO_EVENT evento;
    int tile_size;
    char nombre_archivo[64];
    FILE *archivo;
    int idx_actual;

    // Inicializar
    fila = 0;
    columna = 0;
    salir = 0;
    opcion = 0;
    tile_size = 40;

    // Inicializar todo como piso
    for (i = 0; i < 12; i++)
        for (j = 0; j < 12; j++)
            mapa[i][j] = 0;

    // Poner P y Q fijos
    mapa[1][1] = 6;   // P
    mapa[10][10] = 7; // Q

    // Si ya existe, cargar para mantener estructuras pero sobrescribir P y Q
    sprintf(nombre_archivo, "mapas_1vs1_edit/mapa%d.txt", numero_mapa);
    archivo = fopen(nombre_archivo, "r");
    if (archivo != NULL)
    {
        for (i = 0; i < 12; i++)
        {
            for (j = 0; j < 12; j++)
            {
                int c = fgetc(archivo);
                if (c == EOF || c == '\n') c = '0';
                for (opcion = 0; opcion < 8; opcion++)
                {
                    if (caracteres[opcion] == c)
                    {
                        mapa[i][j] = opcion;
                        break;
                    }
                }
            }
            fgetc(archivo);
        }
        fclose(archivo);
    }

    // Forzar P y Q en sus posiciones
    mapa[1][1] = 6;
    mapa[10][10] = 7;

    // Bucle principal
    while (!salir)
    {
        al_clear_to_color(al_map_rgb(0, 0, 0));

        // Dibujar grilla
        for (i = 0; i < 12; i++)
        {
            for (j = 0; j < 12; j++)
            {
                ALLEGRO_COLOR color_borde;
                if (i == fila && j == columna)
                    color_borde = al_map_rgb(255, 0, 0);
                else
                    color_borde = al_map_rgb(128, 128, 128);

                al_draw_rectangle(j * tile_size, i * tile_size,
                                  (j + 1) * tile_size, (i + 1) * tile_size,
                                  color_borde, 2);

                al_draw_textf(fuente, al_map_rgb(255, 255, 255),
                              j * tile_size + tile_size / 2,
                              i * tile_size + tile_size / 2 - 8,
                              ALLEGRO_ALIGN_CENTRE,
                              "%c", caracteres[mapa[i][j]]);
            }
        }

        al_draw_text(fuente, al_map_rgb(200, 255, 200), 500, 250, ALLEGRO_ALIGN_LEFT, "M = Muro indestructible");
        al_draw_text(fuente, al_map_rgb(200, 255, 200), 500, 300, ALLEGRO_ALIGN_LEFT, "R = Roca destructible");
        al_draw_text(fuente, al_map_rgb(200, 255, 200), 500, 350, ALLEGRO_ALIGN_LEFT, "Mas Bombas = B");
        al_draw_text(fuente, al_map_rgb(200, 255, 200), 500, 400, ALLEGRO_ALIGN_LEFT, "Aumenta rango explosion = X");
        al_draw_text(fuente, al_map_rgb(200, 255, 200), 500, 450, ALLEGRO_ALIGN_LEFT, "Mas Vidas = V");
        
        al_draw_text(fuente, al_map_rgb(200, 255, 200), 500, 500, ALLEGRO_ALIGN_LEFT, "Flechas: mover");
        al_draw_text(fuente, al_map_rgb(200, 255, 200), 500, 550, ALLEGRO_ALIGN_LEFT, "ENTER: cambiar objeto");
        al_draw_text(fuente, al_map_rgb(200, 255, 200), 500, 600, ALLEGRO_ALIGN_LEFT, "G: guardar mapa");
        al_draw_text(fuente, al_map_rgb(200, 255, 200), 500, 650, ALLEGRO_ALIGN_LEFT, "ESC: salir");

        al_flip_display();

        // Evento
        al_wait_for_event(cola_eventos, &evento);

        if (evento.type == ALLEGRO_EVENT_KEY_DOWN)
        {
            if (evento.keyboard.keycode == ALLEGRO_KEY_ESCAPE)
            {
                salir = 1;
            }
            else if (evento.keyboard.keycode == ALLEGRO_KEY_UP && fila > 0)
            {
                fila--;
            }
            else if (evento.keyboard.keycode == ALLEGRO_KEY_DOWN && fila < 11)
            {
                fila++;
            }
            else if (evento.keyboard.keycode == ALLEGRO_KEY_LEFT && columna > 0)
            {
                columna--;
            }
            else if (evento.keyboard.keycode == ALLEGRO_KEY_RIGHT && columna < 11)
            {
                columna++;
            }
            else if (evento.keyboard.keycode == ALLEGRO_KEY_ENTER)
            {
                // Evitar modificar P o Q
                if (!((fila == 1 && columna == 1) || (fila == 10 && columna == 10)))
                {
                    // Buscar el indice actual en opciones_permitidas
                    idx_actual = 0;
                    for (i = 0; i < num_opciones_permitidas; i++)
                    {
                        if (opciones_permitidas[i] == mapa[fila][columna])
                        {
                            idx_actual = i;
                            break;
                        }
                    }
                    idx_actual = (idx_actual + 1) % num_opciones_permitidas;
                    mapa[fila][columna] = opciones_permitidas[idx_actual];
                }
            }
            else if (evento.keyboard.keycode == ALLEGRO_KEY_G)
            {
                // Guardar
                sprintf(nombre_archivo, "mapas_1vs1_edit/mapa%d.txt", numero_mapa);
                archivo = fopen(nombre_archivo, "w");
                if (archivo != NULL)
                {
                    for (i = 0; i < 12; i++)
                    {
                        for (j = 0; j < 12; j++)
                            fputc(caracteres[mapa[i][j]], archivo);
                        fputc('\n', archivo);
                    }
                    fclose(archivo);
                }
                salir = 1;
            }
        }
    }
}
