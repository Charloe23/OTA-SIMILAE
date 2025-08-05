document.getElementById('uploadForm').onsubmit = async function(e) {
  e.preventDefault();
  const formData = new FormData(this);
  const resultDiv = document.getElementById('result');
  resultDiv.textContent = "Subiendo archivo...";
  try {
    const response = await fetch(this.action, {
      method: 'POST',
      body: formData
    });
    const text = await response.text();
    resultDiv.textContent = text;
    resultDiv.style.color = response.ok ? "#1976d2" : "#d32f2f";
  } catch (err) {
    resultDiv.textContent = "Error al subir el archivo";
    resultDiv.style.color = "#d32f2f";
  }
};