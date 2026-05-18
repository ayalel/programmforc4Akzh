# Задание 3: Docker + Apache

## 1. Сборка образа

Откройте терминал в папке с файлами `Dockerfile` и `index.html`.

Если работа выполняется в Windows, а Docker установлен внутри WSL, откройте терминал Ubuntu/WSL и перейдите в папку проекта:

```bash
cd "/mnt/c/Users/nagia/Desktop/Часть 4"
```

Проверьте, что Docker установлен и запущен:

```bash
docker --version
docker ps
```

Выполните команду:

```bash
docker build -t apache-student .
```

Где:

- `docker build` - команда сборки Docker-образа.
- `-t apache-student` - имя создаваемого образа.
- `.` - текущая папка, где находится `Dockerfile`.

## 2. Запуск контейнера

Если контейнер с таким именем уже существует, удалите его:

```bash
docker rm -f apache-container
```

Запустите контейнер:

```bash
docker run -d --name apache-container -p 8080:8080 apache-student
```

Где:

- `-d` - запуск в фоновом режиме.
- `--name apache-container` - имя контейнера.
- `-p 8080:8080` - проброс порта 8080 с компьютера на порт 8080 внутри контейнера.
- `apache-student` - имя образа.

## 3. Проверка работы

Откройте браузер и перейдите по адресу:

```text
http://localhost:8080
```

Если всё настроено правильно, появится приветственная страница Apache.

Также можно проверить через терминал:

```bash
docker ps
docker logs apache-container
curl http://localhost:8080
```

## 4. Остановка и удаление контейнера

Остановить контейнер:

```bash
docker stop apache-container
```

Удалить контейнер:

```bash
docker rm apache-container
```

Удалить образ:

```bash
docker rmi apache-student
```
