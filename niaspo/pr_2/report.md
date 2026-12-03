# Теоретическое введение

`curl` — утилита командной строки для передачи данных по URL. Поддерживает HTTP, HTTPS, FTP, SFTP и другие протоколы. Ключевые опции: `-O` — сохранить с исходным именем, `-o` — с заданным, `-I` — только заголовки, `-L` — следовать редиректам, `-d` — POST-данные, `-u` — авторизация, `--resolve` — подмена DNS, `-w` — вывод времени, `-A` — User-Agent, `-b` — отправка cookie.

# Выполнение работы

## Подготовка

```bash
mkdir -p ~/temp
cd ~/temp
```

## Пункт 1.1. Проверка версии curl

```bash
curl --version
```

**Пояснение:** выводится версия curl, поддерживаемые протоколы и библиотеки.

## Пункт 1.2. Открыть 10 URL

```bash
curl https://example.com
curl https://httpbin.org/get
curl https://httpbin.org/headers
curl https://httpbin.org/user-agent
curl https://httpbin.org/ip
curl https://httpbin.org/uuid
curl https://httpbin.org/html
curl https://httpbin.org/json
curl https://httpbin.org/xml
curl https://httpbin.org/robots.txt
```

**Пояснение:** curl выводит содержимое страниц в консоль. httpbin.org удобен для тестирования.

## Пункт 1.3. Загрузка с опцией `-O`

```bash
curl -O https://example.com/file1.zip -O https://example.com/file2.zip -O https://example.com/file3.zip
```

**Пояснение:** файлы сохраняются с оригинальными именами.

## Пункт 1.4. Загрузка с 3 FTP-серверов

```bash
curl -u anonymous:anonymous -O ftp://ftp.gnu.org/gnu/bash/bash-5.2.tar.gz
curl -u anonymous:anonymous -O ftp://ftp.gnu.org/gnu/coreutils/coreutils-9.4.tar.xz
curl -u anonymous:anonymous -O ftp://ftp.gnu.org/gnu/wget/wget-1.21.4.tar.gz
```

**Пояснение:** скачивание по FTP с анонимным входом. Если сервер не требует авторизации, можно без `-u`.

## Пункт 1.5. Загрузка с опцией `-o`

```bash
curl -o myfile1.zip https://example.com/file1.zip
curl -o myfile2.zip https://example.com/file2.zip
curl -o myfile3.zip https://example.com/file3.zip
```

**Пояснение:** сохранение файлов под заданными именами.

## Пункт 1.6. Сохранение изображений с `-OL`

```bash
curl -OL https://httpbin.org/image/jpeg
curl -OL https://httpbin.org/image/png
curl -OL https://httpbin.org/image/svg
```

**Пояснение:** `-O` сохраняет файл, `-L` следует редиректам.

## Пункт 1.7. Просмотр cookie

```bash
curl --cookie-jar cookies.txt https://httpbin.org/cookies/set?name=value -s -o /dev/null
cat cookies.txt
```

**Пояснение:** cookie сохраняются в файл, затем выводятся командой `cat`.

## Пункт 1.8. Опция `-L`

```bash
curl http://httpbin.org/redirect/1
curl -L http://httpbin.org/redirect/1
```

**Пояснение:** без `-L` curl не выполняет редирект (выводит сообщение о перенаправлении). С `-L` — следует за перенаправлением и выводит конечную страницу.

## Пункт 1.9. Получение заголовков 10 URL

```bash
curl -I https://example.com
curl -I https://httpbin.org
curl -I https://httpbin.org/get
curl -I https://httpbin.org/headers
curl -I https://httpbin.org/ip
curl -I https://httpbin.org/user-agent
curl -I https://httpbin.org/uuid
curl -I https://httpbin.org/html
curl -I https://httpbin.org/json
curl -I https://httpbin.org/xml
```

**Пояснение:** выводятся только HTTP-заголовки.

## Пункт 1.10. POST-запросы

```bash
curl -d "name=John&age=30" https://httpbin.org/post
curl -d '{"name":"John","age":30}' -H "Content-Type: application/json" https://httpbin.org/post
```

**Пояснение:** отправка POST-данных в формате формы и JSON. httpbin.org/post возвращает отправленные данные.

## Пункт 1.11. Авторизация

```bash
curl -u user:passwd https://httpbin.org/basic-auth/user/passwd
```

**Пояснение:** базовая HTTP-авторизация. httpbin.org проверяет логин и пароль.

## Пункт 1.12. Перенаправление с `--resolve`

```bash
curl --resolve example.com:80:127.0.0.1 http://example.com/
```

**Пояснение:** запрос к example.com идёт на локальный адрес 127.0.0.1.

## Пункт 1.13. Вывод времени с `-w`

```bash
curl -w "%{time_total}\n" -o /dev/null -s https://example.com
curl -w "%{time_total}\n" -o /dev/null -s https://httpbin.org/get
curl -w "%{time_total}\n" -o /dev/null -s https://httpbin.org/headers
```

**Пояснение:** выводится общее время выполнения запроса в секундах.

## Пункт 1.14. Имитация браузера с `-A`

```bash
curl -A "Mozilla/5.0 (X11; Linux x86_64) AppleWebKit/537.36" https://httpbin.org/user-agent
```

**Пояснение:** серверу передаётся заданный User-Agent. httpbin.org/user-agent показывает его.

## Пункт 1.15. Отправка cookie при скачивании

```bash
curl -L -b "oraclelicense=a" -O https://download.oracle.com/otn-pub/java/jdk/10.0.2+13/19aef61b38124481863b1413dce1855f/jdk-10.0.2_linux-x64_bin.rpm
```

**Пояснение:** передаётся cookie `oraclelicense=a`, необходимая для загрузки.

## Пункт 1.16. Скачивание без cookie

```bash
curl -L -O https://download.oracle.com/otn-pub/java/jdk/10.0.2+13/19aef61b38124481863b1413dce1855f/jdk-10.0.2_linux-x64_bin.rpm
```

**Пояснение:** без cookie сервер может вернуть ошибку. Сравнить размеры файлов.

## Пункт 1.17. 5 новых опций curl

```bash
curl -C - -O https://example.com/bigfile.zip
curl --limit-rate 100k -O https://example.com/file.zip
curl -x http://proxy:8080 https://example.com
curl --retry 3 -O https://example.com/file.zip
curl -k https://self-signed.example.com
```

**Пояснение:**
- `-C -` — продолжить прерванную загрузку;
- `--limit-rate` — ограничить скорость;
- `-x` — использовать прокси;
- `--retry` — повторить при ошибке;
- `-k` — игнорировать ошибки SSL-сертификата.

# Выводы

В ходе работы получены навыки использования команды `curl` в Arch Linux: проверка версии, загрузка файлов, работа с FTP, cookie, заголовками, POST-запросами, авторизацией, редиректами и User-Agent. Команды выполнялись в bash