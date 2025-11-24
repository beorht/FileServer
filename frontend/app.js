// DOM Elements
const uploadArea = document.getElementById('uploadArea');
const fileInput = document.getElementById('fileInput');
const uploadBtn = document.getElementById('uploadBtn');
const filesList = document.getElementById('filesList');
const progressSection = document.getElementById('progressSection');
const progressFill = document.getElementById('progressFill');
const progressText = document.getElementById('progressText');

// Constants
const MAX_FILE_SIZE = 5 * 1024 * 1024; // 5 MB
const API_BASE = '/api';

// Initialize
document.addEventListener('DOMContentLoaded', () => {
    loadFilesList();
    setupEventListeners();
});

// Event Listeners
function setupEventListeners() {
    uploadBtn.addEventListener('click', () => fileInput.click());
    fileInput.addEventListener('change', handleFileSelection);

    // Drag and drop
    uploadArea.addEventListener('dragover', (e) => {
        e.preventDefault();
        uploadArea.classList.add('dragover');
    });

    uploadArea.addEventListener('dragleave', () => {
        uploadArea.classList.remove('dragover');
    });

    uploadArea.addEventListener('drop', (e) => {
        e.preventDefault();
        uploadArea.classList.remove('dragover');
        handleFiles(e.dataTransfer.files);
    });

    uploadArea.addEventListener('click', () => fileInput.click());
}

// File Selection Handler
function handleFileSelection(e) {
    handleFiles(e.target.files);
}

// Handle Files
function handleFiles(files) {
    if (files.length === 0) return;

    const validFiles = [];
    let errorMsg = '';

    for (let file of files) {
        if (file.size > MAX_FILE_SIZE) {
            errorMsg += `❌ ${file.name} - превышен максимальный размер (5 МБ)\n`;
        } else {
            validFiles.push(file);
        }
    }

    if (errorMsg) {
        alert(errorMsg);
    }

    if (validFiles.length > 0) {
        uploadFiles(validFiles);
    }

    // Reset input
    fileInput.value = '';
}

// Upload Files
function uploadFiles(files) {
    const formData = new FormData();
    
    for (let file of files) {
        formData.append('files', file);
    }

    progressSection.style.display = 'block';
    let progress = 0;

    const xhr = new XMLHttpRequest();

    // Progress tracking
    xhr.upload.addEventListener('progress', (e) => {
        if (e.lengthComputable) {
            progress = (e.loaded / e.total) * 100;
            updateProgress(progress);
        }
    });

    // Success
    xhr.addEventListener('load', () => {
        if (xhr.status === 200) {
            const response = JSON.parse(xhr.responseText);
            updateProgress(100);
            
            setTimeout(() => {
                progressSection.style.display = 'none';
                alert(`✅ ${response.message}`);
                loadFilesList();
            }, 500);
        } else {
            handleUploadError(xhr);
        }
    });

    // Error
    xhr.addEventListener('error', () => {
        handleUploadError(xhr);
    });

    xhr.open('POST', `${API_BASE}/upload`);
    xhr.send(formData);
}

// Update Progress
function updateProgress(percent) {
    progressFill.style.width = percent + '%';
    progressText.textContent = Math.round(percent) + '%';
}

// Handle Upload Error
function handleUploadError(xhr) {
    progressSection.style.display = 'none';
    alert('❌ Ошибка при загрузке файлов. Пожалуйста, попробуйте еще раз.');
    console.error('Upload error:', xhr.statusText);
}

// Load Files List
function loadFilesList() {
    fetch(`${API_BASE}/files`)
        .then(response => response.json())
        .then(files => {
            displayFiles(files);
        })
        .catch(error => {
            console.error('Error loading files:', error);
            filesList.innerHTML = '<p class="empty-message">Ошибка при загрузке списка файлов</p>';
        });
}

// Display Files
function displayFiles(files) {
    if (!files || files.length === 0) {
        filesList.innerHTML = '<p class="empty-message">Файлы не найдены. Загрузите первый файл!</p>';
        return;
    }

    filesList.innerHTML = files.map(file => createFileElement(file)).join('');
    
    // Add event listeners to download buttons
    document.querySelectorAll('.btn-download').forEach(btn => {
        btn.addEventListener('click', (e) => {
            e.preventDefault();
            downloadFile(btn.dataset.filename);
        });
    });
}

// Create File Element
function createFileElement(file) {
    const fileExt = getFileExtension(file.name);
    const fileIcon = getFileIcon(fileExt);
    const fileSize = formatFileSize(file.size);
    const uploadDate = formatDate(file.uploaded_at);

    return `
        <div class="file-item">
            <div style="display: flex; align-items: center; flex: 1; min-width: 0;">
                <span class="file-icon">${fileIcon}</span>
                <div class="file-info">
                    <div class="file-name">${escapeHtml(file.name)}</div>
                    <div class="file-details">
                        <span>📦 ${fileSize}</span>
                        <span>📅 ${uploadDate}</span>
                    </div>
                </div>
            </div>
            <div class="file-actions">
                <a href="#" class="btn btn-download" data-filename="${escapeHtml(file.name)}">⬇️ Скачать</a>
            </div>
        </div>
    `;
}

// Download File
function downloadFile(filename) {
    const link = document.createElement('a');
    link.href = `${API_BASE}/download?file=${encodeURIComponent(filename)}`;
    link.download = filename;
    document.body.appendChild(link);
    link.click();
    document.body.removeChild(link);
}

// Get File Extension
function getFileExtension(filename) {
    const parts = filename.split('.');
    return parts.length > 1 ? parts[parts.length - 1].toLowerCase() : '';
}

// Get File Icon
function getFileIcon(extension) {
    const icons = {
        // Images
        jpg: '🖼️', jpeg: '🖼️', png: '🖼️', gif: '🖼️', webp: '🖼️',
        // Documents
        pdf: '📄', doc: '📝', docx: '📝', txt: '📄', xlsx: '📊', xls: '📊', csv: '📊',
        ppt: '🎯', pptx: '🎯',
        // Archives
        zip: '🗜️', rar: '🗜️', '7z': '🗜️', tar: '🗜️', gz: '🗜️',
        // Video
        mp4: '🎬', avi: '🎬', mkv: '🎬', mov: '🎬', wmv: '🎬',
        // Audio
        mp3: '🎵', wav: '🎵', flac: '🎵', aac: '🎵', m4a: '🎵',
        // Code
        js: '⚙️', py: '🐍', cpp: '⚙️', c: '⚙️', java: '☕', html: '🌐', css: '🎨', php: '🐘',
    };
    
    return icons[extension] || '📦';
}

// Format File Size
function formatFileSize(bytes) {
    const units = ['B', 'KB', 'MB', 'GB'];
    let size = bytes;
    let unitIdx = 0;

    while (size >= 1024 && unitIdx < 3) {
        size /= 1024;
        unitIdx++;
    }

    return size.toFixed(2) + ' ' + units[unitIdx];
}

// Format Date
function formatDate(dateString) {
    const date = new Date(dateString);
    const now = new Date();
    const diff = now - date;

    // Minutes
    if (diff < 60 * 1000) {
        return 'только что';
    }

    // Hours
    if (diff < 60 * 60 * 1000) {
        const hours = Math.floor(diff / (60 * 1000));
        return `${hours} мин назад`;
    }

    // Days
    if (diff < 24 * 60 * 60 * 1000) {
        const hours = Math.floor(diff / (60 * 60 * 1000));
        return `${hours}ч назад`;
    }

    // Format: DD.MM.YYYY HH:MM
    const day = String(date.getDate()).padStart(2, '0');
    const month = String(date.getMonth() + 1).padStart(2, '0');
    const year = date.getFullYear();
    const hours = String(date.getHours()).padStart(2, '0');
    const minutes = String(date.getMinutes()).padStart(2, '0');

    return `${day}.${month}.${year} ${hours}:${minutes}`;
}

function deleteFile(filename) {
    if (!confirm('Вы уверены, что хотите удалить этот файл?')) {
        return;
    }
    
    fetch('/api/delete', {
        method: 'DELETE',
        headers: {'Content-Type': 'application/json'},
        body: JSON.stringify({file: filename})
    })
    .then(res => res.json())
    .then(data => {
        if (data.status === 'success') {
            alert('✅ Файл удалён');
            loadFilesList();
        }
    })
    .catch(e => alert('❌ Ошибка: ' + e.message));
}

function searchFiles(query) {
    fetch(`/api/search?q=${encodeURIComponent(query)}`)
        .then(res => res.json())
        .then(files => displayFiles(files))
        .catch(e => console.error('Search error:', e));
}

// Escape HTML
function escapeHtml(text) {
    const div = document.createElement('div');
    div.textContent = text;
    return div.innerHTML;
}

// Refresh files every 30 seconds
setInterval(loadFilesList, 30000);