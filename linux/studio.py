#!/usr/bin/python
import configparser, ctypes as C, io, json, os, random, sys, tempfile, time, uuid
from pathlib import Path
import pictures
from languages import translate as tr, language_button, style_name
from PySide6.QtCore import *
from PySide6.QtGui import *
from PySide6.QtWidgets import *
from PySide6.QtNetwork import QLocalSocket, QLocalServer
from PySide6.QtDBus import QDBusConnection, QDBusServiceWatcher

HOME = Path.home()
BIN = HOME / ".local/bin/cat-cursor"
if not BIN.is_file():
    BIN = Path("/usr/bin/cat-cursor")
DATA = HOME / ".local/share/cat-cursor"
CONFIG = Path(os.getenv("XDG_CONFIG_HOME", HOME / ".config"))
INI = CONFIG / "cat-cursor/settings.ini"
AUTO = CONFIG / "autostart/cat-cursor.desktop"
ICONS = INI.parent / "icons"
TOYS = ["none", "any", "yarn", "mouse", "feather", "fish"]
BUS = "io.github.catcursor.Linux"
D = dict(
    size="72",
    opacity="1",
    toy="yarn",
    naps="true",
    sounds="false",
    volume="0.5",
    yarn="false",
    theme="rose",
    hideTyping="true",
    hideFull="true",
    reactVolume="true",
    shrinkMenu="true",
)


def parse(path):
    p = configparser.ConfigParser(interpolation=None)
    p.optionxform = str
    p.read(path, encoding="utf8")
    return {k: dict(p[k]) for k in p.sections()}


def encode(data):
    p = configparser.ConfigParser(interpolation=None)
    p.optionxform = str
    p.read_dict(data)
    with io.StringIO() as f:
        p.write(f, space_around_delimiters=False)
        return f.getvalue().encode()


def atomic(path, data):
    path.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.NamedTemporaryFile(dir=path.parent, delete=False) as f:
        f.write(data)
    os.replace(f.name, path)


def flag(x):
    return "true" if x else "false"


builtins = parse(DATA / "styles.ini")


def load():
    global styles, cur, sel
    p = parse(INI)
    styles = {**builtins, **{k: v for k, v in p.items() if k.startswith("pet-")}}
    sel = p.get("style", {}).get("id", "midnight")
    if sel not in styles:
        sel = "midnight"
    cur = {**D, **p.get("cursor", {})}


def icon(k):
    return ICONS / (k + ".png")


def save():
    atomic(
        INI,
        encode(
            {
                "cursor": cur,
                "style": styles[sel],
                **{k: v for k, v in styles.items() if k not in builtins},
            }
        ),
    )


def running():
    return QDBusConnection.sessionBus().interface().isServiceRegistered(BUS).value()


def launch(toggle=False):
    QProcess.startDetached(str(BIN), ["--toggle"] if toggle else [])


render = None


def picture(s, w, h, a=0, t=0.3, heading=-2.3, bones=False):
    global render
    if render is None:
        render = C.CDLL(str(DATA / "libpreview.so")).pet_render
        render.argtypes = [
            C.c_void_p,
            C.c_int,
            C.c_int,
            C.c_char_p,
            C.c_int,
            C.c_float,
            C.c_float,
            C.c_int,
            C.c_int,
        ]
        render.restype = C.c_int
    im = QImage(w, h, QImage.Format_ARGB32_Premultiplied)
    if not render(
        C.addressof(C.c_char.from_buffer(im.bits())),
        w,
        h,
        encode({"style": s}),
        a,
        t,
        heading,
        bones,
        TOYS.index(cur["toy"]),
    ):
        raise RuntimeError("3D preview initialization failed")
    return im


def thumb(k):
    ICONS.mkdir(exist_ok=True, parents=True)
    im = picture(styles[k], 240, 220).copy(49, 38, 142, 142)
    temp = icon(k).with_suffix(".tmp")
    if im.save(str(temp), "PNG"):
        os.replace(temp, icon(k))


def cli():
    load()
    op = sys.argv[1]
    if op == "--list":
        print(
            json.dumps(
                dict(
                    styles=[
                        dict(id=k, name=style_name(k, s["name"]), icon=str(icon(k)))
                        for k, s in styles.items()
                    ],
                    selected=sel,
                    sounds=cur["sounds"] == "true",
                    yarn=cur["yarn"] == "true",
                )
            )
        )
        return
    if op == "--init":
        for k in styles:
            thumb(k)
    elif op == "--select" and sys.argv[2] in styles:
        globals()["sel"] = sys.argv[2]
    elif op in ("--sounds", "--yarn"):
        k = op[2:]
        cur[k] = flag(cur[k] != "true")
    else:
        raise SystemExit(2)
    save()
    if op == "--sounds" and cur["sounds"] == "true":
        play_voice()


def play_voice():
    animal = ["cat", "fox", "bunny", "bear", "dog", "picture"][
        int(styles[sel]["animal"])
    ]
    QProcess.startDetached(
        "pw-play",
        [
            "--volume=" + cur["volume"],
            str(DATA / "Sounds" / ("voice-" + animal + ".wav")),
        ],
    )


if __name__ == "__main__" and len(sys.argv) > 1:
    cli()
    sys.exit()


def btn(title, fn, check=False):
    b = QPushButton(tr(title))
    b.setCursor(Qt.PointingHandCursor)
    b.setCheckable(check)
    b.clicked.connect(lambda: fn())
    return b


def row(parent):
    r = QHBoxLayout()
    parent.addLayout(r)
    return r


def label(text, kind=""):
    w = QLabel(tr(text))
    w.setTextFormat(Qt.PlainText)
    w.setObjectName(kind)
    return w


class Stage(QWidget):
    def __init__(self):
        super().__init__()
        self.setMinimumSize(420, 220)
        self.setCursor(Qt.OpenHandCursor)
        self.angle = -2.3
        self.act = 0
        self.bones = False
        self.start = time.monotonic()
        self.timer = QTimer(self)
        self.timer.timeout.connect(self.update)
        self.timer.start(33)

    def mousePressEvent(self, e):
        self.last = e.position().x()
        self.setCursor(Qt.ClosedHandCursor)

    def mouseReleaseEvent(self, e):
        self.setCursor(Qt.OpenHandCursor)

    def mouseMoveEvent(self, e):
        x = e.position().x()
        self.angle += (x - self.last) * 0.017
        self.last = x

    def paintEvent(self, event):
        h = min(560, int(self.height() * 1.32))
        w = int(h * 1.09)
        im = picture(
            styles[sel],
            w,
            h,
            self.act,
            time.monotonic() - self.start,
            self.angle,
            self.bones,
        )
        p = QPainter(self)
        p.setRenderHint(QPainter.Antialiasing)
        p.setPen(Qt.NoPen)
        p.setBrush(QColor(68, 29, 22, 19))
        if int(styles[sel]["animal"]) != 5:
            p.drawEllipse(
                QPointF(self.width() / 2, self.height() * 0.69), w * 0.32, h * 0.116
            )
        p.drawImage((self.width() - w) // 2, (self.height() - h) // 2, im)
        p.end()


class Studio(QWidget):
    def __init__(self):
        super().__init__()
        load()
        self.setWindowTitle("Cat Cursor")
        self.resize(1030, 770)
        self.setObjectName("studio")
        self.setMinimumSize(920, 680)
        self.debounce = QTimer(self)
        self.debounce.setSingleShot(True)
        self.debounce.timeout.connect(self.flush)
        self.watcher = QFileSystemWatcher([str(INI.parent)], self)
        self.watcher.directoryChanged.connect(self.external)
        self.last = INI.read_bytes()
        self.bus = QDBusServiceWatcher(
            BUS,
            QDBusConnection.sessionBus(),
            QDBusServiceWatcher.WatchForOwnerChange,
            self,
        )
        self.bus.serviceOwnerChanged.connect(lambda *_: self.powerState())
        body = QVBoxLayout(self)
        body.setContentsMargins(22, 14, 22, 14)
        body.setSpacing(12)
        head = row(body)
        self.avatar = QLabel()
        head.addWidget(self.avatar)
        head.addWidget(label("Cat Cursor", "title"))
        head.addStretch()
        self.themeBtn = btn("", self.themeSwitch)
        head.addWidget(self.themeBtn)
        head.addWidget(language_button(self, self.reload_language))
        self.power = btn("", lambda: launch(True), True)
        head.addWidget(self.power)
        self.powerState()
        mid = QHBoxLayout()
        mid.setSpacing(22)
        body.addLayout(mid, 1)
        left = QVBoxLayout()
        mid.addLayout(left, 1)
        self.stage = Stage()
        left.addWidget(self.stage, 1)
        line = row(left)
        line.addStretch()
        line.addWidget(label("Тяните мышью, чтобы повернуть", "hint"))
        line.addWidget(btn("Скелет", self.bones, True))
        self.moves = []
        names = [
            "Покой",
            "Шаг",
            "Бег",
            "Сидеть",
            "Загрузка",
            "Сон",
            "Подъём",
            "Левая лапа",
            "Правая лапа",
            "Обе лапы",
            "Тянуть",
            "Падение",
            "Мурчать",
            "Потянуться",
            "Голос",
            "Кувырок",
            "Играть",
        ]
        for i, name in enumerate(names):
            if i in (0, 7, 12):
                line = row(left)
                line.addStretch()
            b = btn(name, lambda i=i: self.play(i), True)
            self.moves.append(b)
            line.addWidget(b)
            if i in (6, 11, 16):
                line.addStretch()
        self.moves[0].setChecked(True)
        right = QWidget()
        right.setFixedWidth(346)
        mid.addWidget(right)
        layout = QVBoxLayout(right)
        layout.setContentsMargins(0, 0, 0, 0)
        tabs = row(layout)
        self.tabs = []
        for i, (name, glyph) in enumerate(
            zip(
                ["Шерсть", "Мордочка", "Форма", "Аксессуары", "Наклейка", "Курсор"],
                ["󰄛", "󰈈", "\U000f03e9", "\U000f0678", "󰓹", "\U000f01c0"],
            )
        ):
            b = btn(glyph, lambda i=i: self.form(i), True)
            b.setObjectName("tab")
            b.setFixedSize(52, 42)
            b.setToolTip(tr(name))
            b.setAccessibleName(tr(name))
            tabs.addWidget(b)
            self.tabs.append(b)
        self.panel = QScrollArea()
        self.panel.setWidgetResizable(True)
        self.panel.setObjectName("panel")
        self.panel.setHorizontalScrollBarPolicy(Qt.ScrollBarAlwaysOff)
        layout.addWidget(self.panel)
        foot = row(body)
        foot.addWidget(label("Питомцы", "title"))
        foot.addStretch()
        self.remove = btn("Удалить", self.delete)
        foot.addWidget(self.remove)
        foot.addWidget(btn("Случайный", self.surprise))
        foot.addWidget(btn("Создать копию", self.duplicate))
        self.gallery = QScrollArea()
        self.gallery.setFixedHeight(126)
        self.gallery.setWidgetResizable(True)
        self.gallery.setVerticalScrollBarPolicy(Qt.ScrollBarAlwaysOff)
        body.addWidget(self.gallery)
        self.gallery.viewport().installEventFilter(self)
        self.theme()
        self.shelf()
        self.form(5)

    languageChanged = Signal()

    def reload_language(self):
        self.flush()
        self.languageChanged.emit()

    def eventFilter(self, obj, event):
        if (
            obj == self.gallery.viewport()
            and event.type() == QEvent.Wheel
            and event.angleDelta().y()
        ):
            bar = self.gallery.horizontalScrollBar()
            bar.setValue(bar.value() - event.angleDelta().y())
            return True
        return super().eventFilter(obj, event)

    def powerState(self):
        on = running()
        self.power.setText(tr("●   Включён" if on else "○   Выключен"))
        self.power.setChecked(on)

    def themeSwitch(self):
        cur["theme"] = "gold" if cur["theme"] == "rose" else "rose"
        self.theme()
        self.changed()

    def theme(self):
        rose = cur["theme"] == "rose"
        self.themeBtn.setText(tr("☀   Янтарная тема" if rose else "✿   Розовая тема"))
        bg, accent, light, muted = (
            ("#efc9c7", "#bc3656", "#fff5ec", "#84585b")
            if rose
            else ("#f3e1b2", "#a96708", "#fff9eb", "#816235")
        )
        self.setStyleSheet(
            """
        QWidget {font: 13px 'Noto Sans'; color:#322323; background:transparent;}
        #studio {background:BG} #title {font-size:18px;font-weight:750}
        #hint {color:MUTED;font-size:12px}
        QPushButton,QToolButton,QComboBox,QLineEdit {background:LIGHT;border:0;border-radius:14px;padding:6px 12px}
        QComboBox,QLineEdit {background:white;border-radius:9px;min-height:22px}
        QPushButton:hover,QToolButton:hover {background:white;color:ACC}
        QPushButton:checked,QToolButton:checked {background:ACC;color:white}
        QPushButton:disabled {color:MUTED;background:transparent}
        QMenu {background:LIGHT; color:#322323; padding:6px; border:1px solid BG}
        QMenu::item {padding:6px 22px; border-radius:8px}
        QMenu::item:selected {background:ACC; color:white}
        #tab {font:23px 'JetBrainsMono Nerd Font';padding:0}
        QToolButton {padding:4px;font-weight:600;font-size:12px}
        QScrollArea {border:0} #panel {background:LIGHT;border-radius:18px}
        #heading {font-weight:700;font-size:16px}
        QScrollBar {background:transparent;border:none;width:7px;height:7px}
        QScrollBar::handle {background:MUTED;border-radius:3px;min-width:24px;min-height:24px}
        QScrollBar::add-line,QScrollBar::sub-line {width:0;height:0}
        QSlider::groove:horizontal {height:5px;background:BG;border-radius:2px}
        QSlider::sub-page:horizontal {background:ACC;border-radius:2px}
        QSlider::handle:horizontal {background:ACC;border:3px solid white;width:16px;height:16px;margin:-9px 0;border-radius:11px}
        QCheckBox::indicator {background:BG;width:18px;height:18px;border-radius:9px}
        QCheckBox::indicator:checked {background:ACC;border:3px solid BG;width:12px;height:12px}
        QAbstractItemView {background:LIGHT;selection-background-color:ACC;selection-color:white}
        """.replace("BG", bg)
            .replace("ACC", accent)
            .replace("LIGHT", light)
            .replace("MUTED", muted)
        )

    def bones(self):
        self.stage.bones = not self.stage.bones

    def play(self, i):
        self.stage.act = i
        self.stage.start = time.monotonic()
        for j, b in enumerate(self.moves):
            b.setChecked(i == j)
        if cur["sounds"] == "true":
            if i == 14:
                play_voice()
                return
            sound = {
                7: "tap",
                8: "tap2",
                9: "tap",
                11: "fall",
                12: "purr",
                15: "roll",
            }.get(i)
            if sound:
                QProcess.startDetached(
                    "pw-play",
                    [
                        "--volume=" + cur["volume"],
                        str(DATA / "Sounds" / (sound + ".wav")),
                    ],
                )

    def external(self):
        if not INI.exists() or INI.read_bytes() == self.last:
            return
        self.debounce.stop()
        load()
        self.last = INI.read_bytes()
        self.shelf()
        self.form(self.tab)

    def changed(self):
        self.debounce.start(110)

    def flush(self):
        self.debounce.stop()
        if sel not in builtins:
            thumb(sel)
            QPixmapCache.clear()
        save()
        self.last = INI.read_bytes()
        self.shelf()

    def closeEvent(self, e):
        if self.debounce.isActive():
            self.flush()
        super().closeEvent(e)

    def shelf(self):
        self.remove.setVisible(sel not in builtins)
        avatar = QPixmap(str(icon(sel)))
        self.avatar.setPixmap(
            avatar.scaled(38, 38, Qt.KeepAspectRatio, Qt.SmoothTransformation)
        )
        self.setWindowIcon(QIcon(avatar))
        w = QWidget()
        r = QHBoxLayout(w)
        r.setContentsMargins(0, 0, 0, 5)
        r.setSpacing(7)
        for k, s in styles.items():
            b = QToolButton()
            b.setCheckable(True)
            b.setChecked(k == sel)
            b.setCursor(Qt.PointingHandCursor)
            b.setToolButtonStyle(Qt.ToolButtonTextUnderIcon)
            b.setIcon(QIcon(str(icon(k))))
            b.setIconSize(QSize(72, 72))
            b.setFixedSize(91, 106)
            name = style_name(k, s["name"])
            b.setText(b.fontMetrics().elidedText(name, Qt.ElideRight, 81))
            b.setToolTip(name)
            b.clicked.connect(lambda checked=False, k=k: self.select(k))
            r.addWidget(b)
            if k == sel:
                chosen = b
        r.addStretch()
        self.gallery.setWidget(w)
        self.gallery.ensureWidgetVisible(chosen, 0, 0)

    def select(self, k):
        global sel
        if self.debounce.isActive():
            self.flush()
        sel = k
        self.flush()
        self.form(self.tab)

    def clone(self):
        global sel
        src = styles[sel]
        sel = "pet-" + uuid.uuid4().hex
        styles[sel] = dict(
            src,
            id=sel,
            name=tr("edit.copyName", name=style_name(src["id"], src["name"])),
        )

    def duplicate(self):
        self.clone()
        self.flush()
        self.form(0)

    def surprise(self):
        self.clone()
        s = styles[sel]
        s.update(
            name=tr("Сюрприз"),
            animal=str(random.randrange(5)),
            pattern=str(random.randrange(6)),
            accessory=str(random.randrange(4)),
        )
        for k in ["fur", "fur2", "eye", "inner", "accessoryColor"]:
            s[k] = QColor.fromHsv(
                random.randrange(360), random.randint(90, 205), random.randint(145, 245)
            ).name()[1:]
        self.flush()
        self.form(0)

    def delete(self):
        if sel in builtins:
            return
        if (
            QMessageBox.question(
                self, "Cat Cursor", tr("delete.ask", name=styles[sel]["name"])
            )
            == QMessageBox.Yes
        ):
            self.debounce.stop()
            del styles[sel]
            icon(sel).unlink(missing_ok=True)
            self.select("midnight")

    def edit(self, k, v):
        if self.tab == 5:
            cur[k] = str(v)
        else:
            if sel in builtins:
                self.clone()
            styles[sel][k] = str(v)
        self.changed()

    def form(self, i):
        sticker = int(styles[sel]["animal"]) == 5
        if sticker and i in (1, 2, 3):
            i = 0
        self.tab = i
        for j, b in enumerate(self.tabs):
            b.setEnabled(not sticker or j not in (1, 2, 3))
            b.setChecked(i == j)
        w = QWidget()
        v = QVBoxLayout(w)
        v.setContentsMargins(17, 16, 17, 16)
        v.setSpacing(11)
        v.addWidget(label(self.tabs[i].toolTip(), "heading"))
        s = styles[sel] if i != 5 else cur

        def note(text):
            n = label(text, "hint")
            n.setWordWrap(True)
            v.addWidget(n)

        def text(k, title, limit):
            v.addWidget(label(title))
            e = QLineEdit(s[k])
            e.setMaxLength(limit)
            e.textEdited.connect(lambda x: self.edit(k, x.replace("\\", "") or "Котик"))
            v.addWidget(e)

        def combo(k, title, names):
            v.addWidget(label(title))
            box = QComboBox()
            box.addItems([tr(value) for value in names])
            box.setCurrentIndex(int(s[k]))

            def changed(value):
                self.edit(k, value)
                if k == "animal":
                    if value == 5 and not styles[sel].get("imageFile"):
                        styles[sel].update(
                            emoji="🐸", imageFile=pictures.emoji("🐸") or ""
                        )
                    QTimer.singleShot(0, lambda: self.form(0))

            box.currentIndexChanged.connect(changed)
            v.addWidget(box)

        def slide(k, title, lo, hi, unit=100):
            line = row(v)
            line.addWidget(label(title))
            line.addStretch()
            value = label("", "hint")
            line.addWidget(value)
            slider = QSlider(Qt.Horizontal)
            slider.setRange(lo, hi)
            slider.setValue(round(float(s[k]) * unit))
            slider.setFixedHeight(24)

            def update(n):
                value.setText(str(n) + ("%" if k != "size" else ""))

            update(slider.value())
            slider.valueChanged.connect(
                lambda n: (self.edit(k, n if unit == 1 else n / unit), update(n))
            )
            v.addWidget(slider)

        def tint(k, title):
            line = row(v)
            line.addWidget(label(title))
            line.addStretch()

            def paint(x):
                b.setText("#" + x.upper())
                color = "white" if QColor("#" + x).lightness() < 145 else "#241b19"
                b.setStyleSheet(
                    "background:#"
                    + x
                    + ";color:"
                    + color
                    + ";border:1px solid #c7b8ac;"
                )

            def pick():
                color = QColorDialog.getColor(QColor(b.text()), self, tr(title))
                if color.isValid():
                    x = color.name()[1:]
                    self.edit(k, x)
                    paint(x)

            b = btn("", pick)
            paint(s[k])
            line.addWidget(b)

        def check(k, title):
            box = QCheckBox(tr(title))
            box.setChecked(s[k] == "true")

            def toggle(on):
                self.edit(k, flag(on))
                if k == "sounds" and on:
                    self.play(14)

            box.toggled.connect(toggle)
            v.addWidget(box)

        if i == 0:
            text("name", "Имя", 40)
            if sel in builtins:
                note("При изменении появится отдельная копия.")
            combo(
                "animal",
                "Персонаж",
                ["Кот", "Лиса", "Кролик", "Медведь", "Собака", "Картинка / эмодзи"],
            )
            if int(s["animal"]) == 5:
                v.addWidget(label("Эмодзи"))
                line = row(v)
                glyph = QLineEdit(s.get("emoji", ""))
                glyph.setMaxLength(48)
                line.addWidget(glyph)

                def artwork(path, emoji):
                    if not path:
                        return
                    self.edit("imageFile", path)
                    self.edit("emoji", emoji)
                    self.flush()
                    glyph.setText(emoji)

                def applyEmoji():
                    value = glyph.text().strip().replace(chr(92), "")
                    artwork(pictures.emoji(value), value)

                line.addWidget(btn("Применить", applyEmoji))
                glyph.returnPressed.connect(applyEmoji)
                v.addWidget(
                    btn("Выбрать картинку…", lambda: artwork(pictures.choose(self), ""))
                )
                v.addStretch()
                self.panel.setWidget(w)
                return
            combo(
                "pattern",
                "Рисунок",
                [
                    "Однотонный",
                    "Полосатый",
                    "Смокинг",
                    "Лоскутный",
                    "Колор-пойнт",
                    "Пятна",
                ],
            )
            tint("fur", "Основной цвет")
            tint("fur2", "Второй цвет")
            tint("inner", "Внутри ушей")
        if i == 1:
            slide("eyeSize", "Размер глаз", 60, 140)
            slide("pupilSize", "Размер зрачков", 30, 95)
            tint("eye", "Радужка")
            tint("pupil", "Зрачки")
            check("nose", "Показать нос")
        if i == 2:
            for args in [
                ("chub", "Тело", 80, 135),
                ("head", "Голова", 80, 125),
                ("ears", "Уши", 50, 150),
                ("tail", "Хвост", 40, 130),
                ("fluff", "Пушистость", 80, 300),
            ]:
                slide(*args)
        if i == 3:
            combo(
                "accessory",
                "Украшение",
                ["Без украшения", "Ошейник", "Бант", "Новогодняя шапка"],
            )
            tint("accessoryColor", "Цвет украшения")
        if i == 4:
            slide("outlineWidth", "Толщина обводки", 0, 200)
            tint("outline", "Цвет обводки")
            text("word", "Реплика", 10)
            tint("accent", "Сердечки")
            v.addWidget(btn("Показать реплику", lambda: self.play(14)))
        if i == 5:
            slide("size", "Размер питомца", 40, 240, 1)
            slide("opacity", "Непрозрачность", 30, 100)
            v.addWidget(label("Игрушка во время отдыха", "heading"))
            grid = QGridLayout()
            v.addLayout(grid)
            self.toyButtons = []

            def toy(j):
                self.edit("toy", TOYS[j])
                for n, b in enumerate(self.toyButtons):
                    b.setChecked(n == j)
                self.play(16 if j else 0)

            for j, title in enumerate(
                ["Нет", "Случайная", "Клубок", "Мышка", "Перо", "Рыбка"]
            ):
                b = btn(title, lambda j=j: toy(j), True)
                b.setChecked(cur["toy"] == TOYS[j])
                self.toyButtons.append(b)
                b.setStyleSheet(
                    "QPushButton {padding:8px 4px;border:1px solid #d7bfb0;}"
                )
                grid.addWidget(b, j // 3, j % 3)
            check("yarn", "Бросить клубок на рабочий стол")
            check("hideTyping", "Скрывать при печати")
            check("hideFull", "Скрывать в полноэкранном режиме")
            check("reactVolume", "Реагировать на громкость")
            check("shrinkMenu", "Уменьшать в меню")
            check("naps", "Засыпать во время отдыха")
            check("sounds", "Звуки питомца")
            slide("volume", "Громкость", 5, 100)
            auto = QCheckBox(tr("Запускать при входе в систему"))
            auto.setChecked(AUTO.exists())
            auto.toggled.connect(self.autostart)
            v.addWidget(auto)
            note(
                "Ctrl + Alt + Shift + C или средняя кнопка по значку в трее — показать или спрятать питомца."
            )
        v.addStretch()
        self.panel.setWidget(w)

    def autostart(self, on):
        if on:
            atomic(
                AUTO,
                (
                    "[Desktop Entry]\nType=Application\nName=Cat Cursor\nExec="
                    + str(BIN)
                    + "\n"
                ).encode(),
            )
        else:
            AUTO.unlink(missing_ok=True)


def main():
    app = QApplication(sys.argv)
    app.setApplicationName("Cat Cursor")
    app.setDesktopFileName("cat-cursor")
    name = str(
        Path(QStandardPaths.writableLocation(QStandardPaths.RuntimeLocation))
        / "cat-cursor-studio.sock"
    )
    client = QLocalSocket()
    client.connectToServer(name)
    if client.waitForConnected(200):
        return
    server = QLocalServer()
    server.setSocketOptions(QLocalServer.UserAccessOption)
    if not server.listen(name):
        QLocalServer.removeServer(name)
        if not server.listen(name):
            return
    editor = Studio()
    win = QScrollArea()
    win.setWindowTitle(editor.windowTitle())
    win.setFrameShape(QFrame.NoFrame)
    win.setWidgetResizable(True)
    win.setWidget(editor)
    win.resize(editor.size())

    def rebuild():
        nonlocal editor
        old = win.takeWidget()
        editor = Studio()
        editor.languageChanged.connect(rebuild)
        editor.form(old.tab)
        editor.stage.angle = old.stage.angle
        win.setWidget(editor)
        old.deleteLater()

    editor.languageChanged.connect(rebuild)
    app.aboutToQuit.connect(
        lambda: editor.flush() if editor.debounce.isActive() else None
    )

    def show():
        repeat = server.hasPendingConnections()
        if repeat:
            server.nextPendingConnection().deleteLater()
        win.showNormal()
        win.raise_()
        win.activateWindow()
        if repeat and os.getenv("HYPRLAND_INSTANCE_SIGNATURE"):
            QProcess.startDetached(
                "hyprctl", ["dispatch", 'hl.dsp.focus({window = "class:^cat-cursor$"})']
            )

    server.newConnection.connect(show)
    show()
    app.exec()


if __name__ == "__main__":
    main()
