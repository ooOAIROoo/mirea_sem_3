# СиАОД — практические работы, вариант 3

В каталоге находятся два PDF с условиями и две самостоятельные папки с решениями:

- [`part1/`](part1/README.md) — практическая работа 8.1: сжатие и кодирование. Внутри: `report.md` (подробный отчёт Pandoc), `README.md` (краткая теория, описание решения и команды), исходный код и CMake-файл.
- [`part2/`](part2/README.md) — практическая работа 8.2: сокращение переборов динамическим программированием. Внутри — такой же набор файлов.

Из корня репозитория сборка и тестирование:

```bash
cmake -S siaod/pr_4/part1 -B siaod/pr_4/part1/build
cmake --build siaod/pr_4/part1/build
ctest --test-dir siaod/pr_4/part1/build --output-on-failure

cmake -S siaod/pr_4/part2 -B siaod/pr_4/part2/build -DCMAKE_BUILD_TYPE=Release
cmake --build siaod/pr_4/part2/build
ctest --test-dir siaod/pr_4/part2/build --output-on-failure
```

Подробные отчёты написаны для Pandoc и используют стили из корневого `gost-reference.docx`. Для экспорта в Word из корня репозитория:

```bash
pandoc siaod/pr_4/part1/report.md -o siaod/pr_4/part1/report.docx --reference-doc=gost-reference.docx
pandoc siaod/pr_4/part2/report.md -o siaod/pr_4/part2/report.docx --reference-doc=gost-reference.docx
```
