<div align="center">

<img src="assets/invisibilis.png" width="48" height="48" alt="invisibilis">

# invisibilis

**Navigator discretus** · <sub>Минималистичный браузер</sub>

[![Editiones](https://img.shields.io/github/v/release/DanielSnadon/invisibilis?label=editiones&color=536d80)](https://github.com/DanielSnadon/invisibilis/releases/latest)
[![Compilatio](https://github.com/DanielSnadon/invisibilis/actions/workflows/release.yml/badge.svg)](https://github.com/DanielSnadon/invisibilis/actions/workflows/release.yml)

</div>

Pagina totam fenestram occupat. Tria puncta instrumenta aperiunt.
<sub><i>Вся площадь окна отведена странице. Три точки открывают панель вкладок, масштаба, прозрачности и настроек.</i></sub>

## Editiones · <sub>Готовые сборки</sub>

**[GitHub Releases](https://github.com/DanielSnadon/invisibilis/releases)**

| Systema · <sub>Система</sub> | Fasciculus · <sub>Файл</sub> | Institutio · <sub>Установка</sub> |
| --- | --- | --- |
| Fedora KDE 43 · Wayland · x86-64 | `invisibilis-fedora-43-x86_64.rpm` | `sudo dnf install ./invisibilis-fedora-43-x86_64.rpm` |
| Fedora KDE 44 · Wayland · x86-64 | `invisibilis-fedora-44-x86_64.rpm` | `sudo dnf install ./invisibilis-fedora-44-x86_64.rpm` |
| Windows 10/11 · x64 | `invisibilis-windows-x64.zip` | Exprime et aperi `invisibilis.exe`. <sub>Распакуй весь архив и запусти invisibilis.exe.</sub> |

## Usus · <sub>Управление</sub>

| Actio · <sub>Действие</sub> | Modus · <sub>Управление</sub> |
| --- | --- |
| Instrumenta · <sub>Панель и адресная строка</sub> | `···` / `Ctrl+L` |
| Tabula nova / Claude · <sub>Открыть / закрыть вкладку</sub> | `Ctrl+T` / `Ctrl+W` |
| Ostende vel cela · <sub>Показать / скрыть в трей</sub> | `Meta+Shift+I` (Linux) / `Ctrl+Alt+I` (Windows). Optiones → Clavis universalis <sub>Меняется в настройках.</sub> |
| Modus occultus · <sub>Скрытный режим</sub> | Optiones → Modus occultus <sub>Окно сразу показывается у левого края основного монитора. Когда курсор уходит из окна или окно теряет фокус, оно скрывается.</sub> |
| Fenestra · <sub>Размер и положение</sub> | `Ctrl+Shift+M` <sub>Потяни за угол или верхнюю плашку. ⤢ разворачивает окно, Esc сохраняет.</sub> |
| Visibilitas · <sub>Видимость</sub> | 1–100%. `Ctrl+Shift+0` <sub>Возвращает 100%.</sub> |
| Thema · <sub>Тема</sub> | ☀ / ☾ |
| Scala · <sub>Масштаб</sub> | − / + <sub>Клик по проценту возвращает 100%.</sub> |

Ordo tabularum et tabula activa servantur.
<sub><i>При полном выходе сохраняются адреса вкладок, их порядок и активная вкладка. При запуске страницы загружаются заново.</i></sub>

## Compilatio · <sub>Сборка из исходников</sub>

<details>
<summary>Fedora KDE · Wayland</summary>

```bash
sudo dnf install gcc-c++ cmake ninja-build qt6-qtbase-devel qt6-qtdeclarative-devel qt6-qtwebengine-devel qt6-qtwayland layer-shell-qt-devel kf6-kglobalaccel-devel
git clone https://github.com/DanielSnadon/invisibilis.git
cd invisibilis
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
sudo cmake --install build
/usr/local/bin/invisibilis --version
/usr/local/bin/invisibilis
```

</details>

<details>
<summary>Windows x64 · Qt 6.10, MSVC 2022</summary>

Qt WebEngine, Qt WebChannel et Qt Positioning.

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DCMAKE_PREFIX_PATH="$env:QT_ROOT_DIR"
cmake --build build --config Release
cmake --install build --config Release --prefix staging
```

[Compilatio et distributio · <sub>Сборка и упаковка ZIP</sub>](.github/workflows/release.yml)

</details>
