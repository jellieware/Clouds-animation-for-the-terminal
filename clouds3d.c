#include <ncurses.h>
#include <math.h>
#include <stdlib.h>
#include <time.h>

#define MAX_STEPS 28
#define STEP_SIZE 0.12
#define CLOUD_DENSITY 0.35

// Basic 3D hashing for procedural noise
float hash(int x, int y, int z) {
    size_t h = (size_t)x * 73856093 ^ (size_t)y * 19349663 ^ (size_t)z * 83492791;
    return (float)(h % 10000) / 10000.0f;
}

// Trilinear interpolation for smooth noise
float noise(float x, float y, float z) {
    int ix = (int)floorf(x), iy = (int)floorf(y), iz = (int)floorf(z);
    float fx = x - ix, fy = y - iy, fz = z - iz;

    float v000 = hash(ix, iy, iz), v100 = hash(ix+1, iy, iz), v010 = hash(ix, iy+1, iz), v110 = hash(ix+1, iy+1, iz);
    float v001 = hash(ix, iy, iz+1), v101 = hash(ix+1, iy, iz+1), v011 = hash(ix, iy+1, iz+1), v111 = hash(ix+1, iy+1, iz+1);

    float nx00 = v000*(1-fx) + v100*fx, nx01 = v001*(1-fx) + v101*fx, nx10 = v010*(1-fx) + v110*fx, nx11 = v011*(1-fx) + v111*fx;
    float nxy0 = nx00*(1-fy) + nx10*fy, nxy1 = nx01*(1-fy) + nx11*fy;
    return nxy0 * (1-fz) + nxy1 * fz;
}

// FBM combines layers of noise for detail
float fbm(float x, float y, float z) {
    float v = 0.0, amp = 0.5;
    for(int i = 0; i < 3; i++) {
        v += amp * noise(x, y, z);
        x *= 2.0; y *= 2.0; z *= 2.0; amp *= 0.5;
    }
    return v;
}

int main() {
    initscr(); start_color(); curs_set(0); noecho(); nodelay(stdscr, TRUE);
    
    // Set up 24 grayscale shades using xterm-256color palette (232-255)
    if (COLORS >= 256) {
        for (int i = 0; i < 24; i++) init_pair(i + 1, 232 + (23 - i), 232 + (23 - i));
    } else {
        init_pair(1, COLOR_WHITE, COLOR_BLACK);
    }

    int rows, cols;
    float t = 0;
    while (getch() == ERR) {
        getmaxyx(stdscr, rows, cols);
        t += 0.04; // Animation speed

        for (int y = 0; y < rows; y++) {
            for (int x = 0; x < cols / 2; x++) {
                float uvx = (float)x / (cols / 2.0f) * 2.0f - 1.0f;
                float uvy = (float)y / rows * 2.0f - 1.0f;
                
                float density = 0;
                for (int s = 0; s < MAX_STEPS; s++) {
                    float py = s * uvy * STEP_SIZE + t; // Move horizontal
                    float px = s * uvx * STEP_SIZE + sinf(t * 0.2f); // Gentle vertical drift
                    float pz = s * STEP_SIZE;
                    
                    float d = fbm(px * 0.5f, py * 0.5f, pz * 0.5f);
                    if (d > 0.45f) density += (d - 0.45f) * CLOUD_DENSITY;
                    if (density >= 1.0f) break;
                }

                int color_idx = (int)(density * 23);
                color_idx = color_idx > 23 ? 23 : (color_idx < 0 ? 0 : color_idx);

                attron(COLOR_PAIR(color_idx + 1));
                mvaddstr(y, x * 2, "  "); // Two solid blocks per logical pixel
                attroff(COLOR_PAIR(color_idx + 1));
            }
        }
        refresh();
        napms(30); // Frame delay
    }
    endwin();
    return 0;
}
