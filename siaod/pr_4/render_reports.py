#!/usr/bin/env python3
"""Render the two Markdown reports as submission-ready DOCX files (python-docx)."""
from pathlib import Path
import re
from docx import Document
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.enum.table import WD_TABLE_ALIGNMENT, WD_CELL_VERTICAL_ALIGNMENT
from docx.shared import Cm, Pt
from docx.oxml import OxmlElement
from docx.oxml.ns import qn

ROOT = Path(__file__).resolve().parent
REPORTS = [
    ("report_pr_8_1.md", "Отчёт по практической работе № 8.1", "Алгоритмы кодирования и сжатия данных"),
    ("report_pr_8_2.md", "Отчёт по практической работе № 8.2", "Реализация алгоритмов на основе сокращения числа переборов"),
]

def set_cell_shading(cell, fill="D9E2F3"):
    pr = cell._tc.get_or_add_tcPr()
    shd = OxmlElement("w:shd"); shd.set(qn("w:fill"), fill); pr.append(shd)

def set_repeat_table_header(row):
    trPr = row._tr.get_or_add_trPr(); el = OxmlElement("w:tblHeader"); el.set(qn("w:val"), "true"); trPr.append(el)

def set_page_number(paragraph):
    paragraph.alignment = WD_ALIGN_PARAGRAPH.CENTER
    run = paragraph.add_run()
    begin = OxmlElement("w:fldChar"); begin.set(qn("w:fldCharType"), "begin")
    instr = OxmlElement("w:instrText"); instr.set(qn("xml:space"), "preserve"); instr.text = " PAGE "
    end = OxmlElement("w:fldChar"); end.set(qn("w:fldCharType"), "end")
    run._r.extend([begin, instr, end])

def setup(doc):
    sec = doc.sections[0]
    sec.top_margin = Cm(2); sec.bottom_margin = Cm(2); sec.left_margin = Cm(3); sec.right_margin = Cm(1.5)
    styles = doc.styles
    for name in ["Normal", "Body Text"]:
        st = styles[name]; st.font.name = "Times New Roman"; st.font.size = Pt(14)
        st._element.rPr.rFonts.set(qn("w:eastAsia"), "Times New Roman")
        st.paragraph_format.line_spacing = 1.5; st.paragraph_format.space_after = Pt(0)
        st.paragraph_format.first_line_indent = Cm(1.25)
    for name, size in [("Heading 1", 16), ("Heading 2", 14), ("Heading 3", 14)]:
        st = styles[name]; st.font.name = "Times New Roman"; st.font.size = Pt(size); st.font.bold = True
        st._element.rPr.rFonts.set(qn("w:eastAsia"), "Times New Roman")
        st.paragraph_format.first_line_indent = Cm(0); st.paragraph_format.keep_with_next = True
        st.paragraph_format.space_before = Pt(12); st.paragraph_format.space_after = Pt(6)
    sec.different_first_page_header_footer = True
    set_page_number(sec.footer.paragraphs[0])
    sec.first_page_footer.paragraphs[0].text = ""

def add_cover(doc, title, topic):
    for text, size, bold in [
        ("МИНИСТЕРСТВО НАУКИ И ВЫСШЕГО ОБРАЗОВАНИЯ\nРОССИЙСКОЙ ФЕДЕРАЦИИ", 12, True),
        ("ФЕДЕРАЛЬНОЕ ГОСУДАРСТВЕННОЕ БЮДЖЕТНОЕ\nОБРАЗОВАТЕЛЬНОЕ УЧРЕЖДЕНИЕ ВЫСШЕГО ОБРАЗОВАНИЯ", 12, True),
        ("«МИРЭА — Российский технологический университет»\nРТУ МИРЭА", 14, True),
    ]:
        p=doc.add_paragraph();p.alignment=WD_ALIGN_PARAGRAPH.CENTER;r=p.add_run(text);r.bold=bold;r.font.size=Pt(size)
    for _ in range(4): doc.add_paragraph()
    p=doc.add_paragraph();p.alignment=WD_ALIGN_PARAGRAPH.CENTER;r=p.add_run(title);r.bold=True;r.font.size=Pt(16)
    p=doc.add_paragraph();p.alignment=WD_ALIGN_PARAGRAPH.CENTER;r=p.add_run("Дисциплина: «Структуры и алгоритмы обработки данных»\nТема: " + topic);r.font.size=Pt(14)
    for _ in range(3):doc.add_paragraph()
    p=doc.add_paragraph();p.alignment=WD_ALIGN_PARAGRAPH.RIGHT;p.add_run("Выполнил: студент\nБондарев Г. Р.\nВариант 3\n\nПроверил: ____________________").font.size=Pt(14)
    for _ in range(5):doc.add_paragraph()
    p=doc.add_paragraph();p.alignment=WD_ALIGN_PARAGRAPH.CENTER;p.add_run("Москва\n2026").font.size=Pt(14)
    doc.add_page_break()

def clean_inline(text):
    text=re.sub(r'`([^`]*)`',r'\1',text)
    text=re.sub(r'\*\*([^*]+)\*\*',r'\1',text)
    text=re.sub(r'\*([^*]+)\*',r'\1',text)
    text=re.sub(r'!?\[([^\]]+)\]\([^)]*\)',r'\1',text)
    return text

def parse_table(lines, doc):
    rows=[]
    for ln in lines:
        if not ln.strip() or re.fullmatch(r'\|?\s*:?-+:?\s*(\|\s*:?-+:?\s*)+\|?',ln.strip()):continue
        cells=[clean_inline(x.strip()) for x in ln.strip().strip('|').split('|')]
        rows.append(cells)
    if not rows:return
    n=max(map(len,rows)); t=doc.add_table(rows=0,cols=n);t.style="Table Grid";t.alignment=WD_TABLE_ALIGNMENT.CENTER
    for ri,row in enumerate(rows):
        cells=t.add_row().cells
        for j in range(n):
            c=cells[j];c.vertical_alignment=WD_CELL_VERTICAL_ALIGNMENT.CENTER;c.text=row[j] if j<len(row) else ""
            for p in c.paragraphs:
                p.paragraph_format.first_line_indent=Cm(0);p.paragraph_format.line_spacing=1.0
                for r in p.runs:r.font.name="Times New Roman";r.font.size=Pt(10)
            if ri==0:
                set_cell_shading(c)
                for p in c.paragraphs:
                    for r in p.runs:r.bold=True
        if ri==0:set_repeat_table_header(t.rows[0])
    doc.add_paragraph()

def render(src, title, topic):
    doc=Document();setup(doc);add_cover(doc,title,topic)
    lines=src.read_text(encoding="utf-8").splitlines();i=0;in_code=False;code=[]
    while i<len(lines):
        line=lines[i];s=line.strip()
        if s=="```":
            if not in_code:in_code=True;code=[]
            else:
                p=doc.add_paragraph();p.paragraph_format.left_indent=Cm(.5);p.paragraph_format.first_line_indent=Cm(0);p.paragraph_format.line_spacing=1.0
                r=p.add_run("\n".join(code));r.font.name="Courier New";r.font.size=Pt(9)
                in_code=False
            i+=1;continue
        if in_code:code.append(line);i+=1;continue
        if s.startswith("---") or s.startswith(":::") or s.startswith("lang:") or s.startswith("toc-title:"):
            i+=1;continue
        if s.startswith("|"):
            block=[]
            while i<len(lines) and lines[i].strip().startswith("|"):block.append(lines[i]);i+=1
            parse_table(block,doc);continue
        if not s:i+=1;continue
        m=re.match(r'^(#{1,3})\s+(.*)$',s)
        if m:
            p=doc.add_paragraph(clean_inline(m.group(2)),style=f"Heading {len(m.group(1))}")
            if m.group(2).upper() in {"ВВЕДЕНИЕ","ЗАКЛЮЧЕНИЕ","СПИСОК ЛИТЕРАТУРЫ"}:p.alignment=WD_ALIGN_PARAGRAPH.CENTER
            i+=1;continue
        if re.match(r'^[-*]\s+',s):
            p=doc.add_paragraph(style="List Bullet");p.paragraph_format.first_line_indent=Cm(0);p.add_run(clean_inline(re.sub(r'^[-*]\s+','',s)));i+=1;continue
        if re.match(r'^\d+\.\s+',s):
            p=doc.add_paragraph();p.paragraph_format.left_indent=Cm(.75);p.paragraph_format.first_line_indent=Cm(-.75);p.add_run(clean_inline(s));i+=1;continue
        p=doc.add_paragraph(clean_inline(s));i+=1
    out=src.with_suffix('.docx');doc.save(out);print(out)

for md,title,topic in REPORTS:render(ROOT/md,title,topic)
