# -*- coding: utf-8 -*-
"""生成 docs/class-diagram.png —— 图书馆借阅管理系统 UML 类图。

用法： python docs/make_class_diagram.py
依赖： Pillow
"""
import os
from PIL import Image, ImageDraw, ImageFont

BASE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(BASE, "class-diagram.png")
FONTS = "C:/Windows/Fonts/"

F_NAME = ImageFont.truetype(FONTS + "msyhbd.ttc", 21)
F_MEM = ImageFont.truetype(FONTS + "msyh.ttc", 16)
F_TITLE = ImageFont.truetype(FONTS + "msyhbd.ttc", 30)
F_LEGEND = ImageFont.truetype(FONTS + "msyh.ttc", 16)

TITLE_H, LINE_H, PAD = 40, 25, 10
INK = (33, 37, 41)
BORDER = (60, 72, 88)
TITLE_BG = (226, 236, 248)
LINE = (60, 72, 88)
NOTE = (110, 118, 130)
BG = (255, 255, 255)


class Box:
    def __init__(self, name, attrs, methods, x, y, w, abstract=False):
        self.name, self.attrs, self.methods = name, attrs, methods
        self.x, self.y, self.w, self.abstract = x, y, w, abstract
        self.h = TITLE_H + PAD + len(attrs) * LINE_H
        if attrs and methods:
            self.h += PAD
        self.h += len(methods) * LINE_H + PAD

    @property
    def cx(self):
        return self.x + self.w // 2

    @property
    def right(self):
        return self.x + self.w

    @property
    def bottom(self):
        return self.y + self.h

    def draw(self, d):
        d.rectangle([self.x + 4, self.y + 4, self.right + 4, self.bottom + 4], fill=(233, 237, 242))
        d.rectangle([self.x, self.y, self.right, self.bottom], fill=BG, outline=BORDER, width=2)
        d.rectangle([self.x, self.y, self.right, self.y + TITLE_H], fill=TITLE_BG, outline=BORDER, width=2)
        title = self.name + ("  «抽象»" if self.abstract else "")
        tw = d.textlength(title, font=F_NAME)
        d.text((self.x + (self.w - tw) / 2, self.y + 8), title, font=F_NAME, fill=INK)
        yy = self.y + TITLE_H + PAD
        for a in self.attrs:
            d.text((self.x + PAD, yy), a, font=F_MEM, fill=INK)
            yy += LINE_H
        if self.attrs and self.methods:
            d.line([self.x, yy - PAD // 2, self.right, yy - PAD // 2], fill=BORDER, width=1)
            yy += PAD // 2
        for m in self.methods:
            d.text((self.x + PAD, yy), m, font=F_MEM, fill=INK)
            yy += LINE_H


def poly(d, pts, width=2):
    d.line(pts, fill=LINE, width=width, joint="curve")


def triangle(d, tip, tail, size=15):
    (x2, y2), (x1, y1) = tip, tail
    dx, dy = x2 - x1, y2 - y1
    n = max((dx * dx + dy * dy) ** 0.5, 1e-6)
    ux, uy = dx / n, dy / n
    px, py = -uy, ux
    d.polygon([(x2, y2),
               (x2 - ux * size + px * size * 0.6, y2 - uy * size + py * size * 0.6),
               (x2 - ux * size - px * size * 0.6, y2 - uy * size - py * size * 0.6)],
              fill=BG, outline=LINE)


def diamond(d, owner, other, size=18):
    (x1, y1), (x2, y2) = owner, other
    dx, dy = x2 - x1, y2 - y1
    n = max((dx * dx + dy * dy) ** 0.5, 1e-6)
    ux, uy = dx / n, dy / n
    px, py = -uy, ux
    hw = size * 0.5
    d.polygon([(x1, y1),
               (x1 + ux * size / 2 + px * hw, y1 + uy * size / 2 + py * hw),
               (x1 + ux * size, y1 + uy * size),
               (x1 + ux * size / 2 - px * hw, y1 + uy * size / 2 - py * hw)],
              fill=LINE, outline=LINE)


def arrow(d, tip, tail, size=13):
    (x2, y2), (x1, y1) = tip, tail
    dx, dy = x2 - x1, y2 - y1
    n = max((dx * dx + dy * dy) ** 0.5, 1e-6)
    ux, uy = dx / n, dy / n
    px, py = -uy, ux
    d.polygon([(x2, y2),
               (x2 - ux * size + px * size * 0.5, y2 - uy * size + py * size * 0.5),
               (x2 - ux * size - px * size * 0.5, y2 - uy * size - py * size * 0.5)],
              fill=LINE)


def note(d, xy, text, anchor="lm"):
    d.text(xy, text, font=F_LEGEND, fill=NOTE, anchor=anchor)


# --------------------------------------------------------------------------
#  类定义
# --------------------------------------------------------------------------
reader = Box("Reader", [
    "# id_, name_, department_ : string",
    "# password_ : string",
    "# maxBooks_, borrowDays_ : int",
], [
    "+ checkPassword(pw) : bool",
    "+ roleName() : string            = 0",
    "+ isAdmin() : bool",
    "+ clone() : Reader*              = 0",
], 80, 130, 560, abstract=True)

resource = Box("Resource", [
    "# id_ : int",
    "# isbn_, title_, author_, publisher_ : string",
    "# price_ : double",
    "# year_, totalCopies_, availableCopies_ : int",
], [
    "+ typeTag(), typeName() : string  = 0",
    "+ borrowDays() : int              = 0",
    "+ fineRatePerDay() : double       (默认 0.5)",
    "+ countsTowardQuota() : bool      (默认 true)",
    "+ clone() : Resource*             = 0",
    "+ writeTo(os) : void              = 0",
    "+ takeOneCopy() : bool",
], 1440, 130, 640, abstract=True)

CY = 620

student = Box("Student", [], [
    "+ roleName() = \"学生\"",
    "  5 本 / 30 天",
], 60, CY, 320)

teacher = Box("Teacher", [], [
    "+ roleName() = \"教师\"",
    "  10 本 / 60 天",
], 410, CY, 320)

admin = Box("Admin", [], [
    "+ roleName() = \"管理员\"",
    "+ isAdmin() = true",
], 760, CY, 300)

book = Box("Book", [], [
    "+ borrowDays() = 30",
    "+ typeTag() = \"BOOK\"",
], 1200, CY, 300)

magazine = Box("Magazine", [
    "- issue_ : int",
], [
    "+ borrowDays() = 7",
    "+ fineRatePerDay() = 1.0",
], 1540, CY, 300)

ebook = Box("EBook", [
    "- format_ : string",
], [
    "+ borrowDays() = 3",
    "+ fineRatePerDay() = 0.0",
    "+ countsTowardQuota() = false",
], 1880, CY, 340)

date = Box("Date", [
    "- year_, month_, day_ : int",
], [
    "+ toDayNumber() : long long",
    "+ operator+(int) : Date",
    "+ operator-(Date) : int",
    "+ toString() / parse(s)",
], 90, 1810, 420)

loan = Box("Loan", [
    "- readerId_ : string",
    "- resourceId_ : int",
    "- borrowDate_, dueDate_ : Date",
    "- returned_ : bool",
    "- returnDate_ : Date",
    "- finePaid_ : bool",
], [
    "+ overdueDays(today) : int",
    "+ toLine() / parseLine(s, out)",
], 560, 1240, 470)

library = Box("Library", [
    "- resources_ : vector<Resource*>",
    "- readers_ : vector<Reader*>",
    "- loans_ : vector<Loan>",
    "- today_ : Date",
], [
    "+ loadAll() / saveAll() : bool",
    "+ borrow(rid, resId, err) : bool",
    "+ returnResource(...) : bool",
    "+ fineOf() / unpaidFineOf()",
    "+ payFine(rid, paid, err) : bool",
    "+ setToday(d) / advanceDays(n)",
], 1130, 1240, 600)

ui = Box("ConsoleUI", [
    "- library_ : Library&",
], [
    "+ run() : int",
    "- adminMenu / readerMenu",
    "- adminLoanMenu / adminFineMenu",
    "- readerBorrow / readerReturn",
], 1880, 1240, 540)

W, H = 2560, 2110
img = Image.new("RGB", (W, H), BG)
d = ImageDraw.Draw(img)

title = "图书馆借阅管理系统  UML 类图"
tw = d.textlength(title, font=F_TITLE)
d.text(((W - tw) / 2, 34), title, font=F_TITLE, fill=INK)
d.line([(120, 92), (W - 120, 92)], fill=BORDER, width=2)

# ---- 继承线：Reader ----
ty = reader.bottom + 62
poly(d, [(reader.cx, reader.bottom), (reader.cx, ty)])
for b in (student, teacher, admin):
    poly(d, [(reader.cx, ty), (b.cx, ty)])
    poly(d, [(b.cx, ty), (b.cx, b.y)])

# ---- 继承线：Resource ----
ty2 = resource.bottom + 62
poly(d, [(resource.cx, resource.bottom), (resource.cx, ty2)])
for b in (book, magazine, ebook):
    poly(d, [(resource.cx, ty2), (b.cx, ty2)])
    poly(d, [(b.cx, ty2), (b.cx, b.y)])

# ---- 组合线 ----
poly(d, [(library.x + 150, library.y), (library.x + 150, 1150), (395, 1150), (395, reader.bottom + 4)])
poly(d, [(library.right - 150, library.y), (library.right - 150, 1160), (2440, 1160), (2440, 300), (resource.right, 300)])
poly(d, [(library.x, 1330), (loan.right, 1330)])
poly(d, [(library.x + 100, library.bottom), (library.x + 100, 1900), (date.right, 1900)])
poly(d, [(loan.cx, loan.bottom), (loan.cx, 1770), (date.cx + 90, 1770), (date.cx + 90, date.y)])

# ---- 关联：ConsoleUI -> Library ----
poly(d, [(library.right, 1290), (ui.x, 1290)])

# ---- 画类框 ----
for b in (reader, resource, student, teacher, admin, book, magazine, ebook,
          date, loan, library, ui):
    b.draw(d)

# ---- 箭头与菱形（画在最后，避免被覆盖）----
triangle(d, (reader.cx, reader.bottom), (reader.cx, reader.bottom + 40))
triangle(d, (resource.cx, resource.bottom), (resource.cx, resource.bottom + 40))

diamond(d, (library.x + 150, library.y), (library.x + 150, library.y + 40))
diamond(d, (library.right - 150, library.y), (library.right - 150, library.y + 40))
diamond(d, (library.x, 1330), (library.x - 40, 1330))
diamond(d, (library.x + 100, library.bottom), (library.x + 100, library.bottom - 40))
diamond(d, (loan.cx, loan.bottom), (loan.cx, loan.bottom + 40))
arrow(d, (ui.x, 1290), (ui.x - 40, 1290))

# ---- 标注 ----
note(d, (library.x + 160, library.y - 12), "1", "lb")
note(d, (library.right - 140, library.y - 12), "1", "lb")
note(d, (1180, 1158), "0..*", "mb")
note(d, (2380, 1160), "0..*", "mb")
note(d, (1100, 1318), "0..*", "mb")
note(d, (1080, 1888), "1", "mb")
note(d, (1830, 1278), "1       1", "lb")

# ---- 图例（放在右下方的空白处，避免与连线交叉）----
LX, LY = 1160, 860
d.rectangle([LX - 20, LY - 20, LX + 1080, LY + 190], outline=(196, 202, 210), width=1)
d.text((LX, LY), "图例", font=F_LEGEND, fill=INK)

poly(d, [(LX + 80, LY + 44), (LX + 210, LY + 44)])
triangle(d, (LX + 210, LY + 44), (LX + 250, LY + 44))
d.text((LX + 225, LY + 34), "继承 / 派生（is-a，基类端为空心三角）", font=F_LEGEND, fill=INK)

poly(d, [(LX + 80, LY + 92), (LX + 290, LY + 92)])
diamond(d, (LX + 80, LY + 92), (LX + 130, LY + 92))
d.text((LX + 305, LY + 82), "组合（has-a，拥有方负责 new / delete）", font=F_LEGEND, fill=INK)

poly(d, [(LX + 80, LY + 138), (LX + 290, LY + 138)])
arrow(d, (LX + 290, LY + 138), (LX + 250, LY + 138))
d.text((LX + 305, LY + 128), "单向关联 / 调用", font=F_LEGEND, fill=INK)

d.text((LX + 80, LY + 168),
       "多态：Library 只持有 Resource* / Reader*，借期与罚金由虚函数决定。",
       font=F_LEGEND, fill=NOTE)

img.save(OUT)
print("saved:", OUT, img.size)
