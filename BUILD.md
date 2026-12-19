# Исходники «Орбиты»

Выполняй команды из каталога, содержащего папки `src` и `assets`.
У игры одно ядро для WebAssembly и Windows. Итоговые ресурсы уже включены.

## Логика и проверка математики

Нужны компилятор C++17 и стандартная библиотека. Для второго теста нужна папка заголовков Streamline 2.14.16 в настроенном окружении сборки.

```sh
mkdir -p build
g++ -std=c++17 -O2 -Wall src/tests.cpp -o build/tests
./build/tests
g++ -std=c++17 -O2 -Wall -Iassets -I"$SL_ROOT/include" src/test_graphics.cpp -o build/render-tests
./build/render-tests
```

Первый тест проверяет позиции, сброс, границы поля, заряд, вращение, паузу, конец партии и случайные ходы. Второй сверяет репроекцию с независимым преобразованием координат и контролирует геометрию в сложных сценах. Он работает без видеокарты и не оценивает качество DLSS.

## Веб-версия

Нужны Clang с поддержкой wasm32, wasm-ld и Python 3. Сценарий встраивает WebAssembly, значок и текстуру в один HTML. Сетевых зависимостей при игре нет.

```sh
CLANG=clang++-19 sh src/wasm.sh
cp Orbita.html web/index.html
```

## Windows x64

Для MinGW-w64 с POSIX-потоками в Linux при настроенной переменной `SL_ROOT` и установленном Streamline 2.14.16 x64 используй команду ниже. Библиотеки других версий не пройдут проверку целостности. В архив входят только исполняемые модули для игры.

```sh
CXX=x86_64-w64-mingw32-g++-posix sh src/windows.sh
```

Сценарий создаёт папку `release/Orbita`. В ней находятся исполняемый файл, исполняемые модули NVIDIA и лицензии. Для отладки без NVIDIA запусти `Orbita.exe --native`.

## Устройство программы

- `game.h` хранит положение фигур, проверяет столкновения и считает очки.
- `scene.h`, `draw.h` и `ui.h` строят геометрию, управляют камерой и интерфейсом.
- `web.cpp` и `web.html` связывают ядро с WebGL 2, звуком и устройствами ввода.
- `win.cpp` отвечает за окно, звук и рекорд. `renderer.h` и `shaders.hlsl` выполняют отрисовку через Direct3D 11.
- `projection.h` рассчитывает параметры ортографической камеры. `rtx.h` проверяет поддержку DLSS, задаёт режим и передаёт цвет, глубину, движение и текстуру результата в Streamline.
- `makeassets.py` нужен только для замены растрового атласа. Он принимает каталог с вариативными шрифтами `onest.ttf`, `unbounded.ttf` и `jetbrainsmono.ttf`. Используются Python 3 и Pillow.

Графические пресеты описаны в документации NVIDIA для [Streamline](https://github.com/NVIDIA-RTX/Streamline/blob/v2.14.16/docs/ProgrammingGuideDLSS.md) и [DLSS 4.5](https://www.nvidia.com/en-us/geforce/forums/geforce-graphics-cards/5/584406/nvidia-dlss-45-faq/).
