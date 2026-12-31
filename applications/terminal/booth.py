"""Local photo capture. Open a camera only after the user clicks Start Camera."""

from pathlib import Path
from uuid import uuid4

from PyQt6.QtCore import QStandardPaths, QUrl, Qt
from PyQt6.QtGui import QDesktopServices
from PyQt6.QtMultimedia import QCamera, QImageCapture, QMediaCaptureSession, QMediaDevices
from PyQt6.QtMultimediaWidgets import QVideoWidget
from PyQt6.QtWidgets import QApplication, QLabel, QPushButton, QVBoxLayout, QWidget


class Booth(QWidget):
    def __init__(self):
        super().__init__()
        self.setWindowTitle("Photo Booth")
        self.resize(630, 495)
        layout = QVBoxLayout(self)
        self.video = QVideoWidget()
        self.video.hide()
        layout.addWidget(self.video, 1)
        self.info = QLabel()
        self.info.setAlignment(Qt.AlignmentFlag.AlignCenter)
        self.info.setWordWrap(True)
        self.info.setStyleSheet("background:#201f21; color:white; padding:14px; font-size:14px")
        layout.addWidget(self.info)
        self.button = QPushButton("Start Camera")
        self.button.clicked.connect(self.press)
        layout.addWidget(self.button, 0, Qt.AlignmentFlag.AlignCenter)
        self.camera = None
        self.devices = QMediaDevices(self)
        self.devices.videoInputsChanged.connect(self.refresh)
        self.refresh()

    def refresh(self):
        if self.camera:
            return
        if self.devices.videoInputs():
            self.info.setText("Click Start Camera to see a preview.")
            self.button.setText("Start Camera")
        else:
            self.info.setText("No camera connected")
            self.button.setText("Open Pictures")

    def press(self):
        pictures = Path(QStandardPaths.writableLocation(QStandardPaths.StandardLocation.PicturesLocation))
        if not self.camera:
            if not self.devices.videoInputs():
                QDesktopServices.openUrl(QUrl.fromLocalFile(str(pictures)))
                return
            self.camera = QCamera(self)
            self.session = QMediaCaptureSession(self)
            self.capture = QImageCapture(self)
            self.session.setCamera(self.camera)
            self.session.setImageCapture(self.capture)
            self.session.setVideoOutput(self.video)
            self.camera.errorOccurred.connect(lambda _, error: self.info.setText(error))
            self.capture.errorOccurred.connect(lambda _, code, error: self.info.setText(error))
            self.capture.imageSaved.connect(lambda _, path: self.info.setText("Saved " + path))
            self.button.setText("Take Photo")
            self.button.setEnabled(False)
            self.capture.readyForCaptureChanged.connect(self.button.setEnabled)
            self.info.setText("Photos go to Pictures.")
            self.video.show()
            self.camera.start()
        else:
            try:
                pictures.mkdir(exist_ok=True, parents=True)
                self.capture.captureToFile(str(pictures / f"Photo-{uuid4().hex}.jpg"))
            except OSError as error:
                self.info.setText(str(error))


if __name__ == "__main__":
    app = QApplication([])
    app.setDesktopFileName("org.glacier.booth")
    window = Booth()
    window.show()
    app.exec()
