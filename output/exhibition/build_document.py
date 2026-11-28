from pathlib import Path
from docx import Document
from docx.shared import Cm,Pt,RGBColor
from docx.oxml import OxmlElement
from docx.oxml.ns import qn
from PIL import Image
base=Path(__file__).resolve().parent
d=Document();s=d.sections[0];s.page_width=Cm(21);s.page_height=Cm(29.7)
s.top_margin=Cm(1.15);s.bottom_margin=Cm(1.1);s.left_margin=s.right_margin=Cm(1.6)
for name in ['Normal','Title','Heading 1']:
 st=d.styles[name];st.font.name='맑은 고딕';st._element.get_or_add_rPr().rFonts.set(qn('w:eastAsia'),'맑은 고딕');st.font.color.rgb=RGBColor.from_string('111111')
 st.paragraph_format.space_after=Pt(4)
d.styles['Normal'].font.size=Pt(9.5);d.styles['Normal'].paragraph_format.line_spacing=1.08
d.styles['Title'].font.size=Pt(27);d.styles['Title'].font.bold=True
d.styles['Heading 1'].font.size=Pt(11);d.styles['Heading 1'].paragraph_format.space_before=Pt(5)
p=d.add_paragraph('EBON CROWN','Title');p.paragraph_format.space_after=Pt(3)
p=d.add_paragraph('졸업작품 전시 안내');p.runs[0].font.size=Pt(10);p.runs[0].font.color.rgb=RGBColor.from_string('666666')
p=d.add_paragraph();p.paragraph_format.space_after=Pt(6)
for i,(a,b) in enumerate([('장르','3인칭 소울라이크 액션 RPG'),('엔진','UE 5.5'),('개발 언어','C++/Blueprint'),('플랫폼','Windows PC')]):
 if i:p.add_run('  |  ')
 p.add_run(a+' ').bold=True;p.add_run(b)
 for r in p.runs:r.font.size=Pt(8.5)
d.add_paragraph('작품 소개','Heading 1')
d.add_paragraph('적의 공격 패턴을 읽고, 공격과 회피의 타이밍을 선택하며 전진하는 3인칭 소울라이크 액션 RPG입니다. 무기별 고유 스킬과 연속 공격으로 보스에 도전하고, 탐험 중 얻은 재화로 능력치를 성장시키거나 무기를 강화할 수 있습니다. 세이브 포인트에서 회복하고 지역을 이동하며 모험을 이어갑니다.')
d.add_paragraph('조작법','Heading 1')
t=d.add_table(rows=1,cols=3);t.autofit=False
for c,w in zip(t.columns,[3.4,6.6,7.8]):c.width=Cm(w)
for c,txt in zip(t.rows[0].cells,['동작','키보드·마우스','게임패드  Xbox 표기']):c.text=txt
rows=[('이동 / 시점','W A S D / 마우스 이동','왼쪽 스틱 / 오른쪽 스틱'),('기본 공격 / 무기 스킬','마우스 왼쪽 버튼 / Q','RB / RT'),('구르기 / 달리기','C / 왼쪽 Shift 누르기','B 짧게 눌렀다 떼기 / B 길게 누르기'),('타깃 고정','마우스 가운데 버튼','오른쪽 스틱 클릭'),('상호작용','F','Y'),('포션 사용 / 변경','X / Z','X / 십자키 아래'),('인벤토리 / 일시정지','E / Esc','View / Menu'),('메뉴 선택 / 확인','방향키 / Enter','십자키 / A')]
for row in rows:
 for c,txt in zip(t.add_row().cells,row):c.text=txt
for row in t.rows:
 for c,w in zip(row.cells,[4.0,6.0,7.8]):c.width=Cm(w)
for col,w in zip(t.columns,[4.0,6.0,7.8]):col.width=Cm(w)
for i,row in enumerate(t.rows):
 for c in row.cells:
  pr=c._tc.get_or_add_tcPr();sh=OxmlElement('w:shd');sh.set(qn('w:fill'),'E9EDF1' if i==0 else ('F4F6F8' if i%2 else 'FFFFFF'));pr.append(sh)
  mar=OxmlElement('w:tcMar')
  for side in ['top','bottom','left','right']:
   e=OxmlElement('w:'+side);e.set(qn('w:w'),'65');e.set(qn('w:type'),'dxa');mar.append(e)
  pr.append(mar)
  for p in c.paragraphs:
   p.paragraph_format.space_after=Pt(1);p.paragraph_format.line_spacing=1.0
   for r in p.runs:r.font.size=Pt(8);r.bold=i==0
p=d.add_paragraph('게임패드는 Xbox 버튼명 기준입니다. B를 0.25초 이상 누르면 달리기로 전환됩니다.');p.paragraph_format.space_after=Pt(3)
for r in p.runs:r.font.size=Pt(7.5)
d.add_paragraph('플레이 화면','Heading 1')
# Preserve the exact source captures without cropping or compositing.
for name in ['boss-combat','flame-skill','exploration','title','inventory','highlight-poster']:
 im=Image.open(base/(name+'.webp')).convert('RGB');im.save(base/(name+'.png'))
print([(x,Image.open(base/(x+'.png')).size) for x in ['boss-combat','flame-skill','exploration']])
t=d.add_table(rows=2,cols=3);t.autofit=False
for col in t.columns:col.width=Cm(17.8/3)
images=[('title','타이틀 화면'),('boss-combat','보스 전투'),('flame-skill','화염 스킬'),('exploration','던전 탐험'),('inventory','인벤토리'),('highlight-poster','근접 전투')]
for c,(name,cap) in zip([c for row in t.rows for c in row.cells],images):
 c.width=Cm(17.8/3)
 p=c.paragraphs[0];p.paragraph_format.space_after=Pt(0);p.alignment=1;p.add_run().add_picture(str(base/(name+'.png')),width=Cm(5.55))
 p=c.add_paragraph(cap);p.alignment=1;p.paragraph_format.space_after=Pt(5);p.runs[0].font.size=Pt(8)
p=d.add_paragraph('자료 출처  github.com/choijiuk1017/EBON_CROWN · github.com/choijiuk1017/Portfolio')
p.paragraph_format.space_before=Pt(5);p.paragraph_format.space_after=Pt(0)
for r in p.runs:r.font.size=Pt(7);r.font.color.rgb=RGBColor.from_string('666666')
for st in d.styles:
 for bd in list(st.element.iter(qn('w:pBdr'))):bd.getparent().remove(bd)
d.core_properties.title='EBON CROWN 졸업작품 전시 설명문';d.core_properties.author='';d.core_properties.subject='작품 소개와 조작법'
d.save(base/'EBON_CROWN_전시_설명문_타이틀우선.docx')



