"""Create immutable 360px artwork shared by Studio and the Cairo overlay."""

from hashlib import sha256
from languages import translate as tr
import os
from pathlib import Path

from PySide6.QtCore import QBuffer, QIODevice, QRect, QSaveFile, QTextBoundaryFinder, Qt
from PySide6.QtGui import QFont, QImage, QImageReader, QPainter
from PySide6.QtWidgets import QFileDialog, QMessageBox

_FOLDER = (
    Path(os.getenv("XDG_CONFIG_HOME", Path.home() / ".config")).absolute()
    / "cat-cursor/pictures"
)


def _save(canvas):
    buffer = QBuffer()
    buffer.open(QIODevice.OpenModeFlag.WriteOnly)
    if not canvas.save(buffer, "PNG"):
        return None
    data = buffer.data()
    path = _FOLDER / (sha256(data).hexdigest() + ".png")
    if not path.exists():
        try:
            _FOLDER.mkdir(parents=True, exist_ok=True)
        except OSError:
            return None
        output = QSaveFile(str(path))
        if (
            not output.open(QIODevice.OpenModeFlag.WriteOnly)
            or output.write(data) != len(data)
            or not output.commit()
        ):
            return None
    return str(path)


def _canvas():
    canvas = QImage(360, 360, QImage.Format.Format_ARGB32_Premultiplied)
    canvas.fill(Qt.GlobalColor.transparent)
    return canvas


def choose(parent):
    path, _ = QFileDialog.getOpenFileName(
        parent,
        tr("picture.pick"),
        "",
        tr("picture.files") + " (*.png *.jpg *.jpeg *.webp *.gif *.bmp);;* (*)",
    )
    if not path:
        return None
    reader = QImageReader(path)
    reader.setAutoTransform(True)
    image = reader.read()
    if image.isNull():
        QMessageBox.warning(parent, tr("picture.files"), tr("picture.bad"))
        return None
    image = image.scaled(
        300,
        300,
        Qt.AspectRatioMode.KeepAspectRatio,
        Qt.TransformationMode.SmoothTransformation,
    )
    canvas = _canvas()
    with QPainter(canvas) as painter:
        painter.drawImage((360 - image.width()) // 2, 330 - image.height(), image)
    result = _save(canvas)
    if not result:
        QMessageBox.warning(parent, tr("picture.files"), tr("picture.bad"))
    return result


def emoji(text):
    text = text.strip()
    if not text:
        return None
    # Keep a complete grapheme, including joined families, modifiers and flags.
    finder = QTextBoundaryFinder(QTextBoundaryFinder.BoundaryType.Grapheme, text)
    finder.toEnd()
    start = finder.toPreviousBoundary()
    glyph = text.encode("utf-16-le")[2 * start :].decode("utf-16-le")
    canvas = _canvas()
    font = QFont("Noto Color Emoji")
    font.setPixelSize(230)
    with QPainter(canvas) as painter:
        painter.setFont(font)
        painter.drawText(QRect(0, 0, 360, 360), Qt.AlignmentFlag.AlignCenter, glyph)
    return _save(canvas)
