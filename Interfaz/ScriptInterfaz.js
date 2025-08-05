document.addEventListener('DOMContentLoaded', function() {
    // Cargar información del sistema al iniciar
    loadSystemInfo();
    
    // Configurar el formulario de subida
    const uploadForm = document.getElementById('uploadForm');
    const fileInput = document.getElementById('fileInput');
    const submitBtn = document.getElementById('submitBtn');
    const btnText = document.getElementById('btnText');
    const spinner = document.getElementById('spinner');
    const uploadResult = document.getElementById('uploadResult');
    const resultAlert = document.getElementById('resultAlert');
    const resultIcon = document.getElementById('resultIcon');
    const resultText = document.getElementById('resultText');
    const fileDetails = document.getElementById('fileDetails');
    const fileName = document.getElementById('fileName');
    const fileSize = document.getElementById('fileSize');
    const freeSpace = document.getElementById('freeSpace');
    
    uploadForm.addEventListener('submit', async function(e) {
        e.preventDefault();
        
        if (!fileInput.files.length) {
            showAlert('Por favor seleccione un archivo', 'error');
            return;
        }
        
        const file = fileInput.files[0];
        
        // Mostrar estado de carga
        submitBtn.disabled = true;
        btnText.textContent = 'Subiendo...';
        spinner.classList.remove('hidden');
        uploadResult.classList.add('hidden');
        
        try {
            const formData = new FormData();
            formData.append('file', file);
            
            const response = await fetch('/api/spiffs/upload', {
                method: 'POST',
                body: formData
            });
            
            const result = await response.json();
            
            if (result.success) {
                showAlert(result.message || 'Archivo subido correctamente', 'success');
                
                // Mostrar detalles del archivo
                fileName.textContent = result.filename || file.name;
                fileSize.textContent = formatBytes(result.size || file.size);
                freeSpace.textContent = formatBytes(result.freeSpace);
                fileDetails.classList.remove('hidden');
                
                // Actualizar información del sistema
                loadSystemInfo();
            } else {
                showAlert(result.error || 'Error al subir el archivo', 'error');
                fileDetails.classList.add('hidden');
            }
        } catch (error) {
            showAlert('Error de conexión: ' + error.message, 'error');
            fileDetails.classList.add('hidden');
        } finally {
            // Restaurar estado del botón
            submitBtn.disabled = false;
            btnText.textContent = 'Subir Archivo';
            spinner.classList.add('hidden');
        }
    });
    
    function showAlert(message, type) {
        uploadResult.classList.remove('hidden');
        resultAlert.className = 'alert alert-' + type;
        
        // Configurar icono según tipo
        if (type === 'success') {
            resultIcon.innerHTML = '✓';
        } else {
            resultIcon.innerHTML = '✗';
        }
        
        resultText.textContent = message;
    }
    
    async function loadSystemInfo() {
        try {
            const response = await fetch('/api/system/info');
            const data = await response.json();
            
            let html = `
                <p><strong>Espacio SPIFFS:</strong> 
                    ${formatBytes(data.spiffs.used)} usados de 
                    ${formatBytes(data.spiffs.total)} (${formatBytes(data.spiffs.free)} libre)
                </p>
                <p><strong>WiFi:</strong> ${data.wifi.ssid} (${data.wifi.ip})</p>
                <p><strong>Clientes conectados:</strong> ${data.wifi.clients}</p>
                <p><strong>Memoria libre:</strong> ${formatBytes(data.system.heap)}</p>
                <p><strong>Tiempo activo:</strong> ${formatUptime(data.system.uptime)}</p>
            `;
            
            document.getElementById('systemInfo').innerHTML = html;
        } catch (error) {
            document.getElementById('systemInfo').innerHTML = 
                '<p class="text-error">Error al cargar información del sistema</p>';
        }
    }
    
    function formatBytes(bytes) {
        if (bytes === 0) return '0 Bytes';
        const k = 1024;
        const sizes = ['Bytes', 'KB', 'MB', 'GB'];
        const i = Math.floor(Math.log(bytes) / Math.log(k));
        return parseFloat((bytes / Math.pow(k, i)).toFixed(2)) + ' ' + sizes[i];
    }
    
    function formatUptime(seconds) {
        const days = Math.floor(seconds / 86400);
        const hours = Math.floor((seconds % 86400) / 3600);
        const mins = Math.floor((seconds % 3600) / 60);
        const secs = seconds % 60;
        
        let parts = [];
        if (days > 0) parts.push(`${days}d`);
        if (hours > 0) parts.push(`${hours}h`);
        if (mins > 0) parts.push(`${mins}m`);
        parts.push(`${secs}s`);
        
        return parts.join(' ');
    }
});