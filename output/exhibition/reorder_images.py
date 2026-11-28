from pathlib import Path
p=Path('output/exhibition/build_document.py');s=p.read_text(encoding='utf-8-sig')
s=s.replace("images=[('boss-combat','보스 전투'),('flame-skill','화염 스킬'),('exploration','던전 탐험'),('title','타이틀 화면'),('inventory','인벤토리'),('highlight-poster','근접 전투')]", "images=[('title','타이틀 화면'),('boss-combat','보스 전투'),('flame-skill','화염 스킬'),('exploration','던전 탐험'),('inventory','인벤토리'),('highlight-poster','근접 전투')]")
s=s.replace("d.save(base/'EBON_CROWN_전시_설명문_사진6장.docx')", "d.save(base/'EBON_CROWN_전시_설명문_타이틀우선.docx')")
p.write_text(s,encoding='utf-8')
