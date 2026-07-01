# 💣 Bomberman Clásico en C

Clon del clásico juego **Bomberman**, desarrollado en lenguaje **C** utilizando la librería gráfica **Allegro 5**. Proyecto personal/académico creado para poner en práctica estructuras de datos, punteros, manejo de archivos y lógica de juego en tiempo real.

## 🎮 Características

- **Modo historia**: 10 mapas jugables con dificultad progresiva, enemigos y un jefe final.
- **Modo 1vs1**: enfrentamiento entre dos jugadores en el mismo teclado, con mapas propios y editor de mapas incluido.
- **Sistema de usuarios**: inicio de sesión, guardado y carga de progreso por jugador (mapas desbloqueados).
- **Sistema de ranking**: tabla de puntajes por mapa, ordenada automáticamente según puntaje y tiempo.
- **Power-ups**: más bombas, mayor rango de explosión, vida extra y llave para abrir la puerta de salida.
- **Enemigos con IA simple**: movimiento, rango de visión y colisión con el jugador.
- **HUD en pantalla**: vidas, puntaje, tiempo y estado de la partida.
- **Menús completos**: menú principal, selección de mapa, pausa, lobby PvP y ranking.

## 🛠️ Tecnologías utilizadas

- **Lenguaje:** C
- **Librería gráfica:** [Allegro 5](https://liballeg.org/) (allegro, allegro_image, allegro_font, allegro_ttf, allegro_primitives)
- **Persistencia de datos:** archivos de texto plano (`.txt`) para usuarios, progreso y rankings

## 📁 Estructura del proyecto

```
proyecto/
├── avanzando.c              # Código fuente principal del juego
├── mapas/                   # Mapas del modo historia (10 niveles)
├── mapas_1vs1/               # Mapas del modo 1vs1
├── mapas_1vs1_edit/          # Mapas editables del modo 1vs1
├── ranking/                  # Puntajes guardados por mapa
├── Progresos_jugadores/       # Progreso guardado por usuario
├── Sprites/                   # Sprites de jugadores y enemigos
├── *.png                      # Recursos gráficos (fondos, íconos, powerups, etc.)
├── bm.ttf                     # Fuente utilizada en el juego
└── usuarios.txt                # Registro de usuarios
```

## ▶️ Cómo compilar y ejecutar

### Requisitos
- Compilador de C (GCC recomendado)
- Librería Allegro 5 instalada (con los módulos `image`, `font`, `ttf` y `primitives`)

### En Linux / WSL (Ubuntu)
```bash
# Instalar Allegro 5 (si no lo tienes)
sudo apt update
sudo apt install liballegro5-dev liballegro-image5-dev liballegro-font5-dev liballegro-ttf5-dev liballegro-primitives5-dev

# Compilar
gcc avanzando.c -o bomberman $(pkg-config --libs --cflags allegro-5 allegro_image-5 allegro_font-5 allegro_ttf-5 allegro_primitives-5)

# Ejecutar
./bomberman
```

### En Windows
Compilar con MinGW enlazando las librerías de Allegro 5 (`-lallegro -lallegro_image -lallegro_font -lallegro_ttf -lallegro_primitives`), o abrir el proyecto en un IDE configurado con Allegro 5 (Code::Blocks, Visual Studio, etc.).

## 🎯 Controles

| Acción | Tecla |
|---|---|
| Mover jugador 1 | Flechas direccionales |
| Colocar bomba (jugador 1) | (según configuración en el juego) |
| Mover jugador 2 (modo 1vs1) | W A S D |
| Pausa | ESC |

*(Ajusta esta tabla según las teclas reales que definiste en el código si difieren)*

## 📚 Aprendizajes del proyecto

Este proyecto fue una oportunidad para aplicar en un contexto real:
- Manejo de **structs** para representar entidades del juego (jugador, enemigo, bomba, explosión, power-up).
- **Arreglos y punteros** para gestionar múltiples entidades simultáneas en pantalla.
- **Lectura y escritura de archivos** para persistencia de usuarios, progreso y rankings.
- Lógica de **colisiones**, temporización y manejo de eventos en tiempo real con Allegro.
- Estructuración de un programa grande en C dividido por funciones (menús, lógica de juego, guardado, etc.).

## 👤 Autor

**Cristóbal Vidal Sotomayor**
Estudiante de Ingeniería en Computación e Informática — Universidad de Magallanes
[GitHub](https://github.com/crividal-maker)

---
*Proyecto desarrollado con fines de aprendizaje. Con apoyo puntual de IA para la resolución de errores puntuales durante el desarrollo.*
