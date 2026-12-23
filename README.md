# Компьютерная графика · Вариант 5

Сфера состоит из 99 вершин и 140 треугольников. Геометрия, нормали и UV-координаты создаются в [sphere.hpp](common/sphere.hpp).

| Работа | Запуск | Исходники C++ | Шейдеры GLSL |
|---|---|---|---|
| [01 · Основы 3D](lab1/README.md) | `run_lab1.cmd` | [source](lab1/source/) | [shaders](lab1/shaders/) |
| [02 · Камера и освещение](lab2/README.md) | `run_lab2.cmd` | [application.cpp](lab2/source/application.cpp) · [lighting.cpp](lab2/source/lighting.cpp) | [shaders](lab2/shaders/) |
| [03 · Текстурирование](lab3/README.md) | `run_lab3.cmd` | [application.cpp](lab3/source/application.cpp) · [texture.cpp](lab3/source/texture.cpp) · [materials.cpp](lab3/source/materials.cpp) | [shaders](lab3/shaders/) |
| [04 · Карта теней](lab4/README.md) | `run_lab4.cmd` | [application.cpp](lab4/source/application.cpp) · [shadow.cpp](lab4/source/shadow.cpp) | [shaders](lab4/shaders/) |

## Запуск и пересборка

В папке `D:\comp_grafic\dkg` дважды щёлкните по нужному файлу запуска. Чтобы вернуть исходную сцену, нажмите Reset settings. F2 или правая кнопка мыши на панели Scene controls открывает дополнительные настройки. Цвета меняются нажатием на цветной квадрат.

Для изменения шейдеров откройте папку `shaders` соответствующей работы. Вершинный шейдер имеет расширение `.vert`, фрагментный — `.frag`. После правок закройте программы и запустите `build.cmd`. CMake вызовет `glslc` и скопирует скомпилированные файлы `.spv` в `build\bin\Release\labN`. Для переноса готовых программ нужна вся папка Release вместе с DLL и ресурсами.

Сборка использует C++20, CMake 3.24+, Ninja, MSYS2 UCRT64 и Vulkan SDK. Для теней нужен Vulkan 1.3 с Dynamic Rendering. Общие библиотеки лежат в `third_party`. 

## Как читать код

1. [main.cpp](common/main.cpp) создаёт окно GLFW и запускает цикл кадров. [graphics_internal.cpp](common/graphics_internal.cpp) обслуживает Vulkan и ImGui.
2. Файл `source/application.cpp` каждой работы задаёт начальную сцену, её настройки и порядок обновления.
3. [renderer.cpp](common/renderer.cpp) связывает данные с шейдерами, обновляет буферы и записывает команды рисования. [renderer.hpp](common/renderer.hpp) содержит параметры сцены. [panel.cpp](common/panel.cpp) задаёт общий вид панели.
4. Лабораторные используют код предыдущих работ. Освещение берётся из №2, загрузка текстур и материалы — из №3. Открывайте в редакторе всю папку `dkg`.

В папках `reports` и `verification` сохранены старые отчёты и результаты проверок базовой версии. Актуальные снимки интерфейса №2–4 находятся рядом с описаниями этих работ.
