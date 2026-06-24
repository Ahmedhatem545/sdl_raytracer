#include <SDL2/SDL.h>
#include <SDL2/SDL_events.h>
#include <SDL2/SDL_rect.h>
#include <SDL2/SDL_render.h>
#include <SDL2/SDL_video.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>

#define WIDTH 1400
#define HEIGHT 900
#define COLOR_WHITE 0xffffffff
#define RAYS_NUM 500

struct Ray {
  double x_start, y_start;

  double angle;
};
struct Circle {
  float x, y;
  float radius;
  float dx; // Speed/Velocity on X axis
  float dy; // Speed/Velocity on Y axis
};

void gen_rays(struct Circle circle, struct Ray rays[RAYS_NUM]) {
  for (int i = 0; i < RAYS_NUM; i++) {
    double angle = ((double)i / RAYS_NUM) * (2 * M_PI);
    struct Ray ray = {circle.x, circle.y, angle};
    rays[i] = ray;
  }
}

void FillRays(SDL_Renderer *renderer, struct Ray rays[RAYS_NUM],
              struct Circle circle) {
  double radius_squared = circle.radius * circle.radius;
  for (int i = 0; i < RAYS_NUM; i++) {
    struct Ray ray = rays[i];

    int end_of_screen = 0;
    int object_hit = 0;

    double step = 1;
    double x_draw = ray.x_start;
    double y_draw = ray.y_start;

    while (!end_of_screen && !object_hit) {
      x_draw += step * cos(ray.angle);
      y_draw += step * sin(ray.angle);
      SDL_Rect pixel = {x_draw, y_draw, 5, 5};
      SDL_SetRenderDrawColor(renderer,  249, 240, 107, 255);
      SDL_RenderFillRect(renderer, &pixel);

      if (x_draw < 0 || x_draw > WIDTH) {
        end_of_screen = 1;
      }
      if (y_draw < 0 || y_draw > HEIGHT) {
        end_of_screen = 1;
      }

      // is an object being hit ?
      double distance_squared =
          (x_draw - circle.x)*(x_draw - circle.x) +(y_draw - circle.y)*(y_draw - circle.y);
      if (distance_squared < radius_squared) {
         break;
      }
    }
  }
}

void BoundsCheck(struct Circle *c) { // Accept a pointer
  // Right wall collision
  if (c->x + c->radius >= WIDTH) {
    c->x = WIDTH - c->radius; // Reset position exactly to the edge
    c->dx = -c->dx;           // Reverse X direction
  }
  // Left wall collision
  else if (c->x - c->radius <= 0) {
    c->x = c->radius; // Reset position exactly to the edge
    c->dx = -c->dx;   // Reverse X direction
  }

  // Bottom wall collision
  if (c->y + c->radius >= HEIGHT) {
    c->y = HEIGHT - c->radius; // Reset position exactly to the edge
    c->dy = -c->dy;            // Reverse Y direction
  }
  // Top wall collision
  else if (c->y - c->radius <= 0) {
    c->y = c->radius; // Reset position exactly to the edge
    c->dy = -c->dy;   // Reverse Y direction
  }
}

void FillCircle(SDL_Renderer *renderer, struct Circle circle) {
  double radius_squared = circle.radius*circle.radius;
  for (double x = circle.x - circle.radius; x <= circle.x + circle.radius;
       x++) {
    for (double y = circle.y - circle.radius; y <= circle.y + circle.radius;
         y++) {
      double distance_squared = pow(x - circle.x, 2) + pow(y - circle.y, 2);
      if (distance_squared < radius_squared) {

        SDL_Rect pixel = {x, y, 1, 1};
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        SDL_RenderFillRect(renderer, &pixel);
      }
    }
  }
}

int main(int argc, char *argv[]) {
  SDL_Init(SDL_INIT_VIDEO);
  struct Circle circle;
  circle.radius = 30;
  circle.x = 350;
  circle.y = 300;

  struct Circle shadow_circle;
  shadow_circle.radius = 75;
  shadow_circle.x = 700;
  shadow_circle.y = 450;

  struct Ray rays[RAYS_NUM];
  // Create the window
  SDL_Window *window =
      SDL_CreateWindow("raytracing", SDL_WINDOWPOS_CENTERED,
                       SDL_WINDOWPOS_CENTERED, WIDTH, HEIGHT, SDL_WINDOW_SHOWN);
  if (!window) {
    printf("Window error: %s\n", SDL_GetError());
    return 1;
  }

  // Create a renderer (Required for Wayland to actually draw the window
  // buffers)
  SDL_Renderer *renderer =
      SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
  if (!renderer) {
    printf("Renderer error: %s\n", SDL_GetError());
    return 1;
  }

  gen_rays(circle, rays);

  bool running = true;
  SDL_Event event;
  while (running) {
    while (SDL_PollEvent(&event)) {
      if (event.type == SDL_QUIT) {
        running = false;
      }
      if (event.type == SDL_MOUSEMOTION && event.motion.state != 0) {
        circle.x = event.motion.x;
        circle.y = event.motion.y;
        gen_rays(circle, rays);
      }
      BoundsCheck(&circle);
    }
    // 1. Clear screen to black
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);

    // set rectangel color's
    
    FillRays(renderer, rays,shadow_circle);
    FillCircle(renderer, circle);
    FillCircle(renderer, shadow_circle);
    // 2. Present the frame to Hyprland
    SDL_RenderPresent(renderer);

    SDL_Delay(10);
  }

  SDL_DestroyRenderer(renderer);
  SDL_DestroyWindow(window);
  SDL_Quit();
  return 0;
}
