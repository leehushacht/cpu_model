import sys
from PySide6.QtCore import Qt
from PySide6.QtGui import QAction, QFont
from PySide6.QtWidgets import (QApplication, QMainWindow, QPlainTextEdit, QDockWidget,
                               QTableWidget, QTableWidgetItem, QToolBar, QHeaderView)

STYLE = """
QMainWindow, QDockWidget { background: #1e1f22; color: #dfe1e5; }
QToolBar { background: #2b2d30; border: none; padding: 6px; spacing: 6px; }
QToolButton { background: #3574f0; color: white; border: none; border-radius: 6px;
              padding: 6px 14px; font-weight: 600; }
QToolButton:hover { background: #4a86f7; }
QPlainTextEdit { background: #1e1f22; color: #dfe1e5; border: none; padding: 8px;
                 selection-background-color: #214283; }
QDockWidget::title { background: #2b2d30; padding: 6px 10px; }
QTableWidget { background: #1e1f22; color: #dfe1e5; border: none; gridline-color: #393b40; }
QHeaderView::section { background: #2b2d30; color: #9da0a8; border: none; padding: 4px; }
QStatusBar { background: #2b2d30; color: #9da0a8; }
"""

app = QApplication(sys.argv)
app.setStyle("Fusion")          # same base look on every system
app.setStyleSheet(STYLE)

mono = QFont("DejaVu Sans Mono", 11)
mono.setStyleHint(QFont.Monospace)

win = QMainWindow()
win.setWindowTitle("8086 Emulator")
win.resize(1000, 640)

# code editor in the middle
editor = QPlainTextEdit()
editor.setFont(mono)
editor.setPlainText("mov ax, 0003h\nint 10h\n\nmov dx, msg\nmov ah, 09h\nint 21h\n\nmov ah, 4Ch\nint 21h\n\nmsg db 'HI', 13, 10, '$'")
win.setCentralWidget(editor)

# toolbar with the main actions
bar = QToolBar()
bar.setMovable(False)
win.addToolBar(bar)
for name in ("Assemble", "Run", "Step", "Stop"):
    bar.addAction(QAction(name, win))

# registers panel on the right
regs = QTableWidget(8, 2)
regs.setFont(mono)
regs.setHorizontalHeaderLabels(["Register", "Value"])
regs.verticalHeader().hide()
regs.horizontalHeader().setSectionResizeMode(QHeaderView.Stretch)
for row, name in enumerate(("AX", "BX", "CX", "DX", "SI", "DI", "SP", "IP")):
    regs.setItem(row, 0, QTableWidgetItem(name))
    regs.setItem(row, 1, QTableWidgetItem("0000"))
reg_dock = QDockWidget("Registers")
reg_dock.setWidget(regs)
win.addDockWidget(Qt.RightDockWidgetArea, reg_dock)

# output panel at the bottom
output = QPlainTextEdit()
output.setFont(mono)
output.setReadOnly(True)
output.setPlainText("Ready.")
out_dock = QDockWidget("Output")
out_dock.setWidget(output)
win.addDockWidget(Qt.BottomDockWidgetArea, out_dock)

win.statusBar().showMessage("Line 1, Col 1")

if len(sys.argv) > 1:           # test mode: save a screenshot and exit
    win.show()
    app.processEvents()
    win.grab().save(sys.argv[1])
else:
    win.show()
    app.exec()
