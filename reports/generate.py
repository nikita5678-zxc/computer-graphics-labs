"""Create reports from the supplied title-page template and real application captures."""
from pathlib import Path
import os
from xml.sax.saxutils import escape

from docx import Document
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.shared import Cm, Pt
from PIL import Image as PILImage
from reportlab.lib import colors
from reportlab.lib.enums import TA_CENTER, TA_JUSTIFY, TA_LEFT
from reportlab.lib.pagesizes import A4
from reportlab.lib.styles import ParagraphStyle
from reportlab.lib.units import cm
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
from reportlab.platypus import Image, KeepTogether, PageBreak, Paragraph, SimpleDocTemplate, Spacer

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "reports"

GEOMETRY = (
    "Сфера радиуса r = 0,5 построена процедурно по сферическим координатам: "
    "p = r·(sin θ cos φ, cos θ, sin θ sin φ), где θ = πv, φ = 2πu. "
    "Используются 10 секторов по долготе и 8 промежутков по широте. "
    "Получаются 99 записей вершин с учётом повторений на UV-шве и полюсах, "
    "140 треугольников и 420 индексов. В полюсах пропущены треугольники нулевой площади."
)

DATA = {
    1: {
        "title": "Основы 3D-графики",
        "condition": "Цель работы — освоить построение простой трёхмерной модели, передачу её геометрии в Vulkan и перспективное проецирование на экран. Вариант 5 — сфера (~100 вершин). Выполнено базовое задание на оценку 3: на сцене находится один объект постоянного цвета, приложение использует Vulkan, GLFW и Dear ImGui.",
        "method": [
            GEOMETRY,
            "Геометрия хранится в вершинном и индексном VkBuffer. Матрицы model, view и projection передаются в uniform buffer, связанный с одним VkDescriptorSet. Один вызов vkCmdDrawIndexed рисует сферу как список треугольников. Буфер глубины определяет видимость поверхностей.",
            "Вершинный шейдер вычисляет p_clip = P·V·M·p. Матрица M задаёт постоянный масштаб, V строится функцией lookAtRH. Перспективная матрица perspectiveRH_ZO использует глубину в диапазоне [0, 1], а знак элемента P[1][1] меняется для системы координат Vulkan. Фрагментный шейдер записывает постоянный голубой цвет.",
            "В ImGui доступны расстояние камеры и угол обзора; параметры обновляются каждый кадр. Реализован только базовый уровень: без нескольких объектов, анимации, процедурных цветов, переключения проекций и редактора трансформаций. Отсутствие освещения в первой работе соответствует её теме; освещение добавляется в работе №2.",
        ],
        "captions": [
            "Сфера в перспективной проекции при исходном расстоянии камеры. Заметен многоугольный силуэт сетки примерно из 100 вершин.",
            "После увеличения расстояния камеры объект занимает меньшую часть окна. Геометрия и цвет остаются прежними.",
        ],
        "conclusion": "В работе освоены процедурная генерация сферы, индексная отрисовка и передача матриц через uniform buffer. Проверено влияние расстояния камеры на перспективное изображение. Базовое задание варианта 5 выполнено.",
    },
    2: {
        "title": "Камера и освещение",
        "condition": "Цель работы — реализовать управляемую камеру и освещение по модели Блинна–Фонга. Вариант 5 — сфера из предыдущей работы. Базовое задание на оценку 3 включает один направленный источник, фоновое освещение и изменение параметров камеры, света и материала через ImGui.",
        "method": [
            GEOMETRY,
            "Нормаль каждой вершины направлена от центра сферы: N_local = normalize(p). Вершинный шейдер переводит позицию в мировые координаты, а нормаль преобразует матрицей transpose(inverse(mat3(M))). После интерполяции нормаль повторно нормализуется во фрагментном шейдере.",
            "Направление камеры задаётся углами yaw и pitch; матрица вида строится через lookAtRH. В ImGui изменяются позиция, поворот и поле зрения камеры. Направленный свет задаётся азимутом и углом возвышения; также изменяются его цвет и интенсивность, цвет и интенсивность ambient.",
            "Для Блинна–Фонга используются нормаль N, направление на свет L, направление на наблюдателя V и полувектор H = normalize(L + V). Диффузная часть: d = max(N·L, 0). Блик: s = max(N·H, 0)^n при d > 0. Итоговый цвет: C = A·Ca·Ia + (A·d + Ks·s)·Cl·Il, где A — альбедо, Ks — цвет блика, n — показатель степени блика. Все параметры материала изменяются в ImGui.",
            "Параметры сцены и модели размещены в двух uniform-буферах одного набора дескрипторов. Точечные и прожекторные источники, массивы света и их визуализация не добавлялись: они относятся к дополнительным заданиям.",
        ],
        "captions": [
            "Сфера освещена одним направленным источником; видны диффузный переход и блик Блинна–Фонга.",
            "Интенсивность направленного источника уменьшена до нуля. Остаётся только фоновое освещение ambient.",
        ],
        "conclusion": "Реализованы управляемая камера, процедурные нормали сферы и фрагментное освещение Блинна–Фонга. Параметры камеры, света, ambient и материала изменяются во время работы. Базовое задание выполнено.",
    },
    3: {
        "title": "Текстурирование",
        "condition": "Цель работы — загрузить изображение из файла и использовать его как альбедо модели. Вариант 5 — сфера. Выполнено базовое задание на оценку 3: одна текстура без дополнительных эффектов, динамический uniform buffer и вершинные/индексные данные в памяти GPU.",
        "method": [
            GEOMETRY,
            "Вершины содержат позицию, нормаль и UV. Текстурные координаты вычисляются вместе со сферой: u = φ/(2π), v = θ/π. Вдоль меридиана шва одинаковые позиции имеют разные u: 0 и 1. Благодаря этому интерполяция UV внутри последнего сектора не проходит через всё изображение.",
            "Файл lab3/assets/tiles.tga декодируется библиотекой stb_image в RGBA. Пиксели сначала записываются в staging-буфер, затем vkCmdCopyBufferToImage копирует их в VkImage формата R8G8B8A8_SRGB. Изображение переводится из TRANSFER_DST_OPTIMAL в SHADER_READ_ONLY_OPTIMAL и связывается с VkImageView и VkSampler с линейной фильтрацией.",
            "Вершинный и индексный VkBuffer имеют память DEVICE_LOCAL. Данные передаются из staging-буферов командой vkCmdCopyBuffer с последующим барьером. Для модели используется UNIFORM_BUFFER_DYNAMIC; шаг структуры выровнен по minUniformBufferOffsetAlignment, смещение передаётся в vkCmdBindDescriptorSets.",
            "Один набор дескрипторов связывает UBO сцены, динамический UBO модели и одну пару изображение–сэмплер. Во фрагментном шейдере альбедо берётся как texture(albedoTexture, UV).rgb и используется в модели Блинна–Фонга из работы №2. Push-константы и дополнительные текстурные эффекты не используются.",
        ],
        "captions": [
            "На сфере отображается изображение tiles.tga. Рисунок следует сферической UV-развёртке и освещается по Блинну–Фонгу.",
            "После изменения поворота камеры модель сместилась в кадре. Текстура остаётся закреплённой на геометрии.",
        ],
        "conclusion": "Освоены загрузка изображения, создание текстуры и сэмплера Vulkan, генерация сферических UV и перенос геометрии в VRAM через staging-буфер. Параметры модели передаются динамическим UBO. Базовое задание выполнено.",
    },
    4: {
        "title": "Наложение теней",
        "condition": "Цель работы — добавить карту теней от направленного источника. Вариант 5 — сфера, рядом с которой добавлен пол для приёма тени. Выполнено базовое задание на оценку 3: карта глубины создаётся каждый кадр через Dynamic Rendering, а основной проход сравнивает глубину через sampler2DShadow.",
        "method": [
            "Используется сфера из предыдущих работ: 99 записей вершин и 140 треугольников. Дополнительно создаётся прямоугольный пол из четырёх вершин и двух треугольников. Сфера имеет мировой радиус 0,9 и центр на высоте 0,9, поэтому касается пола y = 0. Сфера и пол используют одну текстуру и один динамический UBO с двумя записями.",
            "Создаётся отдельная карта глубины 2048×2048 с флагами DEPTH_STENCIL_ATTACHMENT и SAMPLED. Подбирается поддерживаемый формат D32_SFLOAT или D16_UNORM. Для её чтения создаётся VkSampler с compareEnable = VK_TRUE и compareOp = LESS.",
            "Первый проход начинается vkCmdBeginRendering без VkRenderPass и VkFramebuffer. Его конвейер содержит только вершинный шейдер shadow.vert. Световая матрица равна P_light·V_light: ортографическая проекция задаёт область карты, lookAtRH направляет взгляд от солнца к сцене. Перед рисованием задаётся depth bias, затем в карту выводятся сфера и пол.",
            "После vkCmdEndRendering барьер переводит карту из DEPTH_STENCIL_ATTACHMENT_OPTIMAL в DEPTH_STENCIL_READ_ONLY_OPTIMAL и делает записи глубины доступными фрагментному шейдеру. В основном проходе sampler2DShadow сравнивает глубину текущего фрагмента с записанной глубиной со стороны света. Координаты X и Y переводятся из [-1, 1] в [0, 1], координата Z уже находится в [0, 1].",
            "Коэффициент видимости умножает только прямое освещение; ambient сохраняется. ImGui позволяет изменять направление солнца, область ортографической проекции и постоянный/наклонный depth bias. Для запуска требуется Vulkan 1.3 с dynamicRendering. Тени от точечных и прожекторных источников относятся к дополнительному заданию и не реализуются.",
        ],
        "captions": [
            "Исходное положение солнца: сфера отбрасывает хорошо различимую тень на текстурированный пол.",
            "После изменения азимута солнца направление тени меняется; карта глубины пересчитывается каждый кадр.",
        ],
        "conclusion": "Реализованы проход глубины с Dynamic Rendering и выборка карты теней с аппаратным сравнением глубины. Проверено влияние направления света на положение тени. Параметры проекции карты и depth bias доступны в интерфейсе. Базовое задание выполнено.",
    },
}


def docx_paragraph(doc, text, heading=False):
    paragraph = doc.add_paragraph()
    paragraph.alignment = WD_ALIGN_PARAGRAPH.LEFT if heading else WD_ALIGN_PARAGRAPH.JUSTIFY
    paragraph.paragraph_format.space_after = Pt(7)
    paragraph.paragraph_format.line_spacing = 1.1
    paragraph.paragraph_format.first_line_indent = Cm(0 if heading else 1.0)
    if heading:
        paragraph.paragraph_format.keep_with_next = True
    run = paragraph.add_run(text)
    run.font.name = "Times New Roman"
    run.font.size = Pt(16 if heading else 12)
    run.bold = heading
    return paragraph


def picture_dimensions(path):
    with PILImage.open(path) as image:
        ratio = image.width / image.height
    width = min(15.5, 7.4 * ratio)
    return width, width / ratio


def make_docx(template, lab, data):
    doc = Document(template)
    title = doc.paragraphs[10]
    title.runs[0].text = f"Лабораторная работа №{lab}"
    topic = doc.paragraphs[15]
    topic.runs[0].text = data["title"]
    # Preserve the supplied title page and replace only its sample body.
    paragraphs = list(doc.paragraphs)
    for paragraph in paragraphs[37:]:
        paragraph._element.getparent().remove(paragraph._element)
    for paragraph in doc.paragraphs:
        paragraph.paragraph_format.space_before = Pt(0)
        paragraph.paragraph_format.space_after = Pt(0)
        paragraph.paragraph_format.line_spacing = 1.0
        if not paragraph.text.strip():
            for run in paragraph.runs:
                run.font.size = Pt(12)
    doc.add_page_break()
    docx_paragraph(doc, "Условие", True)
    docx_paragraph(doc, data["condition"])
    docx_paragraph(doc, "Метод решения", True)
    for text in data["method"]:
        docx_paragraph(doc, text)
    doc.add_page_break()
    docx_paragraph(doc, "Результаты", True)
    for index, name in enumerate(("default.png", "changed.png"), 1):
        path = ROOT / "verification" / "interactions" / f"lab{lab}" / name
        width, _ = picture_dimensions(path)
        paragraph = doc.add_paragraph()
        paragraph.alignment = WD_ALIGN_PARAGRAPH.CENTER
        paragraph.paragraph_format.space_after = Pt(2)
        paragraph.paragraph_format.keep_with_next = True
        paragraph.add_run().add_picture(str(path), width=Cm(width))
        paragraph = doc.add_paragraph(f"Рисунок {index}. {data['captions'][index - 1]}")
        paragraph.paragraph_format.space_after = Pt(7)
        paragraph.paragraph_format.line_spacing = 1
        for run in paragraph.runs:
            run.font.name = "Times New Roman"
            run.font.size = Pt(10)
    docx_paragraph(doc, "Выводы", True)
    docx_paragraph(doc, data["conclusion"])
    doc.core_properties.title = f"Лабораторная работа №{lab}. {data['title']}. Вариант 5"
    doc.core_properties.author = "И. О. Фамилия"
    doc.save(OUT / f"lab{lab}.docx")


def make_pdf(template, lab, data):
    font_dir = Path(os.environ.get("WINDIR", r"C:\Windows")) / "Fonts"
    if "TimesRU" not in pdfmetrics.getRegisteredFontNames():
        pdfmetrics.registerFont(TTFont("TimesRU", str(font_dir / "times.ttf")))
        pdfmetrics.registerFont(TTFont("TimesRUBold", str(font_dir / "timesbd.ttf")))
    body = ParagraphStyle("body", fontName="TimesRU", fontSize=12, leading=15,
                          alignment=TA_JUSTIFY, firstLineIndent=0.8*cm, spaceAfter=7)
    heading = ParagraphStyle("heading", fontName="TimesRUBold", fontSize=16, leading=19, spaceAfter=9)
    center = ParagraphStyle("center", fontName="TimesRU", fontSize=14, leading=18, alignment=TA_CENTER)
    title_style = ParagraphStyle("title", parent=center, fontName="TimesRUBold", fontSize=18, leading=23)
    caption = ParagraphStyle("caption", fontName="TimesRU", fontSize=10, leading=12, spaceAfter=8)
    story = []
    source = Document(template)
    for index in (0, 1, 3, 4):
        story.append(Paragraph(escape(source.paragraphs[index].text), center))
    story += [Spacer(1, 3.0*cm), Paragraph(f"Лабораторная работа №{lab}", title_style),
              Paragraph("по курсу «Компьютерная графика»", center), Spacer(1, 0.7*cm),
              Paragraph(data["title"], title_style), Paragraph("Вариант 5 — сфера", center),
              Spacer(1, 2.5*cm)]
    for index in (25, 26, 27):
        story.append(Paragraph(escape(source.paragraphs[index].text), center))
    story += [Spacer(1, 3.2*cm), Paragraph("Москва, 2026", center), PageBreak()]
    story += [Paragraph("Условие", heading), Paragraph(escape(data["condition"]), body),
              Paragraph("Метод решения", heading)]
    story += [Paragraph(escape(text), body) for text in data["method"]]
    story += [PageBreak(), Paragraph("Результаты", heading)]
    for index, name in enumerate(("default.png", "changed.png"), 1):
        path = ROOT / "verification" / "interactions" / f"lab{lab}" / name
        width, height = picture_dimensions(path)
        story.append(KeepTogether([
            Image(str(path), width=width*cm, height=height*cm), Spacer(1, 3),
            Paragraph(f"Рисунок {index}. {escape(data['captions'][index - 1])}", caption),
        ]))
    story += [Paragraph("Выводы", heading), Paragraph(escape(data["conclusion"]), body)]
    document = SimpleDocTemplate(str(OUT / f"lab{lab}.pdf"), pagesize=A4,
                                 rightMargin=2.5*cm, leftMargin=2.5*cm,
                                 topMargin=2*cm, bottomMargin=2*cm,
                                 title=f"Лабораторная работа №{lab}. Вариант 5", author="И. О. Фамилия")

    def page_number(canvas, doc):
        if doc.page > 1:
            canvas.setFont("TimesRU", 10)
            canvas.setFillColor(colors.black)
            canvas.drawCentredString(A4[0]/2, 1.2*cm, str(doc.page))

    document.build(story, onFirstPage=page_number, onLaterPages=page_number)


if __name__ == "__main__":
    import os
    template = OUT / "template.docx"
    if not template.is_file():
        import shutil
        original = next((Path.home() / "Downloads" / "Telegram Desktop").glob("3XX_*.docx"))
        shutil.copy2(original, template)
    for lab, data in DATA.items():
        make_docx(template, lab, data)
        make_pdf(template, lab, data)
        print(f"Created lab{lab}.docx and lab{lab}.pdf")
