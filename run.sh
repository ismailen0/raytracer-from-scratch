#!/bin/zsh
# Derle ve çalıştır (SDL3 penceresi açar).
# Kullanım: ./run.sh
set -e
cd "$(dirname "$0")"

clang++ -std=c++17 -O2 -Wall -I/opt/homebrew/include -Iimgui -Iimgui/backends -L/opt/homebrew/lib -lSDL3 -o raytracer main.cpp imgui/imgui.cpp imgui/imgui_draw.cpp imgui/imgui_tables.cpp imgui/imgui_widgets.cpp imgui/backends/imgui_impl_sdl3.cpp imgui/backends/imgui_impl_sdlrenderer3.cpp
./raytracer
