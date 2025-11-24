# ⚡ Cloud File Server - Quick Start (5 минут)

Самый быстрый способ запустить приложение локально.

## 📦 Что вы получите

✅ Полнофункциональное облачное хранилище файлов  
✅ Веб-интерфейс с drag-and-drop  
✅ REST API для программного доступа  
✅ Логирование всех операций  
✅ SQLite база данных  
✅ Production-ready код на C++

## 🚀 Установка (один раз)

### Шаг 1: Системные зависимости

**Ubuntu/Debian:**
```bash
sudo apt-get install -y build-essential cmake libsqlite3-dev libssl-dev git
```

**macOS:**
```bash
brew install cmake sqlite3 openssl
```

**Windows (WSL2):**
```bash
# Используйте Ubuntu инструкции выше
```

### Шаг 2: Подготовка проекта

```bash
# Создайте папку проекта
mkdir cloud_file_server && cd cloud_file_server

# Создайте структуру
mkdir -p src include build storage/uploads logs frontend

# Скопируйте все файлы проекта из артефактов:
# - main.cpp → src/
# - CMakeLists.txt → ./
# - Makefile → ./
# - index.html, app.js, styles.css → frontend/
```

### Шаг 3: Скачайте Crow Framework

```bash
wget https://github.com/CrowCpp/Crow/releases/download/v1.0%2B5/crow_all.h \
    -O include/crow_all.h
```

### Шаг 4: Сборка проекта

```bash
# Способ 1: С помощью Makefile (проще)
make clean && make

# Способ 2: С помощью CMake
cd build && cmake .. && make && cd ..
```

✅ Готово! Бинарник готов в `build/cloud_server`

## 🏃 Быстрый запуск

```bash
# Запустите сервер
./build/cloud_server

# Вы должны увидеть:
# [2025-01-17 14:00:00] INFO Cloud File Server started
```

Откройте браузер: **http://localhost:8080**

## ✨ Что вы можете делать

### 📤 Загрузить файлы
- Перетащите файлы в зону загрузки
- Или нажмите кнопку "Выбрать файлы"
- Видите прогресс-бар в реальном времени

### 📋 Просмотреть список файлов
- Все загруженные файлы видны в таблице
- Показывается размер и дата загрузки
- Автоматическое обновление каждые 30 сек

### ⬇️ Скачать файлы
- Нажмите кнопку "Скачать" на файле
- Файл сохранится на ваш компьютер

## 🔌 API примеры

### Получить список файлов
```bash
curl http://localhost:8080/api/files
```

### Загрузить файл
```bash
curl -X POST -F "files=@myfile.pdf" http://localhost:8080/api/upload
```

### Скачать файл
```bash
curl "http://localhost:8080/api/download?file=myfile.pdf" -o myfile.pdf
```

## 📁 Структура проекта (итоговая)

```
cloud_file_server/
├── src/
│   └── main.cpp              # 💻 Backend (500+ строк)
├── include/
│   └── crow_all.h            # 🔧 Framework
├── build/
│   └── cloud_server          # 🏃 Скомпилированное приложение
├── storage/
│   └── uploads/              # 📁 Ваши загруженные файлы
├── logs/
│   └── server.log            # 📊 Логи действий
├── frontend/
│   ├── index.html            # 🌐 Главная страница
│   ├── styles.css            # 🎨 Красивые стили
│   └── app.js                # ⚙️ JavaScript логика
├── CMakeLists.txt            # 🛠️ Конфиг CMake
├── Makefile                  # 🛠️ Конфиг Make
└── README.md                 # 📖 Документация
```

## 🧪 Тестирование

### Тест 1: Загрузить несколько файлов
```bash
echo "File 1" > test1.txt
echo "File 2" > test2.txt
curl -X POST \
  -F "files=@test1.txt" \
  -F "files=@test2.txt" \
  http://localhost:8080/api/upload
```

### Тест 2: Проверить список
```bash
curl http://localhost:8080/api/files | jq .
```

### Тест 3: Скачать файл
```bash
curl "http://localhost:8080/api/download?file=test1.txt" -o downloaded.txt
cat downloaded.txt
```

### Тест 4: Проверить логи
```bash
tail -20 logs/server.log
```

## 🛑 Остановка сервера

```bash
# Сервер работает на переднем плане
# Нажмите: Ctrl+C

# Или из другого терминала:
pkill -f cloud_server
```

## 🔧 Если что-то не работает

### Ошибка: "crow_all.h: No such file"
```bash
# Убедитесь, что файл скачан
ls -la include/crow_all.h

# Или скачайте заново
wget https://github.com/CrowCpp/Crow/releases/download/v1.0%2B5/crow_all.h \
    -O include/crow_all.h
```

### Ошибка: "cannot find -lsqlite3"
```bash
# Ubuntu/Debian
sudo apt-get install libsqlite3-dev

# macOS
brew install sqlite3
```

### Ошибка: "Port 8080 already in use"
```bash
# Проверьте, что использует порт
lsof -i :8080

# Или используйте другой порт
# Отредактируйте последнюю строку в src/main.cpp:
# app.port(3000).multithreaded().run();
```

### Приложение медленное
```bash
# Проверьте дисковое пространство
df -h

# Проверьте размер файлов
du -sh storage/uploads/

# Проверьте процессы
top
```

## 📊 Логирование

Все события логируются в `logs/server.log`:

```
[2025-01-17 14:35:22] INFO Cloud File Server started
[2025-01-17 14:35:30] INFO File uploaded: photo.jpg (200 KB)
[2025-01-17 14:35:45] INFO File downloaded: photo.jpg
[2025-01-17 14:36:00] WARNING File too large: bigfile.zip (8 MB)
[2025-01-17 14:36:15] ERROR Cannot read file: missing.txt
```

## 🔒 Безопасность по умолчанию

- ✅ Защита от path traversal (`../`, `..\\`)
- ✅ Максимальный размер файла: 5 МБ
- ✅ Генерация уникальных имён
- ✅ Потоковое чтение/запись (безопасно для памяти)
- ✅ Валидация всех входных данных

## 📈 Что дальше?

### 1. Настроить параметры
Отредактируйте `src/main.cpp`:
```cpp
const size_t MAX_FILE_SIZE = 5 * 1024 * 1024;  // Макс размер (5 МБ)
const std::string STORAGE_DIR = "./storage/uploads";  // Папка хранилища
```

### 2. Запустить в production
Следуйте гайду: **Production Deployment Guide**

### 3. Добавить функции
Примеры добавления:
- ❌ Удаление файлов
- 👤 Авторизация пользователей  
- 🔍 Поиск файлов
- 📸 Предпросмотр изображений
- ☁️ S3 интеграция

### 4. Масштабирование
- PostgreSQL вместо SQLite
- Redis кэширование
- Nginx reverse proxy
- Docker контейнеризация

## 🎓 Обучение

### Понимание кода

1. **main.cpp** - Backend (C++)
   - Logger класс (логирование)
   - Database класс (работа с БД)
   - HTTP маршруты (API endpoints)
   - Файловые операции

2. **app.js** - Frontend (JavaScript)
   - Загрузка файлов
   - Получение списка
   - Скачивание
   - UI обновления

3. **index.html** - Структура
   - Форма загрузки
   - Таблица файлов
   - Прогресс-бар

## 📚 Полная документация

- 📖 **README.md** - Развёрнутое руководство
- 🏗️ **Architecture** - Архитектура проекта
- 🚀 **Deployment** - Production развёртывание
- 🧪 **Testing** - Примеры тестирования

## 💡 Советы профессионалов

```bash
# Мониторьте логи в реальном времени
tail -f logs/server.log

# Проверяйте размер хранилища
watch -n 5 'du -sh storage/uploads/'

# Смотрите активные подключения
watch -n 1 'netstat -tnp | grep cloud_server'

# Запустите с профилированием (Linux)
perf record ./build/cloud_server
perf report
```

## ✅ Готово!

Поздравляем! Ваше облачное хранилище работает. 🎉

### Дальше:
1. Откройте http://localhost:8080 в браузере
2. Загрузите несколько файлов
3. Скачайте их обратно
4. Изучите логи
5. Экспериментируйте с API

**Если нужна помощь:**
- Проверьте логи: `tail logs/server.log`
- Читайте полную документацию
- Тестируйте через curl команды

Удачи! 🚀