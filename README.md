# invisibilis

Navigator discretus pro Fedora KDE Plasma 6 (Wayland).
<sub><i>Минималистичный браузер для Fedora KDE Plasma 6 (Wayland).</i></sub>

## Institutio · <sub>Установка</sub>

```bash
sudo dnf install gcc-c++ cmake ninja-build qt6-qtbase-devel qt6-qtdeclarative-devel qt6-qtwebengine-devel qt6-qtwayland layer-shell-qt-devel kf6-kglobalaccel-devel
git clone https://github.com/DanielSnadon/invisibilis.git
cd invisibilis
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
sudo cmake --install build
invisibilis
```

Institutio tabulam `invisibilis.desktop` in indicem applicationum addit, ut portale XDG navigatorem agnoscat.
<sub><i>Установка добавляет invisibilis.desktop в меню приложений. Этот файл нужен XDG Desktop Portal, чтобы распознать приложение. При запуске сборки без установленного файла портал может вывести «App info not found».</i></sub>

## Renovatio · <sub>Обновление</sub>

Claude navigatorem per iconem systematis et ex directorio proiecti procede.
<sub><i>Выйди из браузера через значок в трее и выполни команды в папке проекта.</i></sub>

```bash
git switch main &&
git pull --ff-only &&
cmake -S . -B build &&
cmake --build build &&
sudo cmake --install build --prefix /usr/local &&
/usr/local/bin/invisibilis --version &&
/usr/local/bin/invisibilis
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
| Thema <sub>Светлая и тёмная тема</sub> | ☀ / ☾ <sub>В нижней панели. Тема сохраняется.</sub> |
| Scala paginae <sub>Масштаб страницы</sub> | − / + <sub>Масштаб текущей вкладки. Нажми на процент, чтобы вернуть 100%.</sub> |
| Fenestra <sub>Размер и положение окна</sub> | Optiones → Fenestra / `Ctrl+Shift+M` <sub>Потяни за угол, чтобы изменить размер, или за верхнюю плашку, чтобы переместить окно. Кнопка ⤢ разворачивает его во всю рабочую область. ✓ или Esc завершает настройку.</sub> |
| Modus occultus <sub>Скрытный режим</sub> | Optiones → Modus occultus <sub>Окно проявляется за одну секунду при наведении на левый край основного монитора. После ухода указателя или потери фокуса оно плавно скрывается.</sub> |

Visibilitas: 1–100%.
<sub><i>Видимость страницы, нижней панели и кнопки «…» регулируется от 1 до 100%. Ctrl+L открывает панель при любой видимости.</i></sub>

Clavis, visibilitas, modus occultus, situs et magnitudo fenestrae servantur.
<sub><i>Хоткей, видимость, скрытный режим, положение и размер окна сохраняются между запусками.</i></sub>
