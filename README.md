# invisibilis

Navigator obscurus et discretus pro Fedora KDE Plasma 6 (Wayland).
<sub><i>Тёмный минималистичный браузер для Fedora KDE Plasma 6 (Wayland).</i></sub>

## Institutio · <sub>Установка</sub>

```bash
sudo dnf install gcc-c++ cmake ninja-build qt6-qtbase-devel qt6-qtdeclarative-devel qt6-qtwebengine-devel qt6-qtwayland layer-shell-qt-devel kf6-kglobalaccel-devel
git clone https://github.com/DanielSnadon/invisibilis.git
cd invisibilis
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/invisibilis
```

Ad indicem applicationum · <sub>В меню приложений</sub>

```bash
sudo cmake --install build
```

## Usus · <sub>Управление</sub>

| Actio <sub>Действие</sub> | Modus <sub>Управление</sub> |
| --- | --- |
| Tabula inferior <sub>Нижняя панель</sub> | `···` · Angulus superior dexter <sub>Правый верхний угол</sub> |
| Inscriptio vel quaestio <sub>Адрес или поиск</sub> | `Ctrl+L` |
| Tabula nova / Claude tabulam <sub>Новая / закрыть вкладку</sub> | `Ctrl+T` / `Ctrl+W` |
| Renova / Claude instrumenta <sub>Обновить / закрыть панель</sub> | `Ctrl+R` / `Esc` |
| Ostende vel cela <sub>Показать / скрыть в трей</sub> | `Meta+Shift+I` · Optiones → Clavis universalis <sub>Меняется в настройках. Meta — клавиша Win.</sub> |
| Visibilitas plena <sub>Вернуть 100% видимости</sub> | `Ctrl+Shift+0` · Plena visibilitas <sub>Или пункт «Видимость 100%» в меню значка трея.</sub> |
| Modus occultus <sub>Скрытный режим</sub> | Optiones → Modus occultus <sub>Спрячь окно и задержи указатель у левого края основного монитора. Окно скрывается после ухода указателя или потери фокуса.</sub> |

Visibilitas: 1–100%. Signum trium punctorum opacum manet.
<sub><i>Видимость страницы и нижней панели регулируется от 1 до 100%. Три точки остаются непрозрачными.</i></sub>

Clavis, visibilitas et modus occultus servantur.
<sub><i>Хоткей, видимость и скрытный режим сохраняются между запусками.</i></sub>
