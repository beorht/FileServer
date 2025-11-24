# 🚀 Production Deployment Guide

Полное руководство по развёртыванию Cloud File Server в production окружении.

## 📋 Предусловия

- VPS или выделенный сервер
- Ubuntu 20.04+ / Debian 10+
- Рут доступ или sudo
- Домен (опционально)

## 🔧 Этап 1: Подготовка сервера

### Обновление системы
```bash
sudo apt-get update
sudo apt-get upgrade -y
```

### Установка зависимостей
```bash
sudo apt-get install -y \
  build-essential \
  cmake \
  libsqlite3-dev \
  libssl-dev \
  git \
  nginx \
  curl \
  wget
```

### Создание пользователя для приложения
```bash
sudo useradd -m -s /bin/bash cloudserver
sudo usermod -aG sudo cloudserver
```

## 📂 Этап 2: Развёртывание приложения

### Клонирование/скачивание проекта
```bash
sudo su - cloudserver
cd ~

# Создайте структуру
mkdir -p cloud_file_server/{src,include,build,storage/uploads,logs,frontend}
cd cloud_file_server

# Скопируйте все файлы проекта сюда
# (код, CMakeLists.txt, Makefile, frontend и т.д.)
```

### Скачивание Crow Framework
```bash
wget https://github.com/CrowCpp/Crow/releases/download/v1.0%2B5/crow_all.h -O include/crow_all.h
```

### Сборка проекта
```bash
make clean
make

# Проверка
ls -la build/cloud_server
```

### Проверка запуска
```bash
./build/cloud_server &
sleep 2
curl http://localhost:8080/api/files
jobs
kill %1
```

## 🔌 Этап 3: Настройка Nginx (Reverse Proxy)

### Создание конфигурации Nginx
```bash
sudo nano /etc/nginx/sites-available/cloud-server
```

### Содержимое конфигурации:
```nginx
upstream cloud_backend {
    server 127.0.0.1:8080;
    keepalive 32;
}

server {
    listen 80;
    listen [::]:80;
    server_name your-domain.com;  # Замените на ваш домен

    # Логи
    access_log /var/log/nginx/cloud-server-access.log;
    error_log /var/log/nginx/cloud-server-error.log;

    # Лимиты размера
    client_max_body_size 10M;

    # Gzip сжатие
    gzip on;
    gzip_vary on;
    gzip_types text/plain text/css text/xml text/javascript application/x-javascript application/xml+rss;

    # Статические файлы
    location / {
        root /home/cloudserver/cloud_file_server/frontend;
        try_files $uri /index.html;
    }

    # API endpoints
    location /api/ {
        proxy_pass http://cloud_backend;
        proxy_http_version 1.1;
        proxy_set_header Upgrade $http_upgrade;
        proxy_set_header Connection 'upgrade';
        proxy_set_header Host $host;
        proxy_set_header X-Real-IP $remote_addr;
        proxy_set_header X-Forwarded-For $proxy_add_x_forwarded_for;
        proxy_set_header X-Forwarded-Proto $scheme;
        proxy_cache_bypass $http_upgrade;
        
        # Timeouts для больших файлов
        proxy_connect_timeout 60s;
        proxy_send_timeout 300s;
        proxy_read_timeout 300s;
    }

    # CSS и JS
    location ~* \.(css|js)$ {
        expires 30d;
        add_header Cache-Control "public, immutable";
    }

    # Security headers
    add_header X-Frame-Options "SAMEORIGIN" always;
    add_header X-Content-Type-Options "nosniff" always;
    add_header X-XSS-Protection "1; mode=block" always;
}

# Редирект HTTP на HTTPS (когда будет SSL)
# server {
#     listen 80;
#     listen [::]:80;
#     server_name your-domain.com;
#     return 301 https://$server_name$request_uri;
# }
```

### Активирование конфигурации
```bash
sudo ln -s /etc/nginx/sites-available/cloud-server /etc/nginx/sites-enabled/
sudo nginx -t
sudo systemctl restart nginx
```

## 🔐 Этап 4: SSL Certificate (Let's Encrypt)

### Установка Certbot
```bash
sudo apt-get install -y certbot python3-certbot-nginx
```

### Получение сертификата
```bash
sudo certbot --nginx -d your-domain.com
# Следуйте указаниям wizard'а
# Выберите автоматический редирект на HTTPS
```

### Автоматическое обновление
```bash
sudo systemctl enable certbot.timer
sudo systemctl start certbot.timer
```

## 🛡️ Этап 5: Systemd Service

### Создание service файла
```bash
sudo nano /etc/systemd/system/cloud-server.service
```

### Содержимое service файла:
```ini
[Unit]
Description=Cloud File Server
After=network.target

[Service]
Type=simple
User=cloudserver
WorkingDirectory=/home/cloudserver/cloud_file_server
ExecStart=/home/cloudserver/cloud_file_server/build/cloud_server
Restart=on-failure
RestartSec=10
StandardOutput=append:/home/cloudserver/cloud_file_server/logs/service.log
StandardError=append:/home/cloudserver/cloud_file_server/logs/service-error.log

# Ограничения ресурсов
LimitNOFILE=65535
MemoryLimit=1G

[Install]
WantedBy=multi-user.target
```

### Активирование service
```bash
sudo systemctl daemon-reload
sudo systemctl enable cloud-server
sudo systemctl start cloud-server

# Проверка статуса
sudo systemctl status cloud-server
```

### Полезные команды
```bash
# Просмотр логов
sudo journalctl -u cloud-server -f

# Перезагрузка
sudo systemctl restart cloud-server

# Остановка
sudo systemctl stop cloud-server
```

## 📊 Этап 6: Мониторинг и Логирование

### Настройка ротации логов
```bash
sudo nano /etc/logrotate.d/cloud-server
```

Содержимое:
```
/home/cloudserver/cloud_file_server/logs/*.log {
    daily
    rotate 7
    compress
    delaycompress
    notifempty
    create 0640 cloudserver cloudserver
    sharedscripts
    postrotate
        systemctl reload cloud-server > /dev/null 2>&1 || true
    endscript
}
```

### Просмотр логов
```bash
# Логи приложения
tail -f /home/cloudserver/cloud_file_server/logs/server.log

# Логи systemd
journalctl -u cloud-server -f

# Логи Nginx
tail -f /var/log/nginx/cloud-server-access.log
```

### Проверка дискового пространства
```bash
# Размер хранилища
du -sh /home/cloudserver/cloud_file_server/storage/uploads

# Свободное место на сервере
df -h

# Мониторинг (установите htop)
sudo apt-get install htop
htop
```

## 🔥 Этап 7: Firewall (UFW)

### Базовая настройка
```bash
sudo ufw enable
sudo ufw default deny incoming
sudo ufw default allow outgoing

# Разрешить SSH
sudo ufw allow 22/tcp

# Разрешить HTTP и HTTPS
sudo ufw allow 80/tcp
sudo ufw allow 443/tcp

# Проверка
sudo ufw status
```

## 📈 Этап 8: Оптимизация производительности

### Увеличение лимитов системы
```bash
sudo nano /etc/security/limits.conf
```

Добавьте в конец:
```
cloudserver soft nofile 65535
cloudserver hard nofile 65535
cloudserver soft nproc 65535
cloudserver hard nproc 65535
```

### Оптимизация Nginx
```bash
sudo nano /etc/nginx/nginx.conf
```

В блоке `http`:
```nginx
worker_processes auto;
worker_connections 4096;
keepalive_timeout 65;
sendfile on;
tcp_nopush on;
tcp_nodelay on;
types_hash_max_size 2048;
```

### Увеличение лимитов для больших файлов
Редактируйте `/home/cloudserver/cloud_file_server/src/main.cpp`:

```cpp
const size_t MAX_FILE_SIZE = 100 * 1024 * 1024; // 100 MB
```

Пересоберите проект:
```bash
cd /home/cloudserver/cloud_file_server
make clean
make
sudo systemctl restart cloud-server
```

## 🧪 Этап 9: Тестирование production

### Тест 1: Доступ через HTTPS
```bash
curl https://your-domain.com/api/files
```

### Тест 2: Загрузка файла
```bash
curl -X POST \
  -F "files=@test.txt" \
  https://your-domain.com/api/upload
```

### Тест 3: Нагрузочное тестирование
```bash
# Установите Apache Bench
sudo apt-get install apache2-utils

# Тест 1000 запросов, 50 одновременно
ab -n 1000 -c 50 https://your-domain.com/api/files
```

## 🔒 Этап 10: Безопасность

### Изменение прав доступа
```bash
sudo chown -R cloudserver:cloudserver /home/cloudserver/cloud_file_server
sudo chmod 750 /home/cloudserver/cloud_file_server
sudo chmod 755 /home/cloudserver/cloud_file_server/storage/uploads
```

### Отключение ненужных сервисов
```bash
sudo systemctl disable apache2
sudo systemctl stop apache2
```

### Обновление системы (cron)
```bash
sudo nano /etc/cron.d/apt-updates
```

Добавьте:
```
0 2 * * * root apt-get update && apt-get upgrade -y
```

## 📊 Мониторинг и Здоровье сервера

### Health check endpoint
Добавьте в код:
```cpp
CROW_ROUTE(app, "/health")
([](){
    crow::json::wvalue resp;
    resp["status"] = "ok";
    resp["timestamp"] = crow::utility::get_datetime_str(std::time(nullptr));
    return crow::response(200, resp);
});
```

### Проверка с помощью curl
```bash
curl -I https://your-domain.com/health
```

## 🚀 Окончательная проверка

```bash
# Проверка всех сервисов
sudo systemctl status cloud-server
sudo systemctl status nginx
sudo systemctl status certbot.timer

# Проверка логов
tail -20 /home/cloudserver/cloud_file_server/logs/server.log

# Проверка портов
sudo netstat -tlnp | grep -E ':(80|443|8080)'

# Проверка SSL сертификата
curl -I https://your-domain.com
```

## 🛠️ Обновление приложения

```bash
# Остановка сервиса
sudo systemctl stop cloud-server

# Обновление кода
cd /home/cloudserver/cloud_file_server
git pull origin main

# Пересборка
make clean
make

# Запуск сервиса
sudo systemctl start cloud-server

# Проверка
sudo systemctl status cloud-server
```

## ⚠️ Устранение проблем

### Сервер не запускается
```bash
# Проверьте логи
sudo journalctl -u cloud-server -n 50

# Проверьте порт
sudo lsof -i :8080

# Проверьте права доступа
ls -la /home/cloudserver/cloud_file_server/build/
```

### 413 Payload Too Large
```bash
# Увеличьте лимит в Nginx
# /etc/nginx/sites-available/cloud-server
# client_max_body_size 100M;

sudo systemctl restart nginx
```

### Медленная загрузка
```bash
# Проверьте дисковое пространство
df -h

# Проверьте производительность диска
iostat -x 1 5

# Проверьте процессор
top
```

---

**Готово к production! ✅**

Ваш Cloud File Server теперь работает на собственном домене с SSL, мониторингом и оптимизацией под production нагрузку.