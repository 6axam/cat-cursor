"""Studio language packs shared with Cat Cursor on Windows and macOS."""

import json
import os
import re
from pathlib import Path

from PySide6.QtCore import QLocale, QSaveFile, QIODevice, Qt, QTimer
from PySide6.QtWidgets import QFileDialog, QMenu, QMessageBox, QPushButton

_CONFIG = Path(os.getenv("XDG_CONFIG_HOME", Path.home() / ".config")) / "cat-cursor"
_ADDED = _CONFIG / "Languages"
_CHOICE = _CONFIG / "language"
_HERE = Path(__file__).resolve().parent
_PACKS = next(
    path / "Languages"
    for path in (
        _HERE,
        _HERE.parent,
        Path.home() / ".local/share/cat-cursor",
        Path("/usr/share/cat-cursor"),
    )
    if (path / "Languages/en.json").is_file()
)
_EN = json.loads((_PACKS / "en.json").read_text(encoding="utf-8-sig"))["texts"]
_RU = {
    "language.title": "Язык",
    "language.auto": "Как в системе",
    "language.add": "Добавить язык…",
    "language.create": "Создать перевод…",
    "language.remove": "Убрать этот перевод",
    "language.pick": "Выберите файл перевода (.json)",
    "language.added": "Перевод «{name}» добавлен. Переведено {done} из {total} строк. Остальные будут на английском.",
    "language.created": "Шаблон сохранён. Переведите текст справа в каждой строке и выберите «Добавить язык…».",
    "language.bad": "Не удалось использовать файл. Причина — {reason}",
    "language.badJson": "некорректный JSON или слишком большой файл.",
    "language.badEmpty": "нужны название языка и хотя бы одна переведённая строка.",
    "state.on": "Включён",
    "state.off": "Выключен",
    "stage.turn": "Тяните мышью, чтобы повернуть",
    "stage.bones": "Скелет",
    "gallery.title": "Питомцы",
    "gallery.delete": "Удалить",
    "gallery.surprise": "Случайный",
    "gallery.copy": "Создать копию",
    "delete.ask": "Удалить питомца «{name}» из галереи?",
    "delete.title": "Удаление питомца",
    "delete.warning": "Восстановить его не получится.",
    "edit.copyName": "{name} · копия",
    "edit.copyNote": "При изменении появится отдельная копия.",
    "edit.name": "Имя",
    "edit.character": "Персонаж",
    "edit.coat": "Шерсть",
    "edit.face": "Мордочка",
    "edit.shape": "Форма",
    "edit.extras": "Аксессуары",
    "edit.sticker": "Наклейка",
    "tab.cursor": "Курсор",
    "tab.style": "Стиль",
    "edit.pattern": "Рисунок",
    "edit.mainColour": "Основной цвет",
    "edit.secondColour": "Второй цвет",
    "edit.insideEars": "Внутри ушей",
    "edit.eyeSize": "Размер глаз",
    "edit.pupilSize": "Размер зрачков",
    "edit.eyes": "Радужка",
    "edit.pupils": "Зрачки",
    "edit.nose": "Показать нос",
    "edit.body": "Тело",
    "edit.head": "Голова",
    "edit.ears": "Уши",
    "edit.tail": "Хвост",
    "edit.fluff": "Пушистость",
    "edit.wearing": "Украшение",
    "edit.itsColour": "Цвет украшения",
    "edit.edgeWidth": "Толщина обводки",
    "edit.edgeColour": "Цвет обводки",
    "edit.says": "Реплика",
    "edit.hearts": "Сердечки",
    "edit.power": "Суперсила",
    "edit.powerColour": "Цвет суперсилы",
    "edit.emoji": "Эмодзи",
    "edit.emojiList": "Список эмодзи",
    "edit.ownPicture": "Выбрать картинку…",
    "picture.pick": "Выберите картинку. Лучше всего подойдёт PNG с прозрачным фоном.",
    "picture.files": "Изображения",
    "picture.bad": "Не удалось открыть изображение. Попробуйте PNG или JPEG.",
    "cursor.size": "Размер питомца",
    "cursor.opacity": "Непрозрачность",
    "cursor.naps": "Засыпать во время отдыха",
    "cursor.sounds": "Звуки питомца",
    "cursor.volume": "Громкость",
    "cursor.login": "Запускать при входе в систему",
    "cursor.hideArrow": "Скрыть обычный указатель",
    "cursor.dot": "Показывать точку при нажатии",
    "cursor.typing": "Отходить в сторону при наборе текста",
    "cursor.shortcut": "{keys} или средняя кнопка по значку в трее — показать или спрятать питомца.",
    "toy.title": "Игрушка во время отдыха",
    "toy.note": "Через несколько секунд бездействия. Игра закончится при движении мыши или нажатии клавиши.",
    "menu.yarnThrow": "Бросить клубок на рабочий стол",
    "menu.yarnAway": "Убрать клубок",
    "move.idle": "Покой",
    "move.walk": "Шаг",
    "move.run": "Бег",
    "move.sit": "Сидеть",
    "move.loading": "Загрузка",
    "move.sleep": "Сон",
    "move.wake": "Подъём",
    "move.leftPaw": "Левая лапа",
    "move.rightPaw": "Правая лапа",
    "move.bothPaws": "Обе лапы",
    "move.drag": "Тянуть",
    "move.fall": "Падение",
    "move.purr": "Мурчать",
    "move.stretch": "Потянуться",
    "move.meow": "Голос",
    "move.roll": "Кувырок",
    "move.play": "Играть",
    "animal.cat": "Кот",
    "animal.fox": "Лиса",
    "animal.bunny": "Кролик",
    "animal.bear": "Медведь",
    "animal.dog": "Собака",
    "animal.picture": "Картинка / эмодзи",
    "pattern.solid": "Однотонный",
    "pattern.tabby": "Полосатый",
    "pattern.tuxedo": "Смокинг",
    "pattern.patches": "Лоскутный",
    "pattern.points": "Колор-пойнт",
    "pattern.spots": "Пятна",
    "pattern.suit": "Костюм и маска",
    "pattern.hood": "Костюм и капюшон",
    "wear.none": "Без украшения",
    "wear.collar": "Ошейник",
    "wear.bow": "Бант",
    "wear.santa": "Новогодняя шапка",
    "wear.cape": "Плащ",
    "power.none": "Без суперсилы",
    "power.lightning": "Молния",
    "power.fire": "Огонь",
    "power.ice": "Лёд",
    "power.quake": "Землетрясение",
    "power.shadow": "Тень",
    "power.stars": "Звёздная пыль",
    "toy.none": "Нет",
    "toy.any": "Случайная",
    "toy.yarn": "Клубок",
    "toy.mouse": "Мышка",
    "toy.feather": "Перо",
    "toy.fish": "Рыбка",
    "surprise.names": "Сюрприз, Пиксель, Моти, Тофу, Комета, Зигги",
    "look.title": "Оформление",
    "look.yarn": "Клубочки",
    "look.parts": "Кошачьи детали",
}
# Linux-specific controls have no upstream translation keys.
_LOCAL = {
    "Скрывать при печати": (
        "Hide while typing",
        "Ocultar al escribir",
        "Masquer pendant la saisie",
        "入力中は隠す",
        "打字时隐藏",
    ),
    "Скрывать в полноэкранном режиме": (
        "Hide in full screen",
        "Ocultar en pantalla completa",
        "Masquer en plein écran",
        "全画面表示で隠す",
        "全屏时隐藏",
    ),
    "Реагировать на громкость": (
        "React to volume changes",
        "Reaccionar al volumen",
        "Réagir au volume",
        "音量の変更に反応",
        "响应音量变化",
    ),
    "Уменьшать в меню": (
        "Shrink in menus",
        "Reducir en los menús",
        "Réduire dans les menus",
        "メニューで縮小",
        "在菜单中缩小",
    ),
    "Применить": ("Apply", "Aplicar", "Appliquer", "適用", "应用"),
    "☀   Янтарная тема": (
        "☀   Amber theme",
        "☀   Tema ámbar",
        "☀   Thème ambre",
        "☀   琥珀色のテーマ",
        "☀   琥珀色主题",
    ),
    "✿   Розовая тема": (
        "✿   Rose theme",
        "✿   Tema rosa",
        "✿   Thème rose",
        "✿   ピンクのテーマ",
        "✿   粉色主题",
    ),
}
_KEYS = {v: k for k, v in _RU.items()}
_KEYS.update({"Показать реплику": "move.meow", "Котик": "animal.cat"})
_SLOTS = re.compile(r"\{([a-z]+)\}")


def _read(path):
    if not path.is_file() or path.stat().st_size > 1_000_000:
        raise ValueError("language.badJson")
    try:
        pack = json.loads(path.read_text(encoding="utf-8-sig"))
    except (ValueError, RecursionError):
        raise ValueError("language.badJson") from None
    if not isinstance(pack, dict) or not isinstance(pack.get("texts"), dict):
        raise ValueError("language.badEmpty")

    def field(key):
        s = pack.get(key)
        return (
            "".join(c for c in s if c.isprintable()).strip()[:40]
            if isinstance(s, str)
            else ""
        )

    texts = {
        k: v
        for k, v in pack["texts"].items()
        if k in _EN
        and isinstance(v, str)
        and v.strip()
        and len(v) <= 600
        and not re.search(r"[\ud800-\udfff]", v)
        and set(_SLOTS.findall(_EN[k])) <= set(_SLOTS.findall(v))
    }
    if not field("language") or not texts:
        raise ValueError("language.badEmpty")
    return dict(
        language=field("language"),
        code=field("code"),
        author=field("author"),
        texts=texts,
    )


def _catalog():
    packs = {"ru": dict(language="Русский", code="ru", texts=_RU)}
    for folder, prefix in ((_PACKS, ""), (_ADDED, "added/")):
        for path in sorted(folder.glob("*.json")):
            try:
                packs[prefix + path.stem] = _read(path)
            except (ValueError, OSError):
                continue
    return packs


def _match(locale):
    code = locale.replace("_", "-").lower()
    if code == "zh" or code.startswith("zh-"):
        return (
            "zh-hant"
            if "hant" in code or code.endswith(("-tw", "-hk", "-mo"))
            else "zh-hans"
        )
    return code.split("-")[0]


def _resolve(choice):
    if choice == "auto":
        for locale in QLocale.system().uiLanguages():
            for key, pack in _all.items():
                if _match(pack["code"]) == _match(locale):
                    return key
        return "en"
    return choice if choice in _all else "ru"


_all = _catalog()
try:
    _choice = _CHOICE.read_text(encoding="utf8").strip()
except (OSError, UnicodeError):
    _choice = "ru"
_current = _resolve(_choice)


def translate(text, **values):
    if text.startswith(("●   ", "○   ")):
        return text[:4] + translate(text[4:])
    if text in _LOCAL and _current != "ru":
        index = {"es": 1, "fr": 2, "ja": 3, "zh-hans": 4}.get(
            _match(_all[_current]["code"]), 0
        )
        return _LOCAL[text][index]
    if text.startswith("Ctrl + Alt + Shift + C или "):
        return translate("cursor.shortcut", keys="Ctrl + Alt + Shift + C")
    if text == "Сюрприз":
        return translate("surprise.names").split(",")[0].strip() or translate(
            "animal.cat"
        )
    if _current == "ru" and text not in _EN:
        return text
    key = _KEYS.get(text, text)
    value = _all[_current]["texts"].get(key, _EN.get(key, text))
    return _SLOTS.sub(lambda m: str(values.get(m[1], m[0])), value)


def style_name(key, fallback):
    key = "style." + key
    return _all[_current]["texts"].get(key, _EN.get(key, fallback))


def _write(path, data):
    path.parent.mkdir(parents=True, exist_ok=True)
    file = QSaveFile(str(path))
    if (
        not file.open(QIODevice.WriteOnly)
        or file.write(data) != len(data)
        or not file.commit()
    ):
        raise OSError(file.errorString())


def _add(path):
    pack = _read(path)
    parts = [pack["code"] or pack["language"], pack["author"]]
    stem = (
        "-".join(filter(None, (re.sub(r"[^\w-]", "", s) for s in parts))) or "language"
    )
    stem = stem[:60]
    _write(
        _ADDED / (stem + ".json"),
        json.dumps(pack, ensure_ascii=False, indent=2).encode(),
    )
    return "added/" + stem, pack


def language_button(parent, reload_language):
    button = QPushButton(_all[_current]["language"], parent)
    button.setToolTip(translate("language.title"))
    button.setAccessibleName(translate("language.title"))
    button.setCursor(Qt.PointingHandCursor)
    menu = QMenu(button)
    button.setMenu(menu)

    def message(text, error=False):
        box = QMessageBox(parent)
        box.setWindowTitle(translate("language.title"))
        box.setTextFormat(Qt.PlainText)
        box.setText(text)
        box.setIcon(QMessageBox.Warning if error else QMessageBox.Information)
        box.exec()

    def choose(key):
        global _choice, _all, _current
        try:
            if key == "create":
                filename, _ = QFileDialog.getSaveFileName(
                    parent,
                    translate("language.create"),
                    "language.json",
                    "JSON (*.json)",
                )
                if filename:
                    template = dict(
                        language="My language", code="", author="", texts=_EN
                    )
                    _write(
                        Path(filename),
                        json.dumps(template, indent=2, ensure_ascii=False).encode(),
                    )
                    message(translate("language.created"))
                return
            if key == "add":
                filename, _ = QFileDialog.getOpenFileName(
                    parent, translate("language.pick"), "", "JSON (*.json)"
                )
                if not filename:
                    return
                key, pack = _add(Path(filename))
                message(
                    translate(
                        "language.added",
                        name=pack["language"],
                        done=len(pack["texts"]),
                        total=len(_EN),
                    )
                )
            if key == "remove":
                path = _ADDED / (_current.split("/", 1)[1] + ".json")
                path.rename(path.with_suffix(".json.removed"))
                key = "ru"
            _write(_CHOICE, key.encode())
            _all = _catalog()
            _choice = key
            _current = _resolve(key)
            QTimer.singleShot(0, reload_language)
        except (ValueError, OSError) as exc:
            message(translate("language.bad", reason=translate(str(exc))), True)

    def item(title, key, radio=False):
        action = menu.addAction(title.replace("&", "&&"))
        action.setCheckable(radio)
        action.setChecked(radio and key == _choice)
        action.triggered.connect(lambda checked=False: choose(key))

    item(translate("language.auto"), "auto", True)
    menu.addSeparator()
    for key, pack in _all.items():
        author = pack.get("author") if key.startswith("added/") else ""
        item(pack["language"] + (f" ({author})" if author else ""), key, True)
    menu.addSeparator()
    item(translate("language.add"), "add")
    item(translate("language.create"), "create")
    if _current.startswith("added/"):
        item(translate("language.remove"), "remove")
    return button
