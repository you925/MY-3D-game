#if defined(_WIN32)           // لمنع التعارض مع واجهة ويندوز
    #define NOGDI
    #define NOUSER
#endif

#include "raylib.h"
#include "rlgl.h"             // مكتبة التحويلات الرسومية لتحريك الأرضية
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <vector>

#if defined(_WIN32)
    #undef PlaySound          // حل مشكلة تعارض دالة الصوت مع نظام ويندوز
#endif

// تعريف هيكل بيانات العقبات
struct Obstacle {
  Vector3 position;
  Vector3 size;
  Color color;
  bool active;
};

// تعريف هيكل بيانات جزيئات المحرك (الشرر الخلفي)
struct Particle {
  Vector3 position;
  Vector3 speed;
  float lifetime;
  Color color;
};

int main() {
  // 1. تهيئة الشاشة والنافذة ونظام الصوت
  const int screenWidth = 1024;
  const int screenHeight = 768;
  InitWindow(screenWidth, screenHeight, "Cyber-Space Runner 3D PRO");
  InitAudioDevice(); // تشغيل نظام الصوت في اللعبة
  SetTargetFPS(60);

  // 2. توليد الأصوات برمجياً (بدون ملفات خارجية)
  Wave moveWave = {0};
  moveWave.frameCount = 44100 / 4;
  moveWave.sampleRate = 44100;
  moveWave.sampleSize = 16;
  moveWave.channels = 1;
  moveWave.data = malloc(moveWave.frameCount * sizeof(short));
  for (int i = 0; i < moveWave.frameCount; i++)
    ((short *)moveWave.data)[i] =
        (short)(10000 * sin(0.1f * i) *
                (1.0f - (float)i / moveWave.frameCount));
  Sound moveSound = LoadSoundFromWave(moveWave);

  Wave explosionWave = {0};
  explosionWave.frameCount = 44100;
  explosionWave.sampleRate = 44100;
  explosionWave.sampleSize = 16;
  explosionWave.channels = 1;
  explosionWave.data = malloc(explosionWave.frameCount * sizeof(short));
  for (int i = 0; i < explosionWave.frameCount; i++)
    ((short *)explosionWave.data)[i] =
        (short)((rand() % 20000 - 10000) *
                (1.0f - (float)i / explosionWave.frameCount));
  Sound explosionSound = LoadSoundFromWave(explosionWave);

  // 3. إعداد الكاميرا ثلاثية الأبعاد (3D Camera)
  Camera3D camera = {0};
  camera.position = Vector3{0.0f, 5.0f, -10.0f};
  camera.target = Vector3{0.0f, 1.0f, 5.0f};
  camera.up = Vector3{0.0f, 1.0f, 0.0f};
  camera.fovy = 65.0f;
  camera.projection = CAMERA_PERSPECTIVE;

  // 4. متغيرات اللاعب (السفينة)
  Vector3 playerPos = {0.0f, 1.0f, 0.0f};
  float playerSpeed = 0.35f;
  int score = 0;
  bool gameOver = false;
  float speedMultiplier = 1.0f;

  std::vector<Obstacle> obstacles;
  std::vector<Particle> particles;
  int framesCounter = 0;

  // ---------------- Main Game Loop ----------------
  while (!WindowShouldClose()) {

    // --- قسم التحديث (Update) ---
    if (!gameOver) {
      framesCounter++;
      score++;

      // زيادة الصعوبة والسرعة تدريجياً مع الوقت
      speedMultiplier = 1.0f + (score / 1000.0f);

      // تحريك اللاعب يميناً ويساراً مع تشغيل الصوت
      if (IsKeyDown(KEY_LEFT) && playerPos.x > -7.0f) {
        playerPos.x -= playerSpeed;
        if (IsKeyPressed(KEY_LEFT))
          PlaySound(moveSound);
      }
      if (IsKeyDown(KEY_RIGHT) && playerPos.x < 7.0f) {
        playerPos.x += playerSpeed;
        if (IsKeyPressed(KEY_RIGHT))
          PlaySound(moveSound);
      }

      // حركة الكاميرا الديناميكية
      camera.position.x = playerPos.x * 0.3f;
      camera.target.x = playerPos.x * 0.5f;

      // توليد عقبات جديدة بشكل أسرع كلما زاد السكور
      if (framesCounter % (int)(40 / speedMultiplier + 5) == 0) {
        float randomX = (rand() % 14) - 7;
        obstacles.push_back({Vector3{randomX, 1.0f, 50.0f},
                             Vector3{1.8f, (float)(rand() % 5 + 1), 1.8f},
                             Color{(unsigned char)(rand() % 155 + 100), 10, 50, 255},
                             true});
      }

      // توليد جزيئات ملونة من المحرك (لهب النيون خلف السفينة)
      particles.push_back(
          {Vector3{playerPos.x + (float)(rand() % 10 - 5) / 20.0f, playerPos.y,
                   playerPos.z - 1.0f},
           Vector3{(float)(rand() % 10 - 5) / 100.0f, 0.0f,
                   -0.4f * speedMultiplier},
           1.0f, (rand() % 2 == 0) ? SKYBLUE : PURPLE});

      // تحديث حركة العقبات والتحقق من الاصطدام
      for (size_t i = 0; i < obstacles.size(); i++) {
        if (obstacles[i].active) {
          obstacles[i].position.z -= 0.5f * speedMultiplier;

          // التحقق من الاصطدام
          if (CheckCollisionBoxes(
                  BoundingBox{Vector3{playerPos.x - 0.8f, playerPos.y - 0.4f,
                                      playerPos.z - 1.0f},
                              Vector3{playerPos.x + 0.8f, playerPos.y + 0.4f,
                                      playerPos.z + 1.0f}},
                  BoundingBox{
                      Vector3{obstacles[i].position.x - obstacles[i].size.x / 2,
                              obstacles[i].position.y - obstacles[i].size.y / 2,
                              obstacles[i].position.z - obstacles[i].size.z / 2},
                      Vector3{obstacles[i].position.x + obstacles[i].size.x / 2,
                              obstacles[i].position.y + obstacles[i].size.y / 2,
                              obstacles[i].position.z + obstacles[i].size.z / 2}})) {
            gameOver = true;
            PlaySound(explosionSound);
          }

          if (obstacles[i].position.z < -5.0f)
            obstacles[i].active = false;
        }
      }

      // تحديث الجزيئات
      for (size_t i = 0; i < particles.size(); i++) {
        particles[i].position.x += particles[i].speed.x;
        particles[i].position.z += particles[i].speed.z;
        particles[i].lifetime -= 0.04f;
      }

      // تنظيف الذاكرة
      if (framesCounter % 300 == 0) {
        obstacles.erase(
            std::remove_if(obstacles.begin(), obstacles.end(),
                           [](const Obstacle &o) { return !o.active; }),
            obstacles.end());
        particles.erase(
            std::remove_if(particles.begin(), particles.end(),
                           [](const Particle &p) { return p.lifetime <= 0; }),
            particles.end());
      }

    } else {
      if (IsKeyPressed(KEY_ENTER)) {
        playerPos = Vector3{0.0f, 1.0f, 0.0f};
        obstacles.clear();
        particles.clear();
        score = 0;
        gameOver = false;
        framesCounter = 0;
      }
    }

    // --- قسم الرسم والمرئيات (Draw) ---
    BeginDrawing();
    ClearBackground(Color{10, 10, 20, 255});

    BeginMode3D(camera);

    // 1. رسم أرضية النيون وتطبيق إزاحة الحركة (تأثير الطيران السريع)
    float gridOffset = fmod(framesCounter * 0.15f * speedMultiplier, 2.0f);
    rlPushMatrix();
    rlTranslatef(0.0f, 0.0f, -gridOffset);
    DrawGrid(40, 2.0f);
    rlPopMatrix();

    // 2. رسم جزيئات المحرك المتلألئة
    for (const auto &p : particles) {
      if (p.lifetime > 0) {
        DrawCube(p.position, 0.2f, 0.2f, 0.2f, Fade(p.color, p.lifetime));
      }
    }

    // 3. رسم السفينة بتصميم نيون مستقبلي متطور
    DrawCube(playerPos, 1.0f, 0.5f, 2.2f, DARKBLUE);
    DrawCube(Vector3{playerPos.x + 0.9f, playerPos.y, playerPos.z - 0.4f}, 0.6f,
             0.15f, 1.2f, MAGENTA);
    DrawCube(Vector3{playerPos.x - 0.9f, playerPos.y, playerPos.z - 0.4f}, 0.6f,
             0.15f, 1.2f, MAGENTA);
    DrawCube(Vector3{playerPos.x, playerPos.y + 0.25f, playerPos.z + 0.4f},
             0.3f, 0.25f, 0.7f, LIME);

    // 4. رسم العقبات المتوهجة باللون الأحمر
    for (const auto &obs : obstacles) {
      if (obs.active) {
        DrawCube(obs.position, obs.size.x, obs.size.y, obs.size.z, obs.color);
        DrawCubeWires(obs.position, obs.size.x, obs.size.y, obs.size.z, RED);
      }
    }

    EndMode3D();

    // --- واجهة المستخدم ثنائية الأبعاد (UI) ---
    DrawRectangle(15, 15, 220, 80, Fade(BLACK, 0.6f));
    DrawText(TextFormat("SCORE: %05i", score), 30, 25, 25, LIME);
    DrawText(TextFormat("SPEED: %.1fx", speedMultiplier), 30, 60, 18, SKYBLUE);

    if (gameOver) {
      DrawRectangle(0, 0, screenWidth, screenHeight, Fade(BLACK, 0.85f));
      DrawText("💥 CRASHED! 💥", screenWidth / 2 - 200, screenHeight / 2 - 60,
               50, RED);
      DrawText(TextFormat("FINAL SCORE: %i", score), screenWidth / 2 - 120,
               screenHeight / 2 + 10, 25, GOLD);
      DrawText("Press ENTER to Try Again", screenWidth / 2 - 170,
               screenHeight / 2 + 60, 22, WHITE);
    }

    EndDrawing();
  }

  // 5. إغلاق وتنظيف الذاكرة الصوتية والنافذة
  UnloadSound(moveSound);
  UnloadSound(explosionSound);
  free(moveWave.data);
  free(explosionWave.data);

  CloseAudioDevice();
  CloseWindow();
  return 0;
}

#ifdef _WIN32
int __stdcall WinMain(void *hInstance, void *hPrevInstance, char *pCmdLine,
                      int nCmdShow) {
  return main();
}
#endif