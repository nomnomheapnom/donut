#include <stdio.h>

#define WIDTH   100
#define HEIGHT  50
#define BIG     2
#define SMALL   1
#define FAR     5
#define ZOOM    37
#define SPIN_X  2
#define SPIN_Z  1
#define SLOW    20000000
#define ONE     16384

int sin_table[256];
int cos_table[256];

void put(char c) { putchar(c); }

int main()
{
    char screen[WIDTH * HEIGHT];
    int depth[WIDTH * HEIGHT];
    char look[] = ".,-~:;=!*#$@";
    int spinx = 0, spinz = 0;
    int i, k, w;
    int s = 0, c = ONE;

    // sin^2 + cos^2 = 1, so (c, s) sits on the unit circle
    // step = 2pi/256 = 0.0245, 0.0245 * 16384 = 402
    // s' = s + c*e
    // c' = c - s'*e   (new s, so the update matrix has det 1 and the radius doesn't drift)
    for (i = 0; i < 256; i++) {
        sin_table[i] = s;
        cos_table[i] = c;
        s = s + ((c * 402) >> 14);
        c = c - ((s * 402) >> 14);
    }

    while (1) {
        for (k = 0; k < WIDTH * HEIGHT; k++) {
            screen[k] = ' ';
            depth[k] = 2000000000;
        }

        // angle index & 255 = angle mod 2pi
        int sx_ = sin_table[spinx & 255];
        int cx_ = cos_table[spinx & 255];
        int sz_ = sin_table[spinz & 255];
        int cz_ = cos_table[spinz & 255];

        int tube, ring;
        for (tube = 0; tube < 256; tube += 2) {
            for (ring = 0; ring < 256; ring += 1) {

                int st = sin_table[tube];
                int ct = cos_table[tube];
                int sr = sin_table[ring];
                int cr = cos_table[ring];

                // tube circle: (R + r cos t, r sin t), revolved around y by p
                // x = (R + r cos t) cos p
                // y = r sin t
                // z = -(R + r cos t) sin p
                // check: (sqrt(x^2 + z^2) - R)^2 + y^2 = r^2
                // every a*b in Q14 needs >>14
                int dist = BIG * ONE + SMALL * ct;
                int x = (dist * cr) >> 14;
                int y = SMALL * st;
                int z = 0 - ((dist * sr) >> 14);

                // a' = a cos q - b sin q
                // b' = a sin q + b cos q
                // Rx first (y,z), then Rz (x,y), order matters since Rz*Rx != Rx*Rz
                // dist*cr <= 3*2^14 * 2^14 < 2^31, fits in 32 bit int
                int y2 = (y * cx_ - z * sx_) >> 14;
                int z2 = (y * sx_ + z * cx_) >> 14;
                int x3 = (x * cz_ - y2 * sz_) >> 14;
                int y3 = (x * sz_ + y2 * cz_) >> 14;

                // similar triangles: x_screen = K1 * x / z, z from camera = z2 + K2
                // y uses K1/2, a char cell is about 1:2 (w:h)
                // screen y goes down, world y goes up, hence the minus
                int d = z2 + FAR * ONE;
                int px = WIDTH / 2 + (ZOOM * x3) / d;
                int py = HEIGHT / 2 - (ZOOM / 2 * y3) / d;

                if (px < 1 || px >= WIDTH || py < 1 || py >= HEIGHT)
                    continue;
                int spot = px + WIDTH * py;

                // normal n = (cos t cos p, sin t, -cos t sin p), unit length
                // rotates with the same matrices as the point
                // light L = (0, 1, -1), n.L = ny - nz, max sqrt(2) = 1.414
                // 1.414 * 8 = 11.3, so clamp at 11
                // negative n.L = facing away, treat as 0
                int nx = (ct * cr) >> 14;
                int ny = st;
                int nz = 0 - ((ct * sr) >> 14);
                int ny2 = (ny * cx_ - nz * sx_) >> 14;
                int nz2 = (ny * sx_ + nz * cx_) >> 14;
                int ny3 = (nx * sz_ + ny2 * cz_) >> 14;
                int light = ny3 - nz2;

                int bright = 0;
                if (light > 0) bright = (light * 8) >> 14;
                if (bright > 11) bright = 11;

                // keep the smallest d (original keeps 1/d, biggest wins)
                if (d < depth[spot]) {
                    depth[spot] = d;
                    screen[spot] = look[bright];
                }
            }
        }

        put(27); put('['); put('H');
        for (k = 0; k < WIDTH * HEIGHT; k++) {
            if (k % WIDTH == 0) put('\n');
            else put(screen[k]);
        }
        fflush(stdout);

        spinx = spinx + SPIN_X;
        spinz = spinz + SPIN_Z;
        for (w = 0; w < SLOW; w++) ;
    }
}
