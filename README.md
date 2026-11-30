# FairyEngine

Собственный 2D-движок для атмосферных визуальных новелл на C++20, GLFW и OpenGL.

## Требования

- Windows 10 или новее
- Visual Studio 2026 с workload **Desktop development with C++**
- Конфигурация **x64**

Внешние зависимости находятся в `FairyEngine/external`:

- GLFW 3.5.1
- GLAD
- GLM
- stb_image/stb_truetype

## Сборка

1. Открыть `FairyEngine.slnx` в Visual Studio.
2. Выбрать конфигурацию `Debug` или `Release` и платформу `x64`.
3. Выполнить **Build → Build Solution**.
4. Запустить проект через Visual Studio.

При запуске открывается окно 1280x720 с начальной локацией из
`FairyEngine/assets/locations/intro.location`. Окно можно менять в размере;
фон и передний план сохраняют пропорции и заполняют область просмотра.
В начальной сцене показывается диалог из `FairyEngine/assets/dialogues/intro.dialogue`;
следующая реплика открывается по `Space`, `Enter` или щелчку мыши. Длинные реплики
переносятся и показываются страницами. Текст поддерживает UTF-8, кириллицу и
резервный системный шрифт Windows; для диалога используется контрастная панель.
Минимальный размер окна — 640x360. Ресурсы находятся в `FairyEngine/assets`;
движок ищет каталог относительно рабочей директории и расположения исполняемого
файла. Ошибки загрузки ресурсов выводятся в консоль, а недоступные графические
слои пропускаются или заменяются нейтральным фоном.

## Автоматические тесты

GitHub Actions собирает приложение и запускает нативные тесты для конфигураций
`Debug` и `Release` (`x64`). Тесты проверяют разбор файлов локаций и диалогов,
переходы по репликам, декодирование UTF-8, переключение и безопасную загрузку
сцен, фоновые/передние изображения и кадры тумана, а также шейдеры и шрифты.

Чтобы запустить тесты локально из корня репозитория:

```powershell
msbuild "FairyEngine\tests\FairyEngine.Tests.vcxproj" /m /t:Rebuild /p:Configuration=Debug /p:Platform=x64 /verbosity:minimal
Push-Location .\FairyEngine
.\tests\bin\x64\Debug\FairyEngine.Tests.exe
Pop-Location
```

## Структура проекта

- `FairyEngine/src/core` — базовые системы движка;
- `FairyEngine/src/world` — мир, локации и переходы;
- `FairyEngine/src/ui` — пользовательский интерфейс и текст;
- `FairyEngine/assets` — шейдеры, шрифты и описания локаций;
- `FairyEngine/external` — сторонние зависимости.
