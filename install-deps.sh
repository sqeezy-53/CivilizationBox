#!/bin/sh
# Civilization Box 1.0.0-RC4 — установка зависимостей для Linux x86_64.
#
# Автоматически поддерживаются Arch Linux и CachyOS (оба основаны на pacman).
# Для остальных дистрибутивов скрипт печатает команды ручной установки и не
# обещает совместимость: готовый бинарный файл из релиза собран на Arch/
# CachyOS с Qt 6.12.1, GCC 16.2 (GLIBCXX_3.4.32) и glibc с символами 2.38+.
# На дистрибутивах со старыми системными библиотеками надёжнее собрать из
# исходников (см. README.md, раздел «Сборка из исходников»).
set -eu

die() { echo "Ошибка: $*" >&2; exit 1; }

need() { command -v "$1" >/dev/null 2>&1 || die "нет команды $1"; }

if [ "$(uname -m)" != x86_64 ]; then
    echo "Внимание: сборка рассчитана на Linux x86_64, ваша архитектура: $(uname -m)." >&2
fi

if command -v pacman >/dev/null 2>&1 && [ -e /etc/arch-release -o -e /etc/os-release ] && grep -qiE '^(ID|NAME)=.*(arch|cachyos)' /etc/os-release 2>/dev/null; then
    echo "Обнаружен Arch-семейный дистрибутив (Arch Linux / CachyOS)."
    echo "Устанавливаю: base-devel cmake ninja qt6-base qt6-multimedia qt6-wayland"
    if [ "$(id -u)" -ne 0 ]; then
        echo "Понадобится root. Выполните:"
        echo "  sudo pacman -S --needed base-devel cmake ninja qt6-base qt6-multimedia qt6-wayland"
        exit 1
    fi
    pacman -S --needed base-devel cmake ninja qt6-base qt6-multimedia qt6-wayland
    echo "Готово. Запуск игры: ./run.sh"
    exit 0
fi

# Прочие дистрибутивы: печатаем команды ручной установки без обещаний.
cat >&2 <<'EOF'
Этот скрипт автоматически устанавливает зависимости только для Arch Linux
и CachyOS. Для вашего дистрибутива выполните ручную установку:

  Ubuntu / Debian (24.04+):
    sudo apt install build-essential cmake ninja-build \
        qt6-base-dev qt6-multimedia-dev libpulse0
    (версия Qt в репозиториях может быть старше 6.12 — готовый бинарник
     из релиза требует GLIBCXX_3.4.32 и glibc-символы 2.38+; на старых
     системах собирайте из исходников)

  Fedora (38+):
    sudo dnf install gcc-c++ cmake ninja-build \
        qt6-qtbase-devel qt6-qtmultimedia-devel pulseaudio-libs

  openSUSE Tumbleweed:
    sudo zypper install gcc-c++ cmake ninja \
        libqt6-qtbase6 libqt6-qtmultimedia6

  После установки проверьте запуск:
    ldd ./civilization-box | grep 'не найден'   # должно быть пусто
    ./run.sh

Совместимость этих дистрибутивов не проверялась — при проблемах используйте
сборку из исходников или Arch/CachyOS.
EOF
exit 1
