# ☁️ Cloud File Storage Server

Полноценное облачное хранилище файлов с веб-интерфейсом на C++ и JavaScript.

## 📋 Требования

- **OS:** Linux (Ubuntu 20.04+, Debian 10+) / macOS / Windows (WSL2)
- **Компилятор:** GCC 9+ или Clang 10+
- **C++:** C++17 и выше
- **Зависимости:**
  - SQLite3
  - OpenSSL
  - Crow Framework (header-only)

## 🚀 Быстрый старт

### 1. Установка зависимостей

#### Ubuntu/Debian:
```bash
sudo apt-get update
sudo apt-get install -y \
  build-essential \
  cmake \
  libsqlite3-dev \
  libssl-dev \
  git
```

#### macOS:
```bash
brew install cmake sqlite3 openssl
```

### 2. Подготовка проекта

```bash
# Клонируйте или распакуйте проект
mkdir -p cloud_file_server
cd cloud_file_server

# Создайте структуру директорий
mkdir -p src include build storage/uploads logs frontend

# Скопируйте файлы:
# - main.cpp → src/
# - crow_all.h → include/
# - index.html, styles.css, app.js → frontend/
```

### 3. Скачивание Crow Framework

```bash
# Скачайте crow_all.h и положите в include/
wget https://github.com/CrowCpp/Crow/releases/download/v1.0%2B5/crow_all.h -O include/crow_all.h

# Или вручную скопируйте из репозитория
# https://github.com/CrowCpp/Crow/blob/master/include/crow_all.h
```

### 4. Сборка проекта

#### С помощью Makefile (проще):
```bash
make clean
make
```

#### С помощью CMake:
```bash
cd build
cmake ..
make
cd ..
```

### 5. Создание необходимых директорий

```bash
mkdir -p storage/uploads logs
chmod 755 storage/uploads logs
```

### 6. Запуск сервера

```bash
# Перейдите в корневую папку проекта
./build/cloud_server

# Или через make
make run
```

Сервер запустится на `http://localhost:8080`

## 📁 Структура проекта

```
cloud_file_server/
├── src/
│   └── main.cpp              # Backend на C++
├── include/
│   └── crow_all.h            # Crow Framework (header-only)
├── build/
│   └── cloud_server          # Скомпилированный бинарник
├── storage/
│   └── uploads/              # Хранилище файлов
├── logs/
│   └── server.log            # Логи сервера
├── frontend/
│   ├── index.html            # Главная страница
│   ├── styles.css            # CSS стили
│   └── app.js                # JavaScript приложение
├── CMakeLists.txt            # Конфигурация CMake
├── Makefile                  # Конфигурация Make
└── README.md                 # Этот файл
```

## 🌐 API Endpoints

### 📋 Получить список файлов
```bash
GET /api/files

# Ответ:
[
  {
    "name": "document.pdf",
    "size": 204800,
    "uploaded_at": "2025-01-15 12:30:00"
  }
]
```

### 📤 Загрузить файлы
```bash
POST /api/upload
Content-Type: multipart/form-data

# С помощью curl:
curl -X POST \
  -F "files=@photo.jpg" \
  -F "files=@document.pdf" \
  http://localhost:8080/api/upload
```

### ⬇️ Скачать файл
```bash
GET /api/download?file=document.pdf

# С помощью curl:
curl -o downloaded_file.pdf "http://localhost:8080/api/download?file=document.pdf"
```

## 🔒 Функции безопасности

- ✅ Защита от path traversal (`../`, `..\\`)
- ✅ Ограничение размера файла (5 МБ)
- ✅ Валидация имён файлов
- ✅ Генерация уникальных имён при дублировании
- ✅ Логирование всех операций
- ✅ Потоковое чтение/запись файлов

## 📊 Логирование

Логи сохраняются в `logs/server.log`:

```
[2025-01-17 14:35:22] INFO File uploaded: photo.jpg (200 KB)
[2025-01-17 14:36:10] INFO File downloaded: document.pdf
[2025-01-17 14:37:00] WARNING File too large: bigfile.zip
[2025-01-17 14:38:15] ERROR Failed to save file: permission denied
```

## 🧪 Тестирование

### Загрузка одного файла:
```bash
curl -X POST \
  -F "files=@test.txt" \
  http://localhost:8080/api/upload
```

### Загрузка нескольких файлов:
```bash
curl -X POST \
  -F "files=@file1.jpg" \
  -F "files=@file2.pdf" \
  -F "files=@file3.txt" \
  http://localhost:8080/api/upload
```

### Получение списка файлов:
```bash
curl http://localhost:8080/api/files
```

### Скачивание файла:
```bash
curl -O "http://localhost:8080/api/download?file=test.txt"
```

### Тестирование лимита размера:
```bash
# Создайте файл > 5 МБ
dd if=/dev/zero of=large_file.bin bs=1M count=10

# Попытайтесь загрузить
curl -X POST -F "files=@large_file.bin" http://localhost:8080/api/upload
```

## ⚙️ Конфигурация

Редактируйте параметры в `src/main.cpp`:

```cpp
const std::string STORAGE_DIR = "./storage/uploads";  // Папка хранилища
const std::string LOGS_DIR = "./logs";                // Папка логов
const std::string DB_PATH = "./storage/files.db";     // База данных
const size_t MAX_FILE_SIZE = 5 * 1024 * 1024;        // Лимит (5 МБ)
```

Порт сервера (последняя строка):
```cpp
app.port(8080).multithreaded().run();  // Меняйте 8080 на нужный порт
```

## 🔧 Возможные ошибки и решения

### Ошибка: "crow_all.h: No such file or directory"
```bash
# Убедитесь, что файл скачан и в include/
ls -la include/crow_all.h

# Или скачайте заново
wget https://github.com/CrowCpp/Crow/releases/download/v1.0%2B5/crow_all.h -O include/crow_all.h
```

### Ошибка: "libsqlite3.so: cannot open shared object file"
```bash
# Ubuntu/Debian
sudo apt-get install libsqlite3-dev

# macOS
brew install sqlite3
```

### Ошибка: "Permission denied" при создании файлов
```bash
# Проверьте права на папку storage
chmod 755 storage/uploads
chmod 755 logs
```

### Сервер не запускается на порту 8080
```bash
# Проверьте, занят ли порт
lsof -i :8080

# Или используйте другой порт в коде
# Измените в main.cpp: app.port(3000)
```

## 📈 Производительность

- **Параллельные загрузки:** поддержка неограниченного числа одновременных запросов
- **Потоковая обработка:** эффективное использование памяти для больших файлов
- **Многопоточность:** `multithreaded()` для параллельной обработки
- **БД:** SQLite оптимизирована для этого использования

### Рекомендации для больших нагрузок:

1. Увеличьте число рабочих потоков в коде (Crow по умолчанию использует оптимальное число)
2. Используйте PostgreSQL вместо SQLite для масштабирования
3. Добавьте кэширование (Redis)
4. Используйте reverse proxy (Nginx)
5. Разделите хранилище на несколько дисков

## 🚀 Расширения и улучшения

### 1. Добавить удаление файлов:
```cpp
CROW_ROUTE(app, "/api/delete").methods("POST"_method)
([](const crow::request& req){
    auto filename = crow::json::load(req.body)["file"];
    // Удалить файл и запись в БД
});
```

### 2. Авторизация пользователей:
- Добавить таблицу users в БД
- JWT токены для API
- Разделение файлов по пользователям

### 3. Предпросмотр изображений:
- GET `/api/preview?file=image.jpg&size=200` (thumbnail)

### 4. Версионирование:
- Хранить старые версии с временными метками
- GET `/api/versions?file=document.pdf`

### 5. S3 совместимость:
- Интеграция с MinIO/AWS S3
- Автоматическое резервное копирование

## 📝 Лицензия

Этот проект открыт для использования и модификации.

## 💬 Поддержка

Если возникли проблемы:
1. Проверьте логи: `tail -f logs/server.log`
2. Убедитесь, что все зависимости установлены
3. Попробуйте пересобрать проект: `make clean && make`

---

**Версия:** 1.0  
**Дата:** Январь 2025  
**Статус:** Production Ready ✅