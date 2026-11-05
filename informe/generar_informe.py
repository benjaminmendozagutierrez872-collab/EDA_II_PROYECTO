# -*- coding: utf-8 -*-
"""
Genera informe/informe.docx (formato IEEE, plantilla Universidad de Lima).

Uso (desde la carpeta del proyecto o desde informe/):
    python informe/generar_informe.py           -> genera el .docx
    python informe/generar_informe.py --word    -> ademas abre Word, actualiza los indices y guarda

Requisitos: pip install python-docx matplotlib
Los numeros se leen de informe/resultados.md (CORRIDA = numero de corrida del benchmark, opcion 98).
"""
import os
import re
import sys
import subprocess

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import FancyBboxPatch

from docx import Document
from docx.enum.section import WD_SECTION
from docx.enum.style import WD_STYLE_TYPE
from docx.enum.table import WD_TABLE_ALIGNMENT
from docx.enum.text import WD_ALIGN_PARAGRAPH, WD_BREAK
from docx.oxml import OxmlElement
from docx.oxml.ns import qn
from docx.shared import Cm, Pt, RGBColor, Inches

# ===================== CONFIGURACION =====================
CORRIDA = 2                       # que corrida del benchmark usar (1 = la primera)
SECCION = "651"
INTEGRANTES = [("Benjamín Mendoza Gutiérrez", "20246405"),
               ("José Ariel Ramos García", "20245821")]
FUENTE = "Calibri"
TAM_FUENTE = 11

CARPETA = os.path.dirname(os.path.abspath(__file__))
RUTA_RESULTADOS = os.path.join(CARPETA, "resultados.md")
RUTA_DOCX = os.path.join(CARPETA, "informe.docx")
CARPETA_FIG = os.path.join(CARPETA, "figuras")


# ===================== LECTURA DE resultados.md =====================
def tablas_markdown(texto):
    """Devuelve las tablas Markdown del texto como listas de filas (sin la fila ---)."""
    tablas, actual = [], []
    for linea in texto.splitlines():
        linea = linea.strip()
        if linea.startswith("|"):
            celdas = [c.strip() for c in linea.strip("|").split("|")]
            if not all(re.fullmatch(r":?-+:?", c) for c in celdas if c):
                actual.append(celdas)
        elif actual:
            tablas.append(actual)
            actual = []
    if actual:
        tablas.append(actual)
    return tablas


def leer_resultados():
    texto = open(RUTA_RESULTADOS, encoding="utf-8").read()
    bloques = texto.split("\n## Etapa 7: Benchmark")
    if len(bloques) <= CORRIDA:
        sys.exit(f"resultados.md solo tiene {len(bloques) - 1} corrida(s) del benchmark; se pidio la {CORRIDA}.")
    encabezado = bloques[CORRIDA].splitlines()[0]
    if "Release" not in encabezado:
        sys.exit("La corrida elegida no se compilo en Release: no usarla en el informe.")
    bloque = bloques[CORRIDA].split("\n## ")[0]
    ops, vol, mem = tablas_markdown(bloque)[:3]
    k = re.search(r"semana k = (\d+), mes k = (\d+)", bloque)

    seccion_hash = texto.split("## Tabla Hash")[1].split("\n## ")[0]
    hash_tabla = tablas_markdown(seccion_hash)[0]

    r = {}
    r["ops"] = [(fila[0], float(fila[1]), float(fila[2])) for fila in ops[1:]]
    r["k_semana"], r["k_mes"] = int(k.group(1)), int(k.group(2))
    r["vol"] = [dict(n=int(f[0]), carga=float(f[1]), busq=float(f[2]), desp=float(f[3]),
                     rango=float(f[4]), k=int(f[5])) for f in vol[1:]]
    r["mem"] = [(f[0], f[1], f[2], f[3]) for f in mem[1:-1]]
    r["mem_total"] = int(re.search(r"(\d+)", mem[-1][3]).group(1))
    r["hash"] = [dict(nombre=f[0], cantidad=int(f[1]), capacidad=int(f[2]), carga=float(f[3]),
                      colisiones=int(f[4]), usados=int(f[5]), cadena=int(f[6]), busq=float(f[7]))
                 for f in hash_tabla[1:]]
    if len(r["ops"]) != 11 or len(r["vol"]) != 4 or len(r["mem"]) != 5:
        sys.exit("El formato de resultados.md cambio: revisar leer_resultados().")
    return r


# ===================== FIGURAS (matplotlib) =====================
def caja(ax, x, y_top, w, titulo, atributos, metodos, lh=2.05, fs=7.2, color="#EAF1FB"):
    """Dibuja una caja tipo UML con la esquina superior izquierda en (x, y_top). Devuelve su alto."""
    n = 1 + len(atributos) + len(metodos)
    h = n * lh + 2.2 + (1.0 if atributos else 0) + (1.0 if metodos else 0)
    ax.add_patch(FancyBboxPatch((x, y_top - h), w, h, boxstyle="round,pad=0,rounding_size=0.8",
                                fc=color, ec="#2F4F7F", lw=1.0))
    y = y_top - 1.0 - lh / 2
    ax.text(x + w / 2, y, titulo, ha="center", va="center", fontsize=fs + 0.8, weight="bold")
    y -= lh / 2 + 0.5
    for grupo in (atributos, metodos):
        if not grupo:
            continue
        ax.plot([x, x + w], [y, y], color="#2F4F7F", lw=0.6)
        y -= 0.5 + lh / 2
        for linea in grupo:
            ax.text(x + 0.9, y, linea, ha="left", va="center", fontsize=fs, family="DejaVu Sans Mono")
            y -= lh
        y += lh / 2
    return h


def flecha(ax, x1, y1, x2, y2, texto="", estilo="-|>", ls="-", desplaz=(0, 0)):
    ax.annotate("", xy=(x2, y2), xytext=(x1, y1),
                arrowprops=dict(arrowstyle=estilo, color="#333333", lw=1.0, linestyle=ls,
                                shrinkA=0, shrinkB=0))
    if texto:
        ax.text((x1 + x2) / 2 + desplaz[0], (y1 + y2) / 2 + desplaz[1], texto, fontsize=6.6,
                ha="center", va="center", color="#333333",
                bbox=dict(fc="white", ec="none", pad=0.6))


def figura_clases(ruta):
    fig, ax = plt.subplots(figsize=(7.2, 7.2))
    fig.subplots_adjust(0, 0, 1, 1)
    ax.axis("off")

    # Fila 1: main, GestorPedidos y Archivos
    y2 = 100
    h_main = caja(ax, 0, y2 - 6, 20, "main", [], ["menú: 0-10, 98, 99", "solo interfaz"], color="#F3F3F3")
    h_arch = caja(ax, 80, y2 - 4, 20, "Archivos", [], ["leerCSV(ruta, ...)", "parsearLinea(...)",
                                                         "generarCSV(...)"], color="#F3F3F3")
    h_ges = caja(ax, 24, y2, 52, "GestorPedidos",
                 ["«dueño único de los Pedido: new/delete»", "- tabla: TablaHash, heap: MaxHeap",
                  "- arbol: ArbolRB", "- totalPedidos, montoTotalCentavos"],
                 ["+ cargarCSV()          + registrar()",
                  "+ buscarPedido()       + despachar(n)",
                  "+ primerosPorFecha()   + consultarRango()",
                  "+ actualizarEstado()   + cancelar()",
                  "+ mostrarDiagnostico() + ~GestorPedidos()"], color="#FFF4DD")
    flecha(ax, 20, y2 - 6 - h_main / 2, 24, y2 - 6 - h_main / 2)
    flecha(ax, 76, y2 - 4 - h_arch / 2, 80, y2 - 4 - h_arch / 2, ls="--")
    ax.text(22, y2 - 6 - h_main / 2 + 1.6, "usa", fontsize=6.4, ha="center")
    ax.text(78, y2 - 4 - h_arch / 2 + 1.6, "usa", fontsize=6.4, ha="center")
    # Fila 2: estructuras
    y3 = y2 - h_ges - 6
    h_hash = caja(ax, 0, y3, 31.5, "TablaHash",
                  ["- tabla: NodoHash**", "- capacidad: int (primo)", "- cantidad, colisiones",
                   "- tipo: TipoHash"],
                  ["+ insertar(Pedido*)", "+ buscar(id): Pedido*", "+ eliminar(id)", "- rehash()",
                   "- hashPolinomial(id)", "- hashSumaASCII(id)"])
    h_heap = caja(ax, 34.25, y3, 31.5, "MaxHeap",
                  ["- arreglo: Pedido**", "- capacidad, tamano"],
                  ["+ insertar(Pedido*)", "+ extraerMax(): Pedido*", "+ eliminarEnIndice(i)",
                   "+ construirHeapify(p, n)", "- siftUp(i)", "- siftDown(i, n)", "- intercambiar(i, j)"])
    h_rb = caja(ax, 68.5, y3, 31.5, "ArbolRB",
                ["- raiz, TNULL: NodoRB*"],
                ["+ insertar(Pedido*)", "+ eliminar(Pedido*)", "+ primerosN(n, salida)",
                 "+ consultarRango(d, h)", "- rotacionIzq/Der(x)", "- repararInsercion(k)",
                 "- repararEliminacion(x)", "+ esValidoRB()"])
    # Fila 4: nodos y Pedido
    y4 = y3 - max(h_hash, h_heap, h_rb) - 6
    h_nh = caja(ax, 0, y4 - 3, 25, "NodoHash", ["pedido: Pedido*", "siguiente: NodoHash*"], [])
    h_nrb = caja(ax, 75, y4 - 3, 25, "NodoRB", ["pedido: Pedido*", "color: ROJO | NEGRO",
                                                 "izq, der, padre: NodoRB*"], [])
    h_ped = caja(ax, 33.5, y4, 33, "Pedido", ["idPedido, dniCliente: string", "tipoEnvio, estado: string",
                                              "nivelPrioridad: int", "montoCentavos: long long",
                                              "fechaHora: long long", "indiceHeap: int"], [],
                 color="#E3F4E1")

    # Flechas
    flecha(ax, 32, y2 - h_ges, 15.75, y3, "1")
    flecha(ax, 50, y2 - h_ges, 50, y3, "1")
    flecha(ax, 68, y2 - h_ges, 84.25, y3, "1")
    flecha(ax, 12.5, y3 - h_hash, 12.5, y4 - 3, "lista enlazada")
    flecha(ax, 87.5, y3 - h_rb, 87.5, y4 - 3, "nodos")
    flecha(ax, 25, y4 - 3 - h_nh / 2, 33.5, y4 - 3 - h_nh / 2)
    flecha(ax, 75, y4 - 3 - h_nrb / 2, 66.5, y4 - 3 - h_nrb / 2)
    flecha(ax, 50, y3 - h_heap, 50, y4, "Pedido*")
    ax.text(29.25, y4 - 3 - h_nh / 2 + 2.0, "Pedido*", fontsize=6.4, ha="center")
    ax.text(70.75, y4 - 3 - h_nrb / 2 + 2.0, "Pedido*", fontsize=6.4, ha="center")
    # Ajustar el alto de la figura al contenido (misma escala en x e y)
    y_min = y4 - h_ped - 1
    ax.set_xlim(-1, 101)
    ax.set_ylim(y_min, 101)
    fig.set_size_inches(7.2, 7.2 * (101 - y_min) / 102)
    fig.savefig(ruta, dpi=220, bbox_inches="tight")
    plt.close(fig)


def figura_estados(ruta):
    fig, ax = plt.subplots(figsize=(7.0, 2.7))
    ax.set_xlim(0, 100)
    ax.set_ylim(0, 41)
    ax.axis("off")

    def estado(x, y, w, titulo, sub, color):
        ax.add_patch(FancyBboxPatch((x, y), w, 9, boxstyle="round,pad=0,rounding_size=2",
                                    fc=color, ec="#2F4F7F", lw=1.0))
        ax.text(x + w / 2, y + 6, titulo, ha="center", va="center", fontsize=8.5, weight="bold")
        ax.text(x + w / 2, y + 2.6, sub, ha="center", va="center", fontsize=6.8)

    estado(2, 24, 24, "Pendiente", "Hash + Árbol + Heap", "#FFF4DD")
    estado(38, 24, 24, "EnTransito", "Hash + Árbol", "#EAF1FB")
    estado(74, 24, 24, "Entregado", "Hash + Árbol", "#E3F4E1")
    estado(26, 2, 30, "Cancelado = eliminado", "sale de todo y se hace delete", "#F9E0E0")
    flecha(ax, 26, 28.5, 38, 28.5)
    ax.text(32, 35.8, "despachar (extraerMax)\no actualizar (eliminarEnIndice)", ha="center", va="center",
            fontsize=6.5)
    flecha(ax, 62, 28.5, 74, 28.5)
    ax.text(68, 32.2, "actualizar", ha="center", fontsize=6.5)
    flecha(ax, 14, 24, 33, 11, "cancelar", desplaz=(-3, 0))
    flecha(ax, 50, 24, 47, 11, "cancelar", desplaz=(3.5, 0))
    ax.text(86, 18.5, "No se puede cancelar\nni volver atrás", ha="center", va="center", fontsize=6.5,
            color="#8B0000")
    fig.savefig(ruta, dpi=220, bbox_inches="tight")
    plt.close(fig)


def figura_volumen(ruta, vol):
    n = [v["n"] for v in vol]
    busq = [v["busq"] for v in vol]                 # us
    desp = [v["desp"] * 1000 for v in vol]          # ms -> us
    rango = [v["rango"] * 1000 for v in vol]        # ms -> us
    fig, ax = plt.subplots(figsize=(6.2, 3.4))
    ax.loglog(n, rango, "s-", color="#C0504D", label="Rango de 1 mes, O(log n + k)")
    ax.loglog(n, desp, "o-", color="#4F81BD", label="Despacho de 100, O(100 log n)")
    ax.loglog(n, busq, "^-", color="#9BBB59", label="Búsqueda por ID, O(1)")
    ref = [rango[0] * x / n[0] for x in n]
    ax.loglog(n, ref, ":", color="gray", label="Referencia lineal O(n)")
    ax.set_xlabel("Número de pedidos N")
    ax.set_ylabel("Tiempo (µs)")
    ax.grid(True, which="major", ls="--", lw=0.5, alpha=0.6)
    ax.legend(fontsize=7.5, loc="upper left")
    ax.tick_params(labelsize=8)
    fig.tight_layout()
    fig.savefig(ruta, dpi=220)
    plt.close(fig)


def figura_hash(ruta, h):
    nombres = ["Suma ASCII", "Polinomial"]
    datos = [("Buckets usados", [x["usados"] for x in h], "{:d}"),
             ("Cadena más larga", [x["cadena"] for x in h], "{:d}"),
             ("Búsqueda promedio (µs)", [x["busq"] for x in h], "{:.4f}")]
    fig, ejes = plt.subplots(1, 3, figsize=(6.4, 2.3))
    for ax, (titulo, valores, fmt) in zip(ejes, datos):
        barras = ax.bar(nombres, valores, color=["#C0504D", "#4F81BD"], width=0.6)
        ax.set_title(titulo, fontsize=8.5)
        ax.tick_params(labelsize=7.5)
        ax.set_ylim(0, max(valores) * 1.22)
        for b, v in zip(barras, valores):
            ax.text(b.get_x() + b.get_width() / 2, b.get_height(), fmt.format(v), ha="center",
                    va="bottom", fontsize=7.5)
        ax.spines[["top", "right"]].set_visible(False)
    fig.tight_layout()
    fig.savefig(ruta, dpi=220)
    plt.close(fig)


# ===================== AYUDAS PARA EL DOCX =====================
def fijar_fuente(estilo, nombre, tam=None, negrita=None, color=RGBColor(0, 0, 0)):
    estilo.font.name = nombre
    rpr = estilo.element.get_or_add_rPr()
    rfonts = rpr.find(qn("w:rFonts"))
    if rfonts is None:
        rfonts = OxmlElement("w:rFonts")
        rpr.append(rfonts)
    for att in ("w:asciiTheme", "w:hAnsiTheme", "w:eastAsiaTheme", "w:cstheme"):
        if rfonts.get(qn(att)) is not None:
            del rfonts.attrib[qn(att)]
    for att in ("w:ascii", "w:hAnsi", "w:eastAsia", "w:cs"):
        rfonts.set(qn(att), nombre)
    if tam:
        estilo.font.size = Pt(tam)
    if negrita is not None:
        estilo.font.bold = negrita
    if color is not None:
        estilo.font.color.rgb = color


def campo(parrafo, instruccion, texto=""):
    """Inserta un campo de Word (TOC, SEQ, PAGE...). 'texto' es lo que se ve antes de actualizar."""
    def fld(tipo):
        r = parrafo.add_run()
        e = OxmlElement("w:fldChar")
        e.set(qn("w:fldCharType"), tipo)
        r._r.append(e)
    fld("begin")
    r = parrafo.add_run()
    it = OxmlElement("w:instrText")
    it.set(qn("xml:space"), "preserve")
    it.text = instruccion
    r._r.append(it)
    fld("separate")
    parrafo.add_run(texto)
    fld("end")


def romano(n):
    valores = [(10, "X"), (9, "IX"), (5, "V"), (4, "IV"), (1, "I")]
    s = ""
    for v, letra in valores:
        while n >= v:
            s += letra
            n -= v
    return s


def sombrear(celda, color="D9D9D9"):
    tcpr = celda._tc.get_or_add_tcPr()
    shd = OxmlElement("w:shd")
    shd.set(qn("w:val"), "clear")
    shd.set(qn("w:color"), "auto")
    shd.set(qn("w:fill"), color)
    tcpr.append(shd)


class Informe:
    def __init__(self):
        self.doc = Document()
        self.num_fig = 0
        self.num_tab = 0
        self._configurar()

    # ---------- formato general ----------
    def _configurar(self):
        d = self.doc
        for s in d.sections:
            s.page_height, s.page_width = Cm(29.7), Cm(21.0)
            s.top_margin = s.bottom_margin = Cm(2.5)
            s.left_margin = s.right_margin = Cm(2.5)
            s.different_first_page_header_footer = True   # portada sin numero
            p = s.footer.paragraphs[0]
            p.alignment = WD_ALIGN_PARAGRAPH.CENTER
            campo(p, "PAGE", "1")

        normal = d.styles["Normal"]
        fijar_fuente(normal, FUENTE, TAM_FUENTE)
        pf = normal.paragraph_format
        pf.line_spacing = 1.15
        pf.space_after = Pt(6)
        pf.alignment = WD_ALIGN_PARAGRAPH.JUSTIFY

        for nombre, tam, antes, despues in (("Heading 1", 14, 0, 12), ("Heading 2", 12, 10, 4)):
            st = d.styles[nombre]
            fijar_fuente(st, FUENTE, tam, negrita=True)
            st.font.italic = False
            st.paragraph_format.space_before = Pt(antes)
            st.paragraph_format.space_after = Pt(despues)
            st.paragraph_format.alignment = WD_ALIGN_PARAGRAPH.LEFT
            st.paragraph_format.keep_with_next = True
        d.styles["Heading 1"].paragraph_format.page_break_before = True

        try:
            cap = d.styles["Caption"]
        except KeyError:
            cap = d.styles.add_style("Caption", WD_STYLE_TYPE.PARAGRAPH)
        fijar_fuente(cap, FUENTE, 9, negrita=False)
        cap.font.italic = False
        cap.paragraph_format.alignment = WD_ALIGN_PARAGRAPH.CENTER
        cap.paragraph_format.space_before = Pt(4)
        cap.paragraph_format.space_after = Pt(8)

        # Word actualiza los campos (indices) al abrir el documento
        ajustes = d.settings.element
        upd = OxmlElement("w:updateFields")
        upd.set(qn("w:val"), "true")
        ajustes.append(upd)

    # ---------- bloques de texto ----------
    def h1(self, texto):
        self.doc.add_heading(texto, level=1)

    def h2(self, texto):
        self.doc.add_heading(texto, level=2)

    def p(self, texto, negrita_inicio=None):
        par = self.doc.add_paragraph()
        if negrita_inicio:
            par.add_run(negrita_inicio).bold = True
        par.add_run(texto)
        return par

    def vinetas(self, items):
        for it in items:
            par = self.doc.add_paragraph(style="List Bullet")
            if isinstance(it, tuple):
                par.add_run(it[0]).bold = True
                par.add_run(it[1])
            else:
                par.add_run(it)
            par.paragraph_format.space_after = Pt(3)

    def numerada(self, items):
        for it in items:
            par = self.doc.add_paragraph(style="List Number")
            if isinstance(it, tuple):
                par.add_run(it[0]).bold = True
                par.add_run(it[1])
            else:
                par.add_run(it)
            par.paragraph_format.space_after = Pt(3)

    def codigo(self, lineas):
        for i, linea in enumerate(lineas):
            par = self.doc.add_paragraph()
            par.alignment = WD_ALIGN_PARAGRAPH.LEFT
            pf = par.paragraph_format
            pf.space_after = Pt(0) if i < len(lineas) - 1 else Pt(8)
            pf.line_spacing = 1.0
            pf.left_indent = Cm(0.6)
            r = par.add_run(linea if linea else " ")
            r.font.name = "Consolas"
            r.font.size = Pt(8.5)
            ppr = par._p.get_or_add_pPr()
            shd = OxmlElement("w:shd")
            shd.set(qn("w:val"), "clear")
            shd.set(qn("w:fill"), "F2F2F2")
            ppr.append(shd)

    def salto_pagina(self):
        self.doc.add_paragraph().add_run().add_break(WD_BREAK.PAGE)

    # ---------- figuras y tablas IEEE ----------
    def figura(self, ruta, ancho_cm, pie):
        self.num_fig += 1
        par = self.doc.add_paragraph()
        par.alignment = WD_ALIGN_PARAGRAPH.CENTER
        par.paragraph_format.keep_with_next = True
        par.paragraph_format.space_after = Pt(0)
        par.add_run().add_picture(ruta, width=Cm(ancho_cm))
        cap = self.doc.add_paragraph(style="Caption")
        cap.add_run("Fig. ")
        campo(cap, r"SEQ Figura \* ARABIC", str(self.num_fig))
        cap.add_run(". " + pie)
        return self.num_fig

    def tabla(self, titulo, encabezado, filas, anchos_cm=None, alinear=None, tam=9):
        self.num_tab += 1
        cap = self.doc.add_paragraph(style="Caption")
        cap.paragraph_format.keep_with_next = True
        cap.add_run("TABLA ")
        campo(cap, r"SEQ Tabla \* ROMAN", romano(self.num_tab))
        cap.add_run(". " + titulo.upper())

        t = self.doc.add_table(rows=1 + len(filas), cols=len(encabezado))
        t.style = "Table Grid"
        t.alignment = WD_TABLE_ALIGNMENT.CENTER
        alinear = alinear or ["L"] + ["R"] * (len(encabezado) - 1)
        mapa = {"L": WD_ALIGN_PARAGRAPH.LEFT, "R": WD_ALIGN_PARAGRAPH.RIGHT, "C": WD_ALIGN_PARAGRAPH.CENTER}
        for i, fila in enumerate([encabezado] + filas):
            for j, valor in enumerate(fila):
                celda = t.cell(i, j)
                celda.text = ""
                par = celda.paragraphs[0]
                par.paragraph_format.space_after = Pt(0)
                par.paragraph_format.line_spacing = 1.0
                par.alignment = WD_ALIGN_PARAGRAPH.CENTER if i == 0 else mapa[alinear[j]]
                texto = str(valor)
                negrita = i == 0 or texto.startswith("**")
                r = par.add_run(texto.strip("*"))
                r.font.size = Pt(tam)
                r.bold = negrita
                if i == 0:
                    sombrear(celda)
                if anchos_cm:
                    celda.width = Cm(anchos_cm[j])
        self.doc.add_paragraph().paragraph_format.space_after = Pt(2)
        return self.num_tab

    def guardar(self, ruta):
        self.doc.save(ruta)


def num(x, dec=4):
    return f"{x:,.{dec}f}".replace(",", " ")


def entero(x):
    return f"{x:,d}".replace(",", " ")


# ===================== CONTENIDO =====================
def construir(r, figs):
    inf = Informe()
    d = inf.doc
    ops = {i: fila for i, fila in enumerate(r["ops"])}
    ms = lambda i: ops[i][1]
    us = lambda i: ops[i][2]
    vol = r["vol"]
    h_ascii, h_pol = r["hash"][0], r["hash"][1]
    mem_total = r["mem_total"]
    mem = {f[0]: int(f[3]) for f in r["mem"]}
    b_ped = mem["Pedido"]
    b_hash = mem["NodoHash"] + mem["Celda del arreglo de buckets (NodoHash*)"]
    b_rb = mem["NodoRB (incluye TNULL)"]
    b_heap = mem["Celda del heap (Pedido*)"]
    pct = lambda b: 100.0 * b / mem_total
    bytes_por_pedido = mem_total / 10000
    v1, v4 = vol[0], vol[-1]

    # ---------------- PORTADA ----------------
    lineas = [("Universidad de Lima", False, 40), ("Facultad de Ingeniería", False, 0),
              ("Carrera de Ingeniería de Sistemas", False, 0), ("Estructuras de Datos II", True, 60),
              ("Sistema Masivo de Gestión Logística y Despacho de Pedidos (E‑Commerce)", True, 24),
              ("Integrantes:", True, 60)]
    for nombre, codigo in INTEGRANTES:
        lineas += [(nombre, True, 6), (f"Código {codigo}", True, 0)]
    lineas += [(f"Sección: {SECCION}", False, 40), ("Docente: Willy Ugarte, Ph.D.", True, 6),
               ("Lima – Perú", False, 80), ("Noviembre del 2026", False, 0)]
    for texto, negrita, antes in lineas:
        par = d.add_paragraph()
        par.alignment = WD_ALIGN_PARAGRAPH.CENTER
        par.paragraph_format.space_before = Pt(antes)
        par.paragraph_format.space_after = Pt(4)
        run = par.add_run(texto)
        run.bold = negrita
        run.font.size = Pt(16 if texto.startswith("Sistema Masivo") else 13)

    # ---------------- INDICES ----------------
    for titulo, instr in (("CONTENIDO", r'TOC \o "1-2" \h \z \u'),
                          ("ÍNDICE DE FIGURAS", r'TOC \h \z \c "Figura"'),
                          ("ÍNDICE DE TABLAS", r'TOC \h \z \c "Tabla"')):
        par = d.add_paragraph()
        par.paragraph_format.page_break_before = True
        par.alignment = WD_ALIGN_PARAGRAPH.CENTER
        par.paragraph_format.space_after = Pt(18)
        run = par.add_run(titulo)
        run.bold = True
        run.font.size = Pt(14)
        campo(d.add_paragraph(), instr, "Clic derecho > Actualizar campos para generar el índice.")

    # ---------------- RESUMEN ----------------
    inf.h1("RESUMEN")
    inf.p("Este trabajo presenta el diseño, la implementación y la evaluación experimental de un sistema de "
          "gestión logística de pedidos para comercio electrónico, desarrollado en C++17 sin contenedores de la "
          "biblioteca estándar. El sistema combina tres estructuras de datos implementadas desde cero con memoria "
          "dinámica: una tabla hash con encadenamiento separado y rehash automático para la búsqueda por "
          "identificador, un max-heap indexado para despachar primero los pedidos más urgentes y un árbol "
          "Red-Black ordenado por fecha y hora para las consultas cronológicas y por rango. Las tres estructuras "
          "comparten un único objeto por pedido mediante punteros, lo que evita duplicar datos y concentra la "
          "gestión de memoria en una sola clase. Con 10 000 pedidos, la búsqueda por identificador tomó "
          f"alrededor de {us(1):.3f} µs, el despacho de 100 pedidos {ms(5):.2f} ms y una consulta de un mes "
          f"{us(8):.1f} µs, en concordancia con las complejidades O(1), O(k log n) y O(log n + k). Además, se "
          "comparó una función hash de suma ASCII con una polinomial: la primera concentró los datos en "
          f"{h_ascii['usados']} buckets y fue unas {h_ascii['busq'] / h_pol['busq']:.0f} veces más lenta. "
          "Finalmente, se analiza el efecto del volumen hasta 1 000 000 de pedidos y el impacto de la memoria "
          "caché.")
    inf.p("tabla hash, max-heap, árbol Red-Black, complejidad algorítmica, gestión de memoria, comercio "
          "electrónico.", negrita_inicio="Palabras clave: ")

    # ---------------- 1. INTRODUCCION ----------------
    inf.h1("1. INTRODUCCIÓN")
    inf.p("Una tienda en línea recibe un flujo continuo de pedidos que deben atenderse con rapidez. Sobre ese "
          "conjunto se repiten cuatro tipos de operaciones: ubicar un pedido concreto cuando un cliente consulta "
          "su estado, decidir cuál es el siguiente pedido que debe despacharse según su urgencia, revisar los "
          "pedidos en orden cronológico o dentro de un periodo para auditorías y reportes, y actualizar o "
          "cancelar pedidos a medida que avanzan. Si todos los pedidos se guardaran en un arreglo o en una lista, "
          "cada una de estas operaciones requeriría recorrer los datos completos, con un costo O(n) que se vuelve "
          "inaceptable cuando el volumen crece a cientos de miles o millones de registros.")
    inf.p("El objetivo general del proyecto es diseñar, implementar y evaluar un sistema de gestión de pedidos "
          "que atienda de forma eficiente la búsqueda, el despacho por prioridad y la consulta cronológica sobre "
          "volúmenes masivos, utilizando estructuras de datos implementadas desde cero en C++. Los objetivos "
          "específicos son:")
    inf.vinetas([
        "Implementar una tabla hash con encadenamiento separado, tamaño primo y rehash, para buscar pedidos por "
        "identificador en tiempo O(1) promedio.",
        "Implementar un max-heap indexado que permita despachar el pedido más urgente y retirar un pedido "
        "arbitrario en O(log n).",
        "Implementar un árbol Red-Black con clave compuesta (fecha y hora, identificador) para consultas "
        "ordenadas y por rango en O(log n + k).",
        "Integrar las tres estructuras compartiendo un único objeto por pedido, sin fugas ni accesos inválidos "
        "de memoria.",
        "Medir experimentalmente cada operación y contrastar los tiempos con la complejidad teórica."])
    inf.p("La elección de las estructuras es la decisión central del diseño, porque ninguna estructura por sí "
          "sola resuelve bien los tres patrones de acceso: la tabla hash encuentra un pedido en tiempo constante "
          "pero no conserva ningún orden; el heap entrega el elemento de mayor prioridad, pero no permite buscar "
          "ni recorrer en orden; y el árbol balanceado mantiene el orden cronológico, pero su búsqueda cuesta "
          "O(log n) [1], [2]. Combinarlas tiene un costo en memoria (punteros adicionales), a cambio de que cada "
          "operación se resuelva con la estructura más adecuada.")

    # ---------------- 2. ANTECEDENTES ----------------
    inf.h1("2. ANTECEDENTES")
    inf.p("Los sistemas de comercio electrónico trabajan con grandes volúmenes de pedidos sobre los que se "
          "repiten tres patrones de acceso: la consulta directa por una clave (el estado de un pedido), la "
          "selección del elemento más prioritario (la planificación del despacho) y el recorrido ordenado de un "
          "periodo (auditorías históricas y reportes). Cada patrón corresponde a una familia clásica de "
          "estructuras de datos, descritas en los textos de referencia de Cormen et al. [1] y Weiss [2].")
    inf.p("Las tablas hash permiten insertar, buscar y eliminar en tiempo esperado O(1), siempre que la función "
          "hash reparta bien las claves y el factor de carga se mantenga acotado. Cuando muchas claves caen en el "
          "mismo bucket, el rendimiento se degrada hacia O(n); por ello se recomienda usar tamaños primos, "
          "funciones que dependan de la posición de cada carácter y redimensionar la tabla cuando el factor de "
          "carga supera un umbral [1], [2].", negrita_inicio="Búsqueda en tiempo constante. ")
    inf.p("El heap binario fue presentado por Williams en 1964 como parte del algoritmo heapsort [4]. Ese "
          "mismo año, Floyd mostró que un heap puede construirse en tiempo lineal hundiendo los nodos desde el "
          "último padre hasta la raíz [5]. El heap es la implementación habitual de una cola de prioridad, en la "
          "que siempre se atiende primero el elemento más importante [1].", negrita_inicio="Colas de prioridad. ")
    inf.p("Los árboles Red-Black fueron formulados por Guibas y Sedgewick en 1978 como un marco bicolor para "
          "árboles balanceados [3]. Sus reglas de color garantizan una altura O(log n), por lo que la inserción, "
          "la eliminación y la búsqueda son logarítmicas en el peor caso, y permiten recorrer un rango en "
          "O(log n + k) [1]. Por estas garantías son la base de los contenedores asociativos ordenados de "
          "bibliotecas estándar como libstdc++ (std::map).",
          negrita_inicio="Índices ordenados para auditoría. ")
    inf.p("El proyecto sigue el enfoque del curso [6]: implementar estas tres estructuras desde cero y "
          "combinarlas, de manera análoga a una tabla de base de datos con varios índices, donde los datos se "
          "guardan una sola vez y cada índice ofrece un camino de acceso distinto.")

    # ---------------- 3. ANALISIS TECNICO Y DISENO ----------------
    inf.h1("3. ANÁLISIS TÉCNICO Y DISEÑO")
    inf.h2("3.1 Arquitectura: un único Pedido y punteros compartidos")
    inf.p("Cada pedido se representa con un solo objeto Pedido creado con new por la clase GestorPedidos. "
          "La tabla hash, el heap y el árbol guardan únicamente punteros Pedido* y nunca liberan el objeto; "
          "solo el gestor hace new y delete. El monto se almacena en centavos (long long) para evitar errores de "
          "redondeo, y la fecha y hora como un entero AAAAMMDDhhmmss, de modo que comparar dos números equivale "
          "a comparar cronológicamente. El pedido guarda además indiceHeap, su posición en el heap (−1 si no "
          "está en él).")
    inf.h2("3.2 Tabla hash")
    inf.p("Se usa encadenamiento separado: cada bucket es una lista enlazada de NodoHash, y los nodos nuevos se "
          "insertan al inicio. Se implementaron dos funciones: la de clase, que suma los códigos ASCII del "
          "identificador, y una polinomial calculada por el método de Horner, h = (h · 31 + c) mod m, que es la "
          "que el sistema usa por defecto. La capacidad inicial es el primo 101; cuando el factor de carga "
          "α = n / m supera 0.75, la tabla crece al siguiente primo mayor o igual a 2m y los nodos existentes se "
          "reubican sin crear nodos nuevos. La inserción rechaza identificadores duplicados, y el contador de "
          "colisiones cumple siempre colisiones = n − buckets usados.")
    inf.h2("3.3 Max-heap indexado")
    inf.p("El heap es un arreglo dinámico propio Pedido** que duplica su capacidad al llenarse; los hijos del "
          "nodo i están en 2i+1 y 2i+2 y su padre en (i−1)/2. Un pedido tiene mayor prioridad si su nivel de "
          "prioridad es mayor; si empata, si su fecha y hora es más antigua; y si también empata, si su "
          "identificador es menor, de modo que el orden de despacho es determinista. La única función que mueve "
          "elementos es intercambiar(i, j), que actualiza el indiceHeap de ambos pedidos. siftUp sube un "
          "elemento mientras supere a su padre y siftDown lo baja hacia su hijo mayor. eliminarEnIndice(i) "
          "reemplaza la posición i con el último elemento, reduce el tamaño y llama a siftUp(i) y siftDown(i, n), "
          "de los cuales solo uno llega a mover el elemento; extraerMax es eliminarEnIndice(0). En la carga "
          "masiva, los pedidos Pendiente se copian al arreglo y se aplica heapify de Floyd, desde n/2 − 1 hasta "
          "0, en O(n) [5]. Solo los pedidos Pendiente están en el heap.")
    inf.h2("3.4 Árbol Red-Black")
    inf.p("El árbol cumple las cinco propiedades Red-Black: todo nodo es rojo o negro, la raíz es negra, las "
          "hojas (el centinela TNULL) son negras, un nodo rojo no tiene hijos rojos y todos los caminos desde un "
          "nodo hasta sus hojas tienen la misma cantidad de nodos negros [1], [3]. La clave es compuesta, "
          "(fechaHora, idPedido), para que dos pedidos con la misma fecha y hora tengan claves distintas y la "
          "eliminación encuentre exactamente el nodo correcto. La inserción agrega el nodo rojo como en un BST y "
          "repararInsercion corrige el árbol recoloreando (tío rojo) o con rotaciones (casos triángulo y "
          "línea). La eliminación usa transplantar y el sucesor cuando el nodo tiene dos hijos; si el nodo que "
          "sale era negro, repararEliminacion resuelve los cuatro casos según el color del hermano.")
    inf.p("La consulta por rango usa poda: desde un nodo con fecha f solo se baja a la izquierda si f ≥ desde y "
          "solo a la derecha si f ≤ hasta, de modo que se visitan los k nodos del rango y dos caminos de borde, "
          "en O(log n + k). Los primeros 30 pedidos se obtienen con un recorrido in-order que se detiene al "
          "llegar a 30. El código base de clase tenía un error: repararInsercion leía k->padre->color cuando el "
          "nodo insertado era la raíz (padre nulo), lo que provocaba un fallo al insertar el primer nodo. Se "
          "corrigió así:")
    inf.codigo(["void ArbolRB::repararInsercion(NodoRB* k) {",
                "    if (k->padre == nullptr) { k->color = NEGRO; return; }  // k es la raiz",
                "    if (k->padre->padre == nullptr) return;   // el padre es la raiz (negra)",
                "    ...   // casos de clase sin cambios",
                "}"])
    inf.h2("3.5 Ciclo de vida y transiciones de estado")
    inf.p(f"Los estados solo avanzan (Fig. {inf.num_fig + 1}). Un pedido Pendiente pasa a EnTransito al ser despachado o "
          "actualizado, y en ese momento sale del heap; un pedido EnTransito pasa a Entregado. Ningún pedido "
          "vuelve a Pendiente, no se permite pasar directamente de Pendiente a Entregado y un pedido Entregado no "
          "puede cancelarse. Cancelar significa eliminar el pedido del sistema, en este orden: heap (si "
          "indiceHeap ≠ −1), árbol, hash, contadores y, al final, delete.")
    inf.figura(figs["estados"], 15.5, "Ciclo de vida de un pedido y estructuras en las que se encuentra en "
                                       "cada estado.")
    inf.h2("3.6 Complejidad de las operaciones")
    inf.p(f"La TABLA {romano(inf.num_tab + 1)} resume la complejidad temporal y espacial de todas las operaciones, donde n es el número "
          "de pedidos, m el número de buckets y k la cantidad de resultados.")
    inf.tabla("Complejidad temporal y espacial de las operaciones",
              ["Estructura / operación", "Tiempo promedio", "Peor caso", "Espacio adicional"],
              [["Hash: insertar, buscar, eliminar", "O(1)", "O(n)", "O(1)"],
               ["Hash: rehash", "O(n) (O(1) amortizado)", "O(n)", "O(n + m)"],
               ["Heap: insertar", "O(log n) amortizado", "O(n) al duplicar", "O(1)"],
               ["Heap: extraerMax, eliminarEnIndice", "O(log n)", "O(log n)", "O(1)"],
               ["Heap: construirHeapify (Floyd)", "O(n)", "O(n)", "O(1)"],
               ["Árbol RB: insertar, eliminar", "O(log n)", "O(log n)", "O(log n) por recursión*"],
               ["Árbol RB: primeros 30", "O(log n + 30)", "O(log n + 30)", "O(log n)"],
               ["Árbol RB: consulta por rango", "O(log n + k)", "O(log n + k)", "O(log n)"],
               ["Sistema: carga masiva de N pedidos", "O(N log N)", "O(N log N)", "O(N)"],
               ["Sistema: registrar, actualizar, cancelar", "O(log n)", "O(n)**", "O(1)"],
               ["Sistema: despachar k pedidos", "O(k log n)", "O(k log n)", "O(k)"],
               ["Sistema: estadísticas generales", "O(1)", "O(1)", "O(1)"],
               ["Memoria total de las estructuras", "—", "—", "O(n + m)"]],
              anchos_cm=[6.2, 3.6, 3.0, 3.6], alinear=["L", "C", "C", "C"])
    inf.p("* Solo los recorridos (in-order, rango, validación) son recursivos; la inserción y la eliminación "
          "son iterativas y usan O(1) espacio adicional. ** El peor caso O(n) proviene de la tabla hash cuando "
          "todas las claves colisionan.").runs[0].font.size = Pt(9)

    # ---------------- 4. IMPLEMENTACION ----------------
    inf.h1("4. IMPLEMENTACIÓN")
    inf.p("El sistema se desarrolló en C++17 con Code::Blocks 20.03 y GCC 14.2 (MinGW-w64), con -Wall -Wextra "
          "y sin advertencias. No se usó ningún contenedor de la biblioteca estándar ni <algorithm>: todos los "
          f"arreglos y nodos se crean con new. La Fig. {inf.num_fig + 1} muestra el diagrama de clases: main solo "
          "implementa el menú, GestorPedidos coordina las estructuras y las estadísticas O(1), y Archivos lee y "
          "valida el CSV y genera datos de prueba. Los principales desafíos de memoria fueron:")
    inf.figura(figs["clases"], 15.5, "Diagrama de clases. Las tres estructuras apuntan al mismo Pedido, cuyo "
                                      "único dueño es GestorPedidos.")
    inf.vinetas([
        ("Dueño único. ", "Solo GestorPedidos hace new y delete; al registrar, el pedido se crea después de "
                          "confirmar en la hash que su identificador no existe."),
        ("Orden de cancelación. ", "El delete va al final, porque el árbol y la hash aún leen la fecha y el "
                                   "identificador para ubicar el pedido."),
        ("Destructores. ", "~GestorPedidos borra los pedidos recorriendo la hash; luego cada estructura libera "
                           "solo sus nodos y arreglos, sin leer campos del pedido."),
        ("Copia desactivada. ", "Constructor de copia y asignación = delete: una copia superficial compartiría "
                                "nodos y causaría liberaciones dobles."),
        ("Verificación. ", "La opción 99 valida las reglas Red-Black, el heap y sus índices, y que hash, árbol y "
                           "contadores coincidan, con una prueba de estrés de 1 000 cancelaciones. Además, con "
                           "AddressSanitizer, LeakSanitizer y UBSan [8] (g++ 13.3 en Ubuntu/WSL) se ejecutaron "
                           "todas las opciones, la prueba de estrés y el benchmark: 0 fugas y 0 accesos "
                           "inválidos.")])

    # ---------------- 5. RESULTADOS ----------------
    inf.h1("5. RESULTADOS")
    inf.p("Las mediciones se realizaron con la opción oculta 98 del programa, compilado en Release (-O2), en "
          "un equipo con procesador Intel Core i5-1035G1 y 8 GB de RAM, con Windows 11. Se usó "
          "chrono::steady_clock sin incluir la impresión en pantalla; cada medición se repitió 5 veces y se "
          "reporta el promedio. Las operaciones muy rápidas se promediaron internamente (búsquedas: 100 000 "
          "repeticiones; primeros 30: 1 000; rango: 100). Los datos provienen de pedidos_masivo.csv (10 000 "
          "pedidos generados con semilla fija).")
    inf.h2("5.1 Tiempos por operación")
    nombres_ops = ["Carga masiva (10 000 pedidos)", "Búsqueda por ID: primer pedido (PD-000001)",
                   "Búsqueda por ID: último pedido (PD-010000)", "Búsqueda por ID: inexistente (PD-999999)",
                   "Inserción individual (promedio de 100)", "Despacho de 100 pedidos urgentes",
                   "Consulta ordenada (primeros 30)",
                   f"Consulta por rango: 1 semana (k = {r['k_semana']})",
                   f"Consulta por rango: 1 mes (k = {r['k_mes']})",
                   "Actualización de 10 pedidos (Pendiente → EnTransito)", "Eliminación de 10 pedidos (cancelar)"]
    inf.tabla("Tiempos medidos por operación (10 000 pedidos)", ["Operación", "Tiempo (ms)", "Tiempo (µs)"],
              [[nombres_ops[i], num(ms(i), 4), num(us(i), 3)] for i in range(11)],
              anchos_cm=[9.5, 3.0, 3.0])
    inf.h2("5.2 Comparación de funciones hash")
    inf.tabla("Suma ASCII frente a función polinomial (10 000 pedidos)",
              ["Función", "Capacidad", "Factor de carga", "Colisiones", "Buckets usados", "Cadena más larga",
               "Búsqueda (µs)"],
              [[x["nombre"], entero(x["capacidad"]), f"{x['carga']:.3f}", entero(x["colisiones"]),
                entero(x["usados"]), entero(x["cadena"]), f"{x['busq']:.4f}"] for x in r["hash"]],
              anchos_cm=[2.6, 2.0, 2.1, 2.1, 2.2, 2.2, 2.2])
    inf.figura(figs["hash"], 15.5, "Distribución de las claves y tiempo de búsqueda con cada función hash.")
    inf.h2("5.3 Memoria estimada")
    nombres_mem = {"Pedido": "Pedido", "NodoHash": "NodoHash",
                   "Celda del arreglo de buckets (NodoHash*)": "Celda del arreglo de buckets (NodoHash*)",
                   "NodoRB (incluye TNULL)": "NodoRB (incluye el centinela TNULL)",
                   "Celda del heap (Pedido*)": "Celda del heap (Pedido*)"}
    filas_mem = [[nombres_mem[f[0]], f[1], f[2].replace("capacidad;", "capacidad;").replace("usadas", "usadas"),
                  entero(int(f[3]))] for f in r["mem"]]
    filas_mem.append(["**Total", "", "", f"**{entero(mem_total)} (≈ {mem_total / 1048576:.2f} MB)"])
    inf.tabla("Memoria estimada con sizeof para 10 000 pedidos", ["Elemento", "Bytes c/u", "Cantidad",
                                                                   "Total (bytes)"],
              filas_mem, anchos_cm=[6.0, 2.0, 4.6, 3.6])
    inf.p("Cada Pedido contiene cuatro objetos string de 32 bytes; como los textos tienen como máximo 15 "
          "caracteres, se almacenan dentro del propio string (optimización de cadenas cortas) y no requieren "
          "memoria adicional. No se incluye el espacio de control que agrega cada new.")
    inf.h2("5.4 Efecto del volumen")
    inf.tabla("Tiempos según el número de pedidos (promedio de 5 ejecuciones)",
              ["N", "Carga (ms)", "Búsqueda (µs)", "Despacho 100 (ms)", "Rango 1 mes (ms)", "k del mes"],
              [[entero(v["n"]), num(v["carga"], 2), num(v["busq"], 4), num(v["desp"], 4), num(v["rango"], 4),
                entero(v["k"])] for v in vol],
              anchos_cm=[2.4, 2.6, 2.6, 2.9, 2.9, 2.2], alinear=["R"] * 6)
    fig_volumen = inf.figura(figs["volumen"], 14.5, "Tiempo frente a N en escala log-log. La búsqueda es el promedio de "
                                       "10 000 identificadores distintos.")

    # ---------------- 6. DISCUSION ----------------
    inf.h1("6. DISCUSIÓN")
    inf.p(f"La búsqueda tardó {us(1):.3f}, {us(2):.3f} y {us(3):.3f} µs para el primer pedido, el último y uno "
          "inexistente: el tiempo no depende de la posición del pedido, como se espera de una tabla hash O(1). "
          f"La inserción ({us(4):.2f} µs), la actualización ({us(9) / 10:.2f} µs por pedido) y la cancelación "
          f"({us(10) / 10:.2f} µs por pedido) son operaciones O(log n) que, con n = 10 000, cuestan menos de "
          f"2 µs. Los primeros 30 pedidos se obtienen en {us(6):.2f} µs gracias al corte del in-order, y el rango "
          f"crece con k: {us(7):.1f} µs para una semana (k = {r['k_semana']}) y {us(8):.1f} µs para un mes "
          f"(k = {r['k_mes']}), lo que confirma el término k de O(log n + k).",
          negrita_inicio="¿Los tiempos coinciden con la teoría? ")
    inf.p(f"Los objetos Pedido ocupan la mayor parte ({pct(b_ped):.1f} %). Entre las estructuras, el árbol "
          f"Red-Black es la que más memoria usa: {entero(b_rb)} bytes ({pct(b_rb):.1f} %), porque cada nodo guarda "
          f"tres punteros de enlace, el puntero al pedido y el color. Le siguen la tabla hash, con "
          f"{entero(b_hash)} bytes entre nodos y buckets ({pct(b_hash):.1f} %), y el heap, con solo "
          f"{entero(b_heap)} bytes ({pct(b_heap):.1f} %), porque es un arreglo de punteros sin nodos. Si cada "
          f"estructura guardara su propia copia del pedido, se necesitarían {entero(2 * b_ped)} bytes más: el "
          "diseño con un único Pedido compartido evita triplicar los datos.",
          negrita_inicio="¿Qué estructura usa más memoria? ")
    inf.p("En la suma ASCII, todos los identificadores comparten el prefijo «PD-», de modo que el valor solo "
          "depende de la suma de los seis dígitos, que no supera 54; además, cualquier permutación de dígitos "
          "(PD-000012 y PD-000021) produce el mismo valor. Por eso los 10 000 pedidos se concentraron en "
          f"{h_ascii['usados']} buckets, con cadenas de hasta {h_ascii['cadena']} nodos, y la búsqueda fue "
          f"{h_ascii['busq'] / h_pol['busq']:.0f} veces más lenta ({h_ascii['busq']:.4f} frente a "
          f"{h_pol['busq']:.4f} µs). La función polinomial pondera cada carácter según su posición, ocupó "
          f"{entero(h_pol['usados'])} buckets y su cadena más larga tuvo {h_pol['cadena']} nodos.",
          negrita_inicio="Colisiones masivas: suma ASCII frente a polinomial. ")
    inf.p(f"Al pasar de 1 000 a 1 000 000 de pedidos, la búsqueda pasó de {v1['busq']:.4f} a {v4['busq']:.4f} µs "
          f"(unas {v4['busq'] / v1['busq']:.0f} veces más con 1 000 veces más datos) y el despacho de 100 pasó "
          f"de {v1['desp']:.4f} a {v4['desp']:.4f} ms, aunque log2 n solo se duplica (de ≈10 a ≈20). La causa es "
          f"la memoria caché: con unos {bytes_por_pedido:.0f} bytes por pedido, 1 000 000 de pedidos ocupan "
          f"cerca de {bytes_por_pedido * 1e6 / 1048576:.0f} MB, mucho más que la caché del procesador, y cada "
          "acceso a un nodo o pedido disperso en memoria debe ir a la RAM. El algoritmo realiza la misma cantidad "
          "de pasos, pero cada paso es más lento. Aun así, el crecimiento está muy por debajo del lineal "
          f"(Fig. {fig_volumen}). "
          f"En el rango de un mes, k creció de {v1['k']} a {entero(v4['k'])} y el tiempo creció en proporción "
          f"a k, más el mismo efecto de caché. La carga creció de {v1['carga']:.1f} a {num(v4['carga'], 1)} ms, "
          "algo más que lineal, como corresponde a N inserciones O(log N) en el árbol más la lectura del archivo.",
          negrita_inicio="Efecto de la caché con 1 000 000 de pedidos. ")

    # ---------------- 7. CONCLUSIONES ----------------
    inf.h1("7. CONCLUSIONES")
    inf.vinetas([
        "Se implementaron desde cero, con punteros y memoria dinámica, una tabla hash con rehash, un max-heap "
        "indexado y un árbol Red-Black con inserción y eliminación completas, e integradas en un sistema que "
        "cubre las nueve operaciones requeridas.",
        "Los tiempos medidos coinciden con la complejidad teórica: búsqueda constante independiente de la "
        "posición, operaciones de actualización por debajo de 2 µs y consultas por rango que crecen con k.",
        "La calidad de la función hash es tan importante como la estructura: la suma ASCII convirtió una "
        "búsqueda O(1) en una cercana a O(n), mientras que la polinomial mantuvo cadenas de a lo sumo "
        f"{h_pol['cadena']} nodos.",
        "Indexar el heap (indiceHeap) permitió retirar cualquier pedido en O(log n), lo que hizo posibles la "
        "actualización y la cancelación sin recorrer el arreglo.",
        "Con volúmenes grandes, la memoria caché influye tanto como la complejidad asintótica, por lo que la "
        "localidad de los datos es un factor a considerar en el diseño.",
        "El manejo manual de memoria en C++ exige definir con claridad quién es el dueño de cada objeto. "
        "Concentrar new y delete en una sola clase, fijar el orden de cancelación, desactivar las copias y "
        "verificar con herramientas como AddressSanitizer fue lo que permitió compartir punteros entre tres "
        "estructuras sin fugas ni accesos inválidos."])

    # ---------------- RESPONSABILIDADES ----------------
    inf.h1("RESPONSABILIDADES")
    inf.p(f"La TABLA {romano(inf.num_tab + 1)} detalla las responsabilidades de cada integrante del equipo.")
    inf.tabla("Responsabilidades de los integrantes", ["Integrante", "Responsabilidades"],
              [[INTEGRANTES[0][0],
                "Diseño de la arquitectura del sistema (objeto Pedido único compartido mediante punteros y clase "
                "GestorPedidos como dueña de la memoria). Implementación del código base: modelo Pedido, generador "
                "y lector de archivos CSV con validación, Tabla Hash con encadenamiento y rehash, Max-Heap indexado "
                "con heapify y Árbol Red-Black con inserción, eliminación y consulta por rango. Integración de las "
                "nueve funcionalidades en el menú, configuración del proyecto en Code::Blocks y del repositorio en "
                "GitHub, y desarrollo del módulo de mediciones (benchmark)."],
               [INTEGRANTES[1][0],
                "Revisión y mejora del código base: legibilidad, comentarios, validaciones de entrada y manejo de "
                "casos límite. Ejecución y verificación de los escenarios de prueba con los archivos pequeño y "
                "masivo, contraste de los resultados de la Tabla Hash, el Heap y el Árbol con lo esperado, y apoyo "
                "en la redacción y revisión de las secciones de Resultados y Discusión del informe."],
               ["Ambos",
                "Análisis del enunciado y definición de las decisiones de diseño, que fueron validadas con el "
                "docente en asesoría (estados, transiciones, cancelación y clave compuesta del árbol). Revisión "
                "conjunta del código de cada etapa, análisis de complejidad, interpretación de las mediciones, "
                "revisión final del informe y preparación de la sustentación."]],
              anchos_cm=[5.0, 11.0], alinear=["L", "L"], tam=10)

    # ---------------- RECOMENDACIONES ----------------
    inf.h1("RECOMENDACIONES")
    inf.numerada([
        ("Persistencia. ", "Guardar los cambios de estado y las cancelaciones en un archivo, para no perder la "
                           "información al cerrar el programa."),
        ("Mejor uso de la caché. ", "Reservar los nodos y pedidos en bloques contiguos (un pool de memoria) en "
                                    "lugar de un new por objeto, para mejorar la localidad con millones de "
                                    "pedidos y reducir el espacio de control de cada asignación."),
        ("Búsqueda por cliente. ", "Agregar un índice adicional por DNI (una tabla hash de DNI a lista de "
                                   "pedidos) para consultar todos los pedidos de un cliente."),
        ("Rehash incremental. ", "Repartir el rehash en varias inserciones para evitar la pausa O(n) al "
                                 "duplicar una tabla con millones de elementos."),
        ("Concurrencia. ", "Si varios operadores trabajaran a la vez, sincronizar el acceso a las estructuras "
                           "compartidas.")])

    # ---------------- REFERENCIAS ----------------
    inf.h1("REFERENCIAS")
    refs = [
        "T. H. Cormen, C. E. Leiserson, R. L. Rivest y C. Stein, Introduction to Algorithms, 4th ed. "
        "Cambridge, MA, USA: MIT Press, 2022.",
        "M. A. Weiss, Data Structures and Algorithm Analysis in C++, 4th ed. Boston, MA, USA: Pearson, 2014.",
        "L. J. Guibas y R. Sedgewick, “A dichromatic framework for balanced trees,” en Proc. 19th Annu. Symp. "
        "Foundations of Computer Science (SFCS), Ann Arbor, MI, USA, 1978, pp. 8–21.",
        "J. W. J. Williams, “Algorithm 232: Heapsort,” Commun. ACM, vol. 7, no. 6, pp. 347–348, jun. 1964.",
        "R. W. Floyd, “Algorithm 245: Treesort 3,” Commun. ACM, vol. 7, no. 12, p. 701, dic. 1964.",
        "W. Ugarte, “Heaps,” “Tablas Hash” y “Árboles Red-Black (hoja de ejercicios),” material del curso "
        "Estructuras de Datos II, Universidad de Lima, Lima, Perú, 2026.",
        "ISO/IEC 14882:2017, Programming Languages — C++. Ginebra, Suiza: ISO, 2017.",
        "K. Serebryany, D. Bruening, A. Potapenko y D. Vyukov, “AddressSanitizer: A fast address sanity "
        "checker,” en Proc. USENIX Annu. Tech. Conf. (USENIX ATC), Boston, MA, USA, 2012, pp. 309–318."]
    for i, ref in enumerate(refs, 1):
        par = d.add_paragraph()
        par.paragraph_format.left_indent = Cm(0.9)
        par.paragraph_format.first_line_indent = Cm(-0.9)
        par.alignment = WD_ALIGN_PARAGRAPH.LEFT
        par.add_run(f"[{i}]\t{ref}")

    # ---------------- ANEXO A ----------------
    inf.h1("ANEXO A – USO DE INTELIGENCIA ARTIFICIAL")
    inf.p("Con autorización del docente, el equipo utilizó el asistente de inteligencia artificial Claude "
          "(Anthropic) como apoyo durante el desarrollo: para proponer y redactar partes del código siguiendo el "
          "estilo y las reglas del curso, detectar errores, preparar pruebas y apoyar la redacción de este "
          "informe. El diseño, las decisiones de arquitectura y sus restricciones fueron definidos por el equipo "
          "y consultados con el docente.")
    inf.p("Todo el código fue revisado, compilado y probado por los integrantes, incluidas las verificaciones "
          "automáticas de las estructuras, la prueba de estrés y la ejecución con AddressSanitizer. Los tiempos "
          "reportados provienen de ejecuciones reales del programa. Ambos integrantes comprenden y pueden "
          "explicar la totalidad del código entregado.")
    return inf


# ===================== WORD: ACTUALIZAR INDICES =====================
def actualizar_con_word(ruta):
    """Abre el .docx en Word (Windows), actualiza los campos e indices y guarda. Devuelve el numero de paginas."""
    ps = f"""
$ErrorActionPreference = 'Stop'
$w = New-Object -ComObject Word.Application
$w.Visible = $false
$w.DisplayAlerts = 0
try {{
  $d = $w.Documents.Open('{ruta}')
  $d.Fields.Update() | Out-Null
  foreach ($t in $d.TablesOfContents) {{ $t.Update() | Out-Null }}
  foreach ($t in $d.TablesOfFigures) {{ $t.Update() | Out-Null }}
  $d.Fields.Update() | Out-Null
  $d.Save()
  $d.ComputeStatistics(2)
  $d.Close()
}} finally {{ $w.Quit() }}
"""
    out = subprocess.run(["powershell", "-NoProfile", "-Command", ps], capture_output=True, text=True)
    if out.returncode != 0:
        print("No se pudo actualizar con Word:", out.stderr.strip()[:300])
        return None
    return out.stdout.strip().splitlines()[-1]


def main():
    r = leer_resultados()
    os.makedirs(CARPETA_FIG, exist_ok=True)
    figs = {k: os.path.join(CARPETA_FIG, f"fig_{k}.png") for k in ("clases", "estados", "hash", "volumen")}
    figura_clases(figs["clases"])
    figura_estados(figs["estados"])
    figura_hash(figs["hash"], r["hash"])
    figura_volumen(figs["volumen"], r["vol"])
    inf = construir(r, figs)
    inf.guardar(RUTA_DOCX)
    print(f"Generado: {RUTA_DOCX}  ({inf.num_fig} figuras, {inf.num_tab} tablas, corrida {CORRIDA})")
    if "--word" in sys.argv:
        paginas = actualizar_con_word(RUTA_DOCX)
        if paginas:
            print(f"Indices actualizados con Word. Paginas: {paginas}")


if __name__ == "__main__":
    main()
