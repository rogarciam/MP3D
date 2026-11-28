import sys
import os
import struct
import io
from glob import glob
from PyQt5.QtWidgets import (QApplication, QMainWindow, QWidget, QVBoxLayout, 
                             QHBoxLayout, QPushButton, QTableWidget, QTableWidgetItem, 
                             QTabWidget, QListWidget, QTextEdit, QFileDialog, 
                             QLabel, QHeaderView, QInputDialog, QMessageBox, QAbstractItemView)
from PyQt5.QtCore import Qt, QThread, pyqtSignal
from mutagen.mp3 import MP3
from mutagen.id3 import ID3, APIC
from PIL import Image

# ==========================================
# ESTILO QSS: FRUTIGER AERO / VISTA STYLE
# ==========================================
AERO_STYLE = """
QMainWindow, QWidget {
    background-color: #EBF4F8; /* Azul muy claro pastel */
    font-family: 'Segoe UI', Arial, sans-serif;
    color: #0f2027;
}

QTabWidget::pane {
    border: 1px solid #A5C2D4;
    border-radius: 4px;
    background: #FFFFFF;
}

QTabBar::tab {
    background: qlineargradient(x1: 0, y1: 0, x2: 0, y2: 1,
                                stop: 0 #F0F9FF, stop: 0.5 #CBE6F8,
                                stop: 0.51 #A6D2F0, stop: 1 #E0F2FE);
    border: 1px solid #90B3CB;
    border-bottom-color: #A5C2D4; 
    border-top-left-radius: 6px;
    border-top-right-radius: 6px;
    min-width: 120px;
    padding: 8px;
    color: #1A365D;
    font-weight: bold;
}

QTabBar::tab:selected {
    background: qlineargradient(x1: 0, y1: 0, x2: 0, y2: 1,
                                stop: 0 #FFFFFF, stop: 0.5 #E6F3FA,
                                stop: 0.51 #D4EDFA, stop: 1 #FFFFFF);
    border-bottom-color: #FFFFFF;
}

QPushButton {
    background: qlineargradient(x1: 0, y1: 0, x2: 0, y2: 1,
                                stop: 0 #FDFDFD, stop: 0.4 #E6E6E6,
                                stop: 0.5 #CCCCCC, stop: 1 #E0E0E0);
    border: 1px solid #A0A0A0;
    border-radius: 5px;
    padding: 6px 15px;
    color: #333;
    font-weight: bold;
}

QPushButton:hover {
    background: qlineargradient(x1: 0, y1: 0, x2: 0, y2: 1,
                                stop: 0 #FFFFFF, stop: 0.4 #F0F8FF,
                                stop: 0.5 #D4E6F1, stop: 1 #EAF2F8);
    border: 1px solid #7FB3D5;
}

QPushButton#syncBtn {
    background: qlineargradient(x1: 0, y1: 0, x2: 0, y2: 1,
                                stop: 0 #A9DFBF, stop: 0.4 #7DCEA0,
                                stop: 0.5 #27AE60, stop: 1 #2ECC71);
    border: 1px solid #1E8449;
    color: white;
    font-size: 14px;
}

QPushButton#syncBtn:hover {
    background: qlineargradient(x1: 0, y1: 0, x2: 0, y2: 1,
                                stop: 0 #D5F5E3, stop: 0.4 #ABEBC6,
                                stop: 0.5 #2ECC71, stop: 1 #58D68D);
}

QTableWidget, QListWidget, QTextEdit {
    background-color: #FFFFFF;
    border: 1px solid #B0C4DE;
    border-radius: 4px;
    gridline-color: #E0E0E0;
}

QHeaderView::section {
    background: qlineargradient(x1: 0, y1: 0, x2: 0, y2: 1,
                                stop: 0 #F2F9FF, stop: 1 #D1E4F3);
    border: 1px solid #B0C4DE;
    padding: 4px;
    font-weight: bold;
    color: #2C3E50;
}
"""

# ==========================================
# MOTOR DE BACKEND (WORKER THREAD)
# ==========================================
class SyncWorker(QThread):
    log_msg = pyqtSignal(str)
    progress = pyqtSignal(int)
    finished_sync = pyqtSignal()

    def __init__(self, songs, playlists, output_dir, base_input_dir):
        super().__init__()
        self.songs = songs
        self.playlists = playlists
        self.output_dir = output_dir
        self.base_input_dir = base_input_dir

    def encode_string(self, s, max_len):
        encoded = str(s).encode('utf-8')[:max_len-1]
        return encoded.ljust(max_len, b'\x00')

    def process_cover(self, audio, album_name, cover_dict, covers_dir):
        if album_name in cover_dict:
            return cover_dict[album_name]
        
        cover_data = None
        if audio.tags:
            for tag in audio.tags.values():
                if isinstance(tag, APIC):
                    cover_data = tag.data
                    break
        
        if not cover_data:
            return 0xFFFF

        try:
            img = Image.open(io.BytesIO(cover_data)).convert('RGB')
            img = img.resize((120, 120), Image.Resampling.LANCZOS)
            
            cover_id = len(cover_dict)
            cover_filename = os.path.join(covers_dir, f"{cover_id:04d}.COV")
            
            with open(cover_filename, 'wb') as f:
                for y in range(img.height):
                    for x in range(img.width):
                        r, g, b = img.getpixel((x, y))
                        rgb565 = ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)
                        f.write(struct.pack('<H', rgb565))
            
            cover_dict[album_name] = cover_id
            return cover_id
        except Exception as e:
            self.log_msg.emit(f"Error cover {album_name}: {e}")
            return 0xFFFF

    def run(self):
        try:
            self.log_msg.emit("Iniciando sincronización...")
            covers_dir = os.path.join(self.output_dir, "covers")
            os.makedirs(covers_dir, exist_ok=True)
            
            songs_dat = os.path.join(self.output_dir, "SONGS.DAT")
            record_format = '<H60s40s40s114s'
            cover_dict = {}
            
            # 1. Generar SONGS.DAT y procesar carátulas
            with open(songs_dat, 'wb') as f_dat:
                for i, song in enumerate(self.songs):
                    audio = MP3(song['filepath'], ID3=ID3)
                    cover_id = self.process_cover(audio, song['album'], cover_dict, covers_dir)
                    
                    # Generar ruta relativa SD (ej. /music/carpeta/cancion.mp3)
                    rel_path = os.path.relpath(song['filepath'], self.base_input_dir)
                    sd_path = "/MUSIC/" + rel_path.replace('\\', '/')
                    
                    record = struct.pack(
                        record_format,
                        cover_id,
                        self.encode_string(song['title'], 60),
                        self.encode_string(song['artist'], 40),
                        self.encode_string(song['album'], 40),
                        self.encode_string(sd_path, 114)
                    )
                    f_dat.write(record)
                    
                    # Guardar el índice real asignado en la BD
                    song['db_index'] = i 
                    
                    pct = int(((i+1)/len(self.songs))*50)
                    self.progress.emit(pct)
                    self.log_msg.emit(f"Procesada: {song['title']}")

            self.log_msg.emit("Base de datos de canciones creada. Generando índices...")

            # 2. Generar ALBUMS.IDX y ARTISTS.IDX
            with open(os.path.join(self.output_dir, "ALBUMS.IDX"), 'wb') as f_idx:
                for s in sorted(self.songs, key=lambda x: (x['album'].lower(), x['title'].lower())):
                    f_idx.write(struct.pack('<I', s['db_index']))
            
            with open(os.path.join(self.output_dir, "ARTISTS.IDX"), 'wb') as f_idx:
                for s in sorted(self.songs, key=lambda x: (x['artist'].lower(), x['title'].lower())):
                    f_idx.write(struct.pack('<I', s['db_index']))

            self.progress.emit(80)
            
            # 3. Generar Playlists (PLAYLIST_nombre.IDX)
            for pl_name, pl_songs in self.playlists.items():
                sanitized_name = "".join([c for c in pl_name if c.isalpha() or c.isdigit() or c==' ']).rstrip()
                pl_filename = os.path.join(self.output_dir, f"PLAYLIST_{sanitized_name.replace(' ', '_')}.IDX")
                
                with open(pl_filename, 'wb') as f_idx:
                    for s in pl_songs:
                        f_idx.write(struct.pack('<I', s['db_index']))
                self.log_msg.emit(f"Playlist guardada: {pl_filename}")

            self.progress.emit(100)
            self.log_msg.emit("¡Sincronización Completada con Éxito!")
            self.finished_sync.emit()

        except Exception as e:
            self.log_msg.emit(f"ERROR FATAL: {str(e)}")
            self.finished_sync.emit()

# ==========================================
# FRONTEND (GUI PYQT5)
# ==========================================
class MP3DManager(QMainWindow):
    def __init__(self):
        super().__init__()
        self.setWindowTitle("MP3D Manager - iTunes Sync")
        self.resize(900, 600)
        
        self.songs = []           # Lista de dicts con metadatos
        self.playlists = {}       # dict: { "Nombre Playlist": [song_dict, song_dict...] }
        self.base_input_dir = ""
        
        self.initUI()

    def initUI(self):
        central_widget = QWidget()
        self.setCentralWidget(central_widget)
        main_layout = QVBoxLayout(central_widget)

        # Tabs
        self.tabs = QTabWidget()
        self.tab_library = QWidget()
        self.tab_playlists = QWidget()
        self.tabs.addTab(self.tab_library, "🎵 Librería General")
        self.tabs.addTab(self.tab_playlists, "📝 Creador de Playlists")
        main_layout.addWidget(self.tabs)

        self.setup_library_tab()
        self.setup_playlist_tab()

        # Log de consola
        self.log_console = QTextEdit()
        self.log_console.setReadOnly(True)
        self.log_console.setFixedHeight(100)
        main_layout.addWidget(QLabel("Consola de Operaciones:"))
        main_layout.addWidget(self.log_console)

        # Botón principal
        self.btn_sync = QPushButton("⚡ Sincronizar a MicroSD")
        self.btn_sync.setObjectName("syncBtn") # Para aplicar estilo verde brillante
        self.btn_sync.setFixedHeight(45)
        self.btn_sync.clicked.connect(self.start_sync)
        main_layout.addWidget(self.btn_sync)

    def setup_library_tab(self):
        layout = QVBoxLayout(self.tab_library)
        
        btn_layout = QHBoxLayout()
        btn_load = QPushButton("📂 Cargar Carpeta Local")
        btn_load.clicked.connect(self.load_folder)
        btn_layout.addWidget(btn_load)
        btn_layout.addStretch()
        layout.addLayout(btn_layout)

        self.table_lib = QTableWidget(0, 4)
        self.table_lib.setHorizontalHeaderLabels(["Título", "Artista", "Álbum", "Ruta"])
        self.table_lib.horizontalHeader().setSectionResizeMode(0, QHeaderView.Stretch)
        self.table_lib.setSelectionBehavior(QAbstractItemView.SelectRows)
        self.table_lib.setEditTriggers(QAbstractItemView.NoEditTriggers)
        layout.addWidget(self.table_lib)

    def setup_playlist_tab(self):
        layout = QHBoxLayout(self.tab_playlists)
        
        # Panel izquierdo: Listas
        left_panel = QVBoxLayout()
        btn_new_pl = QPushButton("➕ Nueva Playlist")
        btn_new_pl.clicked.connect(self.create_playlist)
        left_panel.addWidget(btn_new_pl)
        
        self.list_playlists = QListWidget()
        self.list_playlists.currentTextChanged.connect(self.on_playlist_selected)
        left_panel.addWidget(self.list_playlists)
        layout.addLayout(left_panel, 1)

        # Panel central: Canciones disponibles
        center_panel = QVBoxLayout()
        center_panel.addWidget(QLabel("Canciones en Librería:"))
        self.list_all_songs = QListWidget()
        self.list_all_songs.setSelectionMode(QAbstractItemView.ExtendedSelection)
        center_panel.addWidget(self.list_all_songs)
        
        btn_add = QPushButton("Añadir a Playlist ➡")
        btn_add.clicked.connect(self.add_to_playlist)
        center_panel.addWidget(btn_add)
        layout.addLayout(center_panel, 2)

        # Panel derecho: Canciones en la Playlist seleccionada
        right_panel = QVBoxLayout()
        self.lbl_current_pl = QLabel("Playlist: Ninguna")
        right_panel.addWidget(self.lbl_current_pl)
        
        self.list_pl_songs = QListWidget()
        right_panel.addWidget(self.list_pl_songs)
        
        btn_remove = QPushButton("❌ Quitar de Playlist")
        btn_remove.clicked.connect(self.remove_from_playlist)
        right_panel.addWidget(btn_remove)
        layout.addLayout(right_panel, 2)

    def load_folder(self):
        folder = QFileDialog.getExistingDirectory(self, "Seleccionar Carpeta con MP3")
        if not folder: return
        
        self.base_input_dir = folder
        mp3_files = glob(os.path.join(folder, "**/*.mp3"), recursive=True)
        self.log_console.append(f"Cargando {len(mp3_files)} archivos...")
        QApplication.processEvents() # Actualizar UI
        
        self.songs.clear()
        self.table_lib.setRowCount(0)
        self.list_all_songs.clear()

        for f in mp3_files:
            try:
                audio = MP3(f, ID3=ID3)
                title = audio.tags.get('TIT2', [os.path.basename(f)])[0] if audio.tags else os.path.basename(f)
                artist = audio.tags.get('TPE1', ['Unknown Artist'])[0] if audio.tags else 'Unknown'
                album = audio.tags.get('TALB', ['Unknown Album'])[0] if audio.tags else 'Unknown'
                
                song_obj = {
                    'filepath': f,
                    'title': str(title),
                    'artist': str(artist),
                    'album': str(album)
                }
                self.songs.append(song_obj)
                
                # Añadir a tabla
                row = self.table_lib.rowCount()
                self.table_lib.insertRow(row)
                self.table_lib.setItem(row, 0, QTableWidgetItem(song_obj['title']))
                self.table_lib.setItem(row, 1, QTableWidgetItem(song_obj['artist']))
                self.table_lib.setItem(row, 2, QTableWidgetItem(song_obj['album']))
                self.table_lib.setItem(row, 3, QTableWidgetItem(f))
                
                # Añadir a lista de playlists (guardamos el índice como UserData)
                item = f"{song_obj['title']} - {song_obj['artist']}"
                list_item = QListWidget()
                from PyQt5.QtWidgets import QListWidgetItem
                lw_item = QListWidgetItem(item)
                lw_item.setData(Qt.UserRole, song_obj)
                self.list_all_songs.addItem(lw_item)

            except Exception as e:
                self.log_console.append(f"Error leyendo {f}: {e}")

        self.log_console.append("Librería cargada.")

    def create_playlist(self):
        name, ok = QInputDialog.getText(self, "Nueva Playlist", "Nombre de la Playlist:")
        if ok and name:
            if name not in self.playlists:
                self.playlists[name] = []
                self.list_playlists.addItem(name)
            else:
                QMessageBox.warning(self, "Error", "La playlist ya existe.")

    def on_playlist_selected(self, text):
        self.lbl_current_pl.setText(f"Playlist: {text}")
        self.refresh_playlist_view(text)

    def refresh_playlist_view(self, pl_name):
        self.list_pl_songs.clear()
        if pl_name and pl_name in self.playlists:
            from PyQt5.QtWidgets import QListWidgetItem
            for song in self.playlists[pl_name]:
                item_text = f"{song['title']} - {song['artist']}"
                lw_item = QListWidgetItem(item_text)
                lw_item.setData(Qt.UserRole, song)
                self.list_pl_songs.addItem(lw_item)

    def add_to_playlist(self):
        curr_pl = self.list_playlists.currentItem()
        if not curr_pl:
            QMessageBox.warning(self, "Aviso", "Selecciona una playlist en el panel izquierdo.")
            return
        
        pl_name = curr_pl.text()
        selected_items = self.list_all_songs.selectedItems()
        
        for item in selected_items:
            song_obj = item.data(Qt.UserRole)
            if song_obj not in self.playlists[pl_name]:
                self.playlists[pl_name].append(song_obj)
        
        self.refresh_playlist_view(pl_name)

    def remove_from_playlist(self):
        curr_pl = self.list_playlists.currentItem()
        if not curr_pl: return
        
        pl_name = curr_pl.text()
        selected_items = self.list_pl_songs.selectedItems()
        
        for item in selected_items:
            song_obj = item.data(Qt.UserRole)
            if song_obj in self.playlists[pl_name]:
                self.playlists[pl_name].remove(song_obj)
                
        self.refresh_playlist_view(pl_name)

    def start_sync(self):
        if not self.songs:
            QMessageBox.warning(self, "Aviso", "No hay canciones cargadas en la librería.")
            return
            
        out_dir = QFileDialog.getExistingDirectory(self, "Seleccionar carpeta destino (MicroSD)")
        if not out_dir: return

        self.btn_sync.setEnabled(False)
        self.log_console.clear()
        
        # Instanciar e iniciar el hilo trabajador
        self.worker = SyncWorker(self.songs, self.playlists, out_dir, self.base_input_dir)
        self.worker.log_msg.connect(self.log_console.append)
        self.worker.finished_sync.connect(self.on_sync_finished)
        self.worker.start()

    def on_sync_finished(self):
        self.btn_sync.setEnabled(True)
        QMessageBox.information(self, "Completado", "¡Sincronización terminada! Ya puedes copiar los archivos al ESP32.")

if __name__ == '__main__':
    app = QApplication(sys.argv)
    app.setStyleSheet(AERO_STYLE) # Aplicar el estilo Frutiger Aero
    window = MP3DManager()
    window.show()
    sys.exit(app.exec_())
