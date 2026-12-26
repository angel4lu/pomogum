#!/usr/bin/env python3
"""Throwaway test: does the bunny window behave on this desktop?

Run:  prototype/.venv/bin/python prototype/window_test.py
Drag the bunny to move it. Double-click opens or closes the list. Right-click or Escape quits.
"""
import argparse, json, os, sys
from pathlib import Path

ap = argparse.ArgumentParser()
ap.add_argument("--wayland", action="store_true", help="use plain Wayland, to compare")
ap.add_argument("--check", action="store_true", help="show it briefly, print what the desktop did, then quit")
args = ap.parse_args()
# GNOME on Wayland doesn't let an app keep itself on top or choose its place; through XWayland it can.
os.environ["QT_QPA_PLATFORM"] = "wayland" if args.wayland else "xcb"

from PySide6.QtCore import QPoint, QRect, Qt, QTimer
from PySide6.QtGui import QBitmap, QColor, QFont, QImage, QPainter, QPixmap
from PySide6.QtWidgets import QApplication, QWidget

HERE = Path(__file__).resolve().parent
PLACE = HERE / "position.json"


class Bunny(QWidget):
    def __init__(self):
        super().__init__(None, Qt.FramelessWindowHint | Qt.WindowStaysOnTopHint | Qt.Tool)
        self.setWindowTitle("Bunny window test")
        self.setAttribute(Qt.WA_TranslucentBackground)
        self.setAttribute(Qt.WA_ShowWithoutActivating)
        self.dpr = self.devicePixelRatioF()
        self.cell = max(1, round(4 * self.dpr * self.scale()))  # whole screen pixels, so the art stays crisp
        self.pics = [self.load(n) for n in ("closed", "open")]
        self.open = False
        self.shape()
        try:
            self.move(QPoint(*json.loads(PLACE.read_text())))
        except (OSError, ValueError, TypeError):
            free = self.screen().availableGeometry()
            self.move(free.right() - self.width() - 40, free.top() + 40)

    def scale(self):
        """Under XWayland, Qt may not know the desktop's scaling; the font size setting does."""
        return 1 if self.dpr > 1 else max(1, self.logicalDpiX() / 96)

    def load(self, name):
        small = QImage(str(HERE / f"bunny-{name}.png"))
        pic = QPixmap.fromImage(small.scaled(small.size() * self.cell, Qt.IgnoreAspectRatio, Qt.FastTransformation))
        pic.setDevicePixelRatio(self.dpr)
        return pic

    def shape(self):
        pic = self.pics[self.open]
        self.resize(pic.deviceIndependentSize().toSize())
        mask = QPixmap(pic)
        mask.setDevicePixelRatio(1)
        shape = mask.mask().scaled(self.size())
        self.setMask(QBitmap.fromPixmap(shape))  # clicks outside the bunny reach the window behind it
        self.update()

    def paintEvent(self, _):
        p = QPainter(self)
        p.drawPixmap(0, 0, self.pics[self.open])
        p.setPen(QColor("#40395c"))
        f = QFont("monospace")
        f.setPixelSize(round(9 * self.cell / self.dpr))
        p.setFont(f)
        u = self.cell / self.dpr
        p.drawText(QRect(0, round(56 * u), round(100 * u), round(20 * u)), Qt.AlignCenter, "25:00")

    def mousePressEvent(self, e):
        if e.button() == Qt.RightButton:
            QApplication.quit()

    def mouseMoveEvent(self, e):
        if e.buttons() & Qt.LeftButton:
            self.windowHandle().startSystemMove()

    def mouseDoubleClickEvent(self, _):
        self.open = not self.open
        self.shape()

    def moveEvent(self, _):
        if self.isVisible() and not args.check:
            PLACE.write_text(json.dumps([self.x(), self.y()]))

    def keyPressEvent(self, e):
        if e.key() == Qt.Key_Escape:
            QApplication.quit()


app = QApplication(sys.argv[:1])
bunny = Bunny()
bunny.show()
if args.check:
    import subprocess

    want = QPoint(300, 200)

    def look():
        print("platform", app.platformName(), "| pixel ratio", bunny.dpr, "| dpi", bunny.logicalDpiX(), "| bunny pixel", bunny.cell)
        print("size", bunny.size().toTuple(), "| free screen", bunny.screen().availableGeometry().getRect())
        print("asked for", want.toTuple(), "| got", bunny.pos().toTuple(), "| took the keyboard", bunny.isActiveWindow())
        if not args.wayland:
            print(subprocess.run(["xprop", "-id", str(int(bunny.winId())), "_NET_WM_STATE", "_NET_WM_WINDOW_TYPE", "_NET_FRAME_EXTENTS"], capture_output=True, text=True).stdout)

    def stretch():
        bunny.open = True
        bunny.shape()

    if os.environ.get("SHOT"):
        QTimer.singleShot(2400, lambda: bunny.grab().save(os.environ["SHOT"]))
    QTimer.singleShot(500, lambda: bunny.move(want))
    QTimer.singleShot(1200, look)
    QTimer.singleShot(1500, stretch)
    QTimer.singleShot(2200, look)
    QTimer.singleShot(2600, app.quit)
sys.exit(app.exec())
