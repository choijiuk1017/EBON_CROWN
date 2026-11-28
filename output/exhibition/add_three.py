from pathlib import Path
p=Path('output/exhibition/build_document.py');s=p.read_text(encoding='utf-8-sig')
s=s.replace("for name in ['boss-combat','flame-skill','exploration']:","for name in ['boss-combat','flame-skill','exploration','title','inventory','highlight-poster']:")
a=s.index('t=d.add_table(rows=1,cols=3);t.autofit=False',s.index("d.add_paragraph('플레이 화면'"));b=s.index("p=d.add_paragraph('자료 출처",a)
s=s[:a]+'''t=d.add_table(rows=2,cols=3);t.autofit=False
for col in t.columns:col.width=Cm(17.8/3)
images=[('boss-combat','보스 전투'),('flame-skill','화염 스킬'),('exploration','던전 탐험'),('title','타이틀 화면'),('inventory','인벤토리'),('highlight-poster','근접 전투')]
for c,(name,cap) in zip([c for row in t.rows for c in row.cells],images):
 c.width=Cm(17.8/3)
 p=c.paragraphs[0];p.paragraph_format.space_after=Pt(0);p.alignment=1;p.add_run().add_picture(str(base/(name+'.png')),width=Cm(5.55))
 p=c.add_paragraph(cap);p.alignment=1;p.paragraph_format.space_after=Pt(5);p.runs[0].font.size=Pt(8)
'''+s[b:]
p.write_text(s,encoding='utf-8')
