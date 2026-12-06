## Biblioteka zewnetrzna

W projekcie wykorzystano biblioteke **ncurses**

Biblioteka jest wykrywana przez CMake:

```
find_package(Curses REQUIRED)
```


## Deklaracja wykorzystanych narzędzi

### Srodowisko i narzedzia

| Narzedzie | Wersja | Wykorzystanie |
|---|---|---|
| NixOS (Linux 7.3.7, x86_64) | unstable | środowisko pracy |
| CLion | 2026.2.4.1 | edycja kodu, uruchamianie |
| GCC | 16.2.0 | kompilacja kodu C |
| CMake | 4.5.0 | system budowy |
| ncurses | 6.6 | interfejs TUI |
| Git | 2.56.1 | kontrola wersji |

### Wykorzystanie AI / LLM

- Narzedzie: OpenCode
- Model: DeepSeek V4.1 Flash Free
- Zakres wykorzystania: przeglad kodu, analiza wymagan projektowych, wskazywanie bledow oraz sugestie poprawek.

