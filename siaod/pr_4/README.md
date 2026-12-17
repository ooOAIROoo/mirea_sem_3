# Практические работы 8.1 и 8.2 — СиАОД, вариант 3

В каталоге находятся исходные задания (PDF), программы и отчёты.

| Работа | Реализация | Отчёт | Краткое содержание |
|---|---|---|---|
| 8.1 «Алгоритмы кодирования и сжатия данных» | [`part1/`](part1/README.md) | [`report_pr_8_1.docx`](report_pr_8_1.docx), [`report_pr_8_1.md`](report_pr_8_1.md) | Шеннон—Фано, Хаффман, LZ77 и LZ78; кодирование/декодирование |
| 8.2 «Сокращение числа переборов» | [`part2/`](part2/README.md) | [`report_pr_8_2.docx`](report_pr_8_2.docx), [`report_pr_8_2.md`](report_pr_8_2.md) | Динамическое программирование для наибольшей палиндромной подпоследовательности |

README в папках реализации содержит команды сборки, запуска и перечень вопросов для подготовки к защите. Для сборки обеих работ из корня:

```bash
cmake -S siaod/pr_4/part1 -B siaod/pr_4/part1/build
cmake --build siaod/pr_4/part1/build
ctest --test-dir siaod/pr_4/part1/build --output-on-failure

cmake -S siaod/pr_4/part2 -B siaod/pr_4/part2/build
cmake --build siaod/pr_4/part2/build
ctest --test-dir siaod/pr_4/part2/build --output-on-failure
```

Подробные ограничения и результаты описаны в отчётах. Чтобы пересобрать DOCX после редактирования Markdown, установите `python-docx` (`python -m pip install python-docx`) и выполните `python siaod/pr_4/render_reports.py`. При подготовке к защите читайте README соответствующей части: там перечислены команды и вопросы для повторения.
