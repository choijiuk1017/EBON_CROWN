from pathlib import Path
p=Path('output/exhibition/build_document.py')
s=p.read_text(encoding='utf-8-sig')
a=s.index("p=d.add_paragraph();p.paragraph_format.space_after=Pt(0);p.add_run().add_picture")
b=s.index("p=d.add_paragraph('자료 출처",a)
s=s[:a]+'''t=d.add_table(rows=1,cols=3);t.autofit=False
for col in t.columns:col.width=Cm(17.8/3)
for c,name,cap in zip(t.rows[0].cells,['boss-combat','flame-skill','exploration'],['보스 전투','화염 스킬','던전 탐험']):
 c.width=Cm(17.8/3)
 p=c.paragraphs[0];p.paragraph_format.space_after=Pt(0);p.alignment=1;p.add_run().add_picture(str(base/(name+'.png')),width=Cm(5.55))
 p=c.add_paragraph(cap);p.alignment=1;p.paragraph_format.space_after=Pt(0);p.runs[0].font.size=Pt(8)
'''+s[b:]
p.write_text(s,encoding='utf-8')
