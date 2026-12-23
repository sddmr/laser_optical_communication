import sys
import html
import secrets
from datetime import datetime

import serial
import serial.tools.list_ports
from PyQt5.QtCore import Qt, QTimer
from PyQt5.QtGui import QFont, QTextCursor
from PyQt5.QtWidgets import (
    QApplication, QComboBox, QFrame, QGridLayout, QHBoxLayout, QLabel,
    QLineEdit, QMainWindow, QMessageBox, QPushButton, QTextEdit,
    QVBoxLayout, QWidget
)


class UlakApp(QMainWindow):
    def __init__(self):
        super().__init__()
        self.setWindowTitle("ULAK • Optical Link")
        self.setMinimumSize(920, 680)
        self.serial_port = None
        self.rx_buffer = ""
        self.pending_test = None
        self.pending_delivery = None
        self.alignment_on = False
        self.test_timer = QTimer(self)
        self.test_timer.setSingleShot(True)
        self.test_timer.timeout.connect(self.test_timeout)
        self.delivery_timer = QTimer(self)
        self.delivery_timer.setSingleShot(True)
        self.delivery_timer.timeout.connect(self.delivery_timeout)
        self.make_ui()
        self.reader = QTimer(self)
        self.reader.timeout.connect(self.read_serial)
        self.reader.start(25)
        self.refresh_ports()

    def make_ui(self):
        root = QWidget()
        self.setCentralWidget(root)
        page = QVBoxLayout(root)
        page.setContentsMargins(28, 24, 28, 24)
        page.setSpacing(16)

        header = QHBoxLayout()
        brand = QVBoxLayout()
        title = QLabel("ULAK")
        title.setObjectName("brand")
        subtitle = QLabel("OPTICAL COMMUNICATION  /  STM32F334")
        subtitle.setObjectName("eyebrow")
        brand.addWidget(title)
        brand.addWidget(subtitle)
        header.addLayout(brand)
        header.addStretch()
        self.tx_led = QLabel("●")
        self.tx_led.setObjectName("ledOff")
        self.rx_led = QLabel("●")
        self.rx_led.setObjectName("ledOff")
        for led, caption in ((self.tx_led, "LAZER"), (self.rx_led, "ALICI BITI")):
            group = QHBoxLayout()
            group.addWidget(led)
            group.addWidget(QLabel(caption))
            group.setSpacing(5)
            header.addLayout(group)
        self.link_badge = QLabel("●  CİHAZ BAĞLI DEĞİL")
        self.link_badge.setObjectName("badgeOff")
        header.addWidget(self.link_badge, alignment=Qt.AlignVCenter)
        page.addLayout(header)

        connect = self.card()
        grid = QGridLayout(connect)
        grid.setContentsMargins(18, 15, 18, 16)
        grid.setHorizontalSpacing(10)
        grid.setVerticalSpacing(10)
        grid.addWidget(self.section("SERİ BAĞLANTISI"), 0, 0, 1, 6)
        self.port_combo = QComboBox()
        self.port_combo.setMinimumWidth(270)
        self.baud_combo = QComboBox()
        self.baud_combo.addItems(["115200"])
        refresh = QPushButton("Yenile")
        refresh.clicked.connect(self.refresh_ports)
        self.connect_button = QPushButton("Bağlan")
        self.connect_button.setObjectName("primary")
        self.connect_button.clicked.connect(self.connect_serial)
        self.disconnect_button = QPushButton("Bağlantıyı kes")
        self.disconnect_button.clicked.connect(self.disconnect_serial)
        self.disconnect_button.setEnabled(False)
        grid.addWidget(QLabel("Port"), 1, 0)
        grid.addWidget(self.port_combo, 1, 1)
        grid.addWidget(refresh, 1, 2)
        grid.addWidget(QLabel("Hız"), 1, 3)
        grid.addWidget(self.baud_combo, 1, 4)
        grid.addWidget(self.connect_button, 1, 5)
        grid.addWidget(self.disconnect_button, 2, 5)

        test = self.card()
        row = QHBoxLayout(test)
        row.setContentsMargins(18, 16, 18, 16)
        info = QVBoxLayout()
        info.addWidget(self.section("İKİ YÖNLÜ BAĞLANTI TESTİ"))
        self.test_status = QLabel("Test başlatıldığında karşı STM32’ye istek gönderilir ve yanıt beklenir.")
        self.test_status.setObjectName("muted")
        self.test_status.setWordWrap(True)
        info.addWidget(self.test_status)
        row.addLayout(info, 1)
        self.test_button = QPushButton("Bağlantıyı test et  →")
        self.test_button.setObjectName("testButton")
        self.test_button.setMinimumHeight(48)
        self.test_button.clicked.connect(self.start_test)
        self.test_button.setEnabled(False)
        row.addWidget(self.test_button)
        self.align_button = QPushButton("Lazer hizalama: kapalı")
        self.align_button.setObjectName("alignButton")
        self.align_button.setMinimumHeight(48)
        self.align_button.clicked.connect(self.toggle_alignment)
        self.align_button.setEnabled(False)
        row.addWidget(self.align_button)
        page.addWidget(connect)
        page.addWidget(test)

        body = QHBoxLayout()
        body.setSpacing(14)
        left = self.card()
        left_layout = QVBoxLayout(left)
        left_layout.setContentsMargins(18, 17, 18, 18)
        left_layout.addWidget(self.section("MESAJ GÖNDER"))
        self.message_input = QTextEdit()
        self.message_input.setPlaceholderText("Mesajınızı yazın…  (ASCII, tek satır)")
        self.message_input.setFixedHeight(105)
        left_layout.addWidget(self.message_input)
        self.send_button = QPushButton("Lazer üzerinden gönder")
        self.send_button.setObjectName("primary")
        self.send_button.setMinimumHeight(44)
        self.send_button.clicked.connect(self.send_message)
        self.send_button.setEnabled(False)
        left_layout.addWidget(self.send_button)
        left_layout.addWidget(self.section("GÖNDERİM GEÇMİŞİ"))
        self.tx_log = QTextEdit()
        self.tx_log.setReadOnly(True)
        left_layout.addWidget(self.tx_log, 1)

        right = self.card()
        right_layout = QVBoxLayout(right)
        right_layout.setContentsMargins(18, 17, 18, 18)
        right_layout.addWidget(self.section("ALINAN MESAJLAR"))
        self.rx_log = QTextEdit()
        self.rx_log.setReadOnly(True)
        self.rx_log.setPlaceholderText("Diğer STM32’den gelen mesajlar burada görünür.")
        right_layout.addWidget(self.rx_log, 1)
        body.addWidget(left, 1)
        body.addWidget(right, 1)
        page.addLayout(body, 1)

        self.setStyleSheet("""
            QMainWindow, QWidget { background:#0b1220; color:#dce6f2; font-family:Arial; font-size:13px; }
            QFrame#card { background:#121d2d; border:1px solid #22334a; border-radius:13px; }
            QLabel#brand { color:#55dcf5; font-size:34px; font-weight:800; letter-spacing:2px; }
            QLabel#eyebrow { color:#70839c; font-size:10px; letter-spacing:2px; }
            QLabel#section { color:#a8bed4; font-size:11px; font-weight:bold; letter-spacing:1px; }
            QLabel#muted { color:#8295ab; }
            QLabel#ledOff { color:#344357; font-size:20px; }
            QLabel#ledOn { color:#55edb8; font-size:20px; }
            QLabel#ledTx { color:#55dcf5; font-size:20px; }
            QLabel#badgeOff, QLabel#badgeOn { border-radius:12px; padding:9px 13px; font-weight:bold; }
            QLabel#badgeOff { color:#ff8484; background:#321d29; }
            QLabel#badgeOn { color:#5ce0b1; background:#15352f; }
            QLineEdit, QTextEdit, QComboBox { background:#0c1523; color:#e5eef8; border:1px solid #293b53; border-radius:8px; padding:10px; selection-background-color:#087e98; }
            QTextEdit { font-size:13px; }
            QPushButton { background:#1b2a3d; color:#dce6f2; border:1px solid #2a3e56; border-radius:8px; padding:10px 14px; font-weight:bold; }
            QPushButton:hover { background:#263a52; }
            QPushButton#primary { background:#087e98; border:0; color:white; }
            QPushButton#primary:hover { background:#099ab5; }
            QPushButton#testButton { background:#123d3d; color:#73edce; border:1px solid #1e6a61; }
            QPushButton#testButton:hover { background:#19534e; }
            QPushButton#alignButton { background:#24344a; color:#c9d8e8; border:1px solid #3a526d; }
            QPushButton#alignButton:hover { background:#304660; }
            QPushButton:disabled { background:#1b2635; color:#58687b; border-color:#253245; }
        """)

    def card(self):
        frame = QFrame()
        frame.setObjectName("card")
        return frame

    def section(self, text):
        label = QLabel(text)
        label.setObjectName("section")
        return label

    def refresh_ports(self):
        old = self.port_combo.currentData()
        self.port_combo.clear()
        for port in serial.tools.list_ports.comports():
            self.port_combo.addItem(f"{port.device}  ·  {port.description}", port.device)
        index = self.port_combo.findData(old)
        if index >= 0:
            self.port_combo.setCurrentIndex(index)

    def connect_serial(self):
        port = self.port_combo.currentData()
        if not port:
            QMessageBox.warning(self, "Port bulunamadı", "STM32 seri portunu seçin.")
            return
        try:
            self.serial_port = serial.Serial(port, int(self.baud_combo.currentText()), timeout=0, write_timeout=1)
            self.link_badge.setText("●  STM32 BAĞLI")
            self.link_badge.setObjectName("badgeOn")
            self.link_badge.style().unpolish(self.link_badge)
            self.link_badge.style().polish(self.link_badge)
            self.connect_button.setEnabled(False)
            self.disconnect_button.setEnabled(True)
            self.port_combo.setEnabled(False)
            self.baud_combo.setEnabled(False)
            self.send_button.setEnabled(True)
            self.test_button.setEnabled(True)
            self.align_button.setEnabled(True)
            self.log(self.tx_log, f"Seri bağlantı açıldı: {port}")
        except serial.SerialException as exc:
            QMessageBox.critical(self, "Bağlantı hatası", str(exc))

    def disconnect_serial(self):
        self.test_timer.stop()
        self.delivery_timer.stop()
        self.pending_test = None
        self.pending_delivery = None
        if self.serial_port and self.serial_port.is_open:
            self.serial_port.close()
        self.serial_port = None
        self.link_badge.setText("●  CİHAZ BAĞLI DEĞİL")
        self.link_badge.setObjectName("badgeOff")
        self.link_badge.style().unpolish(self.link_badge)
        self.link_badge.style().polish(self.link_badge)
        self.connect_button.setEnabled(True)
        self.disconnect_button.setEnabled(False)
        self.port_combo.setEnabled(True)
        self.baud_combo.setEnabled(True)
        self.send_button.setEnabled(False)
        self.test_button.setEnabled(False)
        self.align_button.setEnabled(False)
        self.alignment_on = False
        self.set_led(self.tx_led, False)
        self.set_led(self.rx_led, False)
        self.test_status.setText("Bağlantı kesildi.")

    def set_led(self, led, on, transmit=False):
        led.setObjectName("ledTx" if on and transmit else ("ledOn" if on else "ledOff"))
        led.style().unpolish(led)
        led.style().polish(led)

    def toggle_alignment(self):
        if not self.connected():
            return
        enabled = not self.alignment_on
        try:
            self.serial_port.write(f"A|{1 if enabled else 0}\n".encode("ascii"))
            self.alignment_on = enabled
            self.align_button.setText("Hizalama açık · kapat" if enabled else "Lazer hizalama: kapalı")
            self.send_button.setEnabled(not enabled)
            self.test_button.setEnabled(not enabled)
            self.test_status.setText("Lazer sürekli açık. Alıcıyı hizalayın; işlem bitince düğmeye tekrar basın." if enabled else "Hizalama modu kapatıldı.")
            self.set_led(self.tx_led, enabled, transmit=True)
        except serial.SerialException as exc:
            QMessageBox.warning(self, "Hizalama modu", str(exc))

    def start_test(self):
        if not self.connected() or self.pending_test or self.pending_delivery or self.alignment_on:
            return
        token = secrets.token_hex(3).upper()
        self.pending_test = token
        self.test_status.setText("1/2  İstek optik hattan gönderiliyor…  •  2/2 yanıt bekleniyor")
        self.test_button.setEnabled(False)
        self.send_button.setEnabled(False)
        self.align_button.setEnabled(False)
        try:
            self.serial_port.write(f"T|{token}\n".encode("ascii"))
            self.test_timer.start(45000)
            self.log(self.tx_log, f"Test isteği gönderildi · {token}")
        except serial.SerialException as exc:
            self.pending_test = None
            self.test_button.setEnabled(True)
            self.send_button.setEnabled(self.connected())
            self.align_button.setEnabled(self.connected())
            QMessageBox.warning(self, "Test başlatılamadı", str(exc))

    def test_timeout(self):
        self.pending_test = None
        self.test_status.setText("Yanıt alınamadı. Karşı cihazın açık ve lazer hizasının doğru olduğunu kontrol edin.")
        self.test_button.setEnabled(self.connected())
        self.send_button.setEnabled(self.connected())
        self.align_button.setEnabled(self.connected())
        self.log(self.tx_log, "Test zaman aşımına uğradı.")

    def send_message(self):
        message = self.message_input.toPlainText().strip()
        if not message or not self.connected() or self.pending_delivery or self.alignment_on:
            return
        if any(c in message for c in "\r\n|~") or not message.isascii():
            QMessageBox.warning(self, "Mesaj biçimi", "Tek satır ASCII metin kullanın. | ve ~ karakterleri desteklenmiyor.")
            return
        if len(message) > 75:
            QMessageBox.warning(self, "Mesaj uzun", "Mesaj en fazla 75 karakter olabilir.")
            return
        try:
            message_id = secrets.token_hex(3).upper()
            self.pending_delivery = (message_id, message)
            self.serial_port.write(f"D|{message_id}|{message}\n".encode("ascii"))
            self.log(self.tx_log, f"Gönderiliyor · alıcı onayı bekleniyor: {message}")
            self.message_input.clear()
            self.send_button.setEnabled(False)
            self.test_button.setEnabled(False)
            self.align_button.setEnabled(False)
            self.delivery_timer.start(150000)
        except serial.SerialException as exc:
            QMessageBox.warning(self, "Gönderim hatası", str(exc))

    def delivery_timeout(self):
        if self.pending_delivery:
            _, message = self.pending_delivery
            self.pending_delivery = None
            self.log(self.tx_log, f"Teslim onayı gelmedi: {message}")
            self.send_button.setEnabled(self.connected() and not self.alignment_on)
            self.test_button.setEnabled(self.connected() and not self.alignment_on)
            self.align_button.setEnabled(self.connected())

    def read_serial(self):
        if not self.connected():
            return
        try:
            if self.serial_port.in_waiting:
                self.rx_buffer += self.serial_port.read(self.serial_port.in_waiting).decode("ascii", errors="replace")
                while "\n" in self.rx_buffer:
                    line, self.rx_buffer = self.rx_buffer.split("\n", 1)
                    self.handle_line(line.rstrip("\r"))
        except serial.SerialException:
            self.disconnect_serial()

    def handle_line(self, line):
        if line.startswith("RX|D|"):
            parts = line.split("|", 3)
            if len(parts) == 4:
                self.log(self.rx_log, parts[3], received=True)
        elif line.startswith("EV|TEST_RX|"):
            self.log(self.rx_log, f"Karşı STM32 test isteği aldı · {line[11:]}", received=True)
        elif line.startswith("EV|TEST_ACK|"):
            token = line[12:]
            if token == self.pending_test:
                self.test_timer.stop()
                self.pending_test = None
                self.test_status.setText("✓  İki yön doğrulandı: istek karşı cihaza ulaştı, yanıt geri alındı.")
                self.test_button.setEnabled(self.connected() and not self.alignment_on)
                self.send_button.setEnabled(self.connected() and not self.alignment_on)
                self.align_button.setEnabled(self.connected())
                self.log(self.tx_log, f"Test başarılı · {token}")
            else:
                self.log(self.rx_log, f"Test yanıtı · {token}", received=True)
        elif line.startswith("EV|DATA_ACK|"):
            message_id = line[12:]
            if self.pending_delivery and self.pending_delivery[0] == message_id:
                _, message = self.pending_delivery
                self.pending_delivery = None
                self.delivery_timer.stop()
                self.log(self.tx_log, f"✓ İletildi, karşı alıcı onayladı: {message}")
                self.send_button.setEnabled(self.connected() and not self.alignment_on)
                self.test_button.setEnabled(self.connected() and not self.alignment_on)
                self.align_button.setEnabled(self.connected())
        elif line == "EV|ALIGN|1":
            self.alignment_on = True
            self.set_led(self.tx_led, True, transmit=True)
        elif line == "EV|ALIGN|0":
            self.alignment_on = False
            self.set_led(self.tx_led, False)
        elif line == "EV|TX_DONE":
            pass
        elif line.startswith("EV|TXBIT|"):
            self.set_led(self.tx_led, line.endswith("1"), transmit=True)
        elif line.startswith("EV|RXBIT|"):
            self.set_led(self.rx_led, line.endswith("1"))
        elif line.startswith("EV|"):
            self.log(self.tx_log, f"STM32: {line[3:]}")

    def log(self, widget, message, received=False):
        stamp = datetime.now().strftime("%H:%M:%S")
        safe = html.escape(message)
        color = "#63e2b4" if received else "#91a9c1"
        widget.append(f'<span style="color:#60758c">{stamp}</span>  <span style="color:{color}">{safe}</span>')
        widget.moveCursor(QTextCursor.End)

    def connected(self):
        return bool(self.serial_port and self.serial_port.is_open)

    def closeEvent(self, event):
        self.reader.stop()
        if self.connected():
            self.serial_port.close()
        event.accept()


if __name__ == "__main__":
    app = QApplication(sys.argv)
    app.setFont(QFont("Arial", 10))
    window = UlakApp()
    window.show()
    sys.exit(app.exec_())
