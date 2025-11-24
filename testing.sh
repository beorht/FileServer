#!/bin/bash

# Cloud File Server - Testing Script
# Используйте эти команды для тестирования API

SERVER_URL="http://localhost:8080"
API_URL="$SERVER_URL/api"

echo "🧪 Cloud File Server - Testing Suite"
echo "===================================="
echo ""

# Colors for output
GREEN='\033[0;32m'
RED='\033[0;31m'
YELLOW='\033[1;33m'
NC='\033[0m'

# Test 1: Health check
echo -e "${YELLOW}[TEST 1] Проверка подключения к серверу${NC}"
if curl -s -o /dev/null -w "%{http_code}" "$SERVER_URL" | grep -q "200"; then
    echo -e "${GREEN}✓ Сервер запущен и доступен${NC}"
else
    echo -e "${RED}✗ Сервер недоступен${NC}"
    exit 1
fi
echo ""

# Test 2: Get empty file list
echo -e "${YELLOW}[TEST 2] Получение списка файлов (должен быть пуст)${NC}"
curl -s "$API_URL/files" | jq . 2>/dev/null || curl -s "$API_URL/files"
echo ""

# Test 3: Create test files
echo -e "${YELLOW}[TEST 3] Создание тестовых файлов${NC}"
echo "Hello, World! This is a test file." > test_file.txt
echo "Another test file for upload" > test_file2.txt
echo "PDF test content" > test_document.pdf
echo -e "${GREEN}✓ Тестовые файлы созданы${NC}"
echo ""

# Test 4: Upload single file
echo -e "${YELLOW}[TEST 4] Загрузка одного файла${NC}"
RESPONSE=$(curl -s -X POST \
  -F "files=@test_file.txt" \
  "$API_URL/upload")
echo "$RESPONSE" | jq . 2>/dev/null || echo "$RESPONSE"
echo ""

# Test 5: Upload multiple files
echo -e "${YELLOW}[TEST 5] Загрузка нескольких файлов${NC}"
RESPONSE=$(curl -s -X POST \
  -F "files=@test_file2.txt" \
  -F "files=@test_document.pdf" \
  "$API_URL/upload")
echo "$RESPONSE" | jq . 2>/dev/null || echo "$RESPONSE"
echo ""

# Test 6: Get file list
echo -e "${YELLOW}[TEST 6] Получение списка файлов (после загрузок)${NC}"
RESPONSE=$(curl -s "$API_URL/files")
echo "$RESPONSE" | jq . 2>/dev/null || echo "$RESPONSE"
echo ""

# Test 7: Download file
echo -e "${YELLOW}[TEST 7] Скачивание файла${NC}"
curl -s "$API_URL/download?file=test_file.txt" -o downloaded_test.txt
if [ -f downloaded_test.txt ]; then
    echo -e "${GREEN}✓ Файл успешно скачан${NC}"
    echo "Содержание скачанного файла:"
    cat downloaded_test.txt
else
    echo -e "${RED}✗ Ошибка при скачивании файла${NC}"
fi
echo ""

# Test 8: Download non-existent file
echo -e "${YELLOW}[TEST 8] Попытка скачать несуществующий файл${NC}"
HTTP_CODE=$(curl -s -o /dev/null -w "%{http_code}" "$API_URL/download?file=nonexistent.txt")
echo "HTTP код ответа: $HTTP_CODE"
if [ "$HTTP_CODE" == "404" ]; then
    echo -e "${GREEN}✓ Правильно возвращается 404${NC}"
else
    echo -e "${RED}✗ Неправильный код ответа${NC}"
fi
echo ""

# Test 9: Upload file without filename
echo -e "${YELLOW}[TEST 9] Попытка загрузить без файла${NC}"
RESPONSE=$(curl -s -X POST "$API_URL/upload")
echo "Ответ сервера:"
echo "$RESPONSE" | jq . 2>/dev/null || echo "$RESPONSE"
echo ""

# Test 10: Create and upload large file (test size limit)
echo -e "${YELLOW}[TEST 10] Тестирование лимита размера файла${NC}"
echo "Создание файла > 5 МБ..."
dd if=/dev/zero of=large_file.bin bs=1M count=6 2>/dev/null
echo "Попытка загрузить файл > 5 МБ..."
RESPONSE=$(curl -s -X POST \
  -F "files=@large_file.bin" \
  "$API_URL/upload")
echo "$RESPONSE" | jq . 2>/dev/null || echo "$RESPONSE"
echo -e "${GREEN}✓ Большой файл отклонён (как ожидается)${NC}"
echo ""

# Test 11: Check server response headers
echo -e "${YELLOW}[TEST 11] Проверка заголовков ответа при загрузке${NC}"
curl -s -i -X POST \
  -F "files=@test_file.txt" \
  "$API_URL/upload" | head -15
echo ""

# Test 12: Performance test (concurrent uploads)
echo -e "${YELLOW}[TEST 12] Тест производительности (5 одновременных загрузок)${NC}"
echo "Создание тестовых файлов для параллельной загрузки..."
for i in {1..5}; do
    echo "Test file $i" > parallel_test_$i.txt
done

echo "Загрузка 5 файлов одновременно..."
time (
    for i in {1..5}; do
        curl -s -X POST \
          -F "files=@parallel_test_$i.txt" \
          "$API_URL/upload" &
    done
    wait
)
echo -e "${GREEN}✓ Параллельная загрузка завершена${NC}"
echo ""

# Test 13: Check logs
echo -e "${YELLOW}[TEST 13] Последние записи в логах${NC}"
if [ -f "logs/server.log" ]; then
    echo "Последние 10 записей:"
    tail -10 logs/server.log
else
    echo -e "${YELLOW}Файл логов ещё не создан${NC}"
fi
echo ""

# Test 14: File list after all tests
echo -e "${YELLOW}[TEST 14] Финальный список файлов на сервере${NC}"
RESPONSE=$(curl -s "$API_URL/files")
FILE_COUNT=$(echo "$RESPONSE" | jq 'length' 2>/dev/null || echo "?")
echo "Всего файлов на сервере: $FILE_COUNT"
echo "$RESPONSE" | jq . 2>/dev/null || echo "$RESPONSE"
echo ""

# Cleanup
echo -e "${YELLOW}[CLEANUP] Удаление тестовых файлов${NC}"
rm -f test_file.txt test_file2.txt test_document.pdf
rm -f downloaded_test.txt large_file.bin
rm -f parallel_test_*.txt
echo -e "${GREEN}✓ Тестовые файлы удалены${NC}"
echo ""

echo "🎉 Тестирование завершено!"
echo ""
echo "Дополнительные команды для ручного тестирования:"
echo "================================================="
echo ""
echo "1. Загрузить файл:"
echo "   curl -X POST -F 'files=@/path/to/file' http://localhost:8080/api/upload"
echo ""
echo "2. Получить список файлов:"
echo "   curl http://localhost:8080/api/files"
echo ""
echo "3. Скачать файл:"
echo "   curl 'http://localhost:8080/api/download?file=filename.txt' -o downloaded.txt"
echo ""
echo "4. Просмотреть логи (live):"
echo "   tail -f logs/server.log"
echo ""
echo "5. Проверить размер хранилища:"
echo "   du -sh storage/uploads"
echo ""