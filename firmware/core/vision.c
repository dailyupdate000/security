/*
 * vision.c -- see vision.h. Memory: 3 work images of 4.8 KB plus the
 * frames themselves (6 x 4.8 KB), all static (no malloc).
 * vision.c —— 见 vision.h。内存：3 张 4.8 KB 的工作图像，加上帧本身（6 x 4.8 KB），全部静态分配（不用 malloc）。
 */
#include "vision.h"

#define W LG_VIS_W
#define H LG_VIS_H
#define TOTAL (W * H)

static uint8_t  s_mask[H][W];       /* changed pixels / 变化的像素 */
static uint8_t  s_tmp[H][W];        /* clean-up result, then "visited" marks / 清理结果，之后用作“已访问”标记 */
static uint16_t s_stack[TOTAL];     /* flood-fill stack / 填充用的栈 */

static int mean_of(const vis_frame_t *f)
{
    uint32_t s = 0;
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) s += f->px[y][x];
    return (int)(s / TOTAL);
}

/* Changed-pixel mask between two frames. The mean brightness difference is
 * removed first, so the camera's automatic exposure does not count as motion.
 * Returns the number of changed pixels.
 * 两帧之间的变化像素掩码。先去掉平均亮度差，避免摄像头自动曝光被当成运动。返回变化像素数。 */
static int diff_mask(const vis_frame_t *a, const vis_frame_t *b)
{
    int shift = mean_of(b) - mean_of(a);
    uint16_t hist[256] = { 0 };
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            int d = (int)b->px[y][x] - (int)a->px[y][x] - shift;
            if (d < 0) d = -d;
            if (d > 255) d = 255;
            s_mask[y][x] = (uint8_t)d;        /* temporarily the difference / 暂存差值 */
            hist[d]++;
        }
    /* Noise level = median difference; threshold well above it.
     * 噪声水平 = 差值中位数；阈值取在其上方足够远处。 */
    int med = 0, acc = 0;
    while (med < 255 && acc + hist[med] < TOTAL / 2) acc += hist[med++];
    int thr = 3 * med + 6;
    if (thr < LG_VIS_DIFF_MIN) thr = LG_VIS_DIFF_MIN;
    int changed = 0;
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            s_mask[y][x] = s_mask[y][x] > thr;
            changed += s_mask[y][x];
        }
    return changed;
}

static int count3x3(uint8_t m[H][W], int y, int x)
{
    int c = 0;
    for (int dy = -1; dy <= 1; dy++)
        for (int dx = -1; dx <= 1; dx++) {
            int yy = y + dy, xx = x + dx;
            if (yy >= 0 && yy < H && xx >= 0 && xx < W) c += m[yy][xx];
        }
    return c;
}

/* Remove lone noise pixels, then grow by one pixel to join the pieces of
 * one body (a moving person shows up as several edge fragments).
 * 去掉孤立的噪声像素，再向外扩展一个像素，把同一个人体的碎片连起来（移动的人通常表现为几段边缘碎片）。 */
static void clean_mask(void)
{
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++)
            s_tmp[y][x] = s_mask[y][x] && count3x3(s_mask, y, x) >= 3;
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++)
            s_mask[y][x] = count3x3(s_tmp, y, x) > 0;
}

typedef struct { int area, x0, y0, x1, y1; } blob_t;

/* Largest 4-connected region of s_mask. / s_mask 中最大的 4 连通区域。 */
static blob_t largest_blob(void)
{
    blob_t best = { 0, 0, 0, 0, 0 };
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) s_tmp[y][x] = 0;
    for (int sy = 0; sy < H; sy++)
        for (int sx = 0; sx < W; sx++) {
            if (!s_mask[sy][sx] || s_tmp[sy][sx]) continue;
            blob_t b = { 0, sx, sy, sx, sy };
            int sp = 0;
            s_stack[sp++] = (uint16_t)(sy * W + sx);
            s_tmp[sy][sx] = 1;
            while (sp) {
                int p = s_stack[--sp], y = p / W, x = p % W;
                b.area++;
                if (x < b.x0) b.x0 = x;
                if (x > b.x1) b.x1 = x;
                if (y < b.y0) b.y0 = y;
                if (y > b.y1) b.y1 = y;
                static const int8_t dx[4] = { 1, -1, 0, 0 }, dy[4] = { 0, 0, 1, -1 };
                for (int k = 0; k < 4; k++) {
                    int yy = y + dy[k], xx = x + dx[k];
                    if (yy < 0 || yy >= H || xx < 0 || xx >= W) continue;
                    if (s_mask[yy][xx] && !s_tmp[yy][xx]) {
                        s_tmp[yy][xx] = 1;          /* marked when pushed: stack never overflows / 入栈时标记：栈不会溢出 */
                        s_stack[sp++] = (uint16_t)(yy * W + xx);
                    }
                }
            }
            if (b.area > best.area) best = b;
        }
    return best;
}

/* Does this region look like a person? / 这个区域像人吗？ */
static int person_like(const blob_t *b, int *fill_pm)
{
    int w = b->x1 - b->x0 + 1, h = b->y1 - b->y0 + 1;
    int area_pm = b->area * 1000 / TOTAL;
    *fill_pm = b->area * 1000 / (w * h);
    if (area_pm < LG_VIS_AREA_MIN_PM || area_pm > LG_VIS_AREA_MAX_PM) return 0;
    if (h < LG_VIS_MIN_HEIGHT) return 0;
    if (*fill_pm < LG_VIS_FILL_PM) return 0;
    /* Standing / walking: taller than wide. A person close to the camera
     * fills almost the full height; then any width is accepted.
     * 站立/行走：高大于宽。离摄像头很近的人几乎占满整个高度，此时不限宽度。 */
    if (h * 10 >= LG_VIS_ASPECT_X10 * w) return 1;
    return h * 10 >= H * 8;
}

vis_result_t vis_analyze(const vis_frame_t *f, int n, vis_report_t *rep)
{
    vis_report_t r = { 0, 0, 0, 0, 0, 0, 0, 0 };
    if (n < 1) { if (rep) *rep = r; return VIS_NO_PERSON; }
    r.mean = mean_of(&f[n - 1]);
    if (r.mean < LG_VIS_DARK_MEAN) { if (rep) *rep = r; return VIS_DARK; }
    if (n < 2) { if (rep) *rep = r; return VIS_NO_PERSON; }   /* one frame: only the dark check / 只有一帧：只检查是否太暗 */
    for (int i = 1; i < n; i++) {
        r.pairs++;
        int changed = diff_mask(&f[i - 1], &f[i]);
        if (changed * 1000 > LG_VIS_GLOBAL_PM * TOTAL) { r.light_pairs++; continue; }
        clean_mask();
        blob_t b = largest_blob();
        if (b.area == 0) continue;
        int fill;
        if (person_like(&b, &fill)) r.hits++;
        if (b.area > r.best_area) {
            r.best_area = b.area; r.best_w = b.x1 - b.x0 + 1; r.best_h = b.y1 - b.y0 + 1; r.best_fill_pm = fill;
        }
    }
    if (rep) *rep = r;
    if (r.hits >= LG_VIS_HITS_NEEDED) return VIS_PERSON;
    if (r.light_pairs * 2 >= r.pairs) return VIS_LIGHT_CHANGE;
    return VIS_NO_PERSON;
}

const char *vis_result_name(vis_result_t r)
{
    switch (r) {
    case VIS_PERSON:       return "person";
    case VIS_DARK:         return "too dark";
    case VIS_LIGHT_CHANGE: return "light change";
    default:               return "no person";
    }
}
