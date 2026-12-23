# Проверка работ

Сборка: MSYS2 UCRT64, GCC 14.2, CMake/Ninja, Vulkan SDK 1.4.321.1, Release x64.
Готовые программы находятся в `../build/bin/Release`.

- `check_geometry.cpp` проверяет сферу: число вершин и треугольников, радиус,
  единичные нормали, направление обхода, отсутствие треугольников нулевой
  площади, замкнутость поверхности и корректность UV-шва.
- Все девять скомпилированных модулей шейдеров проверены через `spirv-val`.
- `smoke.py` запускает каждую работу, захватывает кадры Vulkan, меняет размер
  окна, закрывает его и проверяет код завершения и журнал валидации.
  Итог — `results.json`, журналы — `lab1.log` … `lab4.log`.
- `capture_interactions.py` меняет параметр через настоящий элемент ImGui:
  расстояние камеры в №1, свет в №2, поворот камеры в №3, азимут солнца в №4.
  Сравнивается изображение сцены за пределами панели управления.
  Итог — `interaction-results.json`, кадры — `interactions/lab*/`. Отдельные
  проверочные EXE используют код сцены, шейдеры и главный цикл лабораторных;
  `capture_main.cpp` подаёт события фокуса и мыши через ImGuiIO, не меняя сцену
  напрямую. Это позволяет проверять элементы ImGui без передачи фокуса Windows.
- `original-sources.sha256.json` содержит SHA-256 всех 46 файлов исходного
  проекта, кроме его каталога сборки. `smoke.py` сравнивает их с оригиналами.

Лабораторные запускаются без Python. Проверочные скрипты используют Python,
Pillow, pywin32 и слой `VK_LAYER_LUNARG_screenshot` из Vulkan SDK.
Обычные EXE лабораторных не содержат этой автоматизации.

Из корня проекта:

```powershell
g++ -std=c++20 -I common -I third_party\glm verification\check_geometry.cpp -o verification\check_geometry.exe
.\verification\check_geometry.exe
python -X utf8 .\verification\smoke.py
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCG_BUILD_VERIFICATION=ON
cmake --build build --target CG_Verify_1 CG_Verify_2 CG_Verify_3 CG_Verify_4 --parallel 4
python -X utf8 .\verification\capture_interactions.py
cmake -S . -B build -DCG_BUILD_VERIFICATION=OFF
```

Сообщение `VK_INSTANCE_LAYERS defined` относится к включённому слою захвата,
а `Swapchain is suboptimal` может появиться при проверочном изменении размера окна.
Это не ошибки валидации Vulkan. По результатам проверок ошибок валидации нет.
