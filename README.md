# Диггер: ГП-5 — нативная версия (C++17 / raylib 5.5)

Порт браузерной 3D-игры «Диггер: ГП-5» (three.js) на C++ без браузера: Android (APK) и Linux.
Диггер в постсоветском городе ищет заброшенные бомбоубежища, снимает решётки с люков,
спускается вниз, добывает противогазы и продаёт их, покупает снаряжение, крафтит на верстаке
и ищет записки пропавшего деда.

## Сборка (Linux)

Нужны: CMake ≥ 3.16, g++ (C++17), dev-пакеты X11/GL:

```sh
sudo apt-get install -y libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev libgl1-mesa-dev libx11-dev
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j4
./build/digger                 # запуск (ассеты копируются в build/assets)
```

Управление на ПК: WASD — ходить, мышь — смотреть, Shift — бег, Пробел — прыжок, E — действие,
C — присесть, I/Tab — рюкзак, F — фонарик, Esc/P — пауза. `--touch` включает сенсорный интерфейс на ПК.

Проверка шейдеров в диалекте Android (GLSL ES 300) на ПК: `cmake -S . -B build-gles -DDIGGER_DESKTOP_GLES=ON`.

## Скриншоты и автотест (для проверки без экрана)

```sh
xvfb-run -a -s "-screen 0 1280x720x24" ./build/digger --screenshot out.png --scene city --time night
xvfb-run -a -s "-screen 0 1280x720x24" ./build/digger --autotest
```

* `--scene`: `menu`, `city`, `street`, `hatch` (люк убежища), `shelter` (с фонариком), `shelter_lit`
  (свет от генератора), `apartment`, `kitchen`, `stairwell`, `shop` (БТА), `food` (Четверочка),
  `inventory` (открытый рюкзак), `craft` (верстак), `story` (пролог).
* `--time`: `day`, `night`, `dusk`, `morning`. `--frames N` (по умолчанию 12), `--seed N` (по умолчанию 7),
  `--width/--height`, `--lang ru|uk|en`, `--touch` (показать сенсорные кнопки).
* Сцены детерминированы (фиксированный seed и шаг 1/30 с), звук в этом режиме выключен,
  сохранения пишутся в `build/screenshot_save/`. Программа печатает `SCREENSHOT saved …` и выходит (код 0).
* `--autotest` проходит основной цикл через настоящие механизмы ввода/взаимодействия: пролог,
  ходьба, двери (квартира → подъезд → улица), покупка ключа и фонарика в БТА, ключ в руку,
  снятие 7 прутьев, спуск в убежище, открытие ящика и взятие предмета, сохранение + загрузка,
  подъём наверх, еда. Печатает строки `AUTOTEST <шаг> PASS/FAIL`, код выхода = число ошибок.
* `DIGGER_STATS=1` печатает число треугольников по зонам.

## Android

Gradle-проект в `android/` (AGP 8.7, compileSdk 34, minSdk 24, NDK 26.3, NativeActivity +
android_native_app_glue, OpenGL ES 3.0, ABI arm64-v8a и armeabi-v7a, альбомная ориентация, полный экран).
CMake собирает корневой `CMakeLists.txt` (raylib с `PLATFORM=Android`). Ассеты берутся из `assets/`
и попадают в корень assets APK; чтение — через AAssetManager (перехват `fopen` в raylib),
сохранения — во внутреннее хранилище приложения.

```sh
cd android && ./gradlew assembleDebug     # нужен Android SDK + NDK 26.3.11579264 + CMake 3.22.1
# APK: android/app/build/outputs/apk/debug/app-debug.apk
```

CI: `.github/workflows/android.yml` собирает отладочный APK (артефакт `digger-apk`), а также
Linux-сборку, прогоняет `--autotest` и выкладывает скриншоты (артефакт `digger-screenshots`).

## Архитектура

```
src/main.cpp            точка входа (на Android её вызывает android_main из raylib)
src/core/               приложение, платформа, ввод (тач+клавиатура), сохранения, i18n, звук, шрифты
src/gfx/                рендерер: материалы, освещённый шейдер, небо, туман, фонарик, погода, пост-эффект
src/tex/                процедурные текстуры (кирпич, бетон, асфальт, металл, дерево, вывески…)
src/models/             процедурные меши (MeshBuilder + здания, машины, люди, ФВУ, ящики, предметы, мебель)
src/game/               мир, игрок, убежища, предметы, магазины, крафт, сюжет, NPC, машина, UI
assets/                 музыка и иконки из оригинала, шрифты DejaVu, словари uk/en
third_party/raylib/     raylib 5.5 (только src/ + cmake; 2 небольших патча, см. docs/PORTING.md)
tools/extract_assets.py извлечение mp3/иконок/словарей из reference/original_game.html
```

Поток кадра: `core::runApp` → `game::Game::frame` → обновление (ввод, игрок, NPC, таймеры) →
`gfx::renderer().beginScene(камера, LightEnv)` → статический меш текущей зоны + пропсы + люди +
предмет в руке → `endScene` → `present` (пост-эффект) → HUD/панели/меню (2D).

Мир, как и в оригинале, — набор зон: город (`out`, y = 0), интерьеры на y = 300
(квартира, подъезд, магазины, больница) и 5 процедурных убежищ на y = −50. Рисуется и
проверяется на столкновения только текущая зона; столкновения — 2D-прямоугольники.
Тексты в коде — русские строки (как в оригинале); перевод выполняется при выводе.

У каждого модуля есть `README.md` с описанием API. Что перенесено и что пропущено —
в `docs/PORTING.md`.

## Лицензии

raylib — zlib/libpng (`third_party/raylib/LICENSE`). Шрифты DejaVu — свободная лицензия
(`assets/fonts/DejaVu-LICENSE.txt`). Музыка и иконки взяты из оригинальной игры.
