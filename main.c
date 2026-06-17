#include <math.h>
#include <stdio.h>
#include <stdlib.h> // Добавлен для malloc и free

#define IMAGE_HEIGHT 1080
#define IMAGE_WIDTH  1920

struct point_f {
    float x_;
    float y_;
};

struct color {
    float r_, g_, b_;
};

struct cube_bezier_curve {
    struct color curve_color_;
    struct point_f point_[4];
};

struct point_f get_bezier_point(float t, const struct cube_bezier_curve *curve);
struct color get_color(const struct point_f *point,
                       const struct point_f bezier_curve_points[],
                       const struct color *bezier_curve_color,
                       int segments);
float distance(const struct point_f *u, const struct point_f *v);

int main() {
    // ---- НАСТРАИВАЕМЫЕ ПАРАМЕТРЫ ----
    int SEGMENTS = 200;   // больше сегментов -> более плавная кривая

    // Новая кривая: "волна"
    struct cube_bezier_curve curve = {
        {1.0f, 0.2f, 0.6f},          // яркий розовый цвет линии
        {                            // контрольные точки (x, y) в [0,1]
            {0.05f, 0.50f},          // P0 – левый край, середина по высоте
            {0.25f, 0.90f},          // P1 – поднимается вверх
            {0.75f, 0.10f},          // P2 – опускается вниз
            {0.95f, 0.50f}           // P3 – правый край, середина
        }
    };

    // Выделение памяти под предрасчёт точек кривой
    struct point_f *bezier_curve_point_segments = (struct point_f *)malloc(SEGMENTS * sizeof(struct point_f));
    if (bezier_curve_point_segments == NULL) {
        fprintf(stderr, "Ошибка выделения памяти!\n");
        return 1;
    }

    for (int i = 0; i < SEGMENTS; ++i) {
        float t = (float)i / (SEGMENTS - 1);
        bezier_curve_point_segments[i] = get_bezier_point(t, &curve);
    }

    // Вывод PPM-заголовка
    printf("P3\n%d %d\n255\n", IMAGE_WIDTH, IMAGE_HEIGHT);

    // Обход всех пикселей
    for (int j = 0; j < IMAGE_HEIGHT; ++j) {
        for (int i = 0; i < IMAGE_WIDTH; ++i) {
            struct point_f point = {
                (float)i / IMAGE_WIDTH,
                (float)j / IMAGE_HEIGHT
            };
            struct color pixel_color = get_color(&point,
                                                 bezier_curve_point_segments,
                                                 &curve.curve_color_,
                                                 SEGMENTS);
            int ri = (int)(pixel_color.r_ * 255.999f);
            int gi = (int)(pixel_color.g_ * 255.999f);
            int bi = (int)(pixel_color.b_ * 255.999f);
            printf("%d %d %d\n", ri, gi, bi);
        }
    }

    // Освобождаем выделенную память
    free(bezier_curve_point_segments);
    return 0;
}

// Вычисляет точку на кубической кривой Безье по параметру t
struct point_f get_bezier_point(float t, const struct cube_bezier_curve *curve) {
    float a = 1.0f - t;
    float a2 = a * a;
    float a3 = a2 * a;
    float t2 = t * t;
    float t3 = t2 * t;

    struct point_f p;
    p.x_ = a3 * curve->point_[0].x_ +
           3.0f * a2 * t * curve->point_[1].x_ +
           3.0f * a * t2 * curve->point_[2].x_ +
           t3 * curve->point_[3].x_;
    p.y_ = a3 * curve->point_[0].y_ +
           3.0f * a2 * t * curve->point_[1].y_ +
           3.0f * a * t2 * curve->point_[2].y_ +
           t3 * curve->point_[3].y_;
    return p;
}

// Евклидово расстояние между двумя точками
float distance(const struct point_f *u, const struct point_f *v) {
    float dx = u->x_ - v->x_;
    float dy = u->y_ - v->y_;
    return sqrtf(dx * dx + dy * dy);
}

// Основная функция смешивания цвета пикселя
struct color get_color(const struct point_f *point,
                       const struct point_f bezier_curve_points[],
                       const struct color *bezier_curve_color,
                       int segments) {
    // Находим минимальное расстояние до кривой
    float min_dist = 1.0f;
    for (int i = 0; i < segments; ++i) {
        float d = distance(point, &bezier_curve_points[i]);
        if (d < min_dist) min_dist = d;
    }

    // ---- ГРАДИЕНТ ФОНА ----
    struct color bg_top    = {0.05f, 0.05f, 0.20f};
    struct color bg_bottom = {1.00f, 0.90f, 0.10f};
    float vy = point->y_;
    struct color background = {
        bg_top.r_ * (1.0f - vy) + bg_bottom.r_ * vy,
        bg_top.g_ * (1.0f - vy) + bg_bottom.g_ * vy,
        bg_top.b_ * (1.0f - vy) + bg_bottom.b_ * vy
    };

    // ---- ТОЛЩИНА ЛИНИИ ----
    float sigma = 0.040f;   // Оптимальное значение для видимой и плавной линии
    float weight = expf(- (min_dist * min_dist) / (2.0f * sigma * sigma));

    // Смешиваем фон с цветом кривой
    struct color pixel_color = {
        background.r_ * (1.0f - weight) + bezier_curve_color->r_ * weight,
        background.g_ * (1.0f - weight) + bezier_curve_color->g_ * weight,
        background.b_ * (1.0f - weight) + bezier_curve_color->b_ * weight
    };
    return pixel_color;
}