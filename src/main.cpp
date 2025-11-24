#include "crow_all.h"
#include <filesystem>
#include <chrono>
#include <fstream>
#include <sstream>
#include <vector>
#include <iomanip>
#include <sqlite3.h>

namespace fs = std::filesystem;

// Constants
const std::string STORAGE_DIR = "./storage/uploads";
const std::string LOGS_DIR = "./logs";
const std::string DB_PATH = "./storage/files.db";
const size_t MAX_FILE_SIZE = 5 * 1024 * 1024; // 5 MB

// Logger utility
class Logger {
public:
    static void init() {
        fs::create_directories(LOGS_DIR);
    }

    static void log(const std::string& level, const std::string& message) {
        auto now = std::chrono::system_clock::now();
        auto time = std::chrono::system_clock::to_time_t(now);
        std::stringstream ss;
        ss << std::put_time(std::localtime(&time), "%Y-%m-%d %H:%M:%S");
        
        std::string logMsg = "[" + ss.str() + "] " + level + " " + message;
        std::cout << logMsg << std::endl;
        
        std::ofstream logFile(LOGS_DIR + "/server.log", std::ios::app);
        logFile << logMsg << std::endl;
        logFile.close();
    }
};

// Database utility
class Database {
public:
    static void init() {
        sqlite3* db;
        char* errMsg = nullptr;
        
        int rc = sqlite3_open(DB_PATH.c_str(), &db);
        if (rc) {
            Logger::log("ERROR", "Cannot open database");
            return;
        }

        const char* sql = R"(
            CREATE TABLE IF NOT EXISTS files (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                name TEXT NOT NULL,
                original_name TEXT NOT NULL,
                size INTEGER NOT NULL,
                uploaded_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
                file_path TEXT NOT NULL
            );
        )";

        rc = sqlite3_exec(db, sql, nullptr, nullptr, &errMsg);
        if (rc != SQLITE_OK) {
            Logger::log("ERROR", "SQL error: " + std::string(errMsg));
            sqlite3_free(errMsg);
        }

        sqlite3_close(db);
    }

    static void addFile(const std::string& name, const std::string& origName, 
                       size_t size, const std::string& path) {
        sqlite3* db;
        sqlite3_stmt* stmt;
        
        sqlite3_open(DB_PATH.c_str(), &db);
        
        const char* sql = "INSERT INTO files (name, original_name, size, file_path) VALUES (?, ?, ?, ?);";
        sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
        
        sqlite3_bind_text(stmt, 1, name.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 2, origName.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_int64(stmt, 3, size);
        sqlite3_bind_text(stmt, 4, path.c_str(), -1, SQLITE_TRANSIENT);
        
        sqlite3_step(stmt);
        sqlite3_finalize(stmt);
        sqlite3_close(db);
    }

    static std::vector<crow::json::wvalue> getFiles() {
        std::vector<crow::json::wvalue> files;
        sqlite3* db;
        sqlite3_stmt* stmt;
        
        sqlite3_open(DB_PATH.c_str(), &db);
        
        const char* sql = "SELECT name, size, uploaded_at FROM files ORDER BY uploaded_at DESC;";
        sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
        
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            crow::json::wvalue file;
            file["name"] = std::string(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0)));
            file["size"] = sqlite3_column_int64(stmt, 1);
            file["uploaded_at"] = std::string(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2)));
            files.push_back(file);
        }
        
        sqlite3_finalize(stmt);
        sqlite3_close(db);
        
        return files;
    }

    static bool fileExists(const std::string& name) {
        sqlite3* db;
        sqlite3_stmt* stmt;
        
        sqlite3_open(DB_PATH.c_str(), &db);
        const char* sql = "SELECT COUNT(*) FROM files WHERE name = ?;";
        sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
        sqlite3_bind_text(stmt, 1, name.c_str(), -1, SQLITE_TRANSIENT);
        
        bool exists = false;
        if (sqlite3_step(stmt) == SQLITE_ROW) {
            exists = sqlite3_column_int(stmt, 0) > 0;
        }
        
        sqlite3_finalize(stmt);
        sqlite3_close(db);
        
        return exists;
    }

    static std::string getFilePath(const std::string& name) {
        sqlite3* db;
        sqlite3_stmt* stmt;
        std::string path;
        
        sqlite3_open(DB_PATH.c_str(), &db);
        const char* sql = "SELECT file_path FROM files WHERE name = ?;";
        sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
        sqlite3_bind_text(stmt, 1, name.c_str(), -1, SQLITE_TRANSIENT);
        
        if (sqlite3_step(stmt) == SQLITE_ROW) {
            path = std::string(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0)));
        }
        
        sqlite3_finalize(stmt);
        sqlite3_close(db);
        
        return path;
    }
};

// Utility functions
std::string sanitizeFilename(const std::string& filename) {
    std::string result = filename;
    // Remove path traversal attempts
    size_t pos;
    while ((pos = result.find("../")) != std::string::npos) {
        result.erase(pos, 3);
    }
    while ((pos = result.find("..\\")) != std::string::npos) {
        result.erase(pos, 3);
    }
    return result;
}

std::string generateUniqueName(const std::string& filename) {
    if (!Database::fileExists(filename)) {
        return filename;
    }
    
    size_t dotPos = filename.rfind('.');
    std::string name = (dotPos != std::string::npos) ? filename.substr(0, dotPos) : filename;
    std::string ext = (dotPos != std::string::npos) ? filename.substr(dotPos) : "";
    
    for (int i = 1; i < 1000; ++i) {
        std::string newName = name + "_" + std::to_string(i) + ext;
        if (!Database::fileExists(newName)) {
            return newName;
        }
    }
    return filename;
}

std::string formatFileSize(size_t bytes) {
    const char* units[] = {"B", "KB", "MB", "GB"};
    double size = bytes;
    int unitIdx = 0;
    
    while (size >= 1024 && unitIdx < 3) {
        size /= 1024;
        unitIdx++;
    }
    
    std::stringstream ss;
    ss << std::fixed << std::setprecision(2) << size << " " << units[unitIdx];
    return ss.str();
}

int main() {
    crow::SimpleApp app;

    // Initialize
    fs::create_directories(STORAGE_DIR);
    Logger::init();
    Database::init();

    Logger::log("INFO", "Cloud File Server started");

    // GET /api/files - List all files
    CROW_ROUTE(app, "/api/files")
    ([](){
        auto files = Database::getFiles();
        crow::json::wvalue response;
        response = files;
        return crow::response(200, response);
    });

    // POST /api/upload - Upload file
    CROW_ROUTE(app, "/api/upload")
        .methods("POST"_method)
    ([](const crow::request& req){
        auto parts = crow::multipart::load(req.body, req.get_header_value("Content-Type"));
        
        crow::json::wvalue response;
        int uploadedCount = 0;
        int failedCount = 0;

        for (auto& part : parts) {
            if (part.name == "files") {
                std::string filename = sanitizeFilename(part.filename);
                
                if (filename.empty()) {
                    failedCount++;
                    continue;
                }

                if (part.body.size() > MAX_FILE_SIZE) {
                    Logger::log("WARNING", "File too large: " + filename);
                    failedCount++;
                    continue;
                }

                std::string uniqueName = generateUniqueName(filename);
                std::string filePath = STORAGE_DIR + "/" + uniqueName;

                try {
                    std::ofstream file(filePath, std::ios::binary);
                    file.write(part.body.data(), part.body.size());
                    file.close();

                    Database::addFile(uniqueName, filename, part.body.size(), filePath);
                    Logger::log("INFO", "File uploaded: " + uniqueName + " (" + formatFileSize(part.body.size()) + ")");
                    uploadedCount++;
                } catch (const std::exception& e) {
                    Logger::log("ERROR", "Failed to save file: " + std::string(e.what()));
                    failedCount++;
                }
            }
        }

        response["status"] = "success";
        response["uploaded"] = uploadedCount;
        response["failed"] = failedCount;
        response["message"] = std::to_string(uploadedCount) + " file(s) uploaded successfully";

        return crow::response(200, response);
    });

    // GET /api/download - Download file
    CROW_ROUTE(app, "/api/download")
    ([](const crow::request& req){
        auto filename = req.url_params.get("file");
        
        if (!filename) {
            return crow::response(400, crow::json::wvalue{{"error", "Missing file parameter"}});
        }

        std::string sanitized = sanitizeFilename(filename);
        
        if (!Database::fileExists(sanitized)) {
            Logger::log("WARNING", "Download attempt for non-existent file: " + sanitized);
            return crow::response(404, crow::json::wvalue{{"error", "File not found"}});
        }

        std::string filePath = Database::getFilePath(sanitized);

        if (!fs::exists(filePath)) {
            Logger::log("ERROR", "File exists in DB but not on disk: " + filePath);
            return crow::response(404, crow::json::wvalue{{"error", "File not found"}});
        }

        try {
            std::ifstream file(filePath, std::ios::binary);
            std::stringstream buffer;
            buffer << file.rdbuf();
            file.close();

            auto response = crow::response(buffer.str());
            response.set_header("Content-Disposition", "attachment; filename=\"" + sanitized + "\"");
            response.set_header("Content-Type", "application/octet-stream");

            Logger::log("INFO", "File downloaded: " + sanitized);
            return response;
        } catch (const std::exception& e) {
            Logger::log("ERROR", "Failed to download file: " + std::string(e.what()));
            return crow::response(500, crow::json::wvalue{{"error", "Server error"}});
        }
    });

    // Serve static files
    CROW_ROUTE(app, "/")
    ([](){
        auto indexPath = "./frontend/index.html";
        if (fs::exists(indexPath)) {
            std::ifstream file(indexPath);
            std::stringstream buffer;
            buffer << file.rdbuf();
            auto response = crow::response(buffer.str());
            response.set_header("Content-Type", "text/html");
            return response;
        }
        return crow::response(404);
    });

    CROW_ROUTE(app, "/styles.css")
    ([](){
        auto cssPath = "./frontend/styles.css";
        if (fs::exists(cssPath)) {
            std::ifstream file(cssPath);
            std::stringstream buffer;
            buffer << file.rdbuf();
            auto response = crow::response(buffer.str());
            response.set_header("Content-Type", "text/css");
            return response;
        }
        return crow::response(404);
    });

    CROW_ROUTE(app, "/app.js")
    ([](){
        auto jsPath = "./frontend/app.js";
        if (fs::exists(jsPath)) {
            std::ifstream file(jsPath);
            std::stringstream buffer;
            buffer << file.rdbuf();
            auto response = crow::response(buffer.str());
            response.set_header("Content-Type", "application/javascript");
            return response;
        }
        return crow::response(404);
    });

    app.port(8080).multithreaded().run();
    
    return 0;
}