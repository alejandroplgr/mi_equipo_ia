import os
from crewai import Agent, Task, Crew, Process
from crewai_tools import FileWriterTool # ¡NUEVA HERRAMIENTA!

os.environ["GEMINI_API_KEY"] = "AIzaSyB5dlpOUWGnqNxIIoMMv7TI9hhxmLj7lyw" # Recuerda poner tu clave real

# ==========================================
# 1. CREAMOS LAS HERRAMIENTAS
# ==========================================
# Le damos la capacidad de crear y escribir archivos en la misma carpeta donde estás.
herramienta_escribir = FileWriterTool()

# ==========================================
# 2. CREAMOS A TUS EMPLEADOS
# ==========================================

developer_backend = Agent(
    role='Senior Backend Developer',
    goal='Diseñar sistemas eficientes, rápidos y seguros.',
    backstory='Eres un experto en lógica de programación para microcontroladores y manejo de datos.',
    verbose=True,
    allow_delegation=False,
    llm='gemini/gemini-2.5-flash'
)

developer_frontend = Agent(
    role='Especialista UX/UI y Frontend',
    goal='Crear interfaces optimizadas para hardware específico.',
    backstory='Tienes un ojo increíble para el diseño en pantallas pequeñas.',
    verbose=True,
    allow_delegation=False,
    llm='gemini/gemini-2.5-flash'
)

developer_embedded = Agent(
    role='Embedded Software Engineer',
    goal='Escribir y guardar código C/C++ optimizado para ESP32 S3.',
    backstory='Eres un veterano programando hardware. Tienes la capacidad de guardar tu código directamente en el disco duro.',
    verbose=True,
    allow_delegation=False,
    tools=[herramienta_escribir], # ¡AQUÍ LE DAMOS LAS MANOS!
    llm='gemini/gemini-2.5-flash'
)

# ==========================================
# 3. LES ASIGNAMOS SUS TAREAS
# ==========================================

tarea_backend = Task(
    description='Diseña la estructura de datos (en formato JSON) para registrar el estado de 8 a 12 jugadores simultáneos. Solo entrega el JSON.',
    expected_output='JSON con la estructura de jugadores.',
    agent=developer_backend
)

tarea_frontend = Task(
    description='Toma el JSON. Diseña un esquema de interfaz gráfica explicando cómo acomodar los nombres en una pantalla TFT de 4 pulgadas. Especifica colores HEX.',
    expected_output='Documento de diseño visual.',
    agent=developer_frontend
)

tarea_embedded = Task(
    description='Toma el JSON y el diseño visual. Escribe el código en C/C++ usando TFT_eSPI. Usa tu herramienta FileWriterTool para crear un archivo llamado "lobby_consola.ino" y guarda el código C/C++ puro allí adentro. No incluyas comillas invertidas de Markdown (```) en el archivo.',
    expected_output='Confirmación de que el archivo lobby_consola.ino fue creado y guardado con éxito.',
    agent=developer_embedded
)

# ==========================================
# 4. A TRABAJAR
# ==========================================

mi_equipo = Crew(
    agents=[developer_backend, developer_frontend, developer_embedded],
    tasks=[tarea_backend, tarea_frontend, tarea_embedded],
    process=Process.sequential
)

print("Iniciando el trabajo del equipo...")
mi_equipo.kickoff()
print("¡Revisa tu carpeta! El archivo lobby_consola.ino debería estar ahí.")